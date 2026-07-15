#pragma once

#include <cstdint>
#include <random>
#include <string>

namespace util
{

namespace detail
{

inline char HexNibbleLower(uint8_t nibble)
{
    return static_cast<char>(nibble < 10 ? '0' + nibble : 'a' + (nibble - 10));
}

inline std::string FormatGuidBytes(const uint8_t bytes[16])
{
    static const char* hex = "0123456789abcdef";
    std::string out(36, '-');
    size_t bit = 0;
    for (size_t i = 0; i < 36; ++i)
    {
        if (i == 8 || i == 13 || i == 18 || i == 23)
        {
            continue;
        }
        uint8_t byte = bytes[bit / 2];
        uint8_t nibble = (bit % 2 == 0) ? ((byte >> 4) & 0x0F) : (byte & 0x0F);
        out[i] = hex[nibble];
        ++bit;
    }
    return out;
}

inline uint64_t UuidSeed()
{
    std::random_device rd;
    uint64_t seed = 0;
    for (int i = 0; i < 4; ++i)
    {
        seed = (seed << 16) | static_cast<uint64_t>(rd());
    }
    return seed;
}

inline uint64_t UuuidRound(uint64_t z)
{
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

} // namespace detail

inline std::string FormatGuid(const uint8_t bytes[16])
{
    return detail::FormatGuidBytes(bytes);
}

inline std::string NewUuid()
{
    uint64_t seed = detail::UuidSeed();
    if (seed == 0)
    {
        seed = 0x9E3779B97F4A7C15ull;
    }

    uint8_t bytes[16];
    for (int i = 0; i < 2; ++i)
    {
        seed += 0x9E3779B97F4A7C15ull;
        uint64_t value = detail::UuuidRound(seed);
        for (int j = 0; j < 8; ++j)
        {
            bytes[i * 8 + j] = static_cast<uint8_t>((value >> (j * 8)) & 0xFF);
        }
    }

    bytes[6] = (bytes[6] & 0x0Fu) | 0x40u;
    bytes[8] = (bytes[8] & 0x3Fu) | 0x80u;

    return detail::FormatGuidBytes(bytes);
}

} // namespace util
