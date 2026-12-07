// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: TerminalFactory.h
 * Purpose: ?
*/
#pragma once
#include "terminal/ITerminalSystem.h"

class TerminalFactory
{
public:
    static sUniquePointer<ITerminalSystem> openTerminalWithRelay(u64 targetPid, const sString& terminalName);
    static sUniquePointer<ITerminalSystem> openTerminal(u64 targetPid);
    static sUniquePointer<ITerminalSystem> connectToTerminal(u64 targetPid);
};
