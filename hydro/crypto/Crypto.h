#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace crypto
{

namespace detail
{

struct Md5Context
{
    uint32_t state[4];
    uint32_t count[2];
    uint8_t buffer[64];
};

inline void Md5Init(Md5Context& ctx)
{
    ctx.state[0] = 0x67452301;
    ctx.state[1] = 0xefcdab89;
    ctx.state[2] = 0x98badcfe;
    ctx.state[3] = 0x10325476;
    ctx.count[0] = ctx.count[1] = 0;
}

#define HYDRO_MD5_F(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define HYDRO_MD5_G(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define HYDRO_MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define HYDRO_MD5_I(x, y, z) ((y) ^ ((x) | (~z)))

#define HYDRO_MD5_ROTATE_LEFT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

#define HYDRO_MD5_FF(a, b, c, d, x, s, ac) { \
    (a) += HYDRO_MD5_F((b), (c), (d)) + (x) + static_cast<uint32_t>(ac); \
    (a) = HYDRO_MD5_ROTATE_LEFT((a), (s)); \
    (a) += (b); \
}
#define HYDRO_MD5_GG(a, b, c, d, x, s, ac) { \
    (a) += HYDRO_MD5_G((b), (c), (d)) + (x) + static_cast<uint32_t>(ac); \
    (a) = HYDRO_MD5_ROTATE_LEFT((a), (s)); \
    (a) += (b); \
}
#define HYDRO_MD5_HH(a, b, c, d, x, s, ac) { \
    (a) += HYDRO_MD5_H((b), (c), (d)) + (x) + static_cast<uint32_t>(ac); \
    (a) = HYDRO_MD5_ROTATE_LEFT((a), (s)); \
    (a) += (b); \
}
#define HYDRO_MD5_II(a, b, c, d, x, s, ac) { \
    (a) += HYDRO_MD5_I((b), (c), (d)) + (x) + static_cast<uint32_t>(ac); \
    (a) = HYDRO_MD5_ROTATE_LEFT((a), (s)); \
    (a) += (b); \
}

