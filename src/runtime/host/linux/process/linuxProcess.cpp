// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "linuxProcess.h"
#include <cerrno>
#include <cstring>
#include <fstream>
#include <signal.h>
#include <sys/wait.h>
#include <sys/prctl.h>

bool setSelfProcessName(const std::string& name)
{
    if (name.empty())
    {
        return false;
    }

    // PR_SET_NAME truncates to 15 chars + '\0'
    char buf[16]{};
    std::strncpy(buf, name.c_str(), sizeof(buf) - 1);

    return ::prctl(PR_SET_NAME, buf, 0, 0, 0) == 0;
}

namespace
{
    fs::path procRoot(pid_t pid)
    {
        return fs::path("/proc") / std::to_string(pid);
    }

    std::string readTrimmedFile(const fs::path& filePath)
    {
        std::ifstream ifs(filePath, std::ios::binary);
        if (!ifs.is_open())
        {
            return {};
        }

        std::string content;
        std::getline(ifs, content);
        while (!content.empty() && (content.back() == '\n' || content.back() == '\r' || content.back() == '\0'))
        {
            content.pop_back();
        }
        return content;
    }

    bool isZombieProcess(pid_t pid)
    {
        // Format of /proc/<pid>/stat usually is "<pid> (<comm>) <state> ..."
        std::string statLine = readTrimmedFile(procRoot(pid) / "stat");
        if (statLine.empty())
        {
            return false;
        }

        size_t closeParen = statLine.rfind(')');
        if (closeParen == std::string::npos)
        {
            return false;
        }

        size_t statePos = statLine.find_first_not_of(' ', closeParen + 1);
        return statePos != std::string::npos && statLine[statePos] == 'Z';
    }
} // namespace

linuxProcess::linuxProcess(pid_t pid, std::string processName, Ownership ownership)
    : pid_(pid)
    , name_(std::move(processName))
    , ownership_(ownership)
{
}

linuxProcess::~linuxProcess() = default;

linuxProcess::linuxProcess(linuxProcess&& other) noexcept
    : pid_(other.pid_)
    , name_(std::move(other.name_))
    , ownership_(other.ownership_)
{
    other.pid_ = -1;
    other.ownership_ = Ownership::AttachedOnly;
}

linuxProcess& linuxProcess::operator=(linuxProcess&& other) noexcept
{
    if (this != &other)
    {
        pid_ = other.pid_;
        name_ = std::move(other.name_);
        ownership_ = other.ownership_;

        other.pid_ = -1;
        other.ownership_ = Ownership::AttachedOnly;
    }
    return *this;
}

bool linuxProcess::terminate(std::error_code& ec)
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return false;
    }

    if (::kill(pid_, SIGTERM) != 0)
    {
        ec = std::error_code(errno, std::system_category());
        return false;
    }

    return true;
}

bool linuxProcess::kill(std::error_code& ec)
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return false;
    }

    if (::kill(pid_, SIGKILL) != 0)
    {
        ec = std::error_code(errno, std::system_category());
        return false;
    }

    return true;
}

bool linuxProcess::isRunning(std::error_code& ec) const
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return false;
    }

    if (::kill(pid_, 0) != 0)
    {
        if (errno == ESRCH)
        {
            return false;
        }
        ec = std::error_code(errno, std::system_category());
        return false;
    }

    if (ownership_ == Ownership::OwnedChild)
    {
        int status = 0;
        pid_t res;
        do
        {
            res = ::waitpid(pid_, &status, WNOHANG);
        } while (res == -1 && errno == EINTR);

        if (res == pid_ || res == -1)
        {
            return false;
        }
    }

    if (isZombieProcess(pid_))
    {
        return false;
    }

    return true;
}

bool linuxProcess::wait(int* exitCode, std::error_code& ec)
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return false;
    }

    if (ownership_ != Ownership::OwnedChild)
    {
        ec = std::make_error_code(std::errc::no_child_process);
        return false;
    }

    int status = 0;
    pid_t res;
    do
    {
        res = ::waitpid(pid_, &status, 0);
    } while (res == -1 && errno == EINTR);

    if (res == -1)
    {
        if (errno == ECHILD)
        {
            return false;
        }
        ec = std::error_code(errno, std::system_category());
        return false;
    }

    if (exitCode != nullptr)
    {
        if (WIFEXITED(status))
        {
            *exitCode = WEXITSTATUS(status);
        }
        else if (WIFSIGNALED(status))
        {
            *exitCode = -WTERMSIG(status);
        }
        else
        {
            *exitCode = 0;
        }
    }

    return true;
}

IProcess::ProcessId linuxProcess::pid() const noexcept
{
    return pid_;
}

std::string linuxProcess::name() const
{
    std::string comm = readTrimmedFile(procRoot(pid_) / "comm");
    if (!comm.empty())
    {
        return comm;
    }

    if (!name_.empty())
    {
        return name_;
    }

    std::error_code ignored;
    fs::path exe = executablePath(ignored);
    return exe.filename().string();
}

fs::path linuxProcess::executablePath(std::error_code& ec) const
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return {};
    }

    return fs::read_symlink(procRoot(pid_) / "exe", ec);
}

fs::path linuxProcess::workingDirectory(std::error_code& ec) const
{
    ec.clear();
    if (pid_ <= 0)
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return {};
    }

    return fs::read_symlink(procRoot(pid_) / "cwd", ec);
}

void linuxProcess::changeName(const sString& name) const
{
    if (ownership_ != Ownership::Self) return;
    setSelfProcessName(name);
}
