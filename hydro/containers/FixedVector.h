#pragma once

#include <array>
#include <cstddef>
#include <iterator>

namespace containers
{

template<typename T, size_t N>
class FixedVector
{
public:
    FixedVector() = default;

    bool PushBack(const T& value)
    {
        if (size_ >= N)
        {
            return false;
        }
        data_[size_] = value;
        ++size_;
        return true;
    }

    bool PushBack(T&& value)
    {
        if (size_ >= N)
        {
            return false;
        }
        data_[size_] = std::move(value);
        ++size_;
        return true;
    }

    void PopBack()
    {
        if (size_ == 0)
        {
            return;
        }
        --size_;
    }

    T& operator[](size_t index)
    {
        return data_[index];
    }

    const T& operator[](size_t index) const
    {
        return data_[index];
    }

    T& Front()
    {
        return data_[0];
    }

    T& Back()
    {
        return data_[size_ - 1];
    }

    const T& Front() const
    {
        return data_[0];
    }

    const T& Back() const
    {
        return data_[size_ - 1];
    }

    T* Data()
    {
        return data_.data();
    }

    const T* Data() const
    {
        return data_.data();
    }

    size_t Size() const
    {
        return size_;
    }

    static constexpr size_t MaxSize()
    {
        return N;
    }

    bool Full() const
    {
        return size_ == N;
    }

    bool Empty() const
    {
        return size_ == 0;
    }

    void Clear()
    {
        size_ = 0;
    }

    T* begin()
    {
        return data_.data();
    }

    T* end()
    {
        return data_.data() + size_;
    }

    const T* begin() const
    {
        return data_.data();
    }

    const T* end() const
    {
        return data_.data() + size_;
    }

private:
    std::array<T, N> data_{};
    size_t size_ = 0;
};

} // namespace containers
