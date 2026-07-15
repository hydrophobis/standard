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

inline const char* Base64Alphabet()
{
    return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
}

inline int Base64Lookup(char ch)
{
    if (ch >= 'A' && ch <= 'Z')
    {
        return ch - 'A';
    }
    if (ch >= 'a' && ch <= 'z')
    {
        return ch - 'a' + 26;
    }
    if (ch >= '0' && ch <= '9')
    {
        return ch - '0' + 52;
    }
    if (ch == '+')
    {
        return 62;
    }
    if (ch == '/')
    {
        return 63;
    }
    return -1;
}

} // namespace detail

inline std::string Encode(const uint8_t* data, size_t length)
{
    const char* alphabet = detail::Base64Alphabet();
    std::string out;
    out.reserve((length + 2) / 3 * 4);

    size_t i = 0;
    while (i + 3 <= length)
    {
        uint32_t triple = (static_cast<uint32_t>(data[i]) << 16)
            | (static_cast<uint32_t>(data[i + 1]) << 8)
            | static_cast<uint32_t>(data[i + 2]);
        out += alphabet[(triple >> 18) & 0x3F];
        out += alphabet[(triple >> 12) & 0x3F];
        out += alphabet[(triple >> 6) & 0x3F];
        out += alphabet[triple & 0x3F];
        i += 3;
    }

    size_t remainder = length - i;
    if (remainder == 1)
    {
        uint32_t triple = static_cast<uint32_t>(data[i]) << 16;
        out += alphabet[(triple >> 18) & 0x3F];
        out += alphabet[(triple >> 12) & 0x3F];
        out += '=';
        out += '=';
    }
    else if (remainder == 2)
    {
        uint32_t triple = (static_cast<uint32_t>(data[i]) << 16)
            | (static_cast<uint32_t>(data[i + 1]) << 8);
        out += alphabet[(triple >> 18) & 0x3F];
        out += alphabet[(triple >> 12) & 0x3F];
        out += alphabet[(triple >> 6) & 0x3F];
        out += '=';
    }
    return out;
}

inline std::string Encode(const std::vector<uint8_t>& data)
{
    return Encode(data.data(), data.size());
}

inline std::optional<std::vector<uint8_t>> Decode(std::string_view text)
{
    std::vector<uint8_t> out;
    std::vector<int> sextets;

    for (size_t i = 0; i < text.size(); ++i)
    {
        char ch = text[i];
        if (ch == '\n' || ch == '\r' || ch == ' ' || ch == '\t')
        {
            continue;
        }
        if (ch == '=')
        {
            break;
        }
        int value = detail::Base64Lookup(ch);
        if (value < 0)
        {
            return std::nullopt;
        }
        sextets.push_back(value);
    }

    if (sextets.empty())
    {
        return out;
    }
    if (sextets.size() % 4 == 1)
    {
        return std::nullopt;
    }

    for (size_t i = 0; i + 4 <= sextets.size(); i += 4)
    {
        uint32_t triple = (static_cast<uint32_t>(sextets[i]) << 18)
            | (static_cast<uint32_t>(sextets[i + 1]) << 12)
            | (static_cast<uint32_t>(sextets[i + 2]) << 6)
            | static_cast<uint32_t>(sextets[i + 3]);
        out.push_back(static_cast<uint8_t>((triple >> 16) & 0xFF));
        out.push_back(static_cast<uint8_t>((triple >> 8) & 0xFF));
        out.push_back(static_cast<uint8_t>(triple & 0xFF));
    }

    size_t leftover = sextets.size() % 4;
    size_t base = sextets.size() - leftover;
    if (leftover == 2)
    {
        uint32_t triple = (static_cast<uint32_t>(sextets[base]) << 18)
            | (static_cast<uint32_t>(sextets[base + 1]) << 12);
        out.push_back(static_cast<uint8_t>((triple >> 16) & 0xFF));
    }
    else if (leftover == 3)
    {
        uint32_t triple = (static_cast<uint32_t>(sextets[base]) << 18)
            | (static_cast<uint32_t>(sextets[base + 1]) << 12)
            | (static_cast<uint32_t>(sextets[base + 2]) << 6);
        out.push_back(static_cast<uint8_t>((triple >> 16) & 0xFF));
        out.push_back(static_cast<uint8_t>((triple >> 8) & 0xFF));
    }
    return out;
}

} // namespace util
