#pragma once

#include <array>
#include <cstddef>
#include <utility>

namespace containers
{

template<typename T, size_t N>
class RingBuffer
{
public:
    static_assert(N > 0, "RingBuffer capacity must be greater than zero");

    RingBuffer() = default;

    void Push(const T& value)
    {
        storage_[head_] = value;
        head_ = (head_ + 1) % N;
        if (size_ < N)
        {
            ++size_;
        }
        else
        {
            tail_ = (tail_ + 1) % N;
        }
    }

    void Push(T&& value)
    {
        storage_[head_] = std::move(value);
        head_ = (head_ + 1) % N;
        if (size_ < N)
        {
            ++size_;
        }
        else
        {
            tail_ = (tail_ + 1) % N;
        }
    }

    void Pop()
    {
        if (size_ == 0)
        {
            return;
        }
        tail_ = (tail_ + 1) % N;
        --size_;
    }

    const T& Front() const
    {
        return storage_[tail_];
    }

    const T& Back() const
    {
        return storage_[(head_ + N - 1) % N];
    }

    bool Empty() const
    {
        return size_ == 0;
    }

    bool Full() const
    {
        return size_ == N;
    }

    size_t Size() const
    {
        return size_;
    }

    static constexpr size_t Capacity()
    {
        return N;
    }

    void Clear()
    {
        head_ = 0;
        tail_ = 0;
        size_ = 0;
    }

private:
    std::array<T, N> storage_{};
    size_t head_ = 0;
    size_t tail_ = 0;
    size_t size_ = 0;
};

} // namespace containers
