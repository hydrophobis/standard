#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <utility>
#include <vector>

namespace async
{

namespace detail
{

struct CancellationTokenState
{
    std::atomic<bool> cancelled{false};
    mutable std::mutex mutex;
    std::condition_variable cv;
    std::vector<std::function<void()>> callbacks;

    void Register(std::function<void()> callback)
    {
        bool alreadyCancelled = cancelled.load(std::memory_order_acquire);
        if (alreadyCancelled)
        {
            callback();
            return;
        }

        {
            std::lock_guard lock(mutex);
            if (cancelled.load(std::memory_order_acquire))
            {
                callback();
                return;
            }
            callbacks.push_back(std::move(callback));
        }
    }

    void Cancel()
    {
        if (cancelled.exchange(true, std::memory_order_acq_rel))
        {
            return;
        }

        std::vector<std::function<void()>> snapshot;
        {
            std::lock_guard lock(mutex);
            snapshot = std::move(callbacks);
            callbacks.clear();
        }
        cv.notify_all();

        for (const auto& callback : snapshot)
        {
            callback();
        }
    }

    bool IsCancelled() const
    {
        return cancelled.load(std::memory_order_acquire);
    }

    bool WaitFor(std::chrono::milliseconds timeout) const
    {
        std::unique_lock<std::mutex> lock(mutex);
        return cv.wait_for(lock, timeout, [this]
        {
            return cancelled.load(std::memory_order_acquire);
        });
    }
};

} // namespace detail

class CancellationToken
{
public:
    CancellationToken() = default;

    explicit CancellationToken(std::shared_ptr<detail::CancellationTokenState> state)
        : state_(std::move(state))
    {
    }

    bool IsCancelled() const
    {
        return state_ != nullptr && state_->IsCancelled();
    }

    operator bool() const
    {
        return IsCancelled();
    }

    void Register(std::function<void()> callback) const
    {
        if (state_ == nullptr)
        {
            callback();
            return;
        }
        state_->Register(std::move(callback));
    }

    bool WaitFor(std::chrono::milliseconds timeout) const
    {
        if (state_ == nullptr)
        {
            return false;
        }
        return state_->WaitFor(timeout);
    }

private:
    std::shared_ptr<detail::CancellationTokenState> state_;
};

class CancellationTokenSource
{
public:
    CancellationTokenSource()
        : state_(std::make_shared<detail::CancellationTokenState>())
    {
    }

    CancellationToken Token() const
    {
        return CancellationToken(state_);
    }

    void Cancel() const
    {
        state_->Cancel();
    }

    bool IsCancelled() const
    {
        return state_->IsCancelled();
    }

private:
    std::shared_ptr<detail::CancellationTokenState> state_;
};

} // namespace async
