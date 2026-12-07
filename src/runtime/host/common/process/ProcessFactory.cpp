// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "ProcessFactory.h"
#ifdef __linux__
#include "process/linuxProcess.h"
#include <spawn.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>
#include <signal.h>
#include <pwd.h>
#include <fcntl.h>
#endif

extern char** environ;

std::unique_ptr<IProcess> ProcessFactory::self()
{
#ifdef __linux__
    const pid_t currentPid = ::getpid();
    std::ifstream ifs("/proc/self/comm", std::ios::binary);
    if (!ifs.is_open())
    {
        return {};
    }

    std::string procName;
    std::getline(ifs, procName);
    while (!procName.empty() && (procName.back() == '\n' || procName.back() == '\r' || procName.back() == '\0'))
    {
        procName.pop_back();
    }

    return std::make_unique<linuxProcess>(
        currentPid,
        std::move(procName),
        linuxProcess::Ownership::Self
    );
#endif
}

std::unique_ptr<IProcess> ProcessFactory::spawn(const ProcessSpawnConfig& config, std::error_code& ec)
{
#ifdef __linux__
   ec.clear();

    if (config.executablePath.empty())
    {
        ec = std::make_error_code(std::errc::invalid_argument);
        return nullptr;
    }

    std::error_code fsEc;
    if (!fs::exists(config.executablePath, fsEc) || fsEc)
    {
        ec = fsEc ? fsEc : std::make_error_code(std::errc::no_such_file_or_directory);
        return nullptr;
    }

    if (!config.workingDirectory.empty() &&
        (!fs::is_directory(config.workingDirectory, fsEc) || fsEc))
    {
        ec = fsEc ? fsEc : std::make_error_code(std::errc::not_a_directory);
        return nullptr;
    }

    sString exeStr = config.executablePath.string();
    sString arg0 = config.processName.empty()
                         ? config.executablePath.filename().string()
                         : config.processName;

    sVec<sString> ownedArgs;
    ownedArgs.reserve(1 + config.arguments.size());
    ownedArgs.push_back(std::move(arg0));
    ownedArgs.insert(ownedArgs.end(), {
"--reuid=1000",
"--regid=1000",
"--init-groups",
    exeStr});
    ownedArgs.insert(ownedArgs.end(), config.arguments.begin(), config.arguments.end());

    sVec<char*> argv;
    argv.reserve(ownedArgs.size() + 1);
    for (auto& s : ownedArgs)
    {
        argv.push_back(s.data());
    }
    argv.push_back(nullptr);

   sVec<char*> envp;
    if (!config.environment.empty())
    {
        sVec<sString> ownedEnv = config.environment;
        envp.reserve(ownedEnv.size() + 1);
        for (auto& e : ownedEnv)
        {
            envp.push_back(e.data());
        }
        envp.push_back(nullptr);
    }

    posix_spawn_file_actions_t actions;
    int initRc = ::posix_spawn_file_actions_init(&actions);
    if (initRc != 0)
    {
        ec = std::error_code(initRc, std::system_category());
        return nullptr;
    }

    if (!config.workingDirectory.empty())
    {
        int chdirRc = ::posix_spawn_file_actions_addchdir_np(&actions,
                                                             config.workingDirectory.c_str());
        if (chdirRc != 0)
        {
            ::posix_spawn_file_actions_destroy(&actions);
            ec = std::error_code(chdirRc, std::system_category());
            return nullptr;
        }
    }

    std::vector<std::string> defaultEnvStorage;
   std::vector<char*> defaultEnvPtrs;
    char* const* spawnEnv = nullptr;
    if (!envp.empty()) {
        spawnEnv = envp.data(); // Ensure caller already pushed nullptr at the end
    } else {
        if (environ != nullptr)
        {
            for (char** env = environ; *env != nullptr; ++env)
            {
                defaultEnvStorage.emplace_back(*env);
            }
        }

        defaultEnvPtrs.reserve(defaultEnvStorage.size() + 1);
        for (std::string& entry : defaultEnvStorage)
        {
            defaultEnvPtrs.push_back(entry.data());
        }
        defaultEnvPtrs.push_back(nullptr);
        spawnEnv = defaultEnvPtrs.data();
    }

    int rc = ::posix_spawn_file_actions_addopen(&actions,
                                                STDOUT_FILENO,
                                                "/dev/null",
                                                O_WRONLY,
                                                0);
    if (rc != 0)
    {
        ::posix_spawn_file_actions_destroy(&actions);
        ec = std::error_code(rc, std::system_category());
        return nullptr;
    }

    rc = ::posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
    if (rc != 0)
    {
        ::posix_spawn_file_actions_destroy(&actions);
        ec = std::error_code(rc, std::system_category());
        return nullptr;
    }

    pid_t pid = -1;
    // usr/bin/setpriv removes the permissions for it.
    int spawnRc = ::posix_spawn(&pid, "/usr/bin/setpriv", &actions, nullptr, argv.data(), spawnEnv);
    ::posix_spawn_file_actions_destroy(&actions);

    if (spawnRc != 0)
    {
        // posix_spawn returns error number directly rather than setting errno
        ec = std::error_code(spawnRc, std::system_category());
        return nullptr;
    }

    return std::make_unique<linuxProcess>(
        pid,
        ownedArgs.front(),
        linuxProcess::Ownership::OwnedChild
    );
#endif
}

std::unique_ptr<IProcess> ProcessFactory::openById(IProcess::ProcessId pid, std::error_code& ec)
{
#ifdef __linux__
ec.clear();

if (pid <= 0 || pid > static_cast<IProcess::ProcessId>(std::numeric_limits<pid_t>::max()))
{
    ec = std::make_error_code(std::errc::invalid_argument);
    return nullptr;
}

const auto targetPid = static_cast<pid_t>(pid);

if (::kill(targetPid, 0) != 0)
{
    if (errno == ESRCH)
    {
        ec = std::make_error_code(std::errc::no_such_process);
    }
    else
    {
        ec = std::error_code(errno, std::system_category());
    }
    return nullptr;
}

std::ifstream ifs("/proc/" + std::to_string(targetPid) + "/comm", std::ios::binary);
if (!ifs.is_open())
{
    return {};
}

sString procName;
std::getline(ifs, procName);
while (!procName.empty() && (procName.back() == '\n' || procName.back() == '\r' || procName.back() == '\0'))
{
    procName.pop_back();
}

return std::make_unique<linuxProcess>(
    targetPid,
    std::move(procName),
    linuxProcess::Ownership::AttachedOnly
);
#endif
}
