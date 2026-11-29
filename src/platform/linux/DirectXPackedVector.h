#pragma once
#include <bit>
#include <cstdint>
namespace DirectX::PackedVector {
inline float XMConvertHalfToFloat(uint16_t h) {
    uint32_t sign = uint32_t(h & 0x8000) << 16, exponent = (h >> 10) & 31, fraction = h & 1023;
    if (!exponent) {
        if (!fraction) return std::bit_cast<float>(sign);
        int e = -14;
        while (!(fraction & 1024)) { fraction <<= 1; --e; }
        return std::bit_cast<float>(sign | uint32_t(e + 127) << 23 | (fraction & 1023) << 13);
    }
    return std::bit_cast<float>(sign | (exponent == 31 ? 255u : exponent + 112) << 23 | fraction << 13);
}
inline uint16_t XMConvertFloatToHalf(float value) {
    uint32_t bits = std::bit_cast<uint32_t>(value), sign = (bits >> 16) & 0x8000, mantissa = bits & 0x7fffff;
    int exponent = int((bits >> 23) & 255) - 127 + 15;
    if (((bits >> 23) & 255) == 255) return uint16_t(sign | 0x7c00 | (mantissa ? 0x200 : 0));
    if (exponent >= 31) return uint16_t(sign | 0x7c00);
    if (exponent <= 0) {
        if (exponent < -10) return uint16_t(sign);
        mantissa |= 0x800000;
        unsigned shift = unsigned(14 - exponent);
        return uint16_t(sign | ((mantissa + ((1u << (shift - 1)) - 1) + ((mantissa >> shift) & 1)) >> shift));
    }
    uint32_t rounded = mantissa + 0xfff + ((mantissa >> 13) & 1);
    if (rounded & 0x800000) { rounded = 0; if (++exponent >= 31) return uint16_t(sign | 0x7c00); }
    return uint16_t(sign | unsigned(exponent) << 10 | rounded >> 13);
}
}
