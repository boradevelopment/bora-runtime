// Apart of the BORA Source which uses the TAOSU License
// Check LICENSE.md for more information regarding the BORA license.
// Main Function for a regular runtime process
#include "__supervisor_main.h"

#include <csignal>
#include <thread>
#include <sys/stat.h>

#include "SupervisorGlobal.h"
#include "app/IAppPermissions.h"
#include "networking/SupervisorSocketManager.h"
#include "networking/supervisor/hooks/SupervisorHookRegister.h"
#include "nNetworking/DomainSocketFactory.h"
#include "nNetworking/IDomainSocket.h"
#include "nWindow/bnUserWindow.h"
#include "nWindow/bnWindowAbstracts.h"
#include "process/ProcessFactory.h"


void signal_handler(int signum) {
    SupervisorGlobal::instance().keep_running = false;
}

inline std::string getCurrentDateString() {
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&time);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d_%H-%M-%S");
    return oss.str();
}

static void updateFunction(bnUserWindow* window, void* userObject, unsigned int msg, uintptr_t wParam, intptr_t lParam) {
    if (msg == ON_UPDATE){
        // std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    }
}


int
supervisor_main(int argc, char *argv[]){
    auto e = new bnWindowTitlebarConfig();
    e->buttonHoverColor = { 25, 25, 25 };
    e->borderColor = { 255, 255, 255 };
    e->enabled = true;

    auto win = new bnUserWindow({ 0, 0, nullptr, L"BoraError1", L"Wano's application", -1, new Data(R"(./borat.png)"),
    {

        0, 0, 0,1,

    }, {0,0,0}, 8, true, e, updateFunction });
    win->run();
    delete win;
    delete e;

    return 0;

    auto rootLogger = LogManager::instance().getLogger("root");
    rootLogger->clearAppenders();
    // should be somewhere good for logging, the file format will be bora-supervisor-[date]
    // for now, we are using linux so somewhere good for logging files
    // linux only for now
    std::string logDir = "/var/log/bora";
    std::filesystem::create_directories(logDir);

    auto path = std::format("/var/log/bora/bora-supervisor-{}.log", getCurrentDateString());
    rootLogger->addAppender(std::make_shared<FileAppender>(path, false));

    std::signal(SIGINT, signal_handler);
    SupervisorHookRegister::registerServer();

    ProcessFactory::self()->changeName("BORA-SUPERVISOR");
    SupervisorGlobal::instance().getSocketManager()->open();
#ifndef NDEBUG
    auto debugLogger = LogManager::instance().getLogger("debug");
    debugLogger->addAppender(std::make_shared<ConsoleAppender>());
    LOG_INFO(debugLogger) << "Press Enter to kill the supervisor";
    std::cin.get();
#else
    while (SupervisorGlobal::instance().keep_running)
    {
        std::this_thread::yield();
    }

#endif

    SupervisorGlobal::instance().getSocketManager()->close();
    return 0;
}
