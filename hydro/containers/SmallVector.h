#pragma once

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

namespace containers
{

template<typename T, size_t Inline>
class SmallVector
{
public:
    SmallVector() = default;

    void PushBack(const T& value)
    {
        if (inlineMode_)
        {
            if (size_ < Inline)
            {
                inline_storage_[size_] = value;
                ++size_;
                return;
            }
            SpillToHeap();
        }
        heap_.push_back(value);
        ++size_;
    }

    void PushBack(T&& value)
    {
        if (inlineMode_)
        {
            if (size_ < Inline)
            {
                inline_storage_[size_] = std::move(value);
                ++size_;
                return;
            }
            SpillToHeap();
        }
        heap_.push_back(std::move(value));
        ++size_;
    }

    void PopBack()
    {
        if (size_ == 0)
        {
            return;
        }
        if (!inlineMode_)
        {
            heap_.pop_back();
        }
        --size_;
    }

    T& operator[](size_t index)
    {
        return inlineMode_ ? inline_storage_[index] : heap_[index];
    }

    const T& operator[](size_t index) const
    {
        return inlineMode_ ? inline_storage_[index] : heap_[index];
    }

    T& Back()
    {
        return (*this)[size_ - 1];
    }

    const T& Back() const
    {
        return (*this)[size_ - 1];
    }

    T* Data()
    {
        return inlineMode_ ? inline_storage_.data() : heap_.data();
    }

    const T* Data() const
    {
        return inlineMode_ ? inline_storage_.data() : heap_.data();
    }

    size_t Size() const
    {
        return size_;
    }

    static constexpr size_t InlineCapacity()
    {
        return Inline;
    }

    bool IsInline() const
    {
        return inlineMode_;
    }

    void Reserve(size_t capacity)
    {
        if (inlineMode_)
        {
            if (capacity > Inline)
            {
                SpillToHeap();
                heap_.reserve(capacity);
            }
        }
        else
        {
            heap_.reserve(capacity);
        }
    }

    void Clear()
    {
        if (!inlineMode_)
        {
            heap_.clear();
        }
        size_ = 0;
    }

    T* begin()
    {
        return Data();
    }

    T* end()
    {
        return Data() + size_;
    }

    const T* begin() const
    {
        return Data();
    }

    const T* end() const
    {
        return Data() + size_;
    }

private:
    void SpillToHeap()
    {
        heap_.reserve(Inline * 2);
        for (size_t i = 0; i < size_; ++i)
        {
            heap_.push_back(std::move(inline_storage_[i]));
        }
        inlineMode_ = false;
    }

    std::array<T, Inline> inline_storage_{};
    std::vector<T> heap_;
    size_t size_ = 0;
    bool inlineMode_ = true;
};

} // namespace containers
