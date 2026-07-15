#pragma once

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace timing
{

class Timer
{
public:
    Timer() = default;

    Timer(const Timer&) = delete;
    Timer& operator=(const Timer&) = delete;

    ~Timer()
    {
        Stop();
    }

    void SetInterval(std::chrono::milliseconds period, std::function<void()> callback)
    {
        if (period.count() < 0)
        {
            throw std::invalid_argument("Timer period must be non-negative");
        }

        Event event;
        event.Fire = Clock::now() + period;
        event.Repeating = true;
        event.Period = period;
        event.Callback = std::move(callback);

        std::lock_guard<std::mutex> lock(mutex_);
        events_.push_back(std::move(event));
        cv_.notify_one();
    }

    void Schedule(std::chrono::milliseconds delay, std::function<void()> callback)
    {
        if (delay.count() < 0)
        {
            throw std::invalid_argument("Timer delay must be non-negative");
        }

        Event event;
        event.Fire = Clock::now() + delay;
        event.Repeating = false;
        event.Callback = std::move(callback);

        std::lock_guard<std::mutex> lock(mutex_);
        events_.push_back(std::move(event));
        cv_.notify_one();
    }

    void Start()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (running_)
            {
                return;
            }
            running_ = true;
        }
        thread_ = std::thread([this]
        {
            WorkerLoop();
        });
    }

    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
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
    }

    bool IsRunning() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return running_;
    }

private:
    using Clock = std::chrono::steady_clock;

    struct Event
    {
        Clock::time_point Fire;
        bool Repeating = false;
        std::chrono::milliseconds Period{0};
        std::function<void()> Callback;
    };

    void WorkerLoop()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        while (running_)
        {
            if (events_.empty())
            {
                cv_.wait(lock, [this]
                {
                    return !running_ || !events_.empty();
                });
                continue;
            }

            Clock::time_point earliest = EarliestFire();
            Clock::time_point now = Clock::now();
            if (earliest > now)
            {
                cv_.wait_until(lock, earliest);
                continue;
            }

            std::vector<Event> ready;
            for (auto it = events_.begin(); it != events_.end(); )
            {
                if (it->Fire <= now)
                {
                    ready.push_back(std::move(*it));
                    it = events_.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            lock.unlock();
            for (Event& event : ready)
            {
                event.Callback();
            }
            lock.lock();

            for (Event& event : ready)
            {
                if (event.Repeating && running_)
                {
                    event.Fire = Clock::now() + event.Period;
                    events_.push_back(std::move(event));
                }
            }
        }
    }

    Clock::time_point EarliestFire() const
    {
        Clock::time_point earliest = events_.front().Fire;
        for (const Event& event : events_)
        {
            if (event.Fire < earliest)
            {
                earliest = event.Fire;
            }
        }
        return earliest;
    }

    std::vector<Event> events_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::thread thread_;
    bool running_ = false;
};

} // namespace timing
