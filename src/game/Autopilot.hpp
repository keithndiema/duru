// =============================================================================
//  game/Autopilot.hpp — scripted "robot player" used to PROVE levels solvable.
//
//  A Script is a list of small actions: walk to x, jump, paint a block, feed
//  Kizikiza, wait. The Autopilot turns each action into InputFrames, exactly
//  as if a person were pressing the buttons, and the World runs normally.
//
//  C++ concept: std::variant + std::visit. `Action` can hold any ONE of the
//  action structs. std::visit calls the right overload for whichever one it
//  currently holds. That gives polymorphism without inheritance, virtual
//  functions or heap allocation.
//
//  The same scripts also drive the in-game "watch a solution" demo, and the
//  screenshot tool (--autoplay) captures action shots for the README.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "game/World.hpp"

#include <functional>
#include <iosfwd>
#include <string>
#include <variant>
#include <vector>

namespace alba::script {

/// Hold raw inputs for a number of frames.
struct Hold {
    float moveX = 0.0f;
    bool jump = false;
    int frames = 1;
};
/// Walk until Nakato's centre x is within `tolerance` px of `x` (and slow).
struct WalkTo {
    float x = 0.0f;
    float tolerance = 8.0f;
};
/// Press jump (held for `holdFrames`) while moving `moveX`; then keep moving
/// for `afterFrames` more frames with jump released.
struct Jump {
    float moveX = 0.0f;
    int holdFrames = 20;
    int afterFrames = 0;
};
/// Drag-paint a rectangle (world pixels).
struct Paint {
    Rect rect;
};
struct Feed {};
struct Wait {
    int frames = 1;
};
/// Wait until Nakato stands on something (or timeout).
struct WaitGrounded {
    int timeoutFrames = 180;
};
/// Wait until Kizikiza is in the given state (or timeout).
struct WaitKizState {
    KizState state = KizState::Follow;
    int timeoutFrames = 600;
};

/// Run at full speed in direction `dir`; press jump the moment Nakato's centre
/// passes `atX`; keep running for holdFrames + afterFrames more frames.
/// This is how a person jumps a gap: with a run-up.
struct RunJump {
    float atX = 0.0f;
    float dir = 1.0f;
    int holdFrames = 20;
    int afterFrames = 10;
};
/// Jump and steer in the air so Nakato lands near x (or near dynamicX(world)
/// if given, e.g. "the sleeping Kizikiza's centre"). Ends on landing.
struct JumpTo {
    float x = 0.0f;
    int holdFrames = 20;
    std::function<float(const World&)> dynamicX;
};
/// Wait (doing nothing, or holding moveX) until a condition is true.
/// std::function can store any callable: a lambda, a function pointer...
struct WaitUntil {
    std::function<bool(const World&)> condition;
    float moveX = 0.0f;
    int timeoutFrames = 600;
};

using Action = std::variant<Hold, WalkTo, Jump, RunJump, JumpTo, Paint, Feed, Wait, WaitGrounded,
                            WaitKizState, WaitUntil>;
using Script = std::vector<Action>;

/// Helpers for writing scripts in tile coordinates.
inline float tileX(float col) {
    return (col + 0.5f) * tuning::kTile;
}
inline Rect tiles(float col, float row, float wTiles, float hTiles) {
    return {col * tuning::kTile, row * tuning::kTile, wTiles * tuning::kTile,
            hTiles * tuning::kTile};
}

class Autopilot {
public:
    explicit Autopilot(Script script) : script_(std::move(script)) {}

    /// Produce the input for the next frame. Call exactly once per World::step.
    InputFrame next(const World& world);

    [[nodiscard]] bool finished() const { return index_ >= script_.size(); }
    [[nodiscard]] bool timedOut() const { return timedOut_; }
    [[nodiscard]] std::size_t actionIndex() const { return index_; }

private:
    void advance() {
        ++index_;
        frame_ = 0;
        jumpFrame_ = -1;
    }
    Script script_;
    std::size_t index_ = 0;
    int frame_ = 0;
    int jumpFrame_ = -1; ///< RunJump: frames since take-off (-1 = not yet)
    bool timedOut_ = false;
};

struct RunResult {
    WorldStatus status = WorldStatus::Playing;
    int frames = 0;
    bool scriptTimedOut = false;
    std::string log; ///< short human-readable trace for failing tests
};

/// Run `script` on a fresh World built from `level` for at most maxFrames.
/// Stops early when the level is won or lost.
/// Pass a stream (e.g. &std::cout) as `trace` to print Nakato's state every
/// 15 frames; invaluable when tuning a level or debugging a script.
RunResult run(const Level& level, const Script& script, int maxFrames = 60 * 90,
              std::ostream* trace = nullptr);

} // namespace alba::script
