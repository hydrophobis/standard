#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace util
{

#if defined(_MSC_VER)

inline int CountTrailingZeros(uint32_t value)
{
    if (value == 0)
    {
        return 32;
    }
    unsigned long index = 0;
    _BitScanForward(&index, value);
    return static_cast<int>(index);
}

inline int CountLeadingZeros(uint32_t value)
{
    if (value == 0)
    {
        return 32;
    }
    unsigned long index = 0;
    _BitScanReverse(&index, value);
    return 31 - static_cast<int>(index);
}

#else

inline int CountTrailingZeros(uint32_t value)
{
    return value == 0 ? 32 : __builtin_ctz(value);
}

inline int CountLeadingZeros(uint32_t value)
{
    return value == 0 ? 32 : __builtin_clz(value);
}

#endif

inline size_t PopCount(uint64_t value)
{
#if defined(_MSC_VER)
    return __popcnt64(value);
#else
    return __builtin_popcountll(value);
#endif
}

inline size_t PopCount(uint32_t value)
{
#if defined(_MSC_VER)
    return __popcnt(value);
#else
    return __builtin_popcount(value);
#endif
}

inline size_t Log2Floor(uint64_t value)
{
    if (value == 0)
    {
        return 0;
    }
#if defined(_MSC_VER)
    unsigned long index = 0;
    _BitScanReverse64(&index, value);
    return static_cast<size_t>(index);
#else
    return static_cast<size_t>(63 - __builtin_clzll(value));
#endif
}

template<typename T>
inline bool IsPowerOfTwo(T value)
{
    return value != 0 && (value & (value - 1)) == 0;
}

inline size_t NextPowerOfTwo(size_t value)
{
    if (value <= 1)
    {
        return 1;
    }
    return static_cast<size_t>(1) << (Log2Floor(static_cast<uint64_t>(value) - 1) + 1);
}

inline size_t PrevPowerOfTwo(size_t value)
{
    if (value <= 1)
    {
        return 1;
    }
    return static_cast<size_t>(1) << Log2Floor(static_cast<uint64_t>(value));
}

} // namespace util
