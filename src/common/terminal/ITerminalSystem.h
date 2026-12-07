// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: ITerminalSystem.h
 * Purpose: For managing terminals in a process
*/
#pragma once
#include <cstdint>
#include <memory>
#include <string>

class ITerminalSystem
{
public:
    virtual ~ITerminalSystem() = default;

    // Starts a terminal relay session identified by a session/PID key (e.g. socket path).
    virtual bool startSession(u64 targetPid, const sString& terminalName, bool spawnRelayTerminal) = 0;
    virtual void stopSession() = 0;
    virtual bool connectToPidTerminal(u64 targetPid) = 0;
    virtual void waitForCompletion() = 0;
};