// =============================================================================
//  platform/Input.hpp — keyboard, mouse and multi-touch, unified.
//
//  Every finger (and the mouse, which "emulates a finger" on desktop) becomes
//  a Pointer with a stable id, a position in VIRTUAL 1280x720 coordinates,
//  and pressed/released flags.
//
//  Edge flags ("pressed this frame") are LATCHED: they stay true until the
//  simulation has actually run a step and called consumeEdges(). Without
//  this, a quick tap on a 120 Hz screen could happen during a frame in which
//  no 60 Hz simulation step runs, and the tap would be lost.
// =============================================================================
#pragma once

#include "core/Letterbox.hpp"
#include "core/Vec2.hpp"

#include <array>
#include <bitset>

namespace lumbra {

struct Pointer {
    int id = -1; ///< raylib touch id; 1000 = left mouse, 1001 = right mouse
    Vec2 pos;    ///< current position (virtual coordinates)
    Vec2 start;  ///< where it went down
    bool down = false;
    bool pressed = false;  ///< went down since the last consumed step
    bool released = false; ///< went up since the last consumed step
    bool isMouse = false;
    bool rightButton = false;
};

class Input {
public:
    static constexpr int kMaxPointers = 10;
    static constexpr int kMouseId = 1000;
    static constexpr int kRightMouseId = 1001;

    /// Read raylib's input state. Call once per rendered frame.
    void poll(const Letterbox& lb);
    /// Clear latched edges. Call after a simulation step has used them.
    void consumeEdges();

    [[nodiscard]] const std::array<Pointer, kMaxPointers>& pointers() const { return ptrs_; }
    [[nodiscard]] bool keyDown(int key) const;
    [[nodiscard]] bool keyPressed(int key) const;
    /// ESC on desktop, the BACK button on Android.
    [[nodiscard]] bool backPressed() const { return back_; }
    /// True once any real touch has been seen (switches on the touch UI).
    [[nodiscard]] bool touchSeen() const { return touchSeen_; }
    [[nodiscard]] Vec2 mouse() const { return mouse_; }
    /// Any pointer pressed this step (used by "tap to continue").
    [[nodiscard]] bool anyPressed() const;

private:
    Pointer* find(int id);
    Pointer* freeSlot();
    void update(int id, Vec2 pos, bool isMouse, bool right);

    std::array<Pointer, kMaxPointers> ptrs_{};
    std::array<bool, kMaxPointers> seen_{};
    std::bitset<512> pressedKeys_;
    bool back_ = false;
    bool touchSeen_ = false;
    Vec2 mouse_;
};

} // namespace lumbra
