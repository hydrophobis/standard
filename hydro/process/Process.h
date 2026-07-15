#pragma once

#include <Windows.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace proc
{

class Process
{
public:
    Process() = default;

    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;

    Process(Process&& other) noexcept
        : pi_(other.pi_)
        , started_(other.started_)
    {
        other.pi_ = {};
        other.started_ = false;
    }

    Process& operator=(Process&& other) noexcept
    {
        if (this != &other)
        {
            ResetHandles();
            pi_ = other.pi_;
            started_ = other.started_;
            other.pi_ = {};
            other.started_ = false;
        }
        return *this;
    }

    ~Process()
    {
        ResetHandles();
    }

    bool Launch(const std::string& exePath, const std::vector<std::string>& args, const std::string& workingDir = "")
    {
        ResetHandles();

        std::string cmdline = exePath;
        for (const std::string& arg : args)
        {
            cmdline += ' ';
            cmdline += arg;
        }

        std::vector<char> buffer(cmdline.begin(), cmdline.end());
        buffer.push_back('\0');

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        ZeroMemory(&pi_, sizeof(pi_));

        BOOL ok = CreateProcessA(
            exePath.c_str(),
            buffer.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            workingDir.empty() ? nullptr : workingDir.c_str(),
            &si,
            &pi_);

        if (!ok)
        {
            started_ = false;
            return false;
        }

        CloseHandle(pi_.hThread);
        pi_.hThread = nullptr;
        started_ = true;
        return true;
    }

    uint32_t Pid() const
    {
        return pi_.dwProcessId;
    }

    bool IsAlive() const
    {
        if (!started_)
        {
            return false;
        }
        return WaitForSingleObject(pi_.hProcess, 0) == WAIT_TIMEOUT;
    }

    int WaitForExit(std::chrono::milliseconds timeout = std::chrono::milliseconds::zero())
    {
        if (!started_)
        {
            return -1;
        }

        DWORD ms = timeout.count() == 0 ? INFINITE : static_cast<DWORD>(timeout.count());
        WaitForSingleObject(pi_.hProcess, ms);

        DWORD code = 0;
        GetExitCodeProcess(pi_.hProcess, &code);
        return static_cast<int>(code);
    }

    std::optional<int> WaitForExitFor(std::chrono::milliseconds timeout)
    {
        if (!started_)
        {
            return std::nullopt;
        }

        DWORD result = WaitForSingleObject(pi_.hProcess, static_cast<DWORD>(timeout.count()));
        if (result != WAIT_OBJECT_0)
        {
            return std::nullopt;
        }

        DWORD code = 0;
        GetExitCodeProcess(pi_.hProcess, &code);
        return static_cast<int>(code);
    }

    bool Terminate(uint32_t exitCode = 1)
    {
        if (!started_)
        {
            return false;
        }
        return TerminateProcess(pi_.hProcess, exitCode) != 0;
    }

    HANDLE NativeHandle() const
    {
        return pi_.hProcess;
    }

private:
    void ResetHandles()
    {
        if (pi_.hThread != nullptr && pi_.hThread != INVALID_HANDLE_VALUE)
        {
            CloseHandle(pi_.hThread);
        }
        if (pi_.hProcess != nullptr && pi_.hProcess != INVALID_HANDLE_VALUE)
        {
            CloseHandle(pi_.hProcess);
        }
        pi_ = {};
        started_ = false;
    }

    PROCESS_INFORMATION pi_{};
    bool started_ = false;
};

} // namespace proc
