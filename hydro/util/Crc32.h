#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace util
{

namespace detail
{

inline const uint32_t* Crc32Table()
{
    static uint32_t table[256];
    static bool initialized = false;
    if (initialized)
    {
        return table;
    }

    for (uint32_t i = 0; i < 256; ++i)
    {
        uint32_t crc = i;
        for (int j = 0; j < 8; ++j)
        {
            if (crc & 1u)
            {
                crc = (crc >> 1) ^ 0xEDB88320u;
            }
            else
            {
                crc >>= 1;
            }
        }
        table[i] = crc;
    }
    initialized = true;
    return table;
}

} // namespace detail

class Crc32Hasher
{
public:
    Crc32Hasher()
        : crc_(0xFFFFFFFFu)
    {
    }

    void Update(const void* data, size_t length)
    {
        const uint32_t* table = detail::Crc32Table();
        const uint8_t* bytes = static_cast<const uint8_t*>(data);
        for (size_t i = 0; i < length; ++i)
        {
            crc_ = table[(crc_ ^ bytes[i]) & 0xFFu] ^ (crc_ >> 8);
        }
    }

    void Update(std::string_view text)
    {
        Update(text.data(), text.size());
    }

    uint32_t Finish()
    {
        return crc_ ^ 0xFFFFFFFFu;
    }

    void Reset()
    {
        crc_ = 0xFFFFFFFFu;
    }

private:
    uint32_t crc_;
};

inline uint32_t Crc32(const void* data, size_t length)
{
    Crc32Hasher hasher;
    hasher.Update(data, length);
    return hasher.Finish();
}

inline uint32_t Crc32(std::string_view text)
{
    return Crc32(text.data(), text.size());
}

} // namespace util
