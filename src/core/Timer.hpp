// =============================================================================
//  core/Timer.hpp — countdown and stopwatch helpers.
//
//  Game-feel timers (coyote time, jump buffer, sleep countdown) are all
//  "set to N seconds, tick down, ask if still running". Wrapping that in a
//  type names the intent and avoids sign mistakes with raw floats.
// =============================================================================
#pragma once

namespace lumbra {

class Countdown {
public:
    constexpr Countdown() = default;

    constexpr void start(float seconds) {
        duration_ = seconds;
        remaining_ = seconds;
    }
    constexpr void stop() { remaining_ = 0.0f; }

    /// Advance time. Returns true on the exact tick it reaches zero.
    constexpr bool tick(float dt) {
        if (remaining_ <= 0.0f) return false;
        remaining_ -= dt;
        if (remaining_ <= 0.0f) {
            remaining_ = 0.0f;
            return true;
        }
        return false;
    }

    [[nodiscard]] constexpr bool running() const { return remaining_ > 0.0f; }
    [[nodiscard]] constexpr float remaining() const { return remaining_; }

    /// 1 when just started, 0 when finished (good for countdown rings).
    [[nodiscard]] constexpr float fractionLeft() const {
        return duration_ > 0.0f ? remaining_ / duration_ : 0.0f;
    }

private:
    float duration_ = 0.0f;
    float remaining_ = 0.0f;
};

} // namespace lumbra
