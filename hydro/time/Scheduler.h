#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <vector>

namespace timing
{

class Scheduler
{
public:
    using TaskId = uint64_t;

    Scheduler() = default;

    TaskId AddRepeated(std::chrono::milliseconds period, std::function<void()> callback)
    {
        return Add(period, std::move(callback), true);
    }

    TaskId AddOnce(std::chrono::milliseconds delay, std::function<void()> callback)
    {
        return Add(delay, std::move(callback), false);
    }

    bool Cancel(TaskId id)
    {
        for (auto it = tasks_.begin(); it != tasks_.end(); ++it)
        {
            if (it->Id == id)
            {
                tasks_.erase(it);
                return true;
            }
        }
        return false;
    }

    size_t Pending() const
    {
        return tasks_.size();
    }

    void Tick()
    {
        Clock::time_point now = Clock::now();
        std::vector<std::function<void()>> ready;

        for (auto it = tasks_.begin(); it != tasks_.end(); )
        {
            if (it->NextFire <= now)
            {
                ready.push_back(it->Callback);
                if (it->Repeating)
                {
                    it->NextFire = now + it->Period;
                    ++it;
                }
                else
                {
                    it = tasks_.erase(it);
                }
            }
            else
            {
                ++it;
            }
        }

        for (const auto& callback : ready)
        {
            callback();
        }
    }

    void Clear()
    {
        tasks_.clear();
    }

private:
    using Clock = std::chrono::steady_clock;

    struct Task
    {
        TaskId Id = 0;
        bool Repeating = false;
        std::chrono::milliseconds Period{0};
        Clock::time_point NextFire;
        std::function<void()> Callback;
    };

    TaskId Add(std::chrono::milliseconds period, std::function<void()> callback, bool repeating)
    {
        Task task;
        task.Id = nextId_++;
        task.Repeating = repeating;
        task.Period = period;
        task.NextFire = Clock::now() + period;
        task.Callback = std::move(callback);
        tasks_.push_back(std::move(task));
        return tasks_.back().Id;
    }

    std::vector<Task> tasks_;
    TaskId nextId_ = 1;
};

} // namespace timing
