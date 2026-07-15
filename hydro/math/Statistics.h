#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace math
{

inline double Mean(const std::vector<double>& values)
{
    if (values.empty())
    {
        throw std::invalid_argument("Mean requires at least one value");
    }

    double sum = 0.0;
    for (double value : values)
    {
        sum += value;
    }
    return sum / static_cast<double>(values.size());
}

inline double Median(std::vector<double> values)
{
    if (values.empty())
    {
        throw std::invalid_argument("Median requires at least one value");
    }

    std::sort(values.begin(), values.end());
    size_t n = values.size();
    if (n % 2 == 0)
    {
        return (values[n / 2 - 1] + values[n / 2]) / 2.0;
    }
    return values[n / 2];
}

inline double Variance(const std::vector<double>& values)
{
    if (values.empty())
    {
        throw std::invalid_argument("Variance requires at least one value");
    }

    double mean = Mean(values);
    double sum = 0.0;
    for (double value : values)
    {
        double diff = value - mean;
        sum += diff * diff;
    }
    return sum / static_cast<double>(values.size());
}

inline double StdDev(const std::vector<double>& values)
{
    return std::sqrt(Variance(values));
}

inline double Min(const std::vector<double>& values)
{
    if (values.empty())
    {
        throw std::invalid_argument("Min requires at least one value");
    }
    double result = values[0];
    for (double value : values)
    {
        if (value < result)
        {
            result = value;
        }
    }
    return result;
}

inline double Max(const std::vector<double>& values)
{
    if (values.empty())
    {
        throw std::invalid_argument("Max requires at least one value");
    }
    double result = values[0];
    for (double value : values)
    {
        if (value > result)
        {
            result = value;
        }
    }
    return result;
}

} // namespace math
