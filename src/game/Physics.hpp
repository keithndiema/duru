// =============================================================================
//  game/Physics.hpp — axis-separated AABB collision.
//
//  The algorithm (used by countless 2D platformers, e.g. Celeste's
//  "move X, then move Y"):
//
//    1. Move the body along X by vel.x * dt.
//       For each solid it now overlaps, push it back out to the side it
//       came from, and zero vel.x.
//    2. Move along Y by vel.y * dt, and do the same. If we were moving down
//       and got pushed up, we are standing on something: onGround = true.
//
//  Doing the axes separately removes the hard question "did I hit the
//  corner from the top or from the side?", because each step only has one
//  direction of travel.
//
//  We remember WHAT we landed on (a tile, a painted block, a platform or
//  the sleeping Kizikiza), so a moving platform can carry Nakato, and a block
//  being eaten can drop her.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"

#include <vector>

namespace alba {

enum class SolidKind : unsigned char { Tile, Block, Platform, Kizikiza, Gate };

struct Solid {
    Rect rect;
    SolidKind kind = SolidKind::Tile;
    int index = -1; ///< which block/platform (meaningless for tiles)
};

struct Body {
    Rect box;
    Vec2 vel;
    bool onGround = false;
    SolidKind groundKind = SolidKind::Tile;
    int groundIndex = -1;
    bool hitWall = false;
    bool hitCeiling = false;
};

struct MoveResult {
    bool landed = false;   ///< was airborne, is now on ground
    float impactSpeed = 0; ///< downward speed at the moment of landing
};

/// Move `body` by `delta`, resolving against `solids`, axis by axis.
/// Solids that ALREADY overlap the body before it moves are ignored. That
/// way a body can never get "stuck" inside something that appeared on top of
/// it (for example Kizikiza falling asleep right on Nakato); it simply walks out.
MoveResult moveAndCollide(Body& body, Vec2 delta, const std::vector<Solid>& solids);

} // namespace alba
