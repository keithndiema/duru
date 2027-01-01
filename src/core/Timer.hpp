// =============================================================================
//  core/Timer.hpp — countdown and stopwatch helpers.
//
//  Game-feel timers (coyote time, jump buffer, sleep countdown) are all
//  "set to N seconds, tick down, ask if still running". Wrapping that in a
//  type names the intent and avoids sign mistakes with raw floats.
// =============================================================================
//
//  STOP 5 of 15 on the C++ trail. Next: src/game/SaveData.cpp
//
//  A `class` is a struct that hides its data. Everything under `private:` can
//  only be touched by the functions above it. So nobody can set the time left to
//  -3 by mistake: every change goes through start, stop or tick.
//
//  Umbra's sleep, Kato's late jumps and every other timer in the game is one of
//  these. Names ending in _ are our habit for private members.
//
//  TRY: delete the word `const` from `running()`, then build. The errors show
//  everyone who was relying on that promise.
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
