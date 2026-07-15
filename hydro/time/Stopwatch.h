#pragma once

#include <chrono>

namespace timing
{

class Stopwatch
{
public:
    Stopwatch()
        : running_(true)
    {
        start_ = Clock::now();
    }

    void Start()
    {
        if (running_)
        {
            return;
        }
        running_ = true;
        start_ = Clock::now();
    }

    void Stop()
    {
        if (!running_)
        {
            return;
        }
        accumulated_ += Clock::now() - start_;
        running_ = false;
    }

    void Reset()
    {
        running_ = false;
        accumulated_ = Duration::zero();
        start_ = Clock::now();
    }

    void Restart()
    {
        running_ = true;
        accumulated_ = Duration::zero();
        start_ = Clock::now();
    }

    std::chrono::nanoseconds Elapsed() const
    {
        if (running_)
        {
            return accumulated_ + std::chrono::duration_cast<Duration>(Clock::now() - start_);
        }
        return accumulated_;
    }

    double ElapsedSeconds() const
    {
        return std::chrono::duration<double>(Elapsed()).count();
    }

    double ElapsedMilliseconds() const
    {
        return std::chrono::duration<double, std::milli>(Elapsed()).count();
    }

    bool IsRunning() const
    {
        return running_;
    }

private:
    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::nanoseconds;

    Clock::time_point start_;
    Duration accumulated_ = Duration::zero();
    bool running_ = false;
};

} // namespace timing
