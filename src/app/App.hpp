// =============================================================================
//  app/App.hpp — owns everything and runs the main loop.
//
//  Ownership (RAII all the way down): the App owns the window, the audio
//  device, the art, the save data and the screen stack. Members are destroyed
//  in REVERSE order of declaration, so the screens (which use the art and
//  audio) die first, then the textures, and the window (OpenGL context)
//  closes last. This order matters: a texture freed after its context is
//  gone would crash.
// =============================================================================
#pragma once

#include "app/LevelLibrary.hpp"
#include "app/Options.hpp"
#include "app/Screen.hpp"
#include "core/FixedTimestep.hpp"
#include "game/SaveData.hpp"
#include "platform/Art.hpp"
#include "platform/Input.hpp"
#include "platform/RaylibHandles.hpp"
#include "platform/Ui.hpp"

#include <memory>
#include <optional>
#include <vector>

namespace lumbra {

class Audio;

class App {
public:
    explicit App(Options options);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    /// Runs until the player quits. Returns the process exit code.
    int run();

private:
    void openFirstScreens();
    void updateScreens(float dt);
    void applyCommands();
    void apply(const Command& c);
    void render(float alpha);
    void drawTransition() const;
    bool saveCapture();

    Options options_;
    std::unique_ptr<rl::Window> window_; // first: everything below needs it
    std::unique_ptr<Audio> audio_;
    Input input_;
    Ui ui_;
    Art art_;
    SaveData save_;
    LevelLibrary levels_;
    std::unique_ptr<AppContext> ctx_;
    std::vector<std::unique_ptr<Screen>> stack_; // last: destroyed first
    FixedTimestep timestep_;
    rl::RenderTexture captureTarget_;
    bool quit_ = false;

    enum class Phase { None, Closing, Opening };
    Phase phase_ = Phase::None;
    float transition_ = 0.0f;
    std::optional<Goto> pendingGoto_;
};

} // namespace lumbra
