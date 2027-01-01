// =============================================================================
//  core/MathUtil.hpp — small numeric helpers used everywhere.
//
//  C++ concept: function TEMPLATES. `clampv<T>` works for int, float, double…
//  The compiler stamps out one version per type you actually use.
// =============================================================================
//
//  STOP 2 of 15 on the C++ trail. Next: src/core/Vec2.hpp
//
//  A FUNCTION takes values in, and gives one answer back:
//
//      float lerpf(float a, float b, float t) { return a + (b - a) * t; }
//      ^answer     ^what it needs               ^what it does
//
//  `float` is a number with a decimal point, `int` a whole number, `bool` is
//  true or false. Functions are how you name an idea once and use it everywhere:
//  the camera, the physics and the menus all share the ones below.
//
//  Start with lerpf and approach. Leave the templates until the end.
// =============================================================================
#pragma once // read this header only once, however many files include it

#include <cmath>

namespace lumbra {

// `constexpr`: fixed for ever, and known while compiling. The k at the start of
// a name is our habit for constants. The f makes it a float, not a double.
inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTau = 2.0f * kPi;

/// Keep v between lo and hi.
/// A TEMPLATE is a recipe with a blank in it. T is the blank: clampv(5, 0, 3)
/// fills in int, clampv(0.5f, 0.0f, 1.0f) fills in float. `a ? b : c` means
/// "if a then b, otherwise c", so read this as two questions in a row.
template <typename T> constexpr T clampv(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

template <typename T> constexpr T sign(T v) {
    return static_cast<T>((T{0} < v) - (v < T{0}));
}

/// A point between a and b: t = 0 gives a, t = 1 gives b, t = 0.5 the middle.
constexpr float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

/// Move `current` towards `target` by at most `maxDelta` (never overshoots).
/// TRY: work out approach(0, 10, 3) on paper, then approach(9, 10, 3).
/// The answers are checked in tests/test_core.cpp.
/// Classic tool for acceleration: vel = approach(vel, targetVel, accel * dt).
constexpr float approach(float current, float target, float maxDelta) {
    if (current < target) return current + maxDelta > target ? target : current + maxDelta;
    return current - maxDelta < target ? target : current - maxDelta;
}

/// Frame-rate-independent exponential smoothing ("damp").
/// `rate` is roughly "how many times per second we close the gap". Using
/// 1 - exp(-rate * dt) instead of a fixed factor keeps the feel identical at
/// 30, 60 or 144 FPS. Used for the camera and Umbra's floating follow.
inline float damp(float current, float target, float rate, float dt) {
    return lerpf(current, target, 1.0f - std::exp(-rate * dt));
}

/// 0..1 smooth step (Hermite), handy for fades.
constexpr float smoothstep(float e0, float e1, float x) {
    const float t = clampv((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace lumbra
