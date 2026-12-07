// This source is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
#include "TerminalFactory.h"
#ifdef __linux__
#include "terminal/linuxTerminalSystem.h"
#endif

sUniquePointer<ITerminalSystem> TerminalFactory::openTerminalWithRelay(u64 targetPid,
                                                                        const sString& terminalName)
{
#ifdef __linux__
    sUniquePointer<ITerminalSystem> terminal = std::make_unique<linuxTerminalSystem>();
    if (!terminal->startSession(targetPid, terminalName, true)) return nullptr;

    return terminal;
#endif
}

sUniquePointer<ITerminalSystem> TerminalFactory::openTerminal(u64 targetPid)
{
#ifdef __linux__
    sUniquePointer<ITerminalSystem> terminal = std::make_unique<linuxTerminalSystem>();
    if (!terminal->startSession(targetPid, "", false)) return nullptr;

    return terminal;
#endif
}

sUniquePointer<ITerminalSystem> TerminalFactory::connectToTerminal(u64 targetPid)
{
#ifdef __linux__
    sUniquePointer<ITerminalSystem> terminal = std::make_unique<linuxTerminalSystem>();
    if (!terminal->connectToPidTerminal(targetPid)) return nullptr;

    return terminal;
#endif
}
