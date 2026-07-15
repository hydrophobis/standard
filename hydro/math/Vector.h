#pragma once

#include <array>
#include <cmath>
#include <cstddef>

namespace math
{

template<typename T, size_t N>
struct Vector
{
    std::array<T, N> data{};

    T& operator[](size_t index)
    {
        return data[index];
    }

    const T& operator[](size_t index) const
    {
        return data[index];
    }

    T* Data()
    {
        return data.data();
    }

    const T* Data() const
    {
        return data.data();
    }

    T& X()
    {
        static_assert(N >= 1, "Vector X requires N >= 1");
        return data[0];
    }

    T& Y()
    {
        static_assert(N >= 2, "Vector Y requires N >= 2");
        return data[1];
    }

    T& Z()
    {
        static_assert(N >= 3, "Vector Z requires N >= 3");
        return data[2];
    }

    T& W()
    {
        static_assert(N >= 4, "Vector W requires N >= 4");
        return data[3];
    }

    Vector operator+(const Vector& other) const
    {
        Vector result;
        for (size_t i = 0; i < N; ++i)
        {
            result.data[i] = data[i] + other.data[i];
        }
        return result;
    }

    Vector operator-(const Vector& other) const
    {
        Vector result;
        for (size_t i = 0; i < N; ++i)
        {
            result.data[i] = data[i] - other.data[i];
        }
        return result;
    }

    Vector operator*(T scalar) const
    {
        Vector result;
        for (size_t i = 0; i < N; ++i)
        {
            result.data[i] = data[i] * scalar;
        }
        return result;
    }

    T Dot(const Vector& other) const
    {
        T sum = T(0);
        for (size_t i = 0; i < N; ++i)
        {
            sum += data[i] * other.data[i];
        }
        return sum;
    }

    T Length() const
    {
        return static_cast<T>(std::sqrt(static_cast<double>(Dot(*this))));
    }

    Vector Normalize() const
    {
        T len = Length();
        if (len == T(0))
        {
            return Vector{};
        }
        Vector result;
        for (size_t i = 0; i < N; ++i)
        {
            result.data[i] = data[i] / len;
        }
        return result;
    }
};

} // namespace math
