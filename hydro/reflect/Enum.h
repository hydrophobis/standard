#pragma once

#include <optional>
#include <string_view>

namespace reflect
{

namespace detail
{

inline bool IEquals(std::string_view a, std::string_view b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'Z')
        {
            ca = static_cast<char>(ca - 'A' + 'a');
        }
        if (cb >= 'A' && cb <= 'Z')
        {
            cb = static_cast<char>(cb - 'A' + 'a');
        }
        if (ca != cb)
        {
            return false;
        }
    }
    return true;
}

} // namespace detail

} // namespace reflect

#define HYDRO_ENUM_TO_NM_(EnumTy, mem) if (value == EnumTy::mem) return #mem;
#define HYDRO_ENUM_FROM_NM_(EnumTy, mem) if (reflect::detail::IEquals(name, #mem)) return EnumTy::mem;

#define HYDRO_ENUM_TO_(EnumTy, m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15, m16, m17, m18, m19, m20, m21, m22, m23, m24, m25, m26, m27, m28, m29, ...) \
    HYDRO_ENUM_TO_NM_(EnumTy, m0) HYDRO_ENUM_TO_NM_(EnumTy, m1) HYDRO_ENUM_TO_NM_(EnumTy, m2) HYDRO_ENUM_TO_NM_(EnumTy, m3) \
    HYDRO_ENUM_TO_NM_(EnumTy, m4) HYDRO_ENUM_TO_NM_(EnumTy, m5) HYDRO_ENUM_TO_NM_(EnumTy, m6) HYDRO_ENUM_TO_NM_(EnumTy, m7) \
    HYDRO_ENUM_TO_NM_(EnumTy, m8) HYDRO_ENUM_TO_NM_(EnumTy, m9) HYDRO_ENUM_TO_NM_(EnumTy, m10) HYDRO_ENUM_TO_NM_(EnumTy, m11) \
    HYDRO_ENUM_TO_NM_(EnumTy, m12) HYDRO_ENUM_TO_NM_(EnumTy, m13) HYDRO_ENUM_TO_NM_(EnumTy, m14) HYDRO_ENUM_TO_NM_(EnumTy, m15) \
    HYDRO_ENUM_TO_NM_(EnumTy, m16) HYDRO_ENUM_TO_NM_(EnumTy, m17) HYDRO_ENUM_TO_NM_(EnumTy, m18) HYDRO_ENUM_TO_NM_(EnumTy, m19) \
    HYDRO_ENUM_TO_NM_(EnumTy, m20) HYDRO_ENUM_TO_NM_(EnumTy, m21) HYDRO_ENUM_TO_NM_(EnumTy, m22) HYDRO_ENUM_TO_NM_(EnumTy, m23) \
    HYDRO_ENUM_TO_NM_(EnumTy, m24) HYDRO_ENUM_TO_NM_(EnumTy, m25) HYDRO_ENUM_TO_NM_(EnumTy, m26) HYDRO_ENUM_TO_NM_(EnumTy, m27) \
    HYDRO_ENUM_TO_NM_(EnumTy, m28) HYDRO_ENUM_TO_NM_(EnumTy, m29)

#define HYDRO_ENUM_FROM_(EnumTy, m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15, m16, m17, m18, m19, m20, m21, m22, m23, m24, m25, m26, m27, m28, m29, ...) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m0) HYDRO_ENUM_FROM_NM_(EnumTy, m1) HYDRO_ENUM_FROM_NM_(EnumTy, m2) HYDRO_ENUM_FROM_NM_(EnumTy, m3) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m4) HYDRO_ENUM_FROM_NM_(EnumTy, m5) HYDRO_ENUM_FROM_NM_(EnumTy, m6) HYDRO_ENUM_FROM_NM_(EnumTy, m7) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m8) HYDRO_ENUM_FROM_NM_(EnumTy, m9) HYDRO_ENUM_FROM_NM_(EnumTy, m10) HYDRO_ENUM_FROM_NM_(EnumTy, m11) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m12) HYDRO_ENUM_FROM_NM_(EnumTy, m13) HYDRO_ENUM_FROM_NM_(EnumTy, m14) HYDRO_ENUM_FROM_NM_(EnumTy, m15) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m16) HYDRO_ENUM_FROM_NM_(EnumTy, m17) HYDRO_ENUM_FROM_NM_(EnumTy, m18) HYDRO_ENUM_FROM_NM_(EnumTy, m19) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m20) HYDRO_ENUM_FROM_NM_(EnumTy, m21) HYDRO_ENUM_FROM_NM_(EnumTy, m22) HYDRO_ENUM_FROM_NM_(EnumTy, m23) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m24) HYDRO_ENUM_FROM_NM_(EnumTy, m25) HYDRO_ENUM_FROM_NM_(EnumTy, m26) HYDRO_ENUM_FROM_NM_(EnumTy, m27) \
    HYDRO_ENUM_FROM_NM_(EnumTy, m28) HYDRO_ENUM_FROM_NM_(EnumTy, m29)

#define HYDRO_ENUM(EnumType, ...) \
    enum class EnumType { __VA_ARGS__, hydro_enum_sentinel }; \
    inline std::string_view ToString(EnumType value) \
    { \
        HYDRO_ENUM_TO_(EnumType, __VA_ARGS__, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel) \
        return "Unknown"; \
    } \
    inline std::optional<EnumType> FromString##EnumType(std::string_view name) \
    { \
        HYDRO_ENUM_FROM_(EnumType, __VA_ARGS__, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel, hydro_enum_sentinel) \
        return std::nullopt; \
    }
