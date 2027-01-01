// =============================================================================
//  game/Tuning.hpp — every "feel" number in one place.
//
//  C++ concept: `inline constexpr` variables. They are real typed constants
//  (unlike #define), evaluated at compile time, and `inline` lets a header
//  define them once for the whole program. Changing one number here and
//  re-running the tests is how you tune the game.
//
//  Units: pixels and seconds. One tile = 48 px.
// =============================================================================
#pragma once

#include <cmath>

namespace lumbra::tuning {

// ---- World ------------------------------------------------------------------
inline constexpr float kTile = 48.0f;
inline constexpr float kStep = 1.0f / 60.0f; ///< fixed simulation step

// ---- Kato: body ---------------------------------------------------------------
inline constexpr float kPlayerW = 30.0f;
inline constexpr float kPlayerH = 40.0f;

// ---- Kato: running ------------------------------------------------------------
// TRY: change a number here, build and play. This is how the game was made to
// feel right. Then run `make test`: the robot player is less forgiving than you.
inline constexpr float kRunSpeed = 290.0f;
inline constexpr float kGroundAccel = 3000.0f;
inline constexpr float kGroundDecel = 3600.0f;
inline constexpr float kAirAccel = 1900.0f;
inline constexpr float kAirDecel = 1100.0f;

// ---- Kato: jumping ------------------------------------------------------------
// We choose the jump by HEIGHT, then derive the launch speed from physics:
//   v^2 = 2 g h   =>   v = sqrt(2 g h)
// 2.6 tiles clears a 2-tile wall but not a 3-tile wall. That gap is exactly
// what the painting puzzles are built around.
inline constexpr float kGravity = 2200.0f;      ///< while rising
inline constexpr float kFallGravityMul = 1.55f; ///< heavier on the way down (snappy feel)
inline constexpr float kMaxFallSpeed = 1000.0f;
inline constexpr float kMaxJumpHeight = 2.6f * kTile;
inline const float kJumpVelocity = std::sqrt(2.0f * kGravity * kMaxJumpHeight);
inline constexpr float kJumpCutMul = 0.45f;     ///< releasing early keeps 45% of upward speed
inline constexpr float kCoyoteTime = 0.10f;     ///< can still jump this long after leaving a ledge
inline constexpr float kJumpBufferTime = 0.12f; ///< a press this early before landing still counts
inline constexpr float kHardLandingSpeed = 760.0f; ///< landing faster than this shakes the screen

// ---- Painting -----------------------------------------------------------------
inline constexpr float kPaintGrid = 12.0f; ///< blocks snap to a quarter-tile grid
inline constexpr float kPaintMinSide = 24.0f;
inline constexpr float kPaintMinArea = 0.5f * kTile * kTile;
inline constexpr int kMaxBlocks = 6;
/// Kato's brush (ekkalaamu) reaches this far: nearest point of the block to Kato's centre.
inline constexpr float kPaintReach = 5.0f * kTile;
/// Ink is measured in "tiles of area": a 48x48 block costs exactly 1.0 ink.
inline constexpr float kInkPerPixelArea = 1.0f / (kTile * kTile);

// ---- Umbra -------------------------------------------------------------------
inline constexpr float kUmbraHuntDelay = 0.7f; ///< a block must exist this long before it is hunted
inline constexpr float kUmbraEatTime = 1.6f;
inline constexpr float kUmbraSleepTime = 14.0f;
inline constexpr float kUmbraFeedRange = 180.0f;
inline constexpr float kUmbraFollowDX = 54.0f;  ///< floats behind Kato…
inline constexpr float kUmbraFollowDY = -74.0f; ///< …and above Kato
inline constexpr float kUmbraFollowRate = 4.5f;
inline constexpr float kUmbraHuntSpeed = 420.0f;
// Size changes everything about it. Index with UmbraSize: small, medium, large.
struct UmbraBuild {
    float bodyW, bodyH; ///< solid size while asleep
    float drawScale;
    float huntDelay; ///< a block must exist this long before it is noticed
    float huntSpeed;
    float eatTime;
    float barrierReach; ///< how far away it can smell a barrier (0 = never)
};
inline constexpr UmbraBuild kUmbraBuilds[3] = {
    {40.0f, 28.0f, 0.55f, kUmbraHuntDelay, kUmbraHuntSpeed, kUmbraEatTime, 0.0f},
    {64.0f, 40.0f, 1.0f, kUmbraHuntDelay, kUmbraHuntSpeed, kUmbraEatTime, 3.0f * kTile},
    {96.0f, 64.0f, 1.5f, 0.45f, 1.3f * kUmbraHuntSpeed, 0.5f * kUmbraEatTime, 5.0f * kTile},
};
inline constexpr float kUmbraChompInterval = 0.22f;
// After eating a whole block Umbra is FULL for a while. A full shadow does
// not eat: it drags fresh paint away from Kato instead (see Umbra.hpp).
inline constexpr float kUmbraFullTime = 7.0f;
inline constexpr float kUmbraDragSpeed = 150.0f;     ///< how fast it drags a block
inline constexpr float kUmbraDragMax = 8.0f * kTile; ///< it gives up after this far
inline constexpr float kUmbraShoveInterval = 0.25f;  ///< scraping sound/particles rate

// ---- Level objects ----------------------------------------------------------------
inline constexpr float kPlatformSpeed = 100.0f;
inline constexpr float kPlatformDwell = 0.7f; ///< pause at each end so stepping on/off is fair
inline constexpr float kPlatformH = 20.0f;
inline constexpr float kFruitRadius = 20.0f;
inline constexpr float kFallDeathMargin = 3.0f * kTile;
inline constexpr float kHelperCooldown = 3.0f;
inline constexpr float kFoodRadius = 18.0f;      ///< pick-up distance for a tuber
inline constexpr float kVillagerGreetGap = 4.0f; ///< seconds between "hello"s from one member
inline constexpr float kGateSpeed = 3.0f;        ///< open/close fraction per second

} // namespace lumbra::tuning
