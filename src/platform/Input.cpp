// =============================================================================
//  platform/Input.cpp — collects what is pressed, once for each picture.
//
//  A quick tap can start and end between two steps of the world. So a press is
//  remembered until a step has seen it, and no tap is ever lost.
// =============================================================================
#include "platform/Input.hpp"

#include <raylib.h>

namespace lumbra {

namespace {
// Only the keys the game uses are latched (cheap to scan every frame).
constexpr int kTrackedKeys[] = {
    KEY_LEFT,  KEY_RIGHT,  KEY_UP,   KEY_DOWN, KEY_A,  KEY_D, KEY_W, KEY_S,        KEY_SPACE,
    KEY_ENTER, KEY_Z,      KEY_X,    KEY_C,    KEY_Q,  KEY_E, KEY_F, KEY_P,        KEY_R,
    KEY_TAB,   KEY_ESCAPE, KEY_BACK, KEY_F1,   KEY_F3, KEY_M, KEY_H, KEY_KP_ENTER,
};
} // namespace

Pointer* Input::find(int id) {
    for (auto& p : ptrs_)
        if (p.id == id) return &p;
    return nullptr;
}

Pointer* Input::freeSlot() {
    for (auto& p : ptrs_)
        if (p.id < 0) return &p;
    return nullptr;
}

void Input::update(int id, Vec2 pos, bool isMouse, bool right) {
    Pointer* p = find(id);
    if (!p || !p->down) {
        if (!p) p = freeSlot();
        if (!p) return; // more than 10 fingers: ignore the extra ones
        *p = Pointer{};
        p->id = id;
        p->start = pos;
        p->pressed = true;
        p->isMouse = isMouse;
        p->rightButton = right;
    }
    p->pos = pos;
    p->down = true;
    seen_[static_cast<std::size_t>(p - ptrs_.data())] = true;
}

void Input::poll(const Letterbox& lb) {
    seen_.fill(false);
    mouse_ = lb.toVirtual({GetMousePosition().x, GetMousePosition().y});

    const int touches = GetTouchPointCount();
#if defined(PLATFORM_ANDROID)
    const bool useTouch = true;
#else
    // On desktop, raylib reports the mouse as a touch too; ignore that so the
    // mouse is not counted twice. Real touch screens (laptops, phones in a
    // browser) report ids other than the mouse emulation.
    const bool useTouch = touches > 0 && !IsMouseButtonDown(MOUSE_BUTTON_LEFT);
#endif
    if (useTouch) {
        for (int i = 0; i < touches && i < kMaxPointers; ++i) {
            const Vector2 tp = GetTouchPosition(i);
            update(GetTouchPointId(i), lb.toVirtual({tp.x, tp.y}), false, false);
            touchSeen_ = true;
        }
    }
#if !defined(PLATFORM_ANDROID)
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) update(kMouseId, mouse_, true, false);
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) update(kRightMouseId, mouse_, true, true);
#endif

    // Anything not seen this frame has been lifted.
    for (std::size_t i = 0; i < ptrs_.size(); ++i) {
        auto& p = ptrs_[i];
        if (p.id >= 0 && p.down && !seen_[i]) {
            p.down = false;
            p.released = true;
        }
    }

    for (int key : kTrackedKeys)
        if (IsKeyPressed(key)) pressedKeys_.set(static_cast<std::size_t>(key));
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACK)) back_ = true;
}

void Input::consumeEdges() {
    pressedKeys_.reset();
    back_ = false;
    for (auto& p : ptrs_) {
        p.pressed = false;
        if (p.released) p = Pointer{}; // free the slot
    }
}

bool Input::keyDown(int key) const {
    return IsKeyDown(key);
}

bool Input::keyPressed(int key) const {
    return key >= 0 && key < 512 && pressedKeys_.test(static_cast<std::size_t>(key));
}

bool Input::anyPressed() const {
    for (const auto& p : ptrs_)
        if (p.pressed) return true;
    return false;
}

} // namespace lumbra
