#pragma once

#include <chrono>
#include <deque>

namespace timing
{

class FpsCounter
{
public:
    FpsCounter() = default;

    void Frame()
    {
        Clock::time_point now = Clock::now();
        frames_.push_back(now);
        Prune(now);
    }

    double Fps()
    {
        if (frames_.size() < 2)
        {
            return 0.0;
        }

        Clock::time_point now = Clock::now();
        Prune(now);
        if (frames_.size() < 2)
        {
            return 0.0;
        }

        std::chrono::duration<double> span = frames_.back() - frames_.front();
        double seconds = span.count();
        if (seconds <= 0.0)
        {
            return 0.0;
        }
        return (static_cast<double>(frames_.size()) - 1.0) / seconds;
    }

    double FrameTimeMs() const
    {
        if (frames_.size() < 2)
        {
            return 0.0;
        }
        std::chrono::duration<double, std::milli> interval = frames_.back() - frames_[frames_.size() - 2];
        return interval.count();
    }

    size_t Samples() const
    {
        return frames_.size();
    }

    void Reset()
    {
        frames_.clear();
    }

private:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    void Prune(TimePoint now)
    {
        TimePoint cutoff = now - std::chrono::seconds(1);
        while (!frames_.empty() && frames_.front() < cutoff)
        {
            frames_.pop_front();
        }
    }

    std::deque<TimePoint> frames_;
};

} // namespace timing
