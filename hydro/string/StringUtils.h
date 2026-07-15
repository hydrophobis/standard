#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <sstream>

namespace strutil
{

static inline void Ltrim(std::string &s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch)
    {
        return !std::isspace(ch);
    }));
}

static inline void Rtrim(std::string &s)
{
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch)
    {
        return !std::isspace(ch);
    }).base(), s.end());
}

static inline void Trim(std::string &s)
{
    Ltrim(s);
    Rtrim(s);
}

static inline std::string LtrimCopy(std::string s)
{
    Ltrim(s);
    return s;
}

static inline std::string RtrimCopy(std::string s)
{
    Rtrim(s);
    return s;
}

static inline std::string TrimCopy(std::string s)
{
    Trim(s);
    return s;
}

static inline void ToLower(std::string &s)
{
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return std::tolower(c); });
}

static inline void ToUpper(std::string &s)
{
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return std::toupper(c); });
}

static inline std::string ToLowerCopy(std::string s)
{
    ToLower(s);
    return s;
}

static inline std::string ToUpperCopy(std::string s)
{
    ToUpper(s);
    return s;
}

static inline bool StartsWith(const std::string &s, const std::string &prefix)
{
    return s.rfind(prefix, 0) == 0;
}

static inline bool EndsWith(const std::string &s, const std::string &suffix)
{
    if (s.length() < suffix.length()) return false;
    return s.rfind(suffix) == (s.length() - suffix.length());
}

static inline std::vector<std::string> Split(const std::string &s, char delim)
{
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delim))
    {
        tokens.push_back(token);
    }
    return tokens;
}

static inline std::string Join(const std::vector<std::string> &parts, const std::string &delimiter)
{
    std::ostringstream oss;
    for (size_t i = 0; i < parts.size(); ++i)
    {
        if (i != 0)
        {
            oss << delimiter;
        }
        oss << parts[i];
    }
    return oss.str();
}

static inline void ReplaceAll(std::string &str, const std::string &from, const std::string &to)
{
    if (from.empty()) return;
    size_t start_pos = 0;
    while ((start_pos = str.find(from, start_pos)) != std::string::npos)
    {
        str.replace(start_pos, from.length(), to);
        start_pos += to.length();
    }
}

static inline std::string ReplaceAllCopy(std::string str, const std::string &from, const std::string &to)
{
    ReplaceAll(str, from, to);
    return str;
}

// Simple format function: replaces {0}, {1}, etc. with corresponding arguments
// Escaped braces: {{ and }} become literal { and }
template<typename... Args>
std::string Format(const std::string &fmt, const Args&... args)
{
    // Convert all arguments to strings
    std::vector<std::string> args_str = {
        ([&] {
            std::ostringstream oss;
            oss << args;
            return oss.str();
        }())...
    };

    std::string result;
    result.reserve(fmt.size() + 16); // Reserve some extra space

    for (size_t i = 0; i < fmt.size(); ++i)
    {
        if (fmt[i] == '{' && i + 1 < fmt.size())
        {
            if (fmt[i + 1] == '{')
            {
                // Escaped opening brace
                result += '{';
                ++i; // Skip the second '{'
            }
            else if (fmt[i + 1] == '}')
            {
                // Escaped closing brace
                result += '}';
                ++i; // Skip the second '}'
            }
            else if (isdigit(static_cast<unsigned char>(fmt[i + 1])))
            {
                // Format placeholder: {N}
                size_t j = i + 2;
                while (j < fmt.size() && isdigit(static_cast<unsigned char>(fmt[j])))
                    ++j;

                if (j < fmt.size() && fmt[j] == '}')
                {
                    // Extract the index
                    std::string index_str = fmt.substr(i + 2, j - (i + 2));
                    try
                    {
                        size_t index = std::stoul(index_str);
                        if (index < args_str.size())
                        {
                            result += args_str[index];
                            i = j; // Skip to the closing '}'
                        }
                        else
                        {
                            // Index out of bounds, output literally
                            result += '{' + index_str + '}';
                            i = j;
                        }
                    }
                    catch (const std::exception&)
                    {
                        // Not a valid number, output literally
                        result += '{' + index_str + '}';
                        i = j;
                    }
                }
                else
                {
                    // Not a valid format item, output literally
                    result += '{';
                }
            }
            else
            {
                // Just a single '{', output it
                result += '{';
            }
        }
        else
        {
            result += fmt[i];
        }
    }

    return result;
}

inline std::string Format(const char *fmt)
{
    return std::string(fmt);
}

} // namespace strutil