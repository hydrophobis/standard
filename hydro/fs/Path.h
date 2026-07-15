#pragma once

#include <filesystem>
#include <initializer_list>
#include <string>

namespace fs
{

inline std::string Extension(const std::filesystem::path& path)
{
    return path.extension().string();
}

inline std::string Filename(const std::filesystem::path& path)
{
    return path.filename().string();
}

inline std::string Stem(const std::filesystem::path& path)
{
    return path.stem().string();
}

inline std::filesystem::path Parent(const std::filesystem::path& path)
{
    return path.parent_path();
}

inline std::filesystem::path Join(std::initializer_list<std::filesystem::path> parts)
{
    std::filesystem::path result;
    for (const auto& part : parts)
    {
        result /= part;
    }
    return result;
}

inline std::filesystem::path Normalize(const std::filesystem::path& path)
{
    return path.lexically_normal();
}

inline bool IsAbsolute(const std::filesystem::path& path)
{
    return path.is_absolute();
}

inline std::filesystem::path Relative(const std::filesystem::path& path, const std::filesystem::path& base)
{
    return std::filesystem::relative(path, base);
}

inline std::filesystem::path ToAbsolute(const std::filesystem::path& path)
{
    return std::filesystem::absolute(path);
}

} // namespace fs
