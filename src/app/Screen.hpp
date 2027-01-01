// =============================================================================
//  app/Screen.hpp — the screen state machine.
//
//      Splash → Title → LevelSelect → Play ⇄ Pause
//                 │                    └──→ LevelComplete → (next level / Credits)
//                 ├──→ Settings (overlay)
//                 ├──→ About
//                 └──→ Credits
//
//  Screens live on a STACK of std::unique_ptr<Screen>. "Goto" replaces the
//  whole stack (with an iris transition); "Push" puts an overlay on top
//  (Pause over Play); "Pop" removes the top one. unique_ptr means the stack
//  OWNS its screens: popping one destroys it automatically (RAII again).
//
//  Screens ask for changes by posting a Command, a std::variant of small
//  structs. The App applies commands between frames, so a screen never
//  deletes itself while its own code is still running.
// =============================================================================
//
//  STOP 14 of 15 on the C++ trail. Next: src/app/App.cpp
//
//  Find `class Screen` near the bottom. The title, the level and the pause menu
//  are all different, yet the main loop treats them alike. How?
//
//      virtual void update(...) = 0;     every screen MUST write its own
//      class TitleScreen final : public Screen     "a TitleScreen IS a Screen"
//      void update(...) override         "this is my version of it"
//
//  Calling screen->update(...) then runs the right one. `override` makes the
//  compiler check that you really matched the original.
//
//  A std::unique_ptr<Screen> OWNS a screen and deletes it when it goes away: the
//  idea from stop 13, ready-made. You will not find `delete` anywhere in our code.
//
//  TRY: open src/app/screens/TextScreens.cpp, and add a line to the About text.
// =============================================================================
#pragma once

#include "core/Letterbox.hpp"
#include "core/Rect.hpp"
#include "core/Vec2.hpp"
#include "game/SaveData.hpp"

#include <raylib.h>

#include <memory>
#include <variant>
#include <vector>

namespace lumbra {

class Input;
class Audio;
class Ui;
class Art;
class LevelLibrary;
struct Options;

enum class ScreenId {
    Splash,
    Title,
    LevelSelect,
    Play,
    Pause,
    Settings,
    LevelComplete,
    Credits,
    About,
    Story ///< arg = interlude (story::kEpilogue for the ending)
};

struct Goto {
    ScreenId id;
    int arg = 0;
};
struct Push {
    ScreenId id;
    int arg = 0;
};
struct Pop {};
struct Quit {};
using Command = std::variant<Goto, Push, Pop, Quit>;

/// Result of a finished level, handed to the LevelComplete screen.
struct LevelResult {
    int levelIndex = 0;
    int stars = 0;
    float seconds = 0.0f;
    int deaths = 0;
    int food = 0;      ///< tubers gathered in this run
    int foodTotal = 0; ///< tubers in the level
    bool newBest = false;
};

/// The services every screen may use. Passed by reference; the App owns them.
struct AppContext {
    Input& input;
    Audio& audio;
    Ui& ui;
    Art& art;
    SaveData& save;
    LevelLibrary& levels;
    const Options& options;
    Letterbox view;         ///< maps virtual 1280x720 onto the physical screen
    float time = 0.0f;      ///< seconds since start
    LevelResult lastResult; ///< written by Play, read by LevelComplete
    int currentLevel = 0;   ///< the level being played (for Pause → Restart)
    std::vector<Command> commands;

    void go(Command c) { commands.push_back(c); }
    /// Write the save file now (progress or settings changed).
    void persist();
    /// Apply audio settings from `save`.
    void applySettings();
    /// Vibrate if enabled.
    void haptic(int ms) const;
    /// Show on-screen buttons?
    [[nodiscard]] bool touchUi() const;

    /// Restrict drawing to a virtual rectangle (e.g. a scrolling text box)…
    void clip(const Rect& r) const {
        const Vec2 a = view.toScreen({r.x, r.y});
        BeginScissorMode(static_cast<int>(a.x), static_cast<int>(a.y),
                         static_cast<int>(r.w * view.scale), static_cast<int>(r.h * view.scale));
    }
    /// …and go back to clipping to the letterboxed canvas.
    void unclip() const {
        const Rect& d = view.destination;
        BeginScissorMode(static_cast<int>(d.x), static_cast<int>(d.y), static_cast<int>(d.w + 0.5f),
                         static_cast<int>(d.h + 0.5f));
    }
};

/// Draws with the virtual 1280x720 coordinate system for as long as it lives.
/// RAII: BeginMode2D in the constructor, EndMode2D in the destructor.
class UiScope {
public:
    explicit UiScope(const Letterbox& lb) {
        Camera2D cam{};
        cam.offset = {lb.offset.x, lb.offset.y};
        cam.zoom = lb.scale;
        BeginMode2D(cam);
    }
    ~UiScope() { EndMode2D(); }
    UiScope(const UiScope&) = delete;
    UiScope& operator=(const UiScope&) = delete;
};

class Screen {
public:
    virtual ~Screen() = default; // virtual: deleting through Screen* calls the right destructor

    /// One fixed 1/60 s step. `focused` is false when an overlay covers us.
    virtual void update(AppContext& ctx, float dt, bool focused) = 0;
    /// Off-screen rendering (render textures) before the canvas pass.
    virtual void prepare(AppContext&, float /*alpha*/) {}
    /// Draw into the canvas. `alpha` = interpolation between sim steps.
    virtual void draw(AppContext& ctx, float alpha) = 0;
    /// Does this screen fully cover what is below it?
    [[nodiscard]] virtual bool opaque() const { return true; }
    /// Should screens below keep simulating while this one is on top?
    [[nodiscard]] virtual bool pausesBelow() const { return true; }
};

/// Factory: builds the screen for an id (defined in screens/Screens.cpp).
std::unique_ptr<Screen> makeScreen(ScreenId id, int arg, AppContext& ctx);

} // namespace lumbra
