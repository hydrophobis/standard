#pragma once

#include <string>
#include <string_view>

namespace reflect
{

namespace detail
{

inline std::string CleanTypeName(std::string_view signature)
{
    size_t start = signature.find('<');
    if (start == std::string_view::npos)
    {
        start = signature.find(' ');
        if (start == std::string_view::npos)
        {
            return std::string(signature);
        }
    }
    ++start;
    size_t end = signature.rfind('>');
    if (end == std::string_view::npos || end <= start)
    {
        return std::string(signature);
    }
    std::string name(signature.substr(start, end - start));
    return name;
}

} // namespace detail

template<typename T>
inline std::string TypeName()
{
#if defined(_MSC_VER)
    std::string_view signature = __FUNCSIG__;
#else
    std::string_view signature = __PRETTY_FUNCTION__;
#endif
    return detail::CleanTypeName(signature);
}

template<typename T>
inline std::string TypeName(const T& value)
{
    return TypeName<T>();
}

} // namespace reflect
