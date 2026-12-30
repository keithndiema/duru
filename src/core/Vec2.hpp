// =============================================================================
//  core/Vec2.hpp — a tiny 2D vector type.
//
//  C++ concepts on show:
//   * `struct` with default member initialisers (x = 0, y = 0)
//   * `constexpr` functions: the compiler can evaluate them at compile time
//   * operator overloading, so `a + b * 2.0f` reads like maths
//   * `[[nodiscard]]`: the compiler warns if you call length() and ignore it
//
//  This header deliberately knows nothing about raylib. The game rules use
//  Vec2 and stay testable without a window. The platform layer converts
//  Vec2 <-> raylib's Vector2 in one place (platform/RaylibConvert.hpp).
// =============================================================================
#pragma once

#include <cmath>

namespace lumbra {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2() = default;
    constexpr Vec2(float xIn, float yIn) : x(xIn), y(yIn) {}

    constexpr Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    constexpr Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2 operator/(float s) const { return {x / s, y / s}; }
    constexpr Vec2 operator-() const { return {-x, -y}; }

    constexpr Vec2& operator+=(Vec2 o) {
        x += o.x;
        y += o.y;
        return *this;
    }
    constexpr Vec2& operator-=(Vec2 o) {
        x -= o.x;
        y -= o.y;
        return *this;
    }
    constexpr Vec2& operator*=(float s) {
        x *= s;
        y *= s;
        return *this;
    }

    constexpr bool operator==(Vec2 o) const { return x == o.x && y == o.y; }
    constexpr bool operator!=(Vec2 o) const { return !(*this == o); }

    [[nodiscard]] constexpr float dot(Vec2 o) const { return x * o.x + y * o.y; }
    [[nodiscard]] constexpr float lengthSq() const { return x * x + y * y; }
    [[nodiscard]] float length() const { return std::sqrt(lengthSq()); }

    /// Unit-length copy; returns (0,0) for a zero vector instead of NaN.
    [[nodiscard]] Vec2 normalized() const {
        const float len = length();
        return len > 1e-6f ? Vec2{x / len, y / len} : Vec2{};
    }
};

constexpr Vec2 operator*(float s, Vec2 v) {
    return v * s;
}

/// Linear interpolation: t = 0 gives a, t = 1 gives b.
constexpr Vec2 lerp(Vec2 a, Vec2 b, float t) {
    return a + (b - a) * t;
}

inline float distance(Vec2 a, Vec2 b) {
    return (b - a).length();
}

} // namespace lumbra
