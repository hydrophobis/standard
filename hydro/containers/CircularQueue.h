#pragma once

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <vector>

namespace containers
{

template<typename T>
class CircularQueue
{
public:
    explicit CircularQueue(size_t capacity)
        : buffer_(capacity)
        , capacity_(capacity)
    {
    }

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    void Push(T item)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        not_full_.wait(lock, [this]
        {
            return count_ < capacity_ || !running_;
        });
        if (!running_)
        {
            return;
        }

        buffer_[tail_] = std::move(item);
        tail_ = (tail_ + 1) % capacity_;
        ++count_;
        not_empty_.notify_one();
    }

    bool TryPush(T item)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!running_ || count_ >= capacity_)
        {
            return false;
        }

        buffer_[tail_] = std::move(item);
        tail_ = (tail_ + 1) % capacity_;
        ++count_;
        not_empty_.notify_one();
        return true;
    }

    bool Pop(T& out)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        not_empty_.wait(lock, [this]
        {
            return count_ > 0 || !running_;
        });
        if (count_ == 0)
        {
            return false;
        }

        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % capacity_;
        --count_;
        not_full_.notify_one();
        return true;
    }

    bool PopFor(T& out, std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!not_empty_.wait_for(lock, timeout, [this]
        {
            return count_ > 0 || !running_;
        }))
        {
            return false;
        }
        if (count_ == 0)
        {
            return false;
        }

        out = std::move(buffer_[head_]);
        head_ = (head_ + 1) % capacity_;
        --count_;
        not_full_.notify_one();
        return true;
    }

    size_t Size() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }

    size_t Capacity() const
    {
        return capacity_;
    }

    void Stop()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            running_ = false;
        }
        not_empty_.notify_all();
        not_full_.notify_all();
    }

private:
    std::vector<T> buffer_;
    size_t capacity_;
    size_t head_ = 0;
    size_t tail_ = 0;
    size_t count_ = 0;
    bool running_ = true;

    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
    std::condition_variable not_full_;
};

} // namespace containers
