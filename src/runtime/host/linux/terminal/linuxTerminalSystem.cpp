// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "linuxTerminalSystem.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <poll.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <vector>
#include <sys/poll.h>
#include <sys/socket.h>


extern char** environ;

linuxTerminalSystem::~linuxTerminalSystem()
{
    stopSession();
}

std::string linuxTerminalSystem::socketPathForPid(std::uint64_t targetPid)
{
    return "/tmp/bora_client_" + std::to_string(targetPid) + ".sock";
}

bool linuxTerminalSystem::createPtyPair(PtyPair& out)
{
    int master = ::posix_openpt(O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (master < 0)
    {
        return false;
    }

    if (::grantpt(master) != 0 || ::unlockpt(master) != 0)
    {
        ::close(master);
        return false;
    }

    const char* ptsPath = ::ptsname(master);
    if (ptsPath == nullptr)
    {
        ::close(master);
        return false;
    }

    int slave = ::open(ptsPath, O_RDWR | O_NOCTTY | O_CLOEXEC);
    if (slave < 0)
    {
        ::close(master);
        return false;
    }

    out.masterFd = master;
    out.slaveFd = slave;
    out.slavePath = ptsPath;
    return true;
}

bool linuxTerminalSystem::attachPtySlaveToStdio(int slaveFd)
{
    if (slaveFd < 0)
    {
        return false;
    }

    if (::dup2(slaveFd, STDIN_FILENO) < 0 ||
        ::dup2(slaveFd, STDOUT_FILENO) < 0 ||
        ::dup2(slaveFd, STDERR_FILENO) < 0)
    {
        return false;
    }

    if (slaveFd > STDERR_FILENO)
    {
        ::close(slaveFd);
    }

    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    return true;
}

int linuxTerminalSystem::createListeningUnixSocket(const std::string& sockPath)
{
    ::unlink(sockPath.c_str());

    const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
    {
        return -1;
    }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (sockPath.size() >= sizeof(addr.sun_path))
    {
        ::close(fd);
        return -1;
    }
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", sockPath.c_str());

    if (::bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0 ||
        ::listen(fd, 1) != 0)
    {
        ::close(fd);
        ::unlink(sockPath.c_str());
        return -1;
    }

    return fd;
}

// todo: name
bool linuxTerminalSystem::spawnRelayTerminal(const sString& terminalName, const sString& sockPath)
{
    if (std::getenv("DISPLAY") == nullptr && std::getenv("WAYLAND_DISPLAY") == nullptr)
    {
        return false;
    }

    const std::string cmd = "socat - \"UNIX-CONNECT:" + sockPath + "\"; echo \"Press Enter to close the terminal.\"; read -r _";

    struct TerminalCandidate
    {
        const char* bin;
        std::vector<std::string> args;
    };

    const std::vector<TerminalCandidate> candidates = {
        {"konsole",        {"konsole", "-p", "tabtitle="+terminalName, "-e", "sh", "-c", cmd}},
        {"gnome-terminal", {"gnome-terminal", "--", "sh", "-c", cmd}},
        {"xfce4-terminal", {"xfce4-terminal", "-e", "sh -c '" + cmd + "'"}},
        {"xterm",          {"xterm", "-T", terminalName, "-e", "sh", "-c", cmd}}
    };

    for (const auto& candidate : candidates)
    {
        std::vector<char*> argv;
        argv.reserve(candidate.args.size() + 1);
        for (const auto& arg : candidate.args)
        {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);

        pid_t termPid = -1;
        if (::posix_spawnp(&termPid, candidate.bin, nullptr, nullptr, argv.data(), environ) == 0)
        {
            return true;
        }
    }

    return false;
}

void linuxTerminalSystem::relayPtyWithSocket(int masterFd, int clientFd, const std::atomic<bool>& stopRequested)
{
    char buf[4096];

    while (!stopRequested.load(std::memory_order_acquire))
    {
        pollfd fds[2]{};
        fds[0].fd = masterFd;
        fds[0].events = POLLIN;
        fds[1].fd = clientFd;
        fds[1].events = POLLIN;

        const int ready = ::poll(fds, 2, 200);
        if (ready < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            break;
        }

        if (fds[0].revents & (POLLIN | POLLHUP | POLLERR))
        {
            const ssize_t n = ::read(masterFd, buf, sizeof(buf));
            if (n > 0)
            {
                size_t sent = 0;
                while (sent < static_cast<size_t>(n))
                {
                    const ssize_t w = ::write(clientFd, buf + sent, static_cast<size_t>(n) - sent);
                    if (w <= 0)
                    {
                        if (w < 0 && errno == EINTR)
                        {
                            continue;
                        }
                        goto cleanup;
                    }
                    sent += static_cast<size_t>(w);
                }
            }
            else if (n == 0 || errno == EIO)
            {
                break;
            }
            else if (errno != EINTR)
            {
                break;
            }
        }

        if (fds[1].revents & (POLLIN | POLLHUP | POLLERR))
        {
            const ssize_t n = ::read(clientFd, buf, sizeof(buf));
            if (n > 0)
            {
                size_t sent = 0;
                while (sent < static_cast<size_t>(n))
                {
                    const ssize_t w = ::write(masterFd, buf + sent, static_cast<size_t>(n) - sent);
                    if (w <= 0)
                    {
                        if (w < 0 && errno == EINTR)
                        {
                            continue;
                        }
                        goto cleanup;
                    }
                    sent += static_cast<size_t>(w);
                }
            }
            else if (n == 0)
            {
                break;
            }
            else if (errno != EINTR)
            {
                break;
            }
        }
    }

cleanup:
    ::close(clientFd);
}

bool linuxTerminalSystem::attachConnectedSocket(int fd)
{
    stopRelay();

    relayFd_.store(fd, std::memory_order_release);
    relayStop_.store(false, std::memory_order_release);

    relayThread_ = std::thread([this, fd]() {
        char buf[4096];

        while (!relayStop_.load(std::memory_order_acquire))
        {
            pollfd fds[2]{};
            fds[0].fd = fd;
            fds[0].events = POLLIN;
            fds[1].fd = STDIN_FILENO;
            fds[1].events = POLLIN;

            const int ready = ::poll(fds, 2, 200);
            if (ready < 0)
            {
                if (errno == EINTR)
                {
                    continue;
                }
                break;
            }

            // Socket -> local stdout
            if (fds[0].revents & (POLLIN | POLLHUP | POLLERR))
            {
                const ssize_t n = ::read(fd, buf, sizeof(buf));
                if (n <= 0)
                {
                    if (n < 0 && errno == EINTR)
                    {
                        continue;
                    }
                    break;
                }
                ::write(STDOUT_FILENO, buf, static_cast<size_t>(n));
            }

            // Local stdin -> socket
            if (fds[1].revents & (POLLIN | POLLHUP | POLLERR))
            {
                const ssize_t n = ::read(STDIN_FILENO, buf, sizeof(buf));
                if (n <= 0)
                {
                    if (n < 0 && errno == EINTR)
                    {
                        continue;
                    }
                    break;
                }

                size_t sent = 0;
                while (sent < static_cast<size_t>(n))
                {
                    const ssize_t w = ::write(fd, buf + sent, static_cast<size_t>(n) - sent);
                    if (w <= 0)
                    {
                        if (w < 0 && errno == EINTR)
                        {
                            continue;
                        }
                        relayStop_.store(true, std::memory_order_release);
                        break;
                    }
                    sent += static_cast<size_t>(w);
                }
            }
        }

        int expected = fd;
        if (relayFd_.compare_exchange_strong(expected, -1, std::memory_order_acq_rel))
        {
            ::close(fd);
        }
    });

    return true;
}

void linuxTerminalSystem::stopRelay()
{
    relayStop_.store(true, std::memory_order_release);

    const int fd = relayFd_.exchange(-1, std::memory_order_acq_rel);
    if (fd >= 0)
    {
        ::shutdown(fd, SHUT_RDWR);
        ::close(fd);
    }

    if (relayThread_.joinable())
    {
        relayThread_.join();
    }
}

bool linuxTerminalSystem::startSession(std::uint64_t targetPid, const sString& terminalName, bool spawnRelayTerminal)
{
    stopSession();

    const std::string sockPath = socketPathForPid(targetPid);

    PtyPair pty;
    if (!createPtyPair(pty))
    {
        return false;
    }

    const int listenFd = createListeningUnixSocket(sockPath);
    if (listenFd < 0)
    {
        ::close(pty.masterFd);
        ::close(pty.slaveFd);
        return false;
    }

    if (spawnRelayTerminal && !linuxTerminalSystem::spawnRelayTerminal(terminalName, sockPath))
    {
        ::close(listenFd);
        ::unlink(sockPath.c_str());
        ::close(pty.masterFd);
        ::close(pty.slaveFd);
        return false;
    }

    activeSockPath_ = sockPath;
    const int masterFd = pty.masterFd;
    const int slaveFd = pty.slaveFd;

    {
        std::lock_guard<std::mutex> lock(connectMutex_);
        relayConnected_ = false;
        acceptFailed_ = false;
    }
    stopRequested_.store(false, std::memory_order_release);
    sessionThread_ = std::thread([this, listenFd, masterFd, slaveFd, sockPath]() {
        std::thread relayThread([this, listenFd, masterFd, sockPath]() {
            const int clientFd = ::accept(listenFd, nullptr, nullptr);
            ::close(listenFd);

            if (clientFd < 0)
            {
                {
                    std::lock_guard<std::mutex> lock(connectMutex_);
                    acceptFailed_ = true;
                }
                connectCv_.notify_all();
                ::close(masterFd);
                ::unlink(sockPath.c_str());
                return;
            }

            {
                std::lock_guard<std::mutex> lock(connectMutex_);
                relayConnected_ = true;
            }
            connectCv_.notify_all();

            relayPtyWithSocket(masterFd, clientFd, stopRequested_);
            ::close(masterFd);
            ::unlink(sockPath.c_str());
        });

        if (attachPtySlaveToStdio(slaveFd))
        {
            std::unique_lock<std::mutex> lock(stopMutex_);
            stopCv_.wait(lock, [this]() {
                return stopRequested_.load(std::memory_order_acquire);
            });

            ::close(STDIN_FILENO);
            ::close(STDOUT_FILENO);
            ::close(STDERR_FILENO);
        }
        else
        {
            ::close(slaveFd);
        }

        if (relayThread.joinable())
        {
            relayThread.join();
        }
    });

    if (spawnRelayTerminal)
    {
        std::unique_lock<std::mutex> lock(connectMutex_);
        const bool ok = connectCv_.wait_for(
            lock,
            std::chrono::seconds(5),
            [this]() { return relayConnected_ || acceptFailed_; });

        if (!ok || acceptFailed_ || !relayConnected_)
        {
            stopSession();
            return false;
        }
    }

    return true;
}

void linuxTerminalSystem::stopSession()
{
    {
        std::lock_guard<std::mutex> lock(stopMutex_);
        stopRequested_.store(true, std::memory_order_release);
    }
    stopCv_.notify_all();

    if (sessionThread_.joinable())
    {
        sessionThread_.join();
    }

    if (!activeSockPath_.empty())
    {
        ::unlink(activeSockPath_.c_str());
        activeSockPath_.clear();
    }
}

bool linuxTerminalSystem::connectToPidTerminal(std::uint64_t targetPid)
{
    const std::string sockPath = socketPathForPid(targetPid);

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (sockPath.size() >= sizeof(addr.sun_path))
    {
        return false;
    }
    std::snprintf(addr.sun_path, sizeof(addr.sun_path), "%s", sockPath.c_str());

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);

    while (true)
    {
        const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0)
        {
            return false;
        }

        if (::connect(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) == 0)
        {
            return attachConnectedSocket(fd);
        }

        const int err = errno;
        ::close(fd);

        // Retry only when the socket isn't created/listening yet or call was interrupted
        const bool retryable = (err == ENOENT || err == ECONNREFUSED || err == EINTR);
        if (!retryable || std::chrono::steady_clock::now() >= deadline)
        {
            return false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void linuxTerminalSystem::waitForCompletion()
{
    if (relayThread_.joinable())
    {
        relayThread_.join();
    }

    if (sessionThread_.joinable())
    {
        sessionThread_.join();
    }
}