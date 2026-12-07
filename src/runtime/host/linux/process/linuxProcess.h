// This header is apart of the BORA Source
// Check LICENSE.md for more information regarding the BORA license.
/*
 * FileName: linuxProcess.h
 * Purpose: ?
*/
#pragma once
#include "process/IProcess.h"

class linuxProcess final : public IProcess
{
public:
    enum class Ownership
    {
        Self, // This is us.
        OwnedChild,   // Spawned by us; we may reap/wait on it
        AttachedOnly  // Opened via openById(); don't accidentally reap unrelated children
    };

    explicit linuxProcess(pid_t pid,
                          std::string processName = {},
                          Ownership ownership = Ownership::AttachedOnly);
    ~linuxProcess() override;

    linuxProcess(const linuxProcess&) = delete;
    linuxProcess& operator=(const linuxProcess&) = delete;
    linuxProcess(linuxProcess&& other) noexcept;
    linuxProcess& operator=(linuxProcess&& other) noexcept;

    bool terminate(std::error_code& ec) override;
    bool kill(std::error_code& ec) override;
    bool isRunning(std::error_code& ec) const override;
    bool wait(int* exitCode, std::error_code& ec) override;

    [[nodiscard]] ProcessId pid() const noexcept override;
    [[nodiscard]] sString name() const override;
    std::filesystem::path executablePath(std::error_code& ec) const override;
    std::filesystem::path workingDirectory(std::error_code& ec) const override;

    void changeName(const sString& name) const override;

private:
    pid_t pid_ = -1;
    sString name_;
    Ownership ownership_ = Ownership::AttachedOnly;
};
