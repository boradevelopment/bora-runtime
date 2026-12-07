// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: IProcess.h
 * Purpose: A abstract class of OS processes for managing them or finding information about them.
*/
#pragma once
#include <filesystem>
#include <string>
#include <system_error>

class IProcess
{
public:
    using ProcessId = i64;
    virtual ~IProcess() = default;

    // Lifecycle & control
    virtual bool terminate(std::error_code& ec) = 0;
    virtual bool kill(std::error_code& ec) = 0;
    virtual bool isRunning(std::error_code& ec) const = 0;
    virtual bool wait(int* exitCode, std::error_code& ec) = 0;

    // Inspection & identity
    virtual ProcessId pid() const noexcept = 0;
    virtual sString name() const = 0;
    virtual fs::path executablePath(std::error_code& ec) const = 0;
    virtual fs::path workingDirectory(std::error_code& ec) const = 0;

    virtual void changeName(const sString& name) const = 0;
};