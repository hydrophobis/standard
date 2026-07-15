#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <system_error>
#include <utility>

namespace resource
{

template<typename T>
class HotReload
{
public:
    HotReload(std::filesystem::path path, std::function<std::shared_ptr<T>()> loader)
        : path_(std::move(path))
        , loader_(std::move(loader))
    {
    }

    bool CheckAndReload()
    {
        std::lock_guard lock(mutex_);
        if (path_.empty() || !std::filesystem::exists(path_))
        {
            return false;
        }

        std::filesystem::file_time_type current = LastWriteTime();
        if (current == lastWrite_)
        {
            return false;
        }

        lastWrite_ = current;
        if (loader_)
        {
            value_ = loader_();
            return value_ != nullptr;
        }
        return false;
    }

    std::shared_ptr<T> Current()
    {
        std::lock_guard lock(mutex_);
        return value_;
    }

    std::shared_ptr<T> EnsureLoaded()
    {
        std::lock_guard lock(mutex_);
        if (value_ == nullptr && loader_)
        {
            value_ = loader_();
            lastWrite_ = SafeLastWriteTime();
        }
        return value_;
    }

    void SetPath(std::filesystem::path path)
    {
        std::lock_guard lock(mutex_);
        path_ = std::move(path);
        value_.reset();
        lastWrite_ = {};
    }

    void SetLoader(std::function<std::shared_ptr<T>()> loader)
    {
        std::lock_guard lock(mutex_);
        loader_ = std::move(loader);
    }

    const std::filesystem::path& Path() const
    {
        return path_;
    }

private:
    std::filesystem::file_time_type LastWriteTime() const
    {
        std::error_code ec;
        std::filesystem::file_time_type t = std::filesystem::last_write_time(path_, ec);
        if (ec)
        {
            return {};
        }
        return t;
    }

    std::filesystem::file_time_type SafeLastWriteTime()
    {
        return LastWriteTime();
    }

    std::filesystem::path path_;
    std::function<std::shared_ptr<T>()> loader_;
    std::shared_ptr<T> value_;
    std::filesystem::file_time_type lastWrite_;
    mutable std::mutex mutex_;
};

} // namespace resource
