// =============================================================================
//  platform/Ui.cpp — text, panels, icons and buttons for the menus.
//
//  paragraph() is a nice small algorithm to read: it adds words to a line for as
//  long as they fit, then starts a new one.
// =============================================================================
#include "platform/Ui.hpp"

#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "platform/Audio.hpp"
#include "platform/Files.hpp"
#include "platform/Gfx.hpp"
#include "platform/Input.hpp"

#include <cmath>

namespace lumbra {

using namespace gfx;

void Ui::load() {
    // One big copy of the font, mip-mapped, then scaled down when drawn:
    // crisp at every size from 18 px labels to the 140 px title.
    const std::string path = files::assetPath("fonts/Comfortaa-Bold.otf");
    Font f = LoadFontEx(path.c_str(), 96, nullptr, 0);
    if (f.texture.id == 0)
        f = GetFontDefault(); // never crash over a font
    else {
        GenTextureMipmaps(&f.texture); // skipped by raylib if the GPU can't
        SetTextureFilter(f.texture, f.texture.mipmaps > 1 ? TEXTURE_FILTER_TRILINEAR
                                                          : TEXTURE_FILTER_BILINEAR);
    }
    font_ = rl::FontHandle(f);
}

Vec2 Ui::measure(const char* s, float size) const {
    const Vector2 m = MeasureTextEx(font(), s, size, size * 0.02f);
    return {m.x, m.y};
}

void Ui::text(const char* s, Vec2 pos, float size, Color color, Align align, bool shadow) const {
    const Vec2 m = measure(s, size);
    if (align == Align::Center) pos.x -= m.x * 0.5f;
    if (align == Align::Right) pos.x -= m.x;
    pos.x = std::round(pos.x);
    pos.y = std::round(pos.y);
    if (shadow)
        DrawTextEx(font(), s, {pos.x + size * 0.04f, pos.y + size * 0.06f}, size, size * 0.02f,
                   fade(pal::kNight, color.a / 255.0f * 0.45f));
    DrawTextEx(font(), s, {pos.x, pos.y}, size, size * 0.02f, color);
}

float Ui::paragraph(const std::string& s, Rect box, float size, Color color, Align align,
                    float lineGap) const {
    // Greedy word wrap: add words to the line while it still fits.
    std::string line;
    std::string word;
    float y = box.y;
    const auto flush = [&]() {
        if (line.empty()) return;
        const float x = align == Align::Center  ? box.x + box.w * 0.5f
                        : align == Align::Right ? box.right()
                                                : box.x;
        text(line.c_str(), {x, y}, size, color, align);
        y += size * lineGap;
        line.clear();
    };
    const auto addWord = [&]() {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (measure(candidate.c_str(), size).x > box.w && !line.empty()) {
            flush();
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (std::size_t i = 0; i <= s.size(); ++i) {
        const char c = i < s.size() ? s[i] : ' ';
        if (c == '\n') {
            addWord();
            flush();
            if (i + 1 < s.size() && s[i + 1] == '\n') y += size * 0.5f;
            continue;
        }
        if (c != ' ') {
            word += c;
            continue;
        }
        addWord();
    }
    flush();
    return y - box.y;
}

void Ui::panel(const Rect& r, Color fill, float radius, bool shadow) {
    const float round = clampv(radius / (std::min(r.w, r.h) * 0.5f), 0.0f, 1.0f);
    if (shadow) {
        DrawRectangleRounded({r.x + 4, r.y + 8, r.w, r.h}, round, 12, fade(pal::kNight, 0.30f));
        DrawRectangleRounded({r.x + 2, r.y + 4, r.w, r.h}, round, 12, fade(pal::kNight, 0.20f));
    }
    DrawRectangleRounded(rr(r), round, 12, fill);
    // A soft top highlight gives the panel a hand-made, slightly raised feel.
    // It fades with the fill, or a see-through panel would show only the highlight.
    const float shine = 0.10f * static_cast<float>(fill.a) / 255.0f;
    DrawRectangleRounded({r.x + 6, r.y + 4, r.w - 12, std::min(18.0f, r.h * 0.3f)}, 1.0f, 8,
                         fade(WHITE, shine));
}

void Ui::kitengeBand(const Rect& r, int palette, float t) {
    const auto& p = pal::kKitenge[palette % 5];
    DrawRectangleRec(rr(r), p[0]);
    // Zig-zag triangles along the band, plus dots: a classic kitenge border.
    // Points are clamped to the band (no scissor needed, which keeps this safe
    // inside the App's letterbox scissor).
    const float step = r.h * 1.2f;
    const float shift = std::fmod(t * 20.0f, step);
    const auto cx = [&](float x) { return clampv(x, r.x, r.right()); };
    for (float x = r.x - step + shift; x < r.right(); x += step) {
        DrawTriangle({cx(x), r.bottom()}, {cx(x + step), r.bottom()},
                     {cx(x + step * 0.5f), r.y + r.h * 0.15f}, p[1]);
        if (x >= r.x && x <= r.right()) DrawCircleV({x, r.y + r.h * 0.25f}, r.h * 0.11f, p[3]);
    }
    DrawRectangleRec({r.x, r.bottom() - r.h * 0.15f, r.w, r.h * 0.15f}, p[2]);
}

void Ui::star(Vec2 c, float r, Color fill, Color outline, float rotation) {
    Vector2 pts[11];
    pts[0] = {c.x, c.y};
    for (int i = 0; i < 10; ++i) {
        const float a = rotation - kPi / 2 + static_cast<float>(i) * kPi / 5;
        const float rad = (i % 2 == 0) ? r : r * 0.45f;
        pts[i + 1] = {c.x + std::cos(a) * rad, c.y + std::sin(a) * rad};
    }
    // Fan triangles; raylib wants counter-clockwise order on screen.
    for (int i = 0; i < 10; ++i) {
        const Vector2 a = pts[i + 1];
        const Vector2 b = pts[(i + 1) % 10 + 1];
        DrawTriangle(pts[0], b, a, fill);
    }
    for (int i = 0; i < 10; ++i)
        DrawLineEx(pts[i + 1], pts[(i + 1) % 10 + 1], std::max(2.0f, r * 0.12f), outline);
}

void Ui::icon(Icon i, Vec2 c, float s, Color col) {
    const float h = s * 0.5f;
    const float lw = std::max(2.5f, s * 0.11f);
    const auto line = [&](float x0, float y0, float x1, float y1) {
        DrawLineEx({c.x + x0 * h, c.y + y0 * h}, {c.x + x1 * h, c.y + y1 * h}, lw, col);
        DrawCircleV({c.x + x0 * h, c.y + y0 * h}, lw * 0.5f, col);
        DrawCircleV({c.x + x1 * h, c.y + y1 * h}, lw * 0.5f, col);
    };
    const auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2) {
        DrawTriangle({c.x + x0 * h, c.y + y0 * h}, {c.x + x1 * h, c.y + y1 * h},
                     {c.x + x2 * h, c.y + y2 * h}, col);
    };
    switch (i) {
    case Icon::None:
        break;
    case Icon::Play:
        tri(-0.45f, -0.6f, -0.45f, 0.6f, 0.65f, 0.0f);
        break;
    case Icon::Next:
        tri(-0.65f, -0.55f, -0.65f, 0.55f, 0.15f, 0.0f);
        DrawRectangleV({c.x + 0.25f * h, c.y - 0.55f * h}, {0.25f * h, 1.1f * h}, col);
        break;
    case Icon::Pause:
        DrawRectangleRounded({c.x - 0.5f * h, c.y - 0.6f * h, 0.36f * h, 1.2f * h}, 0.4f, 4, col);
        DrawRectangleRounded({c.x + 0.14f * h, c.y - 0.6f * h, 0.36f * h, 1.2f * h}, 0.4f, 4, col);
        break;
    case Icon::Restart:
        DrawRing({c.x, c.y}, 0.48f * h, 0.48f * h + lw, 40, 330, 24, col);
        tri(0.25f, -0.85f, 0.75f, -0.3f, 0.05f, -0.2f);
        break;
    case Icon::Home:
        tri(-0.75f, -0.05f, 0.75f, -0.05f, 0.0f, -0.75f);
        DrawRectangleV({c.x - 0.5f * h, c.y - 0.1f * h}, {1.0f * h, 0.75f * h}, col);
        break;
    case Icon::Levels:
        for (int y = 0; y < 2; ++y)
            for (int x = 0; x < 2; ++x)
                DrawRectangleRounded({c.x + (-0.65f + 0.7f * static_cast<float>(x)) * h,
                                      c.y + (-0.65f + 0.7f * static_cast<float>(y)) * h, 0.55f * h,
                                      0.55f * h},
                                     0.3f, 4, col);
        break;
    case Icon::Gear:
        for (int k = 0; k < 8; ++k) {
            const float a = static_cast<float>(k) * kPi / 4;
            DrawLineEx({c.x, c.y}, {c.x + std::cos(a) * 0.75f * h, c.y + std::sin(a) * 0.75f * h},
                       lw * 1.4f, col);
        }
        DrawCircleV(rv(c), 0.5f * h, col);
        break;
    case Icon::Info:
        DrawCircleV({c.x, c.y - 0.5f * h}, lw * 0.75f, col);
        line(0, -0.15f, 0, 0.6f);
        break;
    case Icon::Heart:
        DrawCircleV({c.x - 0.3f * h, c.y - 0.2f * h}, 0.36f * h, col);
        DrawCircleV({c.x + 0.3f * h, c.y - 0.2f * h}, 0.36f * h, col);
        tri(-0.64f, -0.08f, 0.0f, 0.7f, 0.64f, -0.08f);
        break;
    case Icon::Back:
    case Icon::ArrowLeft:
        tri(-0.65f, 0.0f, 0.35f, 0.62f, 0.35f, -0.62f);
        break;
    case Icon::ArrowRight:
        tri(0.65f, 0.0f, -0.35f, -0.62f, -0.35f, 0.62f);
        break;
    case Icon::ArrowUp:
        tri(0.0f, -0.65f, -0.62f, 0.35f, 0.62f, 0.35f);
        break;
    case Icon::Lock:
        DrawRing({c.x, c.y - 0.2f * h}, 0.3f * h, 0.3f * h + lw, 180, 360, 16, col);
        DrawRectangleRounded({c.x - 0.5f * h, c.y - 0.2f * h, 1.0f * h, 0.8f * h}, 0.3f, 4, col);
        break;
    case Icon::Star:
        star(c, 0.7f * h, col, col);
        break;
    case Icon::Sound:
        DrawRectangleV({c.x - 0.7f * h, c.y - 0.25f * h}, {0.3f * h, 0.5f * h}, col);
        tri(-0.45f, -0.25f, -0.45f, 0.25f, 0.05f, 0.65f);
        tri(-0.45f, -0.25f, 0.05f, 0.65f, 0.05f, -0.65f);
        DrawRing({c.x + 0.1f * h, c.y}, 0.35f * h, 0.35f * h + lw * 0.8f, -50, 50, 12, col);
        DrawRing({c.x + 0.1f * h, c.y}, 0.62f * h, 0.62f * h + lw * 0.8f, -50, 50, 12, col);
        break;
    case Icon::Music:
        DrawCircleV({c.x - 0.35f * h, c.y + 0.45f * h}, 0.22f * h, col);
        DrawCircleV({c.x + 0.45f * h, c.y + 0.3f * h}, 0.22f * h, col);
        line(-0.15f, 0.45f, -0.15f, -0.6f);
        line(0.65f, 0.3f, 0.65f, -0.75f);
        line(-0.15f, -0.6f, 0.65f, -0.75f);
        break;
    case Icon::Vibrate:
        DrawRectangleRoundedLinesEx({c.x - 0.3f * h, c.y - 0.6f * h, 0.6f * h, 1.2f * h}, 0.3f, 4,
                                    lw * 0.7f, col);
        line(-0.65f, -0.3f, -0.55f, 0.3f);
        line(0.65f, -0.3f, 0.55f, 0.3f);
        break;
    case Icon::Hand:
        DrawCircleV({c.x, c.y + 0.2f * h}, 0.45f * h, col);
        for (int k = 0; k < 4; ++k)
            DrawRectangleRounded({c.x + (-0.45f + 0.24f * static_cast<float>(k)) * h,
                                  c.y - 0.6f * h, 0.18f * h, 0.7f * h},
                                 1.0f, 4, col);
        break;
    case Icon::Brush:
        DrawLineEx({c.x + 0.55f * h, c.y - 0.6f * h}, {c.x - 0.1f * h, c.y + 0.15f * h}, lw * 1.3f,
                   col);
        DrawCircleV({c.x - 0.3f * h, c.y + 0.38f * h}, 0.3f * h, col);
        tri(-0.55f, 0.35f, -0.75f, 0.8f, -0.25f, 0.62f);
        break;
    case Icon::Ffene:
        ellipse(c, 0.55f * h, 0.7f * h, col);
        ellipse({c.x - 0.15f * h, c.y - 0.2f * h}, 0.15f * h, 0.25f * h, fade(WHITE, 0.5f));
        break;
    case Icon::Close:
        line(-0.5f, -0.5f, 0.5f, 0.5f);
        line(-0.5f, 0.5f, 0.5f, -0.5f);
        break;
    case Icon::Exit:
        DrawRectangleRoundedLinesEx({c.x - 0.7f * h, c.y - 0.7f * h, 0.8f * h, 1.4f * h}, 0.2f, 4,
                                    lw * 0.7f, col);
        line(-0.1f, 0.0f, 0.75f, 0.0f);
        tri(0.85f, 0.0f, 0.5f, -0.3f, 0.5f, 0.3f);
        break;
    }
}

// -----------------------------------------------------------------------------
//  Buttons
// -----------------------------------------------------------------------------
Button& ButtonList::add(int id, Rect r, std::string label, Icon icon, ButtonStyle style) {
    Button b;
    b.id = id;
    b.rect = r;
    b.label = std::move(label);
    b.icon = icon;
    b.style = style;
    buttons_.push_back(std::move(b));
    return buttons_.back();
}

Button* ButtonList::find(int id) {
    for (auto& b : buttons_)
        if (b.id == id) return &b;
    return nullptr;
}

std::optional<int> ButtonList::update(const Input& in, float dt, Audio* audio) {
    std::optional<int> clicked;
    const Vec2 mouse = in.mouse();
    // Generous hit boxes: fingers are less precise than mice.
    const auto hit = [](const Button& b, Vec2 p) {
        return b.enabled && b.rect.expanded(8.0f).contains(p);
    };

    for (const auto& p : in.pointers()) {
        if (p.id < 0 || p.rightButton) continue;
        if (p.pressed) {
            for (std::size_t i = 0; i < buttons_.size(); ++i)
                if (hit(buttons_[i], p.pos)) {
                    pressedPointer_ = p.id;
                    pressedButton_ = static_cast<int>(i);
                }
        }
        if (p.released && p.id == pressedPointer_) {
            if (pressedButton_ >= 0 && pressedButton_ < static_cast<int>(buttons_.size()) &&
                hit(buttons_[static_cast<std::size_t>(pressedButton_)], p.pos))
                clicked = buttons_[static_cast<std::size_t>(pressedButton_)].id;
            pressedPointer_ = -1;
            pressedButton_ = -1;
        }
    }

    // Keyboard / TV-remote navigation.
    const int n = static_cast<int>(buttons_.size());
    if (n > 0) {
        if (in.keyPressed(KEY_DOWN) || in.keyPressed(KEY_RIGHT) || in.keyPressed(KEY_TAB)) {
            focus_ = (focus_ + 1) % n;
            if (audio) audio->play(Sfx::Click, 0.4f, 1.3f);
        }
        if (in.keyPressed(KEY_UP) || in.keyPressed(KEY_LEFT)) {
            focus_ = (focus_ <= 0 ? n : focus_) - 1;
            if (audio) audio->play(Sfx::Click, 0.4f, 1.3f);
        }
        if (focus_ >= 0 && focus_ < n &&
            (in.keyPressed(KEY_ENTER) || in.keyPressed(KEY_SPACE) || in.keyPressed(KEY_KP_ENTER)) &&
            buttons_[static_cast<std::size_t>(focus_)].enabled)
            clicked = buttons_[static_cast<std::size_t>(focus_)].id;
    }

    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        auto& b = buttons_[i];
        const bool hovered = hit(b, mouse) || static_cast<int>(i) == focus_;
        const bool held = static_cast<int>(i) == pressedButton_;
        b.hover = approach(b.hover, hovered ? 1.0f : 0.0f, dt * 8.0f);
        b.press = approach(b.press, held ? 1.0f : 0.0f, dt * 14.0f);
    }
    if (clicked && audio) audio->play(Sfx::Click);
    return clicked;
}

void ButtonList::draw(const Ui& ui, float appear) const {
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        const Button& b = buttons_[i];
        // Stagger the pop-in: each button arrives a little after the previous one.
        const float local = clampv(appear * 1.6f - static_cast<float>(i) * 0.08f, 0.0f, 1.0f);
        if (local <= 0.0f) continue;
        const float s = ease::outBack(local) * (1.0f - 0.06f * b.press) * (1.0f + 0.03f * b.hover);
        const Vec2 c = b.rect.center();
        const Rect r{c.x - b.rect.w * 0.5f * s, c.y - b.rect.h * 0.5f * s + 3.0f * b.press,
                     b.rect.w * s, b.rect.h * s};
        const float alpha = local * (b.enabled ? 1.0f : 0.45f);

        Color fill = pal::kSoil;
        Color fg = pal::kCream;
        switch (b.style) {
        case ButtonStyle::Primary:
            fill = mix(rgb(0xD9542B), rgb(0xE8683A), b.hover);
            break;
        case ButtonStyle::Secondary:
            fill = mix(pal::kCream, rgb(0xFFE7BF), b.hover);
            fg = pal::kInk;
            break;
        case ButtonStyle::Ghost:
            fill = fade(pal::kNight, 0.35f + 0.15f * b.hover);
            break;
        case ButtonStyle::Round:
            fill = mix(fade(pal::kCream, 0.92f), WHITE, b.hover);
            fg = pal::kInk;
            break;
        case ButtonStyle::Card:
            fill = mix(pal::kCream, WHITE, b.hover * 0.5f);
            fg = pal::kInk;
            break;
        }
        if (b.toggled && b.style == ButtonStyle::Secondary)
            fill = mix(rgb(0xFFD58A), rgb(0xFFE3A8), b.hover);

        if (b.style == ButtonStyle::Round) {
            const float rad = r.w * 0.5f;
            DrawCircleV({c.x + 2, c.y + 6}, rad, fade(pal::kNight, 0.3f * alpha));
            DrawCircleV(rv(r.center()), rad, fade(fill, alpha));
            DrawRing(rv(r.center()), rad - 3.0f, rad, 0, 360, 32, fade(pal::kSoil, 0.35f * alpha));
            Ui::icon(b.icon, r.center(), rad * 0.95f, fade(fg, alpha));
            continue;
        }
        Ui::panel(r, fade(fill, alpha), std::min(r.h * 0.5f, 26.0f), alpha > 0.5f);
        const float fontSize = std::min(34.0f, r.h * 0.42f) * s;
        if (b.icon != Icon::None && !b.label.empty()) {
            const float iconSize = r.h * 0.42f;
            const Vec2 m = ui.measure(b.label.c_str(), fontSize);
            const float total = iconSize + 14.0f + m.x;
            const float x0 = r.center().x - total * 0.5f;
            Ui::icon(b.icon, {x0 + iconSize * 0.5f, r.center().y}, iconSize, fade(fg, alpha));
            ui.text(b.label.c_str(), {x0 + iconSize + 14.0f, r.center().y - m.y * 0.5f}, fontSize,
                    fade(fg, alpha));
        } else if (b.icon != Icon::None) {
            Ui::icon(b.icon, r.center(), r.h * 0.5f, fade(fg, alpha));
        } else {
            ui.text(b.label.c_str(), {r.center().x, r.center().y - fontSize * 0.55f}, fontSize,
                    fade(fg, alpha), Align::Center);
        }
        if (static_cast<int>(i) == focus_)
            DrawRectangleRoundedLinesEx(rr(r.expanded(5)), 0.5f, 8, 3.0f, fade(pal::kDawn, alpha));
    }
}

} // namespace lumbra
