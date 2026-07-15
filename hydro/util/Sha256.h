#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>

namespace util
{

namespace detail
{

inline uint32_t Rotr32(uint32_t value, uint32_t shift)
{
    return (value >> shift) | (value << (32 - shift));
}

inline uint32_t ShaCh(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ (~x & z);
}

inline uint32_t ShaMaj(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ (x & z) ^ (y & z);
}

inline uint32_t ShaBigSigma0(uint32_t x)
{
    return Rotr32(x, 2) ^ Rotr32(x, 13) ^ Rotr32(x, 22);
}

inline uint32_t ShaBigSigma1(uint32_t x)
{
    return Rotr32(x, 6) ^ Rotr32(x, 11) ^ Rotr32(x, 25);
}

inline uint32_t ShaSmallSigma0(uint32_t x)
{
    return Rotr32(x, 7) ^ Rotr32(x, 18) ^ (x >> 3);
}

inline uint32_t ShaSmallSigma1(uint32_t x)
{
    return Rotr32(x, 17) ^ Rotr32(x, 19) ^ (x >> 10);
}

inline const uint32_t* Sha256K()
{
    static const uint32_t k[64] = {
        0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
        0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
        0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
        0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
        0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
        0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
        0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
        0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
    };
    return k;
}

} // namespace detail

class Sha256
{
public:
    Sha256()
    {
        Reset();
    }

    void Reset()
    {
        state_[0] = 0x6a09e667u;
        state_[1] = 0xbb67ae85u;
        state_[2] = 0x3c6ef372u;
        state_[3] = 0xa54ff53au;
        state_[4] = 0x510e527fu;
        state_[5] = 0x9b05688cu;
        state_[6] = 0x1f83d9abu;
        state_[7] = 0x5be0cd19u;

        bitCount_ = 0;
        bufferLength_ = 0;
    }

    void Update(const void* data, size_t length)
    {
        bitCount_ += static_cast<uint64_t>(length) * 8;
        const uint8_t* bytes = static_cast<const uint8_t*>(data);

        while (length > 0)
        {
            size_t copy = 64 - bufferLength_;
            if (copy > length)
            {
                copy = length;
            }
            std::memcpy(buffer_.data() + bufferLength_, bytes, copy);
            bufferLength_ += copy;
            bytes += copy;
            length -= copy;

            if (bufferLength_ == 64)
            {
                ProcessBlock(buffer_.data());
                bufferLength_ = 0;
            }
        }
    }

    void Update(std::string_view text)
    {
        Update(text.data(), text.size());
    }

    std::array<uint8_t, 32> Finish()
    {
        buffer_[bufferLength_++] = 0x80;
        if (bufferLength_ > 56)
        {
            while (bufferLength_ < 64)
            {
                buffer_[bufferLength_++] = 0;
            }
            ProcessBlock(buffer_.data());
            bufferLength_ = 0;
        }
        while (bufferLength_ < 56)
        {
            buffer_[bufferLength_++] = 0;
        }

        for (int i = 7; i >= 0; --i)
        {
            buffer_[bufferLength_++] = static_cast<uint8_t>((bitCount_ >> (i * 8)) & 0xFF);
        }
        ProcessBlock(buffer_.data());

        std::array<uint8_t, 32> digest;
        for (int i = 0; i < 8; ++i)
        {
            digest[i * 4] = static_cast<uint8_t>((state_[i] >> 24) & 0xFF);
            digest[i * 4 + 1] = static_cast<uint8_t>((state_[i] >> 16) & 0xFF);
            digest[i * 4 + 2] = static_cast<uint8_t>((state_[i] >> 8) & 0xFF);
            digest[i * 4 + 3] = static_cast<uint8_t>(state_[i] & 0xFF);
        }
        return digest;
    }

private:
    void ProcessBlock(const uint8_t* block)
    {
        const uint32_t* k = detail::Sha256K();
        uint32_t w[64];

        for (int i = 0; i < 16; ++i)
        {
            w[i] = (static_cast<uint32_t>(block[i * 4]) << 24)
                | (static_cast<uint32_t>(block[i * 4 + 1]) << 16)
                | (static_cast<uint32_t>(block[i * 4 + 2]) << 8)
                | static_cast<uint32_t>(block[i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i)
        {
            w[i] = detail::ShaSmallSigma1(w[i - 2]) + w[i - 7] + detail::ShaSmallSigma0(w[i - 15]) + w[i - 16];
        }

        uint32_t a = state_[0];
        uint32_t b = state_[1];
        uint32_t c = state_[2];
        uint32_t d = state_[3];
        uint32_t e = state_[4];
        uint32_t f = state_[5];
        uint32_t g = state_[6];
        uint32_t h = state_[7];

        for (int i = 0; i < 64; ++i)
        {
            uint32_t t1 = h + detail::ShaBigSigma1(e) + detail::ShaCh(e, f, g) + k[i] + w[i];
            uint32_t t2 = detail::ShaBigSigma0(a) + detail::ShaMaj(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

    uint32_t state_[8];
    uint64_t bitCount_;
    std::array<uint8_t, 64> buffer_;
    size_t bufferLength_;
};

namespace detail
{

inline char HexNibbleLower(uint8_t nibble)
{
    return static_cast<char>(nibble < 10 ? '0' + nibble : 'a' + (nibble - 10));
}

} // namespace detail

inline std::string Sha256Hex(std::string_view text)
{
    Sha256 hasher;
    hasher.Update(text);
    std::array<uint8_t, 32> digest = hasher.Finish();

    std::string out(64, '0');
    for (size_t i = 0; i < 32; ++i)
    {
        out[i * 2] = detail::HexNibbleLower((digest[i] >> 4) & 0xF);
        out[i * 2 + 1] = detail::HexNibbleLower(digest[i] & 0xF);
    }
    return out;
}

inline std::string Sha256Hex(const void* data, size_t length)
{
    Sha256 hasher;
    hasher.Update(data, length);
    std::array<uint8_t, 32> digest = hasher.Finish();

    std::string out(64, '0');
    for (size_t i = 0; i < 32; ++i)
    {
        out[i * 2] = detail::HexNibbleLower((digest[i] >> 4) & 0xF);
        out[i * 2 + 1] = detail::HexNibbleLower(digest[i] & 0xF);
    }
    return out;
}

} // namespace util
