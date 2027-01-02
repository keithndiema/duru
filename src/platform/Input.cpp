// =============================================================================
//  platform/Input.cpp — collects what is pressed, once for each picture.
//
//  A quick tap can start and end between two steps of the world. So a press is
//  remembered until a step has seen it, and no tap is ever lost.
// =============================================================================
#include "platform/Input.hpp"

#include <raylib.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten/html5.h>
#endif

namespace lumbra {

namespace {
// Only the keys the game uses are latched (cheap to scan every frame).
constexpr int kTrackedKeys[] = {
    KEY_LEFT,  KEY_RIGHT,  KEY_UP,   KEY_DOWN, KEY_A,  KEY_D, KEY_W, KEY_S,        KEY_SPACE,
    KEY_ENTER, KEY_Z,      KEY_X,    KEY_C,    KEY_Q,  KEY_E, KEY_F, KEY_P,        KEY_R,
    KEY_TAB,   KEY_ESCAPE, KEY_BACK, KEY_F1,   KEY_F3, KEY_M, KEY_H, KEY_KP_ENTER,
};

#if defined(__EMSCRIPTEN__)
// In a browser we listen to fingers and the mouse ourselves. raylib 5.5 can not
// be used for this, for two reasons:
//   - it reports a finger as the left mouse button too, so the two can not be
//     told apart, and the touch buttons were never shown on a phone;
//   - when one of two fingers is lifted, it may keep the one that is gone.
struct WebTouch {
    int id = 0;
    Vector2 pos{};
};
struct WebPointers {
    WebTouch touches[Input::kMaxPointers];
    int count = 0;
    bool left = false;
    bool right = false;
};
WebPointers gWeb;

EM_BOOL onTouch(int type, const EmscriptenTouchEvent* e, void*) {
    double cssW = 0;
    double cssH = 0;
    emscripten_get_element_css_size("#canvas", &cssW, &cssH);
    const float sx = cssW > 0 ? static_cast<float>(GetScreenWidth() / cssW) : 1.0f;
    const float sy = cssH > 0 ? static_cast<float>(GetScreenHeight() / cssH) : 1.0f;
    const bool lifting = type == EMSCRIPTEN_EVENT_TOUCHEND || type == EMSCRIPTEN_EVENT_TOUCHCANCEL;
    gWeb.count = 0;
    for (int i = 0; i < e->numTouches && gWeb.count < Input::kMaxPointers; ++i) {
        const auto& t = e->touches[i];
        if (lifting && t.isChanged) continue; // this is the finger that left
        // Browsers number fingers as they like. Keep clear of -1 (a free slot) and the mouse ids.
        gWeb.touches[gWeb.count++] = {static_cast<int>(t.identifier & 0xFFFFFF) + 2000,
                                      {static_cast<float>(t.targetX) * sx, static_cast<float>(t.targetY) * sy}};
    }
    return EM_TRUE;
}

EM_BOOL onMouse(int, const EmscriptenMouseEvent* e, void*) {
    gWeb.left = (e->buttons & 1) != 0;
    gWeb.right = (e->buttons & 2) != 0;
    return EM_FALSE;
}

void listenToBrowser() {
    static bool done = false;
    if (done) return;
    done = true;
    emscripten_set_touchstart_callback("#canvas", nullptr, EM_TRUE, onTouch);
    emscripten_set_touchmove_callback("#canvas", nullptr, EM_TRUE, onTouch);
    emscripten_set_touchend_callback("#canvas", nullptr, EM_TRUE, onTouch);
    emscripten_set_touchcancel_callback("#canvas", nullptr, EM_TRUE, onTouch);
    emscripten_set_mousedown_callback("#canvas", nullptr, EM_TRUE, onMouse);
    // On the window, so that letting go outside the canvas is noticed as well.
    emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, EM_TRUE, onMouse);
}
#endif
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

#if defined(__EMSCRIPTEN__)
    listenToBrowser();
    for (int i = 0; i < gWeb.count; ++i) {
        const Vector2 tp = gWeb.touches[i].pos;
        update(gWeb.touches[i].id, lb.toVirtual({tp.x, tp.y}), false, false);
        touchSeen_ = true;
    }
    if (gWeb.left) update(kMouseId, mouse_, true, false);
    if (gWeb.right) update(kRightMouseId, mouse_, true, true);
#else
    const int touches = GetTouchPointCount();
#if defined(PLATFORM_ANDROID)
    const bool useTouch = true;
#else
    // On desktop, raylib reports the mouse as a touch too; ignore that so the
    // mouse is not counted twice.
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
