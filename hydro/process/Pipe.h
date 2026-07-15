#pragma once

#include <Windows.h>

#include <cstddef>
#include <stdexcept>

namespace proc
{

class Pipe
{
public:
    Pipe()
    {
        SECURITY_ATTRIBUTES sa{};
        sa.nInheritHandle = TRUE;

        if (!CreatePipe(&readHandle_, &writeHandle_, &sa, 0))
        {
            throw std::runtime_error("CreatePipe failed");
        }
    }

    Pipe(const Pipe&) = delete;
    Pipe& operator=(const Pipe&) = delete;

    Pipe(Pipe&& other) noexcept
        : readHandle_(other.readHandle_)
        , writeHandle_(other.writeHandle_)
    {
        other.readHandle_ = nullptr;
        other.writeHandle_ = nullptr;
    }

    Pipe& operator=(Pipe&& other) noexcept
    {
        if (this != &other)
        {
            Close();
            readHandle_ = other.readHandle_;
            writeHandle_ = other.writeHandle_;
            other.readHandle_ = nullptr;
            other.writeHandle_ = nullptr;
        }
        return *this;
    }

    ~Pipe()
    {
        Close();
    }

    size_t Read(void* buffer, size_t size)
    {
        DWORD bytesRead = 0;
        if (!ReadFile(readHandle_, buffer, static_cast<DWORD>(size), &bytesRead, nullptr))
        {
            throw std::runtime_error("Pipe read failed");
        }
        return static_cast<size_t>(bytesRead);
    }

    void Write(const void* data, size_t size)
    {
        const char* ptr = static_cast<const char*>(data);
        size_t remaining = size;
        while (remaining > 0)
        {
            DWORD written = 0;
            if (!WriteFile(writeHandle_, ptr, static_cast<DWORD>(remaining), &written, nullptr))
            {
                throw std::runtime_error("Pipe write failed");
            }
            ptr += written;
            remaining -= written;
        }
    }

    void CloseRead()
    {
        if (readHandle_ != nullptr)
        {
            CloseHandle(readHandle_);
            readHandle_ = nullptr;
        }
    }

    void CloseWrite()
    {
        if (writeHandle_ != nullptr)
        {
            CloseHandle(writeHandle_);
            writeHandle_ = nullptr;
        }
    }

    void Close()
    {
        CloseRead();
        CloseWrite();
    }

    HANDLE ReadHandle() const
    {
        return readHandle_;
    }

    HANDLE WriteHandle() const
    {
        return writeHandle_;
    }

private:
    HANDLE readHandle_ = nullptr;
    HANDLE writeHandle_ = nullptr;
};

} // namespace proc
