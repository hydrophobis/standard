#pragma once

#include <algorithm>
#include <chrono>
#include <mutex>

namespace timing
{

class RateLimiter
{
public:
    RateLimiter(double tokensPerSecond, size_t maxTokens)
        : rate_(tokensPerSecond)
        , maxTokens_(static_cast<double>(maxTokens))
        , available_(static_cast<double>(maxTokens))
    {
        last_ = Clock::now();
    }

    bool TryAcquire(size_t tokens = 1)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Refill();

        double needed = static_cast<double>(tokens);
        if (available_ < needed)
        {
            return false;
        }
        available_ -= needed;
        return true;
    }

    size_t AvailableTokens()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Refill();
        return static_cast<size_t>(available_);
    }

    void Reset()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        available_ = maxTokens_;
        last_ = Clock::now();
    }

    double Rate() const
    {
        return rate_;
    }

    size_t MaxTokens() const
    {
        return static_cast<size_t>(maxTokens_);
    }

private:
    using Clock = std::chrono::steady_clock;

    void Refill()
    {
        Clock::time_point now = Clock::now();
        std::chrono::duration<double> elapsed = now - last_;
        last_ = now;

        double added = elapsed.count() * rate_;
        available_ = std::min(maxTokens_, available_ + added);
    }

    double rate_;
    double maxTokens_;
    double available_;

    Clock::time_point last_;
    mutable std::mutex mutex_;
};

} // namespace timing
