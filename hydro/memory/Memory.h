/*
This code was originally written by IMXNOOBX in his cs2-external-esp repository.
Cheating stuff was obviously stripped to leave only the actual memory rw code
*/

#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <Psapi.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mem
{

struct ModuleInfo
{
    uintptr_t Base = 0;
    uintptr_t Size = 0;
};

class Process
{
public:
    Process() = default;

    Process(const Process&) = delete;
    Process& operator=(const Process&) = delete;

    Process(Process&& other) noexcept
        : pid_(other.pid_)
        , handle_(other.handle_)
        , hwnd_(other.hwnd_)
        , base_client_(other.base_client_)
    {
        other.pid_ = 0;
        other.handle_ = nullptr;
        other.hwnd_ = nullptr;
        other.base_client_ = {};
    }

    Process& operator=(Process&& other) noexcept
    {
        if (this != &other)
        {
            Detach();
            pid_ = other.pid_;
            handle_ = other.handle_;
            hwnd_ = other.hwnd_;
            base_client_ = other.base_client_;
            other.pid_ = 0;
            other.handle_ = nullptr;
            other.hwnd_ = nullptr;
            other.base_client_ = {};
        }
        return *this;
    }

    ~Process()
    {
        Detach();
    }

    bool AttachByName(const std::string& processName)
    {
        Detach();

        DWORD pid = FindProcessIdByName(processName);
        if (pid == 0)
        {
            return false;
        }

        return AttachByPid(pid);
    }

    bool AttachByWindow(const std::string& windowTitle)
    {
        Detach();

        DWORD pid = FindProcessIdByWindow(windowTitle);
        if (pid == 0)
        {
            return false;
        }

        return AttachByPid(pid);
    }

    std::optional<ModuleInfo> Module(const std::string& moduleName) const
    {
        if (!IsAttached())
        {
            return std::nullopt;
        }

        std::wstring wide = Widen(moduleName);

        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid_);
        if (snapshot == INVALID_HANDLE_VALUE)
        {
            return std::nullopt;
        }

        MODULEENTRY32W entry{};
        entry.dwSize = sizeof(entry);

        ModuleInfo result{};
        bool found = false;
        if (Module32FirstW(snapshot, &entry))
        {
            do
            {
                if (wcscmp(entry.szModule, wide.c_str()) == 0)
                {
                    result.Base = reinterpret_cast<uintptr_t>(entry.modBaseAddr);
                    result.Size = entry.modBaseSize;
                    found = true;
                    break;
                }
            } while (Module32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return found ? std::optional<ModuleInfo>(result) : std::nullopt;
    }

    ModuleInfo BaseModule() const
    {
        return base_client_;
    }

    uintptr_t BaseAddress() const
    {
        return base_client_.Base;
    }

    bool ReadRaw(uintptr_t address, void* buffer, size_t size) const
    {
        if (!IsAttached())
        {
            return false;
        }

        SIZE_T bytesRead = 0;
        BOOL ok = ReadProcessMemory(handle_, reinterpret_cast<LPCVOID>(address), buffer, size, &bytesRead);
        return ok && bytesRead == size;
    }

    template<typename T>
    T Read(uintptr_t address) const
    {
        T buffer{};
        if (!ReadRaw(address, &buffer, sizeof(T)))
        {
            throw std::runtime_error("Read failed");
        }
        return buffer;
    }

    template<typename T>
    void Write(uintptr_t address, T value) const
    {
        if (!IsAttached())
        {
            throw std::runtime_error("Not attached");
        }

        SIZE_T written = 0;
        BOOL ok = WriteProcessMemory(handle_, reinterpret_cast<LPVOID>(address), &value, sizeof(T), &written);
        if (!ok || written != sizeof(T))
        {
            throw std::runtime_error("Write failed");
        }
    }

    void WriteBytes(uintptr_t address, const std::vector<uint8_t>& bytes) const
    {
        if (!IsAttached())
        {
            throw std::exception("Not attached");
        }

        SIZE_T written = 0;
        BOOL ok = WriteProcessMemory(handle_, reinterpret_cast<LPVOID>(address), bytes.data(), bytes.size(), &written);
        if (!ok || written != bytes.size())
        {
            throw std::exception("WriteBytes failed");
        }
    }

    template<typename T>
    T ReadMulti(uintptr_t base, const std::vector<uintptr_t>& offsets) const
    {
        if (offsets.empty())
        {
            return Read<T>(base);
        }

        uintptr_t cursor = base;
        for (size_t i = 0; i + 1 < offsets.size(); ++i)
        {
            cursor = Read<uintptr_t>(cursor + offsets[i]);
        }
        return Read<T>(cursor + offsets.back());
    }

    uintptr_t ReadPointerChain(uintptr_t base, const std::vector<uintptr_t>& offsets) const
    {
        uintptr_t cursor = base;
        for (uintptr_t offset : offsets)
        {
            cursor = Read<uintptr_t>(cursor + offset);
        }
        return cursor;
    }

    void* Allocate(size_t sizeInBytes) const
    {
        if (!IsAttached())
        {
            throw std::exception("Not attached");
        }

        return VirtualAllocEx(handle_, nullptr, sizeInBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    }

    void Free(void* ptr) const
    {
        if (!IsAttached() || ptr == nullptr)
        {
            return;
        }

        VirtualFreeEx(handle_, ptr, 0, MEM_RELEASE);
    }

    uintptr_t FindPattern(const std::vector<uint8_t>& pattern, uintptr_t startAddress, size_t searchSize) const
    {
        if (pattern.empty() || searchSize < pattern.size())
        {
            return 0;
        }

        std::vector<uint8_t> buffer(searchSize);
        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(handle_, reinterpret_cast<LPCVOID>(startAddress), buffer.data(), searchSize, &bytesRead))
        {
            return 0;
        }

        size_t span = bytesRead < searchSize ? bytesRead : searchSize;
        for (size_t i = 0; i + pattern.size() <= span; ++i)
        {
            bool match = true;
            for (size_t j = 0; j < pattern.size(); ++j)
            {
                if (pattern[j] == 0x00)
                {
                    continue;
                }
                if (buffer[i + j] != pattern[j])
                {
                    match = false;
                    break;
                }
            }
            if (match)
            {
                return startAddress + i;
            }
        }
        return 0;
    }

    bool IsAttached() const
    {
        return handle_ != nullptr;
    }

    DWORD Pid() const
    {
        return pid_;
    }

    HANDLE NativeHandle() const
    {
        return handle_;
    }

    HWND WindowHandle() const
    {
        return hwnd_;
    }

    void Detach()
    {
        if (handle_ != nullptr)
        {
            CloseHandle(handle_);
            handle_ = nullptr;
        }
        pid_ = 0;
        hwnd_ = nullptr;
        base_client_ = {};
    }

private:
    bool AttachByPid(DWORD pid)
    {
        handle_ = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_READ | PROCESS_VM_WRITE, FALSE, pid);
        if (handle_ == nullptr)
        {
            return false;
        }

        pid_ = pid;

        HMODULE modules[0xFF];
        MODULEINFO moduleInfo;
        DWORD needed = 0;

        if (EnumProcessModulesEx(handle_, modules, sizeof(modules), &needed, LIST_MODULES_64BIT))
        {
            if (GetModuleInformation(handle_, modules[0], &moduleInfo, sizeof(moduleInfo)))
            {
                base_client_.Base = reinterpret_cast<uintptr_t>(moduleInfo.lpBaseOfDll);
                base_client_.Size = moduleInfo.SizeOfImage;
            }
        }

        hwnd_ = FindWindowFromPid(pid);
        return true;
    }

    static std::wstring Widen(const std::string& text)
    {
        if (text.empty())
        {
            return std::wstring();
        }

        int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
        if (length <= 0)
        {
            return std::wstring();
        }

        std::wstring wide(static_cast<size_t>(length), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), length);
        if (!wide.empty() && wide.back() == L'\0')
        {
            wide.pop_back();
        }
        return wide;
    }

    static DWORD FindProcessIdByName(const std::string& processName)
    {
        std::wstring wide = Widen(processName);

        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE)
        {
            return 0;
        }

        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);

        DWORD pid = 0;
        if (Process32FirstW(snapshot, &entry))
        {
            do
            {
                if (wcscmp(entry.szExeFile, wide.c_str()) == 0)
                {
                    pid = entry.th32ProcessID;
                    break;
                }
            } while (Process32NextW(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return pid;
    }

    static DWORD FindProcessIdByWindow(const std::string& windowTitle)
    {
        HWND hwnd = FindWindowA(nullptr, windowTitle.c_str());
        if (hwnd == nullptr)
        {
            return 0;
        }

        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        return pid;
    }

    static HWND FindWindowFromPid(DWORD pid)
    {
        HWND hwnd = nullptr;
        while ((hwnd = FindWindowEx(nullptr, hwnd, nullptr, nullptr)) != nullptr)
        {
            DWORD current = 0;
            GetWindowThreadProcessId(hwnd, &current);
            if (current == pid && IsWindowVisible(hwnd))
            {
                wchar_t title[MAX_PATH];
                if (GetWindowTextW(hwnd, title, MAX_PATH) > 0)
                {
                    return hwnd;
                }
            }
        }
        return nullptr;
    }

    DWORD pid_ = 0;
    HANDLE handle_ = nullptr;
    HWND hwnd_ = nullptr;
    ModuleInfo base_client_{};
};

} // namespace mem
