// =============================================================================
//  core/Easing.hpp — easing curves for UI transitions and juicy animation.
//
//  Every function maps t in [0,1] to roughly [0,1]. Linear motion looks
//  robotic; eased motion is what makes a menu feel "professional". See
//  Robert Penner's easing equations and https://easings.net for pictures.
// =============================================================================
#pragma once

#include "core/MathUtil.hpp"

#include <cmath>

namespace lumbra::ease {

inline float outCubic(float t) {
    const float u = 1.0f - t;
    return 1.0f - u * u * u;
}
inline float inCubic(float t) {
    return t * t * t;
}
inline float inOutSine(float t) {
    return -(std::cos(kPi * t) - 1.0f) * 0.5f;
}
inline float inOutCubic(float t) {
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

/// Overshoots a little and settles back: buttons popping in.
inline float outBack(float t) {
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    const float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

/// Springy wobble: stars landing on the level-complete card.
inline float outElastic(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    constexpr float c4 = kTau / 3.0f;
    return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
}

} // namespace lumbra::ease
