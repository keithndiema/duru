// =============================================================================
//  platform/Gfx.hpp — conversions between our math types and raylib's, the
//  colour palette, and a few drawing helpers shared by the renderer and UI.
//
//  This is the ONLY place where alba::Vec2 meets raylib's Vector2. Keeping
//  the conversion in one header is what lets src/core and src/game stay
//  raylib-free.
// =============================================================================
#pragma once

#include "core/MathUtil.hpp"
#include "core/Rect.hpp"
#include "core/Vec2.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <cmath>
#include <cstdint>

namespace alba::gfx {

inline Vector2 rv(Vec2 v) {
    return {v.x, v.y};
}
inline Vec2 av(Vector2 v) {
    return {v.x, v.y};
}
inline Rectangle rr(const Rect& r) {
    return {r.x, r.y, r.w, r.h};
}

/// Colour with alpha multiplied by f (0..1).
inline Color fade(Color c, float f) {
    return {c.r, c.g, c.b, static_cast<unsigned char>(clampv(f, 0.0f, 1.0f) * c.a)};
}
inline Color mix(Color a, Color b, float t) {
    t = clampv(t, 0.0f, 1.0f);
    const auto m = [t](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(static_cast<float>(x) +
                                          (static_cast<float>(y) - static_cast<float>(x)) * t);
    };
    return {m(a.r, b.r), m(a.g, b.g), m(a.b, b.b), m(a.a, b.a)};
}
constexpr Color rgb(std::uint32_t hex, unsigned char a = 255) {
    return {static_cast<unsigned char>((hex >> 16) & 0xFF),
            static_cast<unsigned char>((hex >> 8) & 0xFF), static_cast<unsigned char>(hex & 0xFF),
            a};
}

/// Filled ellipse with a sub-pixel centre (raylib's DrawEllipse takes ints,
/// which makes slowly moving characters jitter by a pixel).
inline void ellipse(Vec2 c, float rx, float ry, Color col, int segments = 28) {
    rlBegin(RL_TRIANGLES);
    rlColor4ub(col.r, col.g, col.b, col.a);
    const float step = kTau / static_cast<float>(segments);
    for (int i = 0; i < segments; ++i) {
        const float a0 = step * static_cast<float>(i);
        const float a1 = a0 + step;
        rlVertex2f(c.x, c.y);
        rlVertex2f(c.x + std::sin(a1) * rx, c.y + std::cos(a1) * ry);
        rlVertex2f(c.x + std::sin(a0) * rx, c.y + std::cos(a0) * ry);
    }
    rlEnd();
}

// ---- The Alba palette: warm murram earth, dawn light, kitenge brights --------
namespace pal {
inline constexpr Color kNight = rgb(0x1A1016);     // deepest shadow
inline constexpr Color kSoilDeep = rgb(0x4A1E14);  // far burrow wall
inline constexpr Color kSoil = rgb(0x9A4426);      // murram
inline constexpr Color kSoilLight = rgb(0xC0663A); // sunlit murram crust
inline constexpr Color kSoilDark = rgb(0x6B2A18);
inline constexpr Color kRoot = rgb(0x5A3A22);
inline constexpr Color kLeaf = rgb(0x2F5A2A);
inline constexpr Color kLeafDark = rgb(0x1C3A1E);
inline constexpr Color kDawn = rgb(0xFFB35C); // dawn orange
inline constexpr Color kDawnPink = rgb(0xF27B6B);
inline constexpr Color kCream = rgb(0xFFF3DC); // UI panels
inline constexpr Color kInk = rgb(0x3A1A12);   // text, outlines
inline constexpr Color kNakatoSkin = rgb(0xF4B6A2);
inline constexpr Color kNakatoShade = rgb(0xD98A78);
inline constexpr Color kNakatoLine = rgb(0x7A3328);
inline constexpr Color kTooth = rgb(0xFFF6D8);
inline constexpr Color kShadow = rgb(0x2A1838); // Kizikiza body
inline constexpr Color kShadowEdge = rgb(0x4A2F5E);
inline constexpr Color kFfene = rgb(0xFFC21A); // jackfruit
inline constexpr Color kThorn = rgb(0x3E4A22);
inline constexpr Color kGood = rgb(0x6CCB5F);
inline constexpr Color kBad = rgb(0xE8504A);
inline constexpr Color kTeal = rgb(0x1FA39A);
// Kitenge palettes: {background, primary, secondary, accent}
inline constexpr Color kKitenge[5][4] = {
    {rgb(0xE8501F), rgb(0xFFC21A), rgb(0x1F3A93), rgb(0xFFF3DC)}, // orange / gold / indigo
    {rgb(0x1FA39A), rgb(0xFFD23F), rgb(0xD7263D), rgb(0x1B1B3A)}, // teal / yellow / red
    {rgb(0x7B2D8E), rgb(0xF6AE2D), rgb(0x2EC4B6), rgb(0xFDF0D5)}, // purple / amber / aqua
    {rgb(0x2B9348), rgb(0xFFBA08), rgb(0xD00000), rgb(0x03071E)}, // green / gold / red
    {rgb(0xC2185B), rgb(0x00A6ED), rgb(0xFFD166), rgb(0xFFFFFF)}, // magenta / blue / gold
};
} // namespace pal

} // namespace alba::gfx
