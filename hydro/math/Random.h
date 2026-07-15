#pragma once

#include <cstdint>
#include <utility>
#include <vector>

namespace math
{

class Random
{
public:
    explicit Random(uint64_t seed = 0x9E3779B97F4A7C15ull)
    {
        Seed(seed);
    }

    void Seed(uint64_t seed)
    {
        s_[0] = SplitMix64(seed);
        s_[1] = SplitMix64(s_[0]);
        if (s_[0] == 0)
        {
            s_[0] = 0x853C49E6748FEA9Bull;
        }
        if (s_[1] == 0)
        {
            s_[1] = 0xC3CEC9A2A39F544Dull;
        }
    }

    uint64_t Next64()
    {
        uint64_t s1 = s_[0];
        uint64_t s0 = s_[1];
        uint64_t result = s0 + s1;
        s_[0] = s0;
        s1 ^= s1 << 23;
        s_[1] = s1 ^ s0 ^ (s1 >> 18) ^ (s0 >> 5);
        return result;
    }

    uint32_t Next32()
    {
        return static_cast<uint32_t>(Next64() >> 32);
    }

    int Range(int minInclusive, int maxInclusive)
    {
        if (minInclusive > maxInclusive)
        {
            std::swap(minInclusive, maxInclusive);
        }
        uint64_t span = static_cast<uint64_t>(maxInclusive - minInclusive) + 1;
        return minInclusive + static_cast<int>(Next64() % span);
    }

    double NextDouble()
    {
        return static_cast<double>(Next64() >> 11) * (1.0 / 9007199254740992.0);
    }

    float RangeF(float minValue, float maxValue)
    {
        return minValue + static_cast<float>(NextDouble()) * (maxValue - minValue);
    }

    bool Bool(double probability = 0.5)
    {
        if (probability <= 0.0)
        {
            return false;
        }
        if (probability >= 1.0)
        {
            return true;
        }
        return NextDouble() < probability;
    }

    template<typename T>
    const T& Pick(const std::vector<T>& items)
    {
        return items[static_cast<size_t>(Range(0, static_cast<int>(items.size()) - 1))];
    }

    template<typename T>
    void Shuffle(std::vector<T>& items)
    {
        for (size_t i = items.size(); i > 1; --i)
        {
            size_t j = static_cast<size_t>(Next64() % i);
            std::swap(items[i - 1], items[j]);
        }
    }

private:
    static uint64_t SplitMix64(uint64_t z)
    {
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    uint64_t s_[2]{};
};

} // namespace math
