// =============================================================================
//  core/Rng.hpp — a tiny, fast, *deterministic* random number generator.
//
//  Why not std::rand()? It hides global state (we allow no mutable globals).
//  Why not std::mt19937? It is 5 KB of state and overkill for particles.
//  This is "xorshift32": three shifts and XORs. Given the same seed it
//  always produces the same sequence, so the art (pebbles in the soil,
//  kitenge colours) and the tests are reproducible.
// =============================================================================
#pragma once

#include <cstdint>

namespace lumbra {

class Rng {
public:
    explicit constexpr Rng(std::uint32_t seed = 0x9E3779B9u) : state_(seed ? seed : 1u) {}

    constexpr std::uint32_t nextU32() {
        std::uint32_t x = state_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state_ = x;
        return x;
    }

    /// Uniform float in [0, 1).
    constexpr float next01() { return static_cast<float>(nextU32() >> 8) * (1.0f / 16777216.0f); }

    /// Uniform float in [lo, hi).
    constexpr float range(float lo, float hi) { return lo + (hi - lo) * next01(); }

    /// Uniform int in [lo, hi] (inclusive).
    constexpr int rangeInt(int lo, int hi) {
        const auto span = static_cast<std::uint32_t>(hi - lo + 1);
        return lo + static_cast<int>(nextU32() % span);
    }

    constexpr bool chance(float p) { return next01() < p; }

private:
    std::uint32_t state_;
};

/// Stateless hash -> [0,1): same input always gives the same "random" value.
/// Used by the renderer to decorate tile (col,row) consistently every frame
/// without storing anything.
constexpr float hash01(int a, int b, int salt = 0) {
    auto h = static_cast<std::uint32_t>(a) * 374761393u +
             static_cast<std::uint32_t>(b) * 668265263u +
             static_cast<std::uint32_t>(salt) * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return static_cast<float>(h >> 8) * (1.0f / 16777216.0f);
}

} // namespace lumbra
