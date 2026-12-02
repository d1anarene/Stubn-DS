#pragma once

#include <cstdint>

namespace stubn::gfx {

/// A pixel in the Nintendo DS 16-bit bitmap format: `aBBBBBGGGGGRRRRR`.
///
/// Bit 15 is the "opaque" flag used by 16-bit bitmap backgrounds; colors built
/// with `rgb()` always set it. Keeping the hardware format as the in-memory
/// format means a frame can be copied to VRAM without conversion.
using Color = std::uint16_t;

inline constexpr Color kOpaqueBit = 0x8000;

/// Builds an opaque color from 8-bit-per-channel RGB (precision is reduced to
/// 5 bits per channel, like on the hardware).
constexpr Color rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) {
    return static_cast<Color>(kOpaqueBit | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10));
}

/// Builds an opaque color from a 0xRRGGBB literal, e.g. `hex(0xC8312F)`.
constexpr Color hex(std::uint32_t rrggbb) {
    return rgb(static_cast<std::uint8_t>(rrggbb >> 16), static_cast<std::uint8_t>(rrggbb >> 8),
               static_cast<std::uint8_t>(rrggbb));
}

struct Rgb8 {
    std::uint8_t r, g, b;
};

/// Expands a DS color to 8 bits per channel (used by desktop tools only).
constexpr Rgb8 toRgb8(Color c) {
    auto expand = [](unsigned v) { return static_cast<std::uint8_t>((v << 3) | (v >> 2)); };
    return {expand(c & 31u), expand((c >> 5) & 31u), expand((c >> 10) & 31u)};
}

/// Linear blend between two colors in 5-bit space. `t` is 0..256.
constexpr Color mix(Color a, Color b, int t) {
    auto ch = [&](int shift) {
        int ca = (a >> shift) & 31;
        int cb = (b >> shift) & 31;
        return ((ca * (256 - t) + cb * t) >> 8) << shift;
    };
    return static_cast<Color>(kOpaqueBit | ch(0) | ch(5) | ch(10));
}

}  // namespace stubn::gfx
