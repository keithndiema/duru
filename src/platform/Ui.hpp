// =============================================================================
//  platform/Ui.hpp — fonts, text, panels, icons and buttons.
//
//  All coordinates are VIRTUAL (1280x720). The App scales the whole canvas,
//  so a 64 px button is a comfortable thumb size on a 6.7" phone.
//
//  Icons are drawn from shapes (no image files), so they stay sharp at any
//  scale and cost nothing to download.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"
#include "platform/RaylibHandles.hpp"

#include <raylib.h>

#include <optional>
#include <string>
#include <vector>

namespace lumbra {

class Input;
class Audio;

enum class Align { Left, Center, Right };

enum class Icon {
    None,
    Play,
    Pause,
    Restart,
    Home,
    Levels,
    Gear,
    Info,
    Heart,
    Back,
    Next,
    Lock,
    Star,
    Sound,
    Music,
    Vibrate,
    Hand,
    Brush,
    Ffene,
    ArrowLeft,
    ArrowRight,
    ArrowUp,
    Close,
    Exit,
};

class Ui {
public:
    void load();

    [[nodiscard]] const Font& font() const { return font_.get(); }

    /// Draw text; `pos` is the top-left (Left), top-centre (Center) or top-right (Right).
    void text(const char* s, Vec2 pos, float size, Color color, Align align = Align::Left,
              bool shadow = false) const;
    [[nodiscard]] Vec2 measure(const char* s, float size) const;
    /// Word-wrapped paragraph; returns the height used.
    float paragraph(const std::string& s, Rect box, float size, Color color,
                    Align align = Align::Left, float lineGap = 1.35f) const;

    static void panel(const Rect& r, Color fill, float radius = 22.0f, bool shadow = true);
    /// A thin kitenge-style zig-zag band (decoration on panels and titles).
    static void kitengeBand(const Rect& r, int palette, float t = 0.0f);
    static void icon(Icon i, Vec2 c, float size, Color color);
    static void star(Vec2 c, float r, Color fill, Color outline, float rotation = 0.0f);

private:
    rl::FontHandle font_;
};

enum class ButtonStyle { Primary, Secondary, Ghost, Round, Card };

struct Button {
    int id = 0;
    Rect rect;
    std::string label;
    Icon icon = Icon::None;
    ButtonStyle style = ButtonStyle::Primary;
    bool enabled = true;
    bool toggled = false; ///< for on/off switches
    // animation state
    float hover = 0.0f;
    float press = 0.0f;
};

/// A list of buttons for one screen: handles touch, mouse and keyboard.
class ButtonList {
public:
    void clear() { buttons_.clear(); }
    Button& add(int id, Rect r, std::string label, Icon icon = Icon::None,
                ButtonStyle style = ButtonStyle::Primary);
    Button* find(int id);

    /// Returns the id of a button that was clicked this step.
    std::optional<int> update(const Input& in, float dt, Audio* audio);
    /// `appear` 0..1 animates the buttons popping in.
    void draw(const Ui& ui, float appear = 1.0f) const;

    [[nodiscard]] std::vector<Button>& buttons() { return buttons_; }

private:
    std::vector<Button> buttons_;
    int pressedPointer_ = -1;
    int pressedButton_ = -1;
    int focus_ = -1;
};

} // namespace lumbra
