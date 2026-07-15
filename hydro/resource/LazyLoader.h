#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace resource
{

template<typename T>
class LazyLoader
{
public:
    explicit LazyLoader(std::function<std::shared_ptr<T>()> loader)
        : loader_(std::move(loader))
    {
    }

    std::shared_ptr<T> Get()
    {
        std::lock_guard lock(mutex_);
        if (value_ == nullptr)
        {
            value_ = loader_();
        }
        return value_;
    }

    bool IsLoaded() const
    {
        std::lock_guard lock(mutex_);
        return value_ != nullptr;
    }

    void Reset()
    {
        std::lock_guard lock(mutex_);
        value_.reset();
    }

    void SetLoader(std::function<std::shared_ptr<T>()> loader)
    {
        std::lock_guard lock(mutex_);
        loader_ = std::move(loader);
        value_.reset();
    }

private:
    std::function<std::shared_ptr<T>()> loader_;
    std::shared_ptr<T> value_;
    mutable std::mutex mutex_;
};

} // namespace resource
