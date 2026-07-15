#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace util
{

namespace detail
{

inline char NibbleToCharLower(uint8_t nibble)
{
    return static_cast<char>(nibble < 10 ? '0' + nibble : 'a' + (nibble - 10));
}

inline char NibbleToCharUpper(uint8_t nibble)
{
    return static_cast<char>(nibble < 10 ? '0' + nibble : 'A' + (nibble - 10));
}

inline std::optional<uint8_t> CharToNibble(char ch)
{
    if (ch >= '0' && ch <= '9')
    {
        return static_cast<uint8_t>(ch - '0');
    }
    if (ch >= 'a' && ch <= 'f')
    {
        return static_cast<uint8_t>(ch - 'a' + 10);
    }
    if (ch >= 'A' && ch <= 'F')
    {
        return static_cast<uint8_t>(ch - 'A' + 10);
    }
    return std::nullopt;
}

inline std::string Encode(const uint8_t* data, size_t length, bool upper)
{
    std::string out;
    out.reserve(length * 2);
    for (size_t i = 0; i < length; ++i)
    {
        uint8_t byte = data[i];
        out += upper ? detail::NibbleToCharUpper((byte >> 4) & 0xF) : detail::NibbleToCharLower((byte >> 4) & 0xF);
        out += upper ? detail::NibbleToCharUpper(byte & 0xF) : detail::NibbleToCharLower(byte & 0xF);
    }
    return out;
}

} // namespace detail

inline std::string EncodeLower(const uint8_t* data, size_t length)
{
    return detail::Encode(data, length, false);
}

inline std::string EncodeUpper(const uint8_t* data, size_t length)
{
    return detail::Encode(data, length, true);
}

inline std::string EncodeLower(const std::vector<uint8_t>& data)
{
    return detail::Encode(data.data(), data.size(), false);
}

inline std::string EncodeUpper(const std::vector<uint8_t>& data)
{
    return detail::Encode(data.data(), data.size(), true);
}

inline std::optional<std::vector<uint8_t>> Decode(std::string_view text)
{
    std::vector<uint8_t> out;
    out.reserve(text.size() / 2);

    size_t i = 0;
    while (i < text.size())
    {
        if (text[i] == ' ' || text[i] == '\t' || text[i] == '\n' || text[i] == '\r')
        {
            ++i;
            continue;
        }

        if (i + 1 >= text.size())
        {
            return std::nullopt;
        }

        auto hi = detail::CharToNibble(text[i]);
        auto lo = detail::CharToNibble(text[i + 1]);
        if (!hi || !lo)
        {
            return std::nullopt;
        }
        out.push_back(static_cast<uint8_t>((*hi << 4) | *lo));
        i += 2;
    }
    return out;
}

} // namespace util
