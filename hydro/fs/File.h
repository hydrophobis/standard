#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace fs
{

inline bool Exists(const std::filesystem::path& path)
{
    return std::filesystem::exists(path);
}

inline std::string ReadAllText(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        throw std::runtime_error("Could not open file: " + path.string());
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return content;
}

inline std::vector<uint8_t> ReadAllBytes(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
    {
        throw std::runtime_error("Could not open file: " + path.string());
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> buffer(static_cast<size_t>(size));
    if (size > 0)
    {
        file.read(reinterpret_cast<char*>(buffer.data()), size);
    }
    return buffer;
}

inline void WriteAllText(const std::filesystem::path& path, std::string_view content)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
    {
        throw std::runtime_error("Could not open file for writing: " + path.string());
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
}

inline void WriteAllBytes(const std::filesystem::path& path, const void* data, size_t size)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
    {
        throw std::runtime_error("Could not open file for writing: " + path.string());
    }
    file.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
}

inline void AppendText(const std::filesystem::path& path, std::string_view content)
{
    std::ofstream file(path, std::ios::binary | std::ios::app);
    if (!file)
    {
        throw std::runtime_error("Could not open file for appending: " + path.string());
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
}

} // namespace fs
