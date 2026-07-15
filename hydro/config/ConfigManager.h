#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>

#include "Config.h"

namespace config
{

class ConfigManager
{
public:
    ConfigManager() = default;

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    ~ConfigManager()
    {
        StopWatching();
    }

    void LoadFile(const std::filesystem::path& path)
    {
        path_ = path;
        Reload();
    }

    void Reload()
    {
        std::lock_guard lock(mutex_);
        config_.Load(path_);
        lastWrite_ = LastWriteTime();
    }

    Config& Get()
    {
        return config_;
    }

    const Config& Get() const
    {
        return config_;
    }

    void StartWatching(std::function<void(const Config&)> onChange)
    {
        {
            std::lock_guard lock(mutex_);
            if (running_)
            {
                return;
            }
            running_ = true;
        }
        onChange_ = std::move(onChange);
        thread_ = std::thread([this]
        {
            WatchLoop();
        });
    }

    void StopWatching()
    {
        {
            std::lock_guard lock(mutex_);
            if (!running_)
            {
                return;
            }
            running_ = false;
        }
        cv_.notify_all();
        if (thread_.joinable())
        {
            thread_.join();
        }
        onChange_ = nullptr;
    }

private:
    using Clock = std::chrono::steady_clock;

    void WatchLoop()
    {
        std::unique_lock lock(mutex_);
        while (running_)
        {
            cv_.wait_for(lock, std::chrono::seconds(1), [this]
            {
                return !running_;
            });
            if (!running_)
            {
                break;
            }

            if (path_.empty() || !std::filesystem::exists(path_))
            {
                continue;
            }

            std::filesystem::file_time_type current = LastWriteTime();
            if (current != lastWrite_)
            {
                try
                {
                    config_.Load(path_);
                    lastWrite_ = current;
                    if (onChange_)
                    {
                        onChange_(config_);
                    }
                }
                catch (...)
                {
                }
            }
        }
    }

    std::filesystem::file_time_type LastWriteTime() const
    {
        std::error_code ec;
        std::filesystem::file_time_type t = std::filesystem::last_write_time(path_, ec);
        if (ec)
        {
            throw std::runtime_error("Could not read file time: " + path_.string());
        }
        return t;
    }

    std::filesystem::path path_;
    Config config_;
    std::function<void(const Config&)> onChange_;
    std::filesystem::file_time_type lastWrite_;

    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::thread thread_;
    std::atomic<bool> running_{false};
};

} // namespace config
