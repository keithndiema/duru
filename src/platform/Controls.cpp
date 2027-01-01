// =============================================================================
//  platform/Controls.cpp — turns keys, mouse and fingers into what Kato should do.
//
//  Each finger has an id, and a button remembers which finger pressed it. That is
//  how you can run with one thumb and jump with the other.
// =============================================================================
#include "platform/Controls.hpp"

#include "core/MathUtil.hpp"
#include "platform/Gfx.hpp"
#include "platform/Input.hpp"
#include "platform/Ui.hpp"

#include <raylib.h>

#include <cmath>
#include <cstdio>

namespace lumbra {

using namespace gfx;

void Controls::configure(bool touchVisible, bool hasInk, bool hasFeed) {
    // PlayScreen calls this every frame. Only a real change of layout may drop
    // finger ownership; otherwise a held ◀ ▶, JUMP or paint drag would be
    // forgotten one frame after it started.
    const bool changed =
        !configured_ || touchVisible != touchVisible_ || hasInk != hasInk_ || hasFeed != hasFeed_;
    configured_ = true;
    touchVisible_ = touchVisible;
    hasInk_ = hasInk;
    hasFeed_ = hasFeed;
    // Thumb-sized circles in the bedrock band at the bottom of the screen.
    b(Btn::Left) = {{92, 650}, 58, true};
    b(Btn::Right) = {{232, 650}, 58, true};
    b(Btn::Jump) = {{1186, 640}, 66, true};
    b(Btn::Feed) = {{1036, 656}, 50, hasFeed};
    b(Btn::Paint) = {{hasFeed ? 896.0f : 1036.0f, 656}, 50, hasInk};
    b(Btn::Pause) = {{1236, 44}, 32, true};
    b(Btn::Hint) = {{1160, 44}, 32, true};
    if (changed) releaseAll();
}

void Controls::releaseAll() {
    dpadOwner_ = jumpOwner_ = paintOwner_ = -1;
}

std::optional<Controls::Btn> Controls::hit(Vec2 p) const {
    // Pause/hint are always clickable (mouse too); the rest only when shown.
    for (int i = 0; i < static_cast<int>(Btn::Count); ++i) {
        const auto which = static_cast<Btn>(i);
        const auto& s = b(which);
        if (!s.enabled) continue;
        const bool alwaysOn = which == Btn::Pause || which == Btn::Hint;
        if (!touchVisible_ && !alwaysOn) continue;
        // 25% larger than drawn: forgiving for thumbs.
        if ((p - s.center).length() <= s.radius * 1.25f) return which;
    }
    // The D-pad also catches touches that drift into the left edge/bar.
    if (touchVisible_ && p.x < 310 && p.y > 560) return p.x < 162 ? Btn::Left : Btn::Right;
    return std::nullopt;
}

bool Controls::overButton(Vec2 p) const {
    return hit(p).has_value();
}

ControlState Controls::update(const Input& in, bool paintMode, float dt) {
    ControlState cs;

    // ---- Keyboard ----------------------------------------------------------------
    if (in.keyDown(KEY_LEFT) || in.keyDown(KEY_A)) cs.moveX -= 1.0f;
    if (in.keyDown(KEY_RIGHT) || in.keyDown(KEY_D)) cs.moveX += 1.0f;
    cs.jumpHeld =
        in.keyDown(KEY_SPACE) || in.keyDown(KEY_UP) || in.keyDown(KEY_W) || in.keyDown(KEY_Z);
    cs.jumpPressed = in.keyPressed(KEY_SPACE) || in.keyPressed(KEY_UP) || in.keyPressed(KEY_W) ||
                     in.keyPressed(KEY_Z);
    cs.feedPressed = in.keyPressed(KEY_E) || in.keyPressed(KEY_F) || in.keyPressed(KEY_X);
    cs.paintToggled = in.keyPressed(KEY_Q) || in.keyPressed(KEY_TAB) || in.keyPressed(KEY_C);
    cs.pausePressed = in.keyPressed(KEY_P) || in.backPressed();
    cs.restartPressed = in.keyPressed(KEY_R);
    cs.hintPressed = in.keyPressed(KEY_H);

    for (auto& s : buttons_)
        s.held = false;

    // ---- Pointers (touch + mouse) ---------------------------------------------------
    for (const auto& p : in.pointers()) {
        if (p.id < 0) continue;
        if (p.pressed) {
            const auto which = p.rightButton ? std::nullopt : hit(p.pos);
            if (which) {
                switch (*which) {
                case Btn::Left:
                case Btn::Right:
                    dpadOwner_ = p.id;
                    break;
                case Btn::Jump:
                    jumpOwner_ = p.id;
                    cs.jumpPressed = true;
                    break;
                case Btn::Feed:
                    cs.feedPressed = true;
                    break;
                case Btn::Paint:
                    cs.paintToggled = true;
                    break;
                case Btn::Pause:
                    cs.pausePressed = true;
                    break;
                case Btn::Hint:
                    cs.hintPressed = true;
                    break;
                case Btn::Count:
                    break;
                }
                b(*which).glow = 1.0f;
            } else if ((paintMode || p.rightButton) && paintOwner_ < 0) {
                // A finger on the world, in paint mode: start a paint drag.
                paintOwner_ = p.id;
                paintStart_ = p.pos;
            }
        }
        if (p.id == dpadOwner_) {
            const float mid = (b(Btn::Left).center.x + b(Btn::Right).center.x) * 0.5f;
            const bool left = p.pos.x < mid;
            cs.moveX = left ? -1.0f : 1.0f;
            b(left ? Btn::Left : Btn::Right).held = true;
            if (p.released) dpadOwner_ = -1;
        }
        if (p.id == jumpOwner_) {
            cs.jumpHeld = cs.jumpHeld || p.down;
            b(Btn::Jump).held = p.down;
            if (p.released) jumpOwner_ = -1;
        }
        if (p.id == paintOwner_) {
            paintNow_ = p.pos;
            const Rect r = Rect::fromCorners(paintStart_, paintNow_);
            if (p.released) {
                if (r.w > 8 || r.h > 8) cs.paintFinished = r; // a tap is not a paint
                paintOwner_ = -1;
            } else {
                cs.paintDrag = r;
            }
        }
    }
    cs.moveX = clampv(cs.moveX, -1.0f, 1.0f);
    for (auto& s : buttons_)
        s.glow = std::max(0.0f, s.glow - dt * 3.0f);
    return cs;
}

void Controls::draw(const Ui& ui, bool paintMode, bool canFeed, int fruit, float time) const {
    const auto circle = [&](Btn which, Icon icon, Color accent, bool active) {
        const auto& s = b(which);
        if (!s.enabled) return;
        const float press = s.held ? 0.92f : 1.0f;
        const float r = s.radius * press;
        const float a = s.held || active ? 0.62f : 0.36f; // semi-transparent by design
        DrawCircleV(rv(s.center), r + 3, fade(pal::kNight, a * 0.6f));
        DrawCircleV(rv(s.center), r, fade(active ? accent : pal::kCream, a));
        DrawRing(rv(s.center), r - 3, r, 0, 360, 40, fade(WHITE, 0.35f + 0.4f * s.glow));
        Ui::icon(icon, s.center, r * 0.9f, fade(active ? WHITE : pal::kInk, 0.85f));
    };

    // Pause + hint are always shown (they are also the mouse's way to pause).
    circle(Btn::Pause, Icon::Pause, pal::kCream, false);
    circle(Btn::Hint, Icon::Info, pal::kCream, false);
    if (!touchVisible_) return;

    circle(Btn::Left, Icon::ArrowLeft, pal::kCream, false);
    circle(Btn::Right, Icon::ArrowRight, pal::kCream, false);
    circle(Btn::Jump, Icon::ArrowUp, pal::kDawn, false);
    circle(Btn::Paint, Icon::Brush, rgb(0x1FA39A), paintMode);
    if (b(Btn::Feed).enabled) {
        const bool ready = canFeed;
        circle(Btn::Feed, Icon::Ffene, pal::kFfene, ready);
        if (ready) { // pulse to say "now you can feed!"
            const float pulse = 0.5f + 0.5f * std::sin(time * 6.0f);
            DrawRing(rv(b(Btn::Feed).center), b(Btn::Feed).radius + 4,
                     b(Btn::Feed).radius + 7 + pulse * 4, 0, 360, 40, fade(pal::kFfene, 0.8f));
        }
        if (fruit > 0) { // little badge with the fruit count
            const Vec2 c = b(Btn::Feed).center + Vec2{34, -34};
            DrawCircleV(rv(c), 15, pal::kBad);
            char buf[16];
            std::snprintf(buf, sizeof buf, "%d", fruit);
            ui.text(buf, {c.x, c.y - 10}, 20, WHITE, Align::Center);
        }
    }
    // Labels under the action buttons help first-time players.
    ui.text("JUMP", {b(Btn::Jump).center.x, b(Btn::Jump).center.y + 40}, 15,
            fade(pal::kCream, 0.75f), Align::Center);
    if (b(Btn::Paint).enabled)
        ui.text("PAINT", {b(Btn::Paint).center.x, b(Btn::Paint).center.y + 32}, 15,
                fade(pal::kCream, 0.75f), Align::Center);
    if (b(Btn::Feed).enabled)
        ui.text("FEED", {b(Btn::Feed).center.x, b(Btn::Feed).center.y + 32}, 15,
                fade(pal::kCream, 0.75f), Align::Center);
}

} // namespace lumbra
