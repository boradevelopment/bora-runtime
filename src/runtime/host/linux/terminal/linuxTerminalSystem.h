// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: linuxTerminalSystem.h
 * Purpose: ?
*/
#pragma once
#include "terminal/ITerminalSystem.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

class linuxTerminalSystem final : public ITerminalSystem
{
public:
    linuxTerminalSystem() = default;
    ~linuxTerminalSystem() override;

    linuxTerminalSystem(const linuxTerminalSystem&) = delete;
    linuxTerminalSystem& operator=(const linuxTerminalSystem&) = delete;

    bool startSession(u64 targetPid, const sString& terminalName, bool spawnRelayTerminal) override;
    void stopSession() override;
    bool connectToPidTerminal(std::uint64_t targetPid) override;
    void waitForCompletion() override;

    static std::string socketPathForPid(std::uint64_t targetPid);

private:
    struct PtyPair
    {
        int masterFd = -1;
        int slaveFd = -1;
        std::string slavePath;
    };

    static bool createPtyPair(PtyPair& out);
    static bool attachPtySlaveToStdio(int slaveFd);
    static int createListeningUnixSocket(const std::string& sockPath);
    static bool spawnRelayTerminal(const sString& terminalName, const sString& sockPath);
    static void relayPtyWithSocket(int masterFd, int clientFd, const std::atomic<bool>& stopRequested);

    bool attachConnectedSocket(int fd);
    void stopRelay();

    std::atomic<bool> stopRequested_{false};
    std::mutex stopMutex_;
    std::condition_variable stopCv_;
    std::thread sessionThread_;
    std::string activeSockPath_;

    std::atomic<int> relayFd_{-1};
    std::atomic<bool> relayStop_{false};
    std::thread relayThread_;

    std::mutex connectMutex_;
    std::condition_variable connectCv_;
    bool relayConnected_ = false;
    bool acceptFailed_ = false;
};
