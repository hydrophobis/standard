#pragma once

#include <Windows.h>

#include <atomic>
#include <filesystem>
#include <functional>
#include <stdexcept>
#include <string>
#include <thread>

namespace fs
{

class FileWatcher
{
public:
    explicit FileWatcher(std::filesystem::path root)
        : root_(std::move(root))
    {
    }

    FileWatcher(const FileWatcher&) = delete;
    FileWatcher& operator=(const FileWatcher&) = delete;

    ~FileWatcher()
    {
        Stop();
    }

    void Watch(std::function<void(const std::filesystem::path&)> onChange)
    {
        std::wstring wide = root_.wstring();
        DWORD filter = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_ATTRIBUTES | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_CREATION;

        changeHandle_ = FindFirstChangeNotificationW(wide.c_str(), FALSE, filter);
        if (changeHandle_ == INVALID_HANDLE_VALUE || changeHandle_ == nullptr)
        {
            throw std::runtime_error("FindFirstChangeNotification failed");
        }

        stopEvent_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (stopEvent_ == nullptr)
        {
            FindCloseChangeNotification(changeHandle_);
            changeHandle_ = nullptr;
            throw std::runtime_error("CreateEvent failed");
        }

        running_ = true;
        cb_ = std::move(onChange);
        thread_ = std::thread([this]
        {
            WorkerLoop();
        });
    }

    void Stop()
    {
        if (!running_.exchange(false))
        {
            return;
        }
        if (stopEvent_ != nullptr)
        {
            SetEvent(stopEvent_);
        }
        if (thread_.joinable())
        {
            thread_.join();
        }
        if (changeHandle_ != nullptr && changeHandle_ != INVALID_HANDLE_VALUE)
        {
            FindCloseChangeNotification(changeHandle_);
            changeHandle_ = nullptr;
        }
        if (stopEvent_ != nullptr)
        {
            CloseHandle(stopEvent_);
            stopEvent_ = nullptr;
        }
        cb_ = nullptr;
    }

    bool IsRunning() const
    {
        return running_;
    }

private:
    void WorkerLoop()
    {
        HANDLE handles[2] = { changeHandle_, stopEvent_ };
        while (running_)
        {
            DWORD result = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            if (result == WAIT_OBJECT_0 + 1)
            {
                break;
            }
            if (result == WAIT_OBJECT_0)
            {
                if (cb_)
                {
                    cb_(root_);
                }
                FindNextChangeNotification(changeHandle_);
            }
        }
    }

    std::filesystem::path root_;
    std::thread thread_;
    std::atomic<bool> running_{false};
    std::function<void(const std::filesystem::path&)> cb_;
    HANDLE changeHandle_ = nullptr;
    HANDLE stopEvent_ = nullptr;
};

} // namespace fs
