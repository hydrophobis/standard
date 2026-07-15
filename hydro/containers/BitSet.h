#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <intrin.h>

namespace containers
{

template<size_t N>
class BitSet
{
public:
    static constexpr size_t WordCount = (N + 63) / 64;

    BitSet() = default;

    void Set(size_t index)
    {
        if (index >= N)
        {
            return;
        }
        words_[index / 64] |= (1ull << (index % 64));
    }

    void Clear(size_t index)
    {
        if (index >= N)
        {
            return;
        }
        words_[index / 64] &= ~(1ull << (index % 64));
    }

    void Flip(size_t index)
    {
        if (index >= N)
        {
            return;
        }
        words_[index / 64] ^= (1ull << (index % 64));
    }

    bool Test(size_t index) const
    {
        if (index >= N)
        {
            return false;
        }
        return (words_[index / 64] & (1ull << (index % 64))) != 0;
    }

    void SetAll()
    {
        for (size_t w = 0; w < WordCount; ++w)
        {
            words_[w] = ~0ull;
        }
        TrimLast();
    }

    void ClearAll()
    {
        for (size_t w = 0; w < WordCount; ++w)
        {
            words_[w] = 0;
        }
    }

    void FlipAll()
    {
        for (size_t w = 0; w < WordCount; ++w)
        {
            words_[w] = ~words_[w];
        }
        TrimLast();
    }

    size_t Count() const
    {
        size_t total = 0;
        for (size_t w = 0; w < WordCount; ++w)
        {
            total += __popcnt64(words_[w]);
        }
        return total;
    }

    static constexpr size_t Size()
    {
        return N;
    }

    bool operator[](size_t index) const
    {
        return Test(index);
    }

private:
    void TrimLast()
    {
        size_t remainder = N % 64;
        size_t last = N / 64;
        if (remainder != 0 && last < WordCount)
        {
            uint64_t mask = (1ull << remainder) - 1;
            words_[last] &= mask;
        }
    }

    std::array<uint64_t, WordCount> words_{};
};

} // namespace containers
