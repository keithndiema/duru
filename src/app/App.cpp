// =============================================================================
//  app/App.cpp — start everything, then loop until the player quits.
//
//  STOP 15 of 15 on the C++ trail. You have reached the end!
//
//  Go to App::run and find `while (!quit_ && ...)`. Every game has this loop:
//
//      read the input  ->  move the world  ->  draw it  ->  again, 60 times a second
//
//  Everything you have read is called from here. Follow it once: run() calls
//  updateScreens(), which calls update() on a PlayScreen, which calls
//  World::step(), which calls Umbra::update(). You know all of those now.
//
//  WHAT NEXT? Write your own C++:
//   1. Umbra::landedOn in src/game/Umbra.cpp. Its tests are already waiting.
//   2. Your own level, in assets/levels/08_yours_to_build.txt.
//   3. Anything you wish the game did. Write its test first.
// =============================================================================
#include "app/App.hpp"

#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "platform/Audio.hpp"
#include "platform/Files.hpp"
#include "platform/Gfx.hpp"
#include "platform/Haptics.hpp"

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <cstdio>
#include <type_traits>

namespace lumbra {

using namespace gfx;

// ---- AppContext helpers ---------------------------------------------------------
void AppContext::persist() {
    if (options.capturing()) return; // screenshots must never touch the real save
    if (!files::writeSave(save.serialize()))
        TraceLog(LOG_WARNING, "LUMBRA: could not write save file");
}

void AppContext::applySettings() {
    audio.setSoundEnabled(save.sound);
    audio.setMusicEnabled(save.music);
    audio.setSfxVolume(save.sfxVolume);
    audio.setMusicVolume(save.musicVolume);
}

void AppContext::haptic(int ms) const {
    if (save.haptics) haptics::pulse(ms);
}

bool AppContext::touchUi() const {
#if defined(PLATFORM_ANDROID)
    const bool touchDevice = true;
#else
    const bool touchDevice = input.touchSeen();
#endif
    return options.mobilePreview || (save.touchControls && touchDevice);
}

// ---- App -------------------------------------------------------------------------
App::App(Options options) : options_(std::move(options)) {
    unsigned int flags = FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT;
#if !defined(PLATFORM_ANDROID)
    flags |= FLAG_WINDOW_RESIZABLE; // on the web: the canvas follows the browser window
#endif
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
    if (options_.capturing()) flags |= FLAG_WINDOW_HIDDEN;
#endif
    SetConfigFlags(flags);
    if (options_.capturing()) SetTraceLogLevel(LOG_WARNING);
#if defined(PLATFORM_ANDROID)
    // 0 x 0 = "use the phone's full native resolution"; we letterbox ourselves.
    window_ = std::make_unique<rl::Window>(0, 0, "Lumbra");
#else
    window_ = std::make_unique<rl::Window>(options_.width, options_.height, "Lumbra");
#endif
    SetExitKey(KEY_NULL); // ESC / Android BACK must pause, never quit
    SetTargetFPS(60);
    if (options_.fullscreen) ToggleFullscreen();
    rlDisableBackfaceCulling(); // characters are flipped with negative scale

    files::init();
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
    if (Image icon = LoadImage(files::assetPath("icon.png").c_str()); icon.data) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
#endif
    haptics::init();
    audio_ = std::make_unique<Audio>();
    ui_.load();
    art_.build();
    levels_.load();
    if (!options_.capturing())
        if (const auto text = files::readSave()) save_ = SaveData::parse(*text);

    ctx_ = std::make_unique<AppContext>(
        AppContext{input_, *audio_, ui_, art_, save_, levels_, options_, {}, 0.0f, {}, 0, {}});
    ctx_->applySettings();
    if (options_.capturing()) {
        // Supersampled capture: render at 2x and scale down = smooth edges.
        captureTarget_ = rl::RenderTexture(LoadRenderTexture(2560, 1440));
        SetTextureFilter(captureTarget_.get().texture, TEXTURE_FILTER_BILINEAR);
    }
}

App::~App() {
    stack_.clear(); // screens first (they reference art/audio/ui)
    haptics::shutdown();
}

void App::openFirstScreens() {
    const auto& o = options_;
    const int level = o.level ? *o.level - 1 : 0;
    const std::string screen = o.screen.value_or(o.level ? "play" : "splash");
    const auto open = [&](ScreenId id, int arg = 0) {
        stack_.push_back(makeScreen(id, arg, *ctx_));
    };
    if (screen == "title")
        open(ScreenId::Title);
    else if (screen == "levels")
        open(ScreenId::LevelSelect);
    else if (screen == "credits")
        open(ScreenId::Credits);
    else if (screen == "story")
        open(ScreenId::Story, o.level ? *o.level - 1 : 0); // --level 6 = the ending
    else if (screen == "about")
        open(ScreenId::About);
    else if (screen == "settings") {
        open(ScreenId::Title);
        open(ScreenId::Settings);
    } else if (screen == "play" || screen == "pause" || screen == "complete") {
        open(ScreenId::Play, level);
        if (screen == "pause") open(ScreenId::Pause);
        if (screen == "complete") {
            LevelResult demo; // named fields: safer than {level, 3, ...} when fields are added
            demo.levelIndex = level;
            demo.stars = 3;
            demo.seconds = 11.4f;
            demo.food = 1;
            demo.foodTotal = 1;
            demo.newBest = true;
            ctx_->lastResult = demo;
            open(ScreenId::LevelComplete, level);
        }
    } else
        open(ScreenId::Splash);
}

int App::run() {
    if (!window_->ready()) return 1;
    openFirstScreens();
    int frame = 0;
    double fpsTime = 0.0;
    float worstFrame = 0.0f;
#if defined(__EMSCRIPTEN__)
    int mouseWidth = 0;
    int mouseHeight = 0;
#endif
    // ---- The game loop. Each time round is one picture on the screen. ----
    while (!quit_ && !WindowShouldClose()) {
#if defined(__EMSCRIPTEN__)
        // raylib resizes the canvas to fit the browser, but the browser's GLFW
        // keeps the size the window was created with and scales the mouse by it,
        // so clicks land in the wrong place. Tell it the real size on a change.
        if (mouseWidth != GetScreenWidth() || mouseHeight != GetScreenHeight()) {
            mouseWidth = GetScreenWidth();
            mouseHeight = GetScreenHeight();
            SetWindowSize(mouseWidth, mouseHeight);
        }
#endif
        // In capture mode time is FAKE and exact: 1/60 s per frame, so the same
        // command line always produces the same screenshot.
        const float dt = options_.capturing() ? 1.0f / 60.0f : GetFrameTime();
        ctx_->view = options_.capturing()
                         ? Letterbox::compute(2560, 1440)
                         : Letterbox::compute(static_cast<float>(GetScreenWidth()),
                                              static_cast<float>(GetScreenHeight()));
        input_.poll(ctx_->view); // 1. what is the player pressing?

        // 2. Move the world in exact steps of 1/60 s: none, one or a few of them,
        // depending on how long the last picture took (see FixedTimestep.hpp).
        const int steps = options_.capturing() ? 1 : timestep_.advance(dt);
        for (int i = 0; i < steps; ++i) {
            updateScreens(timestep_.stepSeconds());
            input_.consumeEdges();
            applyCommands();
            if (quit_) break;
        }
        audio_->update(dt);
        // 3. Draw it. (A screenshot only needs its last picture, so skip the others.)
        if (!options_.capturing() || frame + 1 >= options_.frames)
            render(options_.capturing() ? 0.0f : timestep_.alpha());
        ++frame;
        if (frame > 30) { // ignore start-up frames (sound synthesis)
            fpsTime += static_cast<double>(dt);
            worstFrame = std::max(worstFrame, dt);
        }
        if (options_.showFps && options_.frames > 0 && frame >= options_.frames) break;
        if (options_.capturing() && frame >= options_.frames) {
            const bool ok = saveCapture();
            return ok ? 0 : 2;
        }
    }
    if (options_.showFps && frame > 30)
        std::printf("frames=%d  average=%.1f FPS  worst frame=%.1f ms\n", frame - 30,
                    static_cast<double>(frame - 30) / fpsTime,
                    static_cast<double>(worstFrame) * 1000.0);
    ctx_->persist();
    return 0;
}

void App::updateScreens(float dt) {
    ctx_->time += dt;
    // Transition timing
    if (phase_ == Phase::Closing) {
        transition_ += dt / 0.32f;
        if (transition_ >= 1.0f && pendingGoto_) {
            stack_.clear();
            stack_.push_back(makeScreen(pendingGoto_->id, pendingGoto_->arg, *ctx_));
            pendingGoto_.reset();
            phase_ = Phase::Opening;
            transition_ = 0.0f;
        }
    } else if (phase_ == Phase::Opening) {
        transition_ += dt / 0.4f;
        if (transition_ >= 1.0f) phase_ = Phase::None;
    }
    if (stack_.empty()) return;
    // The top screen is focused; screens below keep running only if every
    // overlay above them allows it (LevelComplete lets the hug finish).
    int lowest = static_cast<int>(stack_.size()) - 1;
    while (lowest > 0 && !stack_[static_cast<std::size_t>(lowest)]->pausesBelow())
        --lowest;
    for (int i = lowest; i < static_cast<int>(stack_.size()); ++i) {
        const bool focused = i == static_cast<int>(stack_.size()) - 1 && phase_ != Phase::Closing;
        stack_[static_cast<std::size_t>(i)]->update(*ctx_, dt, focused);
    }
}

void App::apply(const Command& c) {
    // std::visit + `if constexpr`: one branch per alternative, chosen at compile time.
    std::visit(
        [this](const auto& cmd) {
            using T = std::decay_t<decltype(cmd)>;
            if constexpr (std::is_same_v<T, Goto>) {
                if (phase_ == Phase::Closing) return; // already leaving
                pendingGoto_ = cmd;
                phase_ = Phase::Closing;
                transition_ = 0.0f;
            } else if constexpr (std::is_same_v<T, Push>) {
                stack_.push_back(makeScreen(cmd.id, cmd.arg, *ctx_));
            } else if constexpr (std::is_same_v<T, Pop>) {
                if (stack_.size() > 1) stack_.pop_back();
            } else if constexpr (std::is_same_v<T, Quit>) {
                quit_ = true;
            }
        },
        c);
}

void App::applyCommands() {
    // Move the list out first: applying a command may create screens that
    // post new commands while we are iterating.
    auto commands = std::move(ctx_->commands);
    ctx_->commands.clear();
    for (const auto& c : commands)
        apply(c);
}

void App::drawTransition() const {
    if (phase_ == Phase::None) return;
    // An iris wipe: a dark ring closes in on the centre, then opens again.
    const float t = clampv(transition_, 0.0f, 1.0f);
    const float maxR = 760.0f;
    const float r =
        phase_ == Phase::Closing ? maxR * (1.0f - ease::inCubic(t)) : maxR * ease::outCubic(t);
    UiScope ui(ctx_->view);
    DrawRing({640, 360}, r, 1600, 0, 360, 72, pal::kNight);
    DrawRing({640, 360}, std::max(0.0f, r - 10), r, 0, 360, 72, fade(pal::kDawn, 0.6f));
}

void App::render(float alpha) {
    // 1. Off-screen passes (light maps) before anything touches the screen.
    std::size_t first = stack_.size();
    while (first > 0) {
        --first;
        if (stack_[first]->opaque()) break;
    }
    for (std::size_t i = first; i < stack_.size(); ++i)
        stack_[i]->prepare(*ctx_, alpha);

    // 2. Main pass.
    const Letterbox& lb = ctx_->view;
    if (options_.capturing())
        BeginTextureMode(captureTarget_.get());
    else
        BeginDrawing();
    ClearBackground(rgb(0x140C0A)); // the letterbox bars
    BeginScissorMode(static_cast<int>(lb.destination.x), static_cast<int>(lb.destination.y),
                     static_cast<int>(lb.destination.w + 0.5f),
                     static_cast<int>(lb.destination.h + 0.5f));
    for (std::size_t i = first; i < stack_.size(); ++i)
        stack_[i]->draw(*ctx_, alpha);
    drawTransition();
    EndScissorMode();
    if (options_.showFps) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%d FPS", GetFPS());
        DrawText(buf, 10, 10, 20, LIME);
    }
    if (options_.capturing())
        EndTextureMode();
    else
        EndDrawing();
}

bool App::saveCapture() {
    Image img = LoadImageFromTexture(captureTarget_.get().texture);
    ImageFlipVertical(&img); // OpenGL textures are stored bottom-up
    // Drop the alpha channel: translucent drawing lowers alpha in the render
    // texture, and image viewers would show that as a washed-out, see-through PNG.
    ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8);
    ImageResize(&img, 1280, 720);
    const bool ok = ExportImage(img, options_.screenshot->c_str());
    UnloadImage(img);
    std::printf("%s %s\n", ok ? "saved" : "FAILED to save", options_.screenshot->c_str());
    return ok;
}

} // namespace lumbra
