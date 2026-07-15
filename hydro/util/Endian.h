#pragma once

#include <cstdint>
#include <cstring>

namespace util
{

inline uint16_t Swap16(uint16_t value)
{
    return (value >> 8) | (value << 8);
}

inline uint32_t Swap32(uint32_t value)
{
    return ((value & 0x000000FFu) << 24)
        | ((value & 0x0000FF00u) << 8)
        | ((value & 0x00FF0000u) >> 8)
        | ((value & 0xFF000000u) >> 24);
}

inline uint64_t Swap64(uint64_t value)
{
    return ((value & 0x00000000000000FFull) << 56)
        | ((value & 0x000000000000FF00ull) << 40)
        | ((value & 0x0000000000FF0000ull) << 24)
        | ((value & 0x00000000FF000000ull) << 8)
        | ((value & 0x000000FF00000000ull) >> 8)
        | ((value & 0x0000FF0000000000ull) >> 24)
        | ((value & 0x00FF000000000000ull) >> 40)
        | ((value & 0xFF00000000000000ull) >> 56);
}

constexpr bool IsLittleEndian()
{
#if defined(_WIN32) || defined(__LITTLE_ENDIAN__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    return true;
#else
    return false;
#endif
}

template<typename T>
inline T SwapGeneric(T value)
{
    static_assert(sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8, "Unsupported type size");
    if constexpr (sizeof(T) == 1)
    {
        return value;
    }
    else if constexpr (sizeof(T) == 2)
    {
        uint16_t raw;
        std::memcpy(&raw, &value, sizeof(raw));
        raw = Swap16(raw);
        std::memcpy(&value, &raw, sizeof(value));
        return value;
    }
    else if constexpr (sizeof(T) == 4)
    {
        uint32_t raw;
        std::memcpy(&raw, &value, sizeof(raw));
        raw = Swap32(raw);
        std::memcpy(&value, &raw, sizeof(value));
        return value;
    }
    else
    {
        uint64_t raw;
        std::memcpy(&raw, &value, sizeof(raw));
        raw = Swap64(raw);
        std::memcpy(&value, &raw, sizeof(value));
        return value;
    }
}

template<typename T>
inline T ToLittleEndian(T value)
{
    if (IsLittleEndian())
    {
        return value;
    }
    return SwapGeneric(value);
}

template<typename T>
inline T FromLittleEndian(T value)
{
    if (IsLittleEndian())
    {
        return value;
    }
    return SwapGeneric(value);
}

template<typename T>
inline T ToBigEndian(T value)
{
    if (IsLittleEndian())
    {
        return SwapGeneric(value);
    }
    return value;
}

template<typename T>
inline T FromBigEndian(T value)
{
    if (IsLittleEndian())
    {
        return SwapGeneric(value);
    }
    return value;
}

inline uint16_t HostToNetwork16(uint16_t value)
{
    return ToBigEndian(value);
}

inline uint32_t HostToNetwork32(uint32_t value)
{
    return ToBigEndian(value);
}

inline uint16_t NetworkToHost16(uint16_t value)
{
    return FromBigEndian(value);
}

inline uint32_t NetworkToHost32(uint32_t value)
{
    return FromBigEndian(value);
}

} // namespace util
