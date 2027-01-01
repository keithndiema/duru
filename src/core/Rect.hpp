// =============================================================================
//  core/Rect.hpp — axis-aligned rectangle (AABB = "axis-aligned bounding box").
//
//  Every collider in Lumbra is a Rect: Kato, tiles, painted blocks, the sleeping
//  Umbra, moving platforms. Keeping one simple shape makes the physics easy
//  to reason about and cheap enough for a budget phone.
//
//  Convention: (x, y) is the TOP-LEFT corner, y grows DOWNWARDS (screen style).
// =============================================================================
//
//  STOP 4 of 15 on the C++ trail. Next: src/core/Timer.hpp
//
//  Types can use other types: a Rect speaks in Vec2. Two new ideas:
//
//      const Rect& o     a REFERENCE: borrow the caller's Rect, do not copy it.
//                        const: and promise not to change it.
//      static            belongs to the type, not to one object, so you call it
//                        as Rect::fromCorners(a, b).
//
//  Read `overlaps` slowly. That one line decides whether Kato is standing on
//  something, touching thorns, or picking up food. && means "and".
//  TRY: draw two rectangles on paper that do NOT overlap. Which of the four parts
//  of the condition is false? Is there always at least one?
// =============================================================================
#pragma once

#include "core/Vec2.hpp"

#include <algorithm>

namespace lumbra {

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    constexpr Rect() = default;
    constexpr Rect(float xIn, float yIn, float wIn, float hIn) : x(xIn), y(yIn), w(wIn), h(hIn) {}

    /// Build a rect from any two opposite corners (e.g. a finger drag, which
    /// may go up-left as easily as down-right).
    static Rect fromCorners(Vec2 a, Vec2 b) {
        const float left = std::min(a.x, b.x);
        const float top = std::min(a.y, b.y);
        return {left, top, std::max(a.x, b.x) - left, std::max(a.y, b.y) - top};
    }

    /// Build a rect of size (w, h) whose bottom-centre sits on `foot`.
    static constexpr Rect fromBottomCenter(Vec2 foot, float w, float h) {
        return {foot.x - w * 0.5f, foot.y - h, w, h};
    }

    [[nodiscard]] constexpr float left() const { return x; }
    [[nodiscard]] constexpr float right() const { return x + w; }
    [[nodiscard]] constexpr float top() const { return y; }
    [[nodiscard]] constexpr float bottom() const { return y + h; }
    [[nodiscard]] constexpr float area() const { return w * h; }
    [[nodiscard]] constexpr Vec2 center() const { return {x + w * 0.5f, y + h * 0.5f}; }
    [[nodiscard]] constexpr Vec2 bottomCenter() const { return {x + w * 0.5f, y + h}; }
    [[nodiscard]] constexpr Vec2 position() const { return {x, y}; }

    /// Strict overlap: rectangles that only *touch* edges do NOT overlap.
    /// This matters: Kato standing exactly on top of a tile must not count
    /// as "inside" it, or Kato would be pushed out every frame.
    [[nodiscard]] constexpr bool overlaps(const Rect& o) const {
        return x < o.x + o.w && o.x < x + w && y < o.y + o.h && o.y < y + h;
    }

    [[nodiscard]] constexpr bool contains(Vec2 p) const {
        return p.x >= x && p.x <= x + w && p.y >= y && p.y <= y + h;
    }

    [[nodiscard]] constexpr Rect translated(Vec2 d) const { return {x + d.x, y + d.y, w, h}; }

    /// Grow (or shrink, with negative values) on every side.
    [[nodiscard]] constexpr Rect expanded(float m) const {
        return {x - m, y - m, w + 2 * m, h + 2 * m};
    }

    constexpr bool operator==(const Rect& o) const {
        return x == o.x && y == o.y && w == o.w && h == o.h;
    }
};

/// Linear interpolation of position and size (used for smooth rendering).
constexpr Rect lerp(const Rect& a, const Rect& b, float t) {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.w + (b.w - a.w) * t,
            a.h + (b.h - a.h) * t};
}

} // namespace lumbra
