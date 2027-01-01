// =============================================================================
//  platform/Controls.hpp — turns keyboard, mouse and multi-touch into one
//  ControlState that the PlayScreen feeds to the World.
//
//  Multi-touch design: every finger is OWNED by whatever it first touched.
//    * a finger that lands on the D-pad steers until it lifts, and may slide
//      between ◀ and ▶;
//    * a finger on JUMP holds the jump (variable jump height!);
//    * in paint mode, a finger that lands on the world draws a rectangle.
//  So the left thumb can keep running while the right finger paints:
//  exactly what the brief asks for.
//
//  Layout: the buttons sit in the bottom 130 px of the 720 px screen. Every
//  level has bedrock there (rows 12–14), so thumbs never cover Kato, her
//  spawn point, or anything the player must see.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"

#include <array>
#include <optional>

namespace lumbra {

class Input;
class Ui;

struct ControlState {
    float moveX = 0.0f;
    bool jumpHeld = false;
    bool jumpPressed = false;
    bool feedPressed = false;
    bool pausePressed = false;
    bool paintToggled = false;
    bool restartPressed = false;
    bool hintPressed = false;
    std::optional<Rect> paintDrag;     ///< in progress (virtual coordinates)
    std::optional<Rect> paintFinished; ///< released this step (virtual coordinates)
};

class Controls {
public:
    enum class Btn { Left, Right, Jump, Paint, Feed, Pause, Hint, Count };

    /// Configure which buttons exist for this level.
    void configure(bool touchVisible, bool hasInk, bool hasFeed);
    /// Forget which finger owns which control (call when input stops reaching
    /// us, e.g. while paused: Android reuses finger ids, so a stale owner would
    /// make the next unrelated touch act like the D-pad).
    void releaseAll();
    /// Read input (once per simulation step).
    ControlState update(const Input& in, bool paintMode, float dt);
    void draw(const Ui& ui, bool paintMode, bool canFeed, int fruit, float time) const;

    [[nodiscard]] bool touchVisible() const { return touchVisible_; }
    /// Is this virtual point on top of any on-screen control? (No painting there.)
    [[nodiscard]] bool overButton(Vec2 p) const;

private:
    struct ButtonState {
        Vec2 center;
        float radius = 50.0f;
        bool enabled = true;
        bool held = false;
        float glow = 0.0f;
    };
    [[nodiscard]] std::optional<Btn> hit(Vec2 p) const;
    ButtonState& b(Btn which) { return buttons_[static_cast<std::size_t>(which)]; }
    [[nodiscard]] const ButtonState& b(Btn which) const {
        return buttons_[static_cast<std::size_t>(which)];
    }

    std::array<ButtonState, static_cast<std::size_t>(Btn::Count)> buttons_{};
    /// Which pointer id owns which role (-1 = free).
    int dpadOwner_ = -1;
    int jumpOwner_ = -1;
    int paintOwner_ = -1;
    Vec2 paintStart_;
    Vec2 paintNow_;
    bool configured_ = false;
    bool touchVisible_ = false;
    bool hasInk_ = false;
    bool hasFeed_ = false;
};

} // namespace lumbra
