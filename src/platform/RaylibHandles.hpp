// =============================================================================
//  platform/RaylibHandles.hpp — RAII wrappers for raylib resources.
//
//  raylib is a C library: LoadTexture() gives you a Texture2D and YOU must
//  remember to call UnloadTexture() exactly once. Forget it and you leak GPU
//  memory; call it twice and you crash.
//
//  RAII ("Resource Acquisition Is Initialisation") hands that job to the
//  compiler: the destructor runs automatically when the object goes out of
//  scope, so the resource is ALWAYS released exactly once, even on early
//  returns.
//
//  C++ concepts on show:
//   * a class TEMPLATE with a non-type parameter (the Unload function itself);
//   * deleted copy constructor/assignment: a texture has ONE owner;
//   * MOVE constructor/assignment: ownership can be transferred, e.g. when
//     returning a Handle from a function or storing it in a std::vector;
//   * std::exchange: "take the old value and leave a new one behind".
// =============================================================================
//
//  STOP 13 of 15 on the C++ trail. Next: src/app/Screen.hpp
//
//  The most important idea in C++, so take your time. Look at class Window at the
//  bottom of this file before the template above it:
//
//      Window(...)  { InitWindow(...); }     the constructor opens it
//      ~Window()    { CloseWindow(); }       the DESTRUCTOR closes it
//
//  The destructor runs by itself when the object's life ends: at the closing
//  brace, after an early return, always. So cleaning up cannot be forgotten.
//
//  Copying is forbidden (`= delete`), because two owners would both clean up.
//  MOVING is allowed: the new owner takes over and the old one is left empty.
//  && in `Handle(Handle&& other)` means "something that is about to be moved from".
//
//  Handle does the same for textures, sounds and fonts, with a template so that
//  we only had to write it once.
// =============================================================================
#pragma once

#include <raylib.h>

#include <utility>

namespace lumbra::rl {

template <typename T, void (*Unload)(T)> class Handle {
public:
    Handle() = default;
    explicit Handle(T resource) : res_(resource), owns_(true) {}
    ~Handle() { reset(); }

    Handle(const Handle&) = delete; // no copies: one owner only
    Handle& operator=(const Handle&) = delete;

    Handle(Handle&& other) noexcept : res_(other.res_), owns_(std::exchange(other.owns_, false)) {}
    Handle& operator=(Handle&& other) noexcept {
        if (this != &other) {
            reset();
            res_ = other.res_;
            owns_ = std::exchange(other.owns_, false);
        }
        return *this;
    }

    /// Release now (safe to call twice).
    void reset() {
        if (owns_) {
            Unload(res_);
            owns_ = false;
        }
    }

    [[nodiscard]] const T& get() const { return res_; }
    [[nodiscard]] T& get() { return res_; }
    [[nodiscard]] bool valid() const { return owns_; }
    explicit operator bool() const { return owns_; }

private:
    T res_{};
    bool owns_ = false;
};

using Texture = Handle<Texture2D, UnloadTexture>;
using RenderTexture = Handle<RenderTexture2D, UnloadRenderTexture>;
using FontHandle = Handle<Font, UnloadFont>;
using SoundHandle = Handle<Sound, UnloadSound>;
using AudioStreamHandle = Handle<AudioStream, UnloadAudioStream>;
using ImageHandle = Handle<Image, UnloadImage>;
using WaveHandle = Handle<Wave, UnloadWave>;

/// The window itself is a resource too: InitWindow in the constructor,
/// CloseWindow in the destructor. Create exactly one, and create it before
/// any texture (textures need an OpenGL context).
class Window {
public:
    Window(int width, int height, const char* title) { InitWindow(width, height, title); }
    ~Window() { CloseWindow(); }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    [[nodiscard]] bool ready() const { return IsWindowReady(); }
};

/// Same idea for the audio device.
class AudioDevice {
public:
    AudioDevice() { InitAudioDevice(); }
    ~AudioDevice() {
        if (IsAudioDeviceReady()) CloseAudioDevice();
    }
    AudioDevice(const AudioDevice&) = delete;
    AudioDevice& operator=(const AudioDevice&) = delete;
    [[nodiscard]] bool ready() const { return IsAudioDeviceReady(); }
};

} // namespace lumbra::rl
