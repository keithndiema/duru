// =============================================================================
//  core/Letterbox.hpp — fit a fixed virtual canvas into any physical screen.
//
//  Lumbra is always drawn onto a 1280x720 "virtual" canvas. A phone might be
//  1600x720 (20:9), a laptop 1920x1080 (16:9), a tablet 2000x1200 (5:3).
//  We scale the canvas uniformly by the largest factor that still fits, centre
//  it, and fill the leftover bars. Touch coordinates go the other way through
//  toVirtual(), so a button at virtual (100,600) is hit at the same spot on
//  every device.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"

#include <algorithm>

namespace lumbra {

inline constexpr float kVirtualWidth = 1280.0f;
inline constexpr float kVirtualHeight = 720.0f;

struct Letterbox {
    float scale = 1.0f; ///< physical pixels per virtual pixel
    Vec2 offset{};      ///< top-left of the canvas on the physical screen
    Rect destination{}; ///< where the canvas is drawn on the physical screen

    static Letterbox compute(float screenW, float screenH, float virtualW = kVirtualWidth,
                             float virtualH = kVirtualHeight) {
        Letterbox lb;
        lb.scale = std::min(screenW / virtualW, screenH / virtualH);
        const float w = virtualW * lb.scale;
        const float h = virtualH * lb.scale;
        lb.offset = {(screenW - w) * 0.5f, (screenH - h) * 0.5f};
        lb.destination = {lb.offset.x, lb.offset.y, w, h};
        return lb;
    }

    /// Physical screen point -> virtual canvas point (may lie outside 0..1280
    /// when the finger is on a letterbox bar; callers decide what to do).
    [[nodiscard]] Vec2 toVirtual(Vec2 screen) const {
        return {(screen.x - offset.x) / scale, (screen.y - offset.y) / scale};
    }

    [[nodiscard]] Vec2 toScreen(Vec2 virt) const {
        return {virt.x * scale + offset.x, virt.y * scale + offset.y};
    }
};

} // namespace lumbra
