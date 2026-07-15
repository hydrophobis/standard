#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../util/Crc32.h"
#include "../util/Sha256.h"

namespace fs
{

namespace detail
{

inline std::string BytesToHex(const uint8_t* data, size_t length)
{
    static const char* digits = "0123456789abcdef";
    std::string out(length * 2, '0');
    for (size_t i = 0; i < length; ++i)
    {
        out[2 * i] = digits[(data[i] >> 4) & 0xF];
        out[2 * i + 1] = digits[data[i] & 0xF];
    }
    return out;
}

inline std::string Hex32(uint32_t value)
{
    static const char* digits = "0123456789abcdef";
    std::string out(8, '0');
    for (int i = 0; i < 8; ++i)
    {
        out[7 - i] = digits[(value >> (4 * i)) & 0xF];
    }
    return out;
}

inline std::string Hex64(uint64_t value)
{
    static const char* digits = "0123456789abcdef";
    std::string out(16, '0');
    for (int i = 0; i < 16; ++i)
    {
        out[15 - i] = digits[(value >> (4 * i)) & 0xF];
    }
    return out;
}

} // namespace detail

inline std::string FileCrc32Hex(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Could not open file: " + path.string());
    }

    util::Crc32Hasher hasher;
    std::vector<uint8_t> buffer(65536);
    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        std::streamsize read = file.gcount();
        if (read > 0)
        {
            hasher.Update(buffer.data(), static_cast<size_t>(read));
        }
    }
    return detail::Hex32(hasher.Finish());
}

inline std::string FileSha256Hex(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Could not open file: " + path.string());
    }

    util::Sha256 hasher;
    std::vector<uint8_t> buffer(65536);
    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        std::streamsize read = file.gcount();
        if (read > 0)
        {
            hasher.Update(buffer.data(), static_cast<size_t>(read));
        }
    }

    std::array<uint8_t, 32> digest = hasher.Finish();
    return detail::BytesToHex(digest.data(), digest.size());
}

inline std::string FileFnvHex(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Could not open file: " + path.string());
    }

    uint64_t hash = 0xcbf29ce484222325ull;
    std::vector<uint8_t> buffer(65536);
    while (file)
    {
        file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        std::streamsize read = file.gcount();
        for (std::streamsize i = 0; i < read; ++i)
        {
            hash ^= buffer[static_cast<size_t>(i)];
            hash *= 0x100000001b3ull;
        }
    }
    return detail::Hex64(hash);
}

} // namespace fs
