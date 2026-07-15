#pragma once

#include <array>
#include <cstddef>

namespace math
{

template<typename T, size_t M, size_t N>
struct Matrix
{
    std::array<T, M * N> data{};

    T& operator()(size_t row, size_t col)
    {
        return data[row * N + col];
    }

    const T& operator()(size_t row, size_t col) const
    {
        return data[row * N + col];
    }

    T* Data()
    {
        return data.data();
    }

    const T* Data() const
    {
        return data.data();
    }

    Matrix operator*(T scalar) const
    {
        Matrix result;
        for (size_t i = 0; i < M * N; ++i)
        {
            result.data[i] = data[i] * scalar;
        }
        return result;
    }

    template<size_t P>
    Matrix<T, M, P> Mul(const Matrix<T, N, P>& other) const
    {
        Matrix<T, M, P> result;
        for (size_t r = 0; r < M; ++r)
        {
            for (size_t c = 0; c < P; ++c)
            {
                T sum = T(0);
                for (size_t k = 0; k < N; ++k)
                {
                    sum += (*this)(r, k) * other(k, c);
                }
                result(r, c) = sum;
            }
        }
        return result;
    }

    static Matrix Identity()
    {
        static_assert(M == N, "Identity requires a square matrix");
        Matrix result;
        for (size_t i = 0; i < M; ++i)
        {
            result(i, i) = T(1);
        }
        return result;
    }

    Matrix<T, N, M> Transpose() const
    {
        Matrix<T, N, M> result;
        for (size_t r = 0; r < M; ++r)
        {
            for (size_t c = 0; c < N; ++c)
            {
                result(c, r) = (*this)(r, c);
            }
        }
        return result;
    }
};

} // namespace math
