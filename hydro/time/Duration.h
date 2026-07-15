#pragma once

#include <chrono>
#include <cmath>
#include <cctype>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace timing
{

inline std::string FormatDuration(std::chrono::milliseconds duration)
{
    long long total = duration.count();
    long long hours = total / 3600000;
    long long minutes = (total % 3600000) / 60000;
    long long seconds = (total % 60000) / 1000;
    long long millis = total % 1000;

    std::string result;
    auto emit = [&](long long value, const char* unit)
    {
        if (value <= 0)
        {
            return;
        }
        if (!result.empty())
        {
            result += ' ';
        }
        result += std::to_string(value);
        result += unit;
    };

    emit(hours, "h");
    emit(minutes, "m");
    emit(seconds, "s");
    emit(millis, "ms");

    if (result.empty())
    {
        return "0ms";
    }
    return result;
}

inline std::string FormatSeconds(double seconds)
{
    long long total = static_cast<long long>(std::round(seconds));
    long long hours = total / 3600;
    long long minutes = (total % 3600) / 60;
    long long secs = total % 60;

    std::string result;
    auto pad2 = [](long long value)
    {
        return value < 10 ? "0" + std::to_string(value) : std::to_string(value);
    };

    if (hours > 0)
    {
        result += std::to_string(hours);
        result += "h";
        result += pad2(minutes);
        result += "m";
        result += pad2(secs);
        result += "s";
    }
    else if (minutes > 0)
    {
        result += std::to_string(minutes);
        result += "m";
        result += pad2(secs);
        result += "s";
    }
    else
    {
        result += std::to_string(secs);
        result += "s";
    }
    return result;
}

inline std::optional<std::chrono::milliseconds> ParseDuration(std::string_view input)
{
    using milliseconds = std::chrono::milliseconds;

    size_t i = 0;
    long long total = 0;
    bool any = false;

    while (i < input.size())
    {
        while (i < input.size() && std::isspace(static_cast<unsigned char>(input[i])))
        {
            ++i;
        }
        if (i >= input.size())
        {
            break;
        }

        if (!std::isdigit(static_cast<unsigned char>(input[i])))
        {
            return std::nullopt;
        }

        long long value = 0;
        while (i < input.size() && std::isdigit(static_cast<unsigned char>(input[i])))
        {
            value = value * 10 + (input[i] - '0');
            ++i;
        }

        while (i < input.size() && std::isspace(static_cast<unsigned char>(input[i])))
        {
            ++i;
        }

        size_t unitStart = i;
        while (i < input.size() && std::isalpha(static_cast<unsigned char>(input[i])))
        {
            ++i;
        }
        std::string unit(input.substr(unitStart, i - unitStart));

        long long millis = 0;
        if (unit == "ms")
        {
            millis = value;
        }
        else if (unit == "s")
        {
            millis = value * 1000;
        }
        else if (unit == "m" || unit == "min")
        {
            millis = value * 60000;
        }
        else if (unit == "h" || unit == "hr")
        {
            millis = value * 3600000;
        }
        else
        {
            return std::nullopt;
        }

        total += millis;
        any = true;
    }

    if (!any)
    {
        return std::nullopt;
    }
    return milliseconds(total);
}

inline void SleepFor(std::chrono::milliseconds duration)
{
    std::this_thread::sleep_for(duration);
}

} // namespace timing
