#pragma once

#include <filesystem>
#include <functional>
#include <stdexcept>
#include <vector>

namespace fs
{

inline bool Create(const std::filesystem::path& path)
{
    return std::filesystem::create_directory(path);
}

inline bool CreateRecursive(const std::filesystem::path& path)
{
    return std::filesystem::create_directories(path);
}

inline bool Remove(const std::filesystem::path& path)
{
    return std::filesystem::remove(path);
}

inline std::uintmax_t RemoveRecursive(const std::filesystem::path& path)
{
    return std::filesystem::remove_all(path);
}

inline void Walk(const std::filesystem::path& root, std::function<void(const std::filesystem::path&)> visitor, bool recursive)
{
    if (!std::filesystem::exists(root))
    {
        throw std::runtime_error("Path does not exist: " + root.string());
    }

    if (recursive)
    {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root))
        {
            visitor(entry.path());
        }
    }
    else
    {
        for (const auto& entry : std::filesystem::directory_iterator(root))
        {
            visitor(entry.path());
        }
    }
}

inline std::vector<std::filesystem::path> List(const std::filesystem::path& root)
{
    std::vector<std::filesystem::path> result;
    for (const auto& entry : std::filesystem::directory_iterator(root))
    {
        result.push_back(entry.path());
    }
    return result;
}

inline void CopyDirectory(const std::filesystem::path& source, const std::filesystem::path& destination, std::filesystem::copy_options options = std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing)
{
    std::filesystem::copy(source, destination, options);
}

} // namespace fs
