// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: ProcessFactory.h
 * Purpose: For creating or finding a process into an IProcess object
*/
#pragma once
#include "process/IProcess.h"

struct ProcessSpawnConfig
{
    fs::path executablePath;
    fs::path workingDirectory;
    sString processName;             // e.g., argv[0] / display name
    sVec<sString> arguments;
    sVec<sString> environment; // empty = inherit or explicit per policy
};

class ProcessFactory
{
public:
    static std::unique_ptr<IProcess> self();

    static std::unique_ptr<IProcess> spawn(const ProcessSpawnConfig& config,
                                            std::error_code& ec);

    static std::unique_ptr<IProcess> openById(IProcess::ProcessId pid,
                                               std::error_code& ec);
};

