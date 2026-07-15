#pragma once

#include <cmath>

namespace math
{

constexpr float PI = 3.14159265358979323846f;

template<typename T>
constexpr T Clamp01(T t)
{
    return t < T(0) ? T(0) : (t > T(1) ? T(1) : t);
}

template<typename T>
constexpr T Lerp(T a, T b, T t)
{
    return a + (b - a) * t;
}

template<typename T>
constexpr T InverseLerp(T a, T b, T value)
{
    if (a == b)
    {
        return T(0);
    }
    return (value - a) / (b - a);
}

inline float SmoothStep(float edge0, float edge1, float x)
{
    if (edge0 == edge1)
    {
        return Clamp01(x >= edge0 ? 1.0f : 0.0f);
    }
    float t = Clamp01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

inline float SmootherStep(float edge0, float edge1, float x)
{
    if (edge0 == edge1)
    {
        return Clamp01(x >= edge0 ? 1.0f : 0.0f);
    }
    float t = Clamp01((x - edge0) / (edge1 - edge0));
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

inline float EaseInQuad(float t)
{
    return t * t;
}

inline float EaseOutQuad(float t)
{
    return t * (2.0f - t);
}

inline float EaseInCubic(float t)
{
    return t * t * t;
}

inline float EaseOutCubic(float t)
{
    float f = 1.0f - t;
    return 1.0f - f * f * f;
}

inline float EaseInOutCubic(float t)
{
    if (t < 0.5f)
    {
        return 4.0f * t * t * t;
    }
    float f = 2.0f - 2.0f * t;
    return 1.0f - 0.5f * f * f * f;
}

inline float EaseInSine(float t)
{
    return 1.0f - std::cos((t * PI) / 2.0f);
}

inline float EaseOutSine(float t)
{
    return std::sin((t * PI) / 2.0f);
}

inline float EaseInOutSine(float t)
{
    return -(std::cos(PI * t) - 1.0f) / 2.0f;
}

inline float EaseOutBounce(float t)
{
    const float n1 = 7.5625f;
    const float d1 = 2.75f;

    if (t < 1.0f / d1)
    {
        return n1 * t * t;
    }
    if (t < 2.0f / d1)
    {
        t -= 1.5f / d1;
        return n1 * t * t + 0.75f;
    }
    if (t < 2.5f / d1)
    {
        t -= 2.25f / d1;
        return n1 * t * t + 0.9375f;
    }
    t -= 2.625f / d1;
    return n1 * t * t + 0.984375f;
}

inline float EaseOutElastic(float t)
{
    if (t == 0.0f)
    {
        return 0.0f;
    }
    if (t == 1.0f)
    {
        return 1.0f;
    }
    const float c4 = (2.0f * PI) / 3.0f;
    return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
}

} // namespace math