inline void Md5Transform(uint32_t state[4], const uint8_t block[64])
{
    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t x[16];

    for (int i = 0, j = 0; j < 64; i++, j += 4)
    {
        x[i] = (static_cast<uint32_t>(block[j])) |
               (static_cast<uint32_t>(block[j + 1]) << 8) |
               (static_cast<uint32_t>(block[j + 2]) << 16) |
               (static_cast<uint32_t>(block[j + 3]) << 24);
    }

    HYDRO_MD5_FF(a, b, c, d, x[0], 7, 0xd76aa478);
    HYDRO_MD5_FF(d, a, b, c, x[1], 12, 0xe8c7b756);
    HYDRO_MD5_FF(c, d, a, b, x[2], 17, 0x242070db);
    HYDRO_MD5_FF(b, c, d, a, x[3], 22, 0xc1bdceee);
    HYDRO_MD5_FF(a, b, c, d, x[4], 7, 0xf57c0faf);
    HYDRO_MD5_FF(d, a, b, c, x[5], 12, 0x4787c62a);
    HYDRO_MD5_FF(c, d, a, b, x[6], 17, 0xa8304613);
    HYDRO_MD5_FF(b, c, d, a, x[7], 22, 0xfd469501);
    HYDRO_MD5_FF(a, b, c, d, x[8], 7, 0x698098d8);
    HYDRO_MD5_FF(d, a, b, c, x[9], 12, 0x8b44f7af);
    HYDRO_MD5_FF(c, d, a, b, x[10], 17, 0xffff5bb1);
    HYDRO_MD5_FF(b, c, d, a, x[11], 22, 0x895cd7be);
    HYDRO_MD5_FF(a, b, c, d, x[12], 7, 0x6b901122);
    HYDRO_MD5_FF(d, a, b, c, x[13], 12, 0xfd987193);
    HYDRO_MD5_FF(c, d, a, b, x[14], 17, 0xa679438e);
    HYDRO_MD5_FF(b, c, d, a, x[15], 22, 0x49b40821);

    HYDRO_MD5_GG(a, b, c, d, x[1], 5, 0xf61e2562);
    HYDRO_MD5_GG(d, a, b, c, x[6], 9, 0xc040b340);
    HYDRO_MD5_GG(c, d, a, b, x[11], 14, 0x265e5a51);
    HYDRO_MD5_GG(b, c, d, a, x[0], 20, 0xe9b6c7aa);
    HYDRO_MD5_GG(a, b, c, d, x[5], 5, 0xd62f105d);
    HYDRO_MD5_GG(d, a, b, c, x[10], 9, 0x02441453);
    HYDRO_MD5_GG(c, d, a, b, x[15], 14, 0xd8a1e681);
    HYDRO_MD5_GG(b, c, d, a, x[4], 20, 0xe7d3fbc8);
    HYDRO_MD5_GG(a, b, c, d, x[9], 5, 0x21e1cde6);
    HYDRO_MD5_GG(d, a, b, c, x[14], 9, 0xc33707d6);
    HYDRO_MD5_GG(c, d, a, b, x[3], 14, 0xf4d50d87);
    HYDRO_MD5_GG(b, c, d, a, x[8], 20, 0x455a14ed);
    HYDRO_MD5_GG(a, b, c, d, x[13], 5, 0xa9e3e905);
    HYDRO_MD5_GG(d, a, b, c, x[2], 9, 0xfcefa3f8);
    HYDRO_MD5_GG(c, d, a, b, x[7], 14, 0x676f02d9);
    HYDRO_MD5_GG(b, c, d, a, x[12], 20, 0x8d2a4c8a);

    HYDRO_MD5_HH(a, b, c, d, x[5], 4, 0xfffa3942);
    HYDRO_MD5_HH(d, a, b, c, x[8], 11, 0x8771f681);
    HYDRO_MD5_HH(c, d, a, b, x[11], 16, 0x6d9d6122);
    HYDRO_MD5_HH(b, c, d, a, x[14], 23, 0xfde5380c);
    HYDRO_MD5_HH(a, b, c, d, x[1], 4, 0xa4beea44);
    HYDRO_MD5_HH(d, a, b, c, x[4], 11, 0x4bdecfa9);
    HYDRO_MD5_HH(c, d, a, b, x[7], 16, 0xf6bb4b60);
    HYDRO_MD5_HH(b, c, d, a, x[10], 23, 0xbebfbc70);
    HYDRO_MD5_HH(a, b, c, d, x[13], 4, 0x289b7ec6);
    HYDRO_MD5_HH(d, a, b, c, x[0], 11, 0xeaa127fa);
    HYDRO_MD5_HH(c, d, a, b, x[3], 16, 0xd4ef3085);
    HYDRO_MD5_HH(b, c, d, a, x[6], 23, 0x04881d05);
    HYDRO_MD5_HH(a, b, c, d, x[9], 4, 0xd9d4d039);
    HYDRO_MD5_HH(d, a, b, c, x[12], 11, 0xe6db99e5);
    HYDRO_MD5_HH(c, d, a, b, x[15], 16, 0x1fa27cf8);
    HYDRO_MD5_HH(b, c, d, a, x[2], 23, 0xc4ac5665);

    HYDRO_MD5_II(a, b, c, d, x[0], 6, 0xf4292244);
    HYDRO_MD5_II(d, a, b, c, x[7], 10, 0x432aff97);
    HYDRO_MD5_II(c, d, a, b, x[14], 15, 0xab9423a7);
    HYDRO_MD5_II(b, c, d, a, x[5], 21, 0xfc93a039);
    HYDRO_MD5_II(a, b, c, d, x[12], 6, 0x655b59c3);
    HYDRO_MD5_II(d, a, b, c, x[3], 10, 0x8f0ccc92);
    HYDRO_MD5_II(c, d, a, b, x[10], 15, 0xffeff47d);
    HYDRO_MD5_II(b, c, d, a, x[1], 21, 0x85845dd1);
    HYDRO_MD5_II(a, b, c, d, x[8], 6, 0x6fa87e4f);
    HYDRO_MD5_II(d, a, b, c, x[15], 10, 0xfe2ce6e0);
    HYDRO_MD5_II(c, d, a, b, x[6], 15, 0xa3014314);
    HYDRO_MD5_II(b, c, d, a, x[13], 21, 0x4e0811a1);
    HYDRO_MD5_II(a, b, c, d, x[4], 6, 0xf7537e82);
    HYDRO_MD5_II(d, a, b, c, x[11], 10, 0xbd3af235);
    HYDRO_MD5_II(c, d, a, b, x[2], 15, 0x2ad7d2bb);
    HYDRO_MD5_II(b, c, d, a, x[9], 21, 0xeb86d391);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

#undef HYDRO_MD5_F
#undef HYDRO_MD5_G
#undef HYDRO_MD5_H
#undef HYDRO_MD5_I
#undef HYDRO_MD5_ROTATE_LEFT
#undef HYDRO_MD5_FF
#undef HYDRO_MD5_GG
#undef HYDRO_MD5_HH
#undef HYDRO_MD5_II

inline void Md5Update(Md5Context& ctx, const uint8_t* input, size_t inputLen)
{
    size_t index = (ctx.count[0] >> 3) & 0x3F;
    if ((ctx.count[0] += (static_cast<uint32_t>(inputLen) << 3)) < (static_cast<uint32_t>(inputLen) << 3))
    {
        ctx.count[1]++;
    }
    ctx.count[1] += (static_cast<uint32_t>(inputLen) >> 29);

    size_t partLen = 64 - index;
    size_t i = 0;
    if (inputLen >= partLen)
    {
        std::copy(input, input + partLen, &ctx.buffer[index]);
        Md5Transform(ctx.state, ctx.buffer);
        for (i = partLen; i + 63 < inputLen; i += 64)
        {
            Md5Transform(ctx.state, &input[i]);
        }
        index = 0;
    }
    std::copy(input + i, input + inputLen, &ctx.buffer[index]);
}

inline void Md5Final(Md5Context& ctx, uint8_t digest[16])
{
    uint8_t bits[8];
    for (int i = 0, j = 0; j < 8; i++, j += 4)
    {
        bits[j] = static_cast<uint8_t>(ctx.count[i] & 0xFF);
        bits[j + 1] = static_cast<uint8_t>((ctx.count[i] >> 8) & 0xFF);
        bits[j + 2] = static_cast<uint8_t>((ctx.count[i] >> 16) & 0xFF);
        bits[j + 3] = static_cast<uint8_t>((ctx.count[i] >> 24) & 0xFF);
    }

    size_t index = (ctx.count[0] >> 3) & 0x3F;
    size_t padLen = (index < 56) ? (56 - index) : (120 - index);

    static const uint8_t PADDING[64] = { 0x80 };
    Md5Update(ctx, PADDING, padLen);
    Md5Update(ctx, bits, 8);

    for (int i = 0, j = 0; j < 16; i++, j += 4)
    {
        digest[j] = static_cast<uint8_t>(ctx.state[i] & 0xFF);
        digest[j + 1] = static_cast<uint8_t>((ctx.state[i] >> 8) & 0xFF);
        digest[j + 2] = static_cast<uint8_t>((ctx.state[i] >> 16) & 0xFF);
        digest[j + 3] = static_cast<uint8_t>((ctx.state[i] >> 24) & 0xFF);
    }
}

inline uint32_t Sha256Ch(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ (~x & z);
}

inline uint32_t Sha256Maj(uint32_t x, uint32_t y, uint32_t z)
{
    return (x & y) ^ (x & z) ^ (y & z);
}

inline uint32_t Sha256Rotr(uint32_t val, uint32_t shift)
{
    return (val >> shift) | (val << (32 - shift));
}

inline uint32_t Sha256Sigma0(uint32_t x)
{
    return Sha256Rotr(x, 2) ^ Sha256Rotr(x, 13) ^ Sha256Rotr(x, 22);
}

inline uint32_t Sha256Sigma1(uint32_t x)
{
    return Sha256Rotr(x, 6) ^ Sha256Rotr(x, 11) ^ Sha256Rotr(x, 25);
}

inline uint32_t Sha256sigma0(uint32_t x)
{
    return Sha256Rotr(x, 7) ^ Sha256Rotr(x, 18) ^ (x >> 3);
}

inline uint32_t Sha256sigma1(uint32_t x)
{
    return Sha256Rotr(x, 17) ^ Sha256Rotr(x, 19) ^ (x >> 10);
}

struct Sha256Context
{
    uint32_t state[8];
    uint64_t count;
    uint8_t buffer[64];
};

inline void Sha256Init(Sha256Context& ctx)
{
    ctx.state[0] = 0x6a09e667;
    ctx.state[1] = 0xbb67ae85;
    ctx.state[2] = 0x3c6ef372;
    ctx.state[3] = 0xa54ff53a;
    ctx.state[4] = 0x510e527f;
    ctx.state[5] = 0x9b05688c;
    ctx.state[6] = 0x1f83d9ab;
    ctx.state[7] = 0x5be0cd19;
    ctx.count = 0;
}

inline void Sha256Transform(uint32_t state[8], const uint8_t block[64])
{
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };

    uint32_t w[64];
    for (int i = 0; i < 16; i++)
    {
        w[i] = (static_cast<uint32_t>(block[i * 4]) << 24) |
               (static_cast<uint32_t>(block[i * 4 + 1]) << 16) |
               (static_cast<uint32_t>(block[i * 4 + 2]) << 8) |
               (static_cast<uint32_t>(block[i * 4 + 3]));
    }

    for (int i = 16; i < 64; i++)
    {
        w[i] = Sha256sigma1(w[i - 2]) + w[i - 7] + Sha256sigma0(w[i - 15]) + w[i - 16];
    }

    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    uint32_t f = state[5];
    uint32_t g = state[6];
    uint32_t h = state[7];

    for (int i = 0; i < 64; i++)
    {
        uint32_t t1 = h + Sha256Sigma1(e) + Sha256Ch(e, f, g) + K[i] + w[i];
        uint32_t t2 = Sha256Sigma0(a) + Sha256Maj(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

inline void Sha256Update(Sha256Context& ctx, const uint8_t* input, size_t inputLen)
{
    for (size_t i = 0; i < inputLen; i++)
    {
        ctx.buffer[ctx.count & 63] = input[i];
        ctx.count++;
        if ((ctx.count & 63) == 0)
        {
            Sha256Transform(ctx.state, ctx.buffer);
        }
    }
}

inline void Sha256Final(Sha256Context& ctx, uint8_t digest[32])
{
    uint64_t bitCount = ctx.count * 8;
    Sha256Update(ctx, reinterpret_cast<const uint8_t*>("\x80"), 1);

    while ((ctx.count & 63) != 56)
    {
        Sha256Update(ctx, reinterpret_cast<const uint8_t*>("\0"), 1);
    }

    uint8_t bits[8];
    for (int i = 0; i < 8; i++)
    {
        bits[i] = static_cast<uint8_t>((bitCount >> (56 - i * 8)) & 0xFF);
    }
    Sha256Update(ctx, bits, 8);

    for (int i = 0; i < 8; i++)
    {
        digest[i * 4] = static_cast<uint8_t>((ctx.state[i] >> 24) & 0xFF);
        digest[i * 4 + 1] = static_cast<uint8_t>((ctx.state[i] >> 16) & 0xFF);
        digest[i * 4 + 2] = static_cast<uint8_t>((ctx.state[i] >> 8) & 0xFF);
        digest[i * 4 + 3] = static_cast<uint8_t>(ctx.state[i] & 0xFF);
    }
}

} // namespace detail

inline std::string Base64Encode(std::string_view input)
{
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    result.reserve((input.size() + 2) / 3 * 4);

    size_t i = 0;
    while (i < input.size())
    {
        uint32_t octet_a = static_cast<uint8_t>(input[i++]);
        uint32_t octet_b = (i < input.size()) ? static_cast<uint8_t>(input[i++]) : 0;
        uint32_t octet_c = (i < input.size()) ? static_cast<uint8_t>(input[i++]) : 0;

        uint32_t triple = (octet_a << 0x10) + (octet_b << 0x08) + octet_c;

        result.push_back(alphabet[(triple >> 3 * 6) & 0x3F]);
        result.push_back(alphabet[(triple >> 2 * 6) & 0x3F]);
        result.push_back((i > input.size() + 1) ? '=' : alphabet[(triple >> 1 * 6) & 0x3F]);
        result.push_back((i > input.size()) ? '=' : alphabet[(triple >> 0 * 6) & 0x3F]);
    }

    return result;
}

inline std::string Base64Decode(std::string_view input)
{
    if (input.empty())
    {
        return "";
    }

    static const int lookup[] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
        52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
        -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
        15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
        -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
        41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1
    };

    std::string result;
    result.reserve(input.size() / 4 * 3);

    uint32_t val = 0;
    int valb = -8;
    for (char c : input)
    {
        if (c == '=')
        {
            break;
        }
        if (static_cast<uint8_t>(c) >= 128 || lookup[static_cast<uint8_t>(c)] == -1)
        {
            throw std::runtime_error("Invalid base64 character");
        }
        val = (val << 6) + lookup[static_cast<uint8_t>(c)];
        valb += 6;
        if (valb >= 0)
        {
            result.push_back(static_cast<char>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return result;
}

inline std::string Md5(std::string_view input)
{
    detail::Md5Context ctx;
    detail::Md5Init(ctx);
    detail::Md5Update(ctx, reinterpret_cast<const uint8_t*>(input.data()), input.size());
    uint8_t digest[16];
    detail::Md5Final(ctx, digest);

    std::stringstream ss;
    for (int i = 0; i < 16; i++)
    {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(digest[i]);
    }
    return ss.str();
}

inline std::string Sha256(std::string_view input)
{
    detail::Sha256Context ctx;
    detail::Sha256Init(ctx);
    detail::Sha256Update(ctx, reinterpret_cast<const uint8_t*>(input.data()), input.size());
    uint8_t digest[32];
    detail::Sha256Final(ctx, digest);

    std::stringstream ss;
    for (int i = 0; i < 32; i++)
    {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(digest[i]);
    }
    return ss.str();
}

} // namespace crypto
