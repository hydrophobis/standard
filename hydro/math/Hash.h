#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace math
{

constexpr uint32_t Fnv1a32(const char* str)
{
    uint32_t hash = 0x811c9dc5u;
    for (size_t i = 0; str[i] != '\0'; ++i)
    {
        hash ^= static_cast<uint8_t>(str[i]);
        hash *= 0x01000193u;
    }
    return hash;
}

constexpr uint32_t Fnv1a32(std::string_view str)
{
    uint32_t hash = 0x811c9dc5u;
    for (char ch : str)
    {
        hash ^= static_cast<uint8_t>(ch);
        hash *= 0x01000193u;
    }
    return hash;
}

inline uint32_t Fnv1a32(const uint8_t* data, size_t length)
{
    uint32_t hash = 0x811c9dc5u;
    for (size_t i = 0; i < length; ++i)
    {
        hash ^= data[i];
        hash *= 0x01000193u;
    }
    return hash;
}

constexpr uint64_t Fnv1a64(const char* str)
{
    uint64_t hash = 0xcbf29ce484222325ull;
    for (size_t i = 0; str[i] != '\0'; ++i)
    {
        hash ^= static_cast<uint8_t>(str[i]);
        hash *= 0x100000001b3ull;
    }
    return hash;
}

constexpr uint64_t Fnv1a64(std::string_view str)
{
    uint64_t hash = 0xcbf29ce484222325ull;
    for (char ch : str)
    {
        hash ^= static_cast<uint8_t>(ch);
        hash *= 0x100000001b3ull;
    }
    return hash;
}

inline uint64_t Fnv1a64(const uint8_t* data, size_t length)
{
    uint64_t hash = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < length; ++i)
    {
        hash ^= data[i];
        hash *= 0x100000001b3ull;
    }
    return hash;
}

inline size_t HashCombine(size_t seed, size_t value)
{
    return seed ^ (value + 0x9e3779b9u + (seed << 6) + (seed >> 2));
}

inline uint32_t RotateLeft32(uint32_t value, uint32_t shift)
{
    return (value << shift) | (value >> (32 - shift));
}

inline uint32_t Murmur3_32(const uint8_t* data, size_t length, uint32_t seed)
{
    const uint32_t c1 = 0xcc9e2d51u;
    const uint32_t c2 = 0x1b873593u;
    uint32_t hash = seed;

    size_t blocks = length / 4;
    for (size_t i = 0; i < blocks; ++i)
    {
        uint32_t k1 = static_cast<uint32_t>(data[i * 4])
            | (static_cast<uint32_t>(data[i * 4 + 1]) << 8)
            | (static_cast<uint32_t>(data[i * 4 + 2]) << 16)
            | (static_cast<uint32_t>(data[i * 4 + 3]) << 24);
        k1 *= c1;
        k1 = RotateLeft32(k1, 15);
        k1 *= c2;

        hash ^= k1;
        hash = RotateLeft32(hash, 13);
        hash = hash * 5u + 0xe6546b64u;
    }

    const uint8_t* tail = data + blocks * 4;
    uint32_t k1 = 0;
    uint32_t remainder = static_cast<uint32_t>(length & 3);
    if (remainder >= 3)
    {
        k1 ^= static_cast<uint32_t>(tail[2]) << 16;
    }
    if (remainder >= 2)
    {
        k1 ^= static_cast<uint32_t>(tail[1]) << 8;
    }
    if (remainder >= 1)
    {
        k1 ^= static_cast<uint32_t>(tail[0]);
        k1 *= c1;
        k1 = RotateLeft32(k1, 15);
        k1 *= c2;
        hash ^= k1;
    }

    hash ^= static_cast<uint32_t>(length);
    hash ^= hash >> 16;
    hash *= 0x85ebca6bu;
    hash ^= hash >> 13;
    hash *= 0xc2b2ae35u;
    hash ^= hash >> 16;
    return hash;
}

inline uint32_t Murmur3_32(std::string_view str, uint32_t seed)
{
    return Murmur3_32(reinterpret_cast<const uint8_t*>(str.data()), str.size(), seed);
}

} // namespace math
