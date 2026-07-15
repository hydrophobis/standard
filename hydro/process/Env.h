#pragma once

#include <Windows.h>

#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace proc
{

inline std::optional<std::string> Get(std::string_view name)
{
    std::string key(name);
    DWORD size = GetEnvironmentVariableA(key.c_str(), nullptr, 0);
    if (size == 0)
    {
        return std::nullopt;
    }

    std::string value(static_cast<size_t>(size), '\0');
    DWORD got = GetEnvironmentVariableA(key.c_str(), value.data(), size);
    if (got == 0)
    {
        return std::nullopt;
    }
    value.resize(got);
    return value;
}

inline void Set(std::string_view name, std::string_view value)
{
    std::string key(name);
    std::string val(value);
    if (!SetEnvironmentVariableA(key.c_str(), val.c_str()))
    {
        throw std::runtime_error("SetEnvironmentVariable failed");
    }
}

inline void Unset(std::string_view name)
{
    std::string key(name);
    SetEnvironmentVariableA(key.c_str(), nullptr);
}

inline std::unordered_map<std::string, std::string> All()
{
    std::unordered_map<std::string, std::string> result;
    LPSTR block = GetEnvironmentStringsA();
    if (block == nullptr)
    {
        return result;
    }

    LPSTR cursor = block;
    while (*cursor != '\0')
    {
        std::string entry(cursor);
        cursor += static_cast<LPSTR>(entry.size() + 1);

        size_t eq = entry.find('=');
        if (eq != std::string::npos && eq > 0)
        {
            result[entry.substr(0, eq)] = entry.substr(eq + 1);
        }
    }

    FreeEnvironmentStringsA(block);
    return result;
}

inline std::string Expand(std::string_view input)
{
    std::string out;
    out.reserve(input.size());
    size_t i = 0;

    while (i < input.size())
    {
        if (i + 1 < input.size() && input[i] == '$' && input[i + 1] == '{')
        {
            size_t end = input.find('}', i + 2);
            if (end == std::string_view::npos)
            {
                out += input[i];
                ++i;
                continue;
            }
            std::string_view name = input.substr(i + 2, end - (i + 2));
            auto value = Get(name);
            out += value ? *value : std::string();
            i = end + 1;
        }
        else if (input[i] == '%')
        {
            size_t end = input.find('%', i + 1);
            if (end == std::string_view::npos)
            {
                out += input[i];
                ++i;
                continue;
            }
            std::string_view name = input.substr(i + 1, end - (i + 1));
            auto value = Get(name);
            out += value ? *value : std::string();
            i = end + 1;
        }
        else
        {
            out += input[i];
            ++i;
        }
    }
    return out;
}

} // namespace proc
