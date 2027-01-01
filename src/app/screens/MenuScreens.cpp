// =============================================================================
//  app/screens/MenuScreens.cpp — Splash, Title and Level Select.
//
//  Each screen is a small class deriving from Screen and overriding
//  update() and draw(): runtime polymorphism through virtual functions.
//  The classes live in an anonymous namespace (private to this file); the
//  rest of the program only sees the make...() factory functions.
// =============================================================================
#include "app/LevelLibrary.hpp"
#include "app/Options.hpp"
#include "app/screens/Common.hpp"
#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "core/Rng.hpp"
#include "game/Story.hpp"
#include "platform/Art.hpp"
#include "platform/Audio.hpp"
#include "platform/Gfx.hpp"
#include "platform/Input.hpp"
#include "platform/Ui.hpp"

#include <cmath>
#include <cstdio>

namespace lumbra {

using namespace gfx;

namespace {

// -----------------------------------------------------------------------------
//  Splash: the sun rises behind the name, then on to the title.
// -----------------------------------------------------------------------------
class SplashScreen final : public Screen {
public:
    void update(AppContext& ctx, float dt, bool focused) override {
        // Synthesize the sounds during the first visible frame of the splash,
        // so the player sees something while it works (~0.3 s on a laptop).
        if (t_ > 0.05f && !ctx.audio.generated()) ctx.audio.generate();
        t_ += dt;
        const bool skip = focused && (ctx.input.anyPressed() || ctx.input.keyPressed(KEY_ENTER) ||
                                      ctx.input.keyPressed(KEY_SPACE));
        if ((t_ > 2.8f || (skip && t_ > 0.4f)) && !leaving_) {
            leaving_ = true;
            ctx.go(Goto{ScreenId::Title});
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        DrawRectangleGradientV(0, 0, 1280, 720, rgb(0x1A1030), rgb(0x5A2618));
        const float rise = ease::outCubic(clampv(t_ / 1.6f, 0.0f, 1.0f));
        const Vec2 sun{640, 470 - 120 * rise};
        for (int i = 8; i > 0; --i)
            DrawCircleV(rv(sun), 60.0f + static_cast<float>(i) * 26.0f * rise,
                        fade(pal::kDawn, 0.05f * rise));
        DrawCircleV(rv(sun), 70 * rise, rgb(0xFFD58A));
        DrawRectangle(0, 470, 1280, 250, rgb(0x2A100A)); // the horizon hides the sun's lower half
        DrawRectangle(0, 466, 1280, 6, rgb(0x3E6B2A));
        const float a = clampv((t_ - 0.5f) / 0.8f, 0.0f, 1.0f);
        ctx.ui.text("Lumbra", {640, 300}, 130, fade(pal::kCream, a), Align::Center, true);
        const float b = clampv((t_ - 1.1f) / 0.8f, 0.0f, 1.0f);
        ctx.ui.text("an open C++ learning project", {640, 520}, 28, fade(pal::kCream, b),
                    Align::Center);
        ctx.ui.text("made with C++ and raylib", {640, 660}, 18, fade(pal::kCream, b * 0.6f),
                    Align::Center);
    }

private:
    float t_ = 0.0f;
    bool leaving_ = false;
};

// -----------------------------------------------------------------------------
//  Title: an animated scene. Kato walks through the burrow at dawn, with
//  Umbra trailing behind on its tether.
// -----------------------------------------------------------------------------
enum TitleButton { kPlay = 1, kSettings, kAbout, kCredits, kQuit };

class TitleScreen final : public Screen {
public:
    explicit TitleScreen(AppContext& ctx) {
        const float x = 880;
        buttons_.add(kPlay, {x, 330, 320, 76}, "Play", Icon::Play, ButtonStyle::Primary);
        buttons_.add(kSettings, {x, 422, 320, 62}, "Settings", Icon::Gear, ButtonStyle::Secondary);
        buttons_.add(kAbout, {x, 500, 155, 62}, "About", Icon::Heart, ButtonStyle::Secondary);
        buttons_.add(kCredits, {x + 165, 500, 155, 62}, "Credits", Icon::Star,
                     ButtonStyle::Secondary);
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
        buttons_.add(kQuit, {x + 80, 578, 160, 52}, "Quit", Icon::Exit, ButtonStyle::Ghost);
#endif
        if (!ctx.audio.generated()) ctx.audio.generate(); // when started with --screen title
        ctx.audio.setMusicDuck(1.0f);
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        t_ += dt;
        appear_ = std::min(1.0f, appear_ + dt * 1.6f);
        if (!focused) return;
        if (auto id = buttons_.update(ctx.input, dt, &ctx.audio)) {
            switch (*id) {
            case kPlay:
                ctx.go(Goto{ScreenId::LevelSelect});
                break;
            case kSettings:
                ctx.go(Push{ScreenId::Settings});
                break;
            case kAbout:
                ctx.go(Goto{ScreenId::About});
                break;
            case kCredits:
                ctx.go(Goto{ScreenId::Credits});
                break;
            case kQuit:
                ctx.go(Quit{});
                break;
            default:
                break;
            }
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        const float scroll = t_ * 60.0f;
        drawMenuBackdrop(ctx, t_, scroll);
        // The burrow tunnel the friends walk through
        const float floorY = 600.0f;
        DrawRectangleGradientV(0, 470, 1280, 130, fade(pal::kNight, 0.0f),
                               fade(pal::kNight, 0.35f));
        DrawRectangle(0, static_cast<int>(floorY), 1280, 120, pal::kSoil);
        DrawRectangle(0, static_cast<int>(floorY), 1280, 10, pal::kSoilLight);
        DrawRectangle(0, static_cast<int>(floorY) - 1, 1280, 2, pal::kInk);
        for (int i = 0; i < 40; ++i) {
            float x = std::fmod(static_cast<float>(i) * 61.0f - scroll, 1340.0f);
            if (x < -30) x += 1340.0f;
            DrawCircleV({x, floorY + 30 + 60 * hash01(i, 7)}, 2 + 3 * hash01(i, 8), pal::kSoilDark);
        }
        // Kato walking (in place; the world scrolls past)
        CritterPose kp;
        kp.squashX = kp.squashY = 1.6f; // the title shows our hero up close
        kp.runAmount = 0.55f;
        kp.runPhase = t_ * 9.0f;
        kp.brush = pal::kKitenge[static_cast<int>(t_ / 3) % 5][0];
        kp.blink = std::fmod(t_, 3.3f) < 0.12f ? 1.0f : 0.0f;
        const Vec2 kato{360, floorY};
        ellipse({kato.x, floorY - 1}, 34, 7, fade(pal::kNight, 0.3f));
        Art::drawKato(kato, kp, t_);
        // Umbra floating behind, on its tether
        const Vec2 umbra{360 - 150 + std::sin(t_ * 0.7f) * 12,
                         floorY - 150 + std::sin(t_ * 2.2f) * 8};
        Art::drawTether({345, floorY - 34}, umbra, t_, 1.0f);
        UmbraPose kz;
        kz.scale = 1.5f;
        kz.lookX = 0.6f;
        Art::drawUmbra(umbra, kz, t_);
        // A paint block that Kato "just painted", drifting by
        const float bx = std::fmod(1400.0f - scroll * 1.0f, 1700.0f) - 200.0f;
        const Rect block{bx, floorY - 48, 96, 48};
        DrawRectangleRounded(rr(block.expanded(3)), 0.12f, 4, pal::kInk);
        DrawTexturePro(ctx.art.kitenge(1, 0), {0, 0, 96, 48}, rr(block), {0, 0}, 0, WHITE);

        // Logo + buttons on a soft panel
        drawLogo(ctx, {430, 60}, 1.0f, t_);
        buttons_.draw(ctx.ui, appear_);
        ctx.ui.text("v" LUMBRA_VERSION, {1268, 700}, 14, fade(pal::kCream, 0.5f), Align::Right);
    }

private:
    ButtonList buttons_;
    float t_ = 0.0f;
    float appear_ = 0.0f;
};

// -----------------------------------------------------------------------------
//  Level select: one column per act, two levels in each, with locks and stars.
// -----------------------------------------------------------------------------
constexpr int kBack = 100;
constexpr int kChapterChip = 200; ///< ids 200..204: chapter story buttons

class LevelSelectScreen final : public Screen {
public:
    explicit LevelSelectScreen(AppContext& ctx) {
        buttons_.add(kBack, {36, 30, 64, 64}, "", Icon::Back, ButtonStyle::Round);
        const int n = std::min(ctx.levels.count(), 2 * story::kChapterCount);
        for (int i = 0; i < n; ++i) {
            const float x = 56.0f + static_cast<float>(i / 2) * 236.0f;
            const float y = 170.0f + static_cast<float>(i % 2) * 250.0f;
            Button& b = buttons_.add(i, {x, y, 222, 226}, "", Icon::None, ButtonStyle::Card);
            b.enabled = i < ctx.save.unlocked && ctx.levels.at(i).level.has_value();
        }
        // Chapter chips: replay a chapter's story (once you have reached it).
        for (int c = 0; c < story::kChapterCount; ++c) {
            const auto& ch = story::chapters()[static_cast<std::size_t>(c)];
            char label[64];
            std::snprintf(label, sizeof label, "%d  %s", c + 1, ch.title);
            Button& b = buttons_.add(kChapterChip + c,
                                     {56.0f + static_cast<float>(c) * 236.0f, 112, 222, 42}, label,
                                     Icon::None, ButtonStyle::Ghost);
            b.enabled = ch.firstLevel < ctx.save.unlocked;
        }
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        t_ += dt;
        appear_ = std::min(1.0f, appear_ + dt * 1.4f);
        if (!focused) return;
        if (ctx.input.backPressed()) {
            ctx.audio.play(Sfx::Back);
            ctx.go(Goto{ScreenId::Title});
        }
        if (auto id = buttons_.update(ctx.input, dt, &ctx.audio)) {
            if (*id == kBack)
                ctx.go(Goto{ScreenId::Title});
            else if (*id >= kChapterChip)
                ctx.go(Goto{ScreenId::Story, *id - kChapterChip});
            else
                ctx.go(startLevel(ctx, *id)); // the chapter's story first, once
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        drawMenuBackdrop(ctx, t_, t_ * 8.0f);
        dimBackground(0.35f);
        ctx.ui.text("Choose a day", {640, 44}, 54, pal::kCream, Align::Center, true);
        int total = 0;
        for (int s : ctx.save.stars)
            total += s;
        char buf[48];
        std::snprintf(buf, sizeof buf, "%d / %d", total, ctx.levels.count() * 3);
        Ui::star({1150, 64}, 20, pal::kFfene, pal::kInk);
        ctx.ui.text(buf, {1178, 50}, 28, pal::kCream);

        buttons_.draw(ctx.ui, appear_);
        // Card contents drawn on top of the button cards.
        for (auto& b : buttons_.buttons()) {
            if (b.id == kBack || b.id >= kChapterChip) continue;
            const int i = b.id;
            const float local =
                clampv(appear_ * 1.6f - static_cast<float>(i + 1) * 0.08f, 0.0f, 1.0f);
            if (local <= 0) continue;
            const float s =
                ease::outBack(local) * (1.0f - 0.06f * b.press) * (1.0f + 0.03f * b.hover);
            const Vec2 c = b.rect.center();
            const Rect r{c.x - b.rect.w * 0.5f * s, c.y - b.rect.h * 0.5f * s, b.rect.w * s,
                         b.rect.h * s};
            const LevelEntry& e = ctx.levels.at(i);
            Ui::kitengeBand({r.x + 10, r.y + 10, r.w - 20, 22 * s}, i % 5, b.hover * t_);
            std::snprintf(buf, sizeof buf, "%d", i + 1);
            const bool locked = !b.enabled;
            ctx.ui.text(buf, {c.x, r.y + 40 * s}, 74 * s,
                        locked ? fade(pal::kInk, 0.35f) : pal::kSoil, Align::Center);
            const char* name = e.level ? e.level->name.c_str() : "broken level";
            ctx.ui.text(name, {c.x, r.y + 126 * s}, 22 * s, fade(pal::kInk, locked ? 0.4f : 1.0f),
                        Align::Center);
            if (locked) {
                Ui::icon(Icon::Lock, {c.x, r.y + 182 * s}, 36 * s, fade(pal::kInk, 0.5f));
            } else {
                const int stars = ctx.save.stars[static_cast<std::size_t>(i)];
                for (int k = 0; k < 3; ++k)
                    Ui::star({c.x + static_cast<float>(k - 1) * 46 * s, r.y + 176 * s}, 19 * s,
                             k < stars ? pal::kFfene : fade(pal::kInk, 0.12f),
                             k < stars ? pal::kInk : fade(pal::kInk, 0.3f));
                // Food: the most tubers ever gathered here, out of how many there are.
                const int foodHere = e.level ? static_cast<int>(e.level->food.size()) : 0;
                if (foodHere > 0) {
                    const int got = ctx.save.food[static_cast<std::size_t>(i)];
                    std::snprintf(buf, sizeof buf, "%d/%d", got, foodHere);
                    Art::drawTuber({c.x - 22 * s, r.y + 214 * s}, t_, 0.6f * s);
                    ctx.ui.text(buf, {c.x + 14 * s, r.y + 204 * s}, 18 * s,
                                got >= foodHere ? pal::kTeal : fade(pal::kInk, 0.6f),
                                Align::Center);
                }
            }
            if (!e.error.empty())
                ctx.ui.paragraph(e.error, {r.x + 10, r.y + 150, r.w - 20, 60}, 12, pal::kBad);
        }
    }

private:
    ButtonList buttons_;
    float t_ = 0.0f;
    float appear_ = 0.0f;
};

} // namespace

std::unique_ptr<Screen> makeSplashScreen(AppContext&) {
    return std::make_unique<SplashScreen>();
}
std::unique_ptr<Screen> makeTitleScreen(AppContext& ctx) {
    return std::make_unique<TitleScreen>(ctx);
}
std::unique_ptr<Screen> makeLevelSelectScreen(AppContext& ctx) {
    return std::make_unique<LevelSelectScreen>(ctx);
}

} // namespace lumbra
