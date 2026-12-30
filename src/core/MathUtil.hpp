// =============================================================================
//  core/MathUtil.hpp — small numeric helpers used everywhere.
//
//  C++ concept: function TEMPLATES. `clampv<T>` works for int, float, double…
//  The compiler stamps out one version per type you actually use.
// =============================================================================
#pragma once

#include <cmath>

namespace lumbra {

inline constexpr float kPi = 3.14159265358979323846f;
inline constexpr float kTau = 2.0f * kPi;

template <typename T> constexpr T clampv(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

template <typename T> constexpr T sign(T v) {
    return static_cast<T>((T{0} < v) - (v < T{0}));
}

constexpr float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

/// Move `current` towards `target` by at most `maxDelta` (never overshoots).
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
