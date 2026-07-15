#pragma once

#include <cmath>

namespace math
{

constexpr float RadiansToDegrees(float radians)
{
    return radians * (180.0f / 3.14159265358979323846f);
}

constexpr float DegreesToRadians(float degrees)
{
    return degrees * (3.14159265358979323846f / 180.0f);
}

inline float NormalizeAngle(float radians)
{
    const float twoPi = 6.28318530717958647692f;
    float r = std::fmod(radians, twoPi);
    if (r > 3.14159265358979323846f)
    {
        r -= twoPi;
    }
    else if (r < -3.14159265358979323846f)
    {
        r += twoPi;
    }
    return r;
}

inline float WrapAngle(float radians)
{
    const float twoPi = 6.28318530717958647692f;
    float r = std::fmod(radians, twoPi);
    if (r < 0.0f)
    {
        r += twoPi;
    }
    return r;
}

inline float LerpAngleDegrees(float a, float b, float t)
{
    float diff = std::fmod(b - a, 360.0f);
    if (diff > 180.0f)
    {
        diff -= 360.0f;
    }
    else if (diff < -180.0f)
    {
        diff += 360.0f;
    }
    float result = std::fmod(a + diff * t, 360.0f);
    if (result < 0.0f)
    {
        result += 360.0f;
    }
    return result;
}

} // namespace math
