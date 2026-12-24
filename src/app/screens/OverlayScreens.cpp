// =============================================================================
//  app/screens/OverlayScreens.cpp — Pause, Settings and Level Complete.
//  These are drawn ON TOP of the screen below (opaque() returns false).
// =============================================================================
#include "app/LevelLibrary.hpp"
#include "app/Options.hpp"
#include "app/screens/Common.hpp"
#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "game/Story.hpp"
#include "platform/Art.hpp"
#include "platform/Audio.hpp"
#include "platform/Files.hpp"
#include "platform/Gfx.hpp"
#include "platform/Haptics.hpp"
#include "platform/Input.hpp"
#include "platform/Ui.hpp"

#include <array>
#include <cmath>
#include <cstdio>

namespace alba {

using namespace gfx;

namespace {

// -----------------------------------------------------------------------------
//  Pause
// -----------------------------------------------------------------------------
enum PauseButton { kResume = 1, kRestart, kSettings, kLevels, kHome };

class PauseScreen final : public Screen {
public:
    explicit PauseScreen(AppContext& ctx) {
        const float x = 640 - 170;
        buttons_.add(kResume, {x, 230, 340, 72}, "Resume", Icon::Play, ButtonStyle::Primary);
        buttons_.add(kRestart, {x, 316, 340, 60}, "Restart", Icon::Restart, ButtonStyle::Secondary);
        buttons_.add(kSettings, {x, 388, 340, 60}, "Settings", Icon::Gear, ButtonStyle::Secondary);
        buttons_.add(kLevels, {x, 460, 165, 60}, "Levels", Icon::Levels, ButtonStyle::Secondary);
        buttons_.add(kHome, {x + 175, 460, 165, 60}, "Home", Icon::Home, ButtonStyle::Secondary);
        ctx.audio.setMusicDuck(0.4f);
        ctx.persist();
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        appear_ = std::min(1.0f, appear_ + dt * 4.0f);
        if (!focused) return;
        // BACK / ESC again simply resumes, as players expect.
        if (ctx.input.backPressed() || ctx.input.keyPressed(KEY_P)) {
            resume(ctx);
            return;
        }
        if (auto id = buttons_.update(ctx.input, dt, &ctx.audio)) {
            switch (*id) {
            case kResume:
                resume(ctx);
                break;
            case kRestart:
                ctx.go(Goto{ScreenId::Play, ctx.currentLevel});
                break;
            case kSettings:
                ctx.go(Push{ScreenId::Settings});
                break;
            case kLevels:
                ctx.go(Goto{ScreenId::LevelSelect});
                break;
            case kHome:
                ctx.go(Goto{ScreenId::Title});
                break;
            default:
                break;
            }
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        const float a = ease::outCubic(appear_);
        dimBackground(0.55f * a);
        const Rect panel{640 - 220, 120 + (1 - a) * 60, 440, 430};
        Ui::panel(panel, fade(pal::kCream, 0.97f * a), 30, true);
        Ui::kitengeBand({panel.x + 24, panel.y + 18, panel.w - 48, 14}, 2);
        ctx.ui.text("Paused", {640, panel.y + 42}, 48, fade(pal::kInk, a), Align::Center);
        buttons_.draw(ctx.ui, appear_);
        ctx.ui.text("Take a breath. The burrow will wait for you.", {640, 610}, 22,
                    fade(pal::kCream, a), Align::Center, true);
    }
    [[nodiscard]] bool opaque() const override { return false; }

private:
    void resume(AppContext& ctx) {
        ctx.audio.setMusicDuck(1.0f);
        ctx.audio.play(Sfx::Back);
        ctx.go(Pop{});
    }
    ButtonList buttons_;
    float appear_ = 0.0f;
};

// -----------------------------------------------------------------------------
//  Settings
// -----------------------------------------------------------------------------
enum SettingsButton {
    kSound = 1,
    kMusic,
    kHaptics,
    kTouch,
    kSfxDown,
    kSfxUp,
    kMusicDown,
    kMusicUp,
    kReset,
    kBack
};

class SettingsScreen final : public Screen {
public:
    explicit SettingsScreen(AppContext& ctx) {
        const float x = 640 - 270;
        buttons_.add(kSound, {x, 170, 260, 58}, "Sound", Icon::Sound, ButtonStyle::Secondary);
        buttons_.add(kMusic, {x + 280, 170, 260, 58}, "Music", Icon::Music, ButtonStyle::Secondary);
        buttons_.add(kHaptics, {x, 240, 260, 58}, "Vibration", Icon::Vibrate,
                     ButtonStyle::Secondary);
        buttons_.add(kTouch, {x + 280, 240, 260, 58}, "Touch buttons", Icon::Hand,
                     ButtonStyle::Secondary);
        buttons_.add(kSfxDown, {x + 230, 322, 56, 56}, "", Icon::ArrowLeft, ButtonStyle::Round);
        buttons_.add(kSfxUp, {x + 484, 322, 56, 56}, "", Icon::ArrowRight, ButtonStyle::Round);
        buttons_.add(kMusicDown, {x + 230, 392, 56, 56}, "", Icon::ArrowLeft, ButtonStyle::Round);
        buttons_.add(kMusicUp, {x + 484, 392, 56, 56}, "", Icon::ArrowRight, ButtonStyle::Round);
        buttons_.add(kReset, {x, 470, 260, 56}, "Reset progress", Icon::Restart,
                     ButtonStyle::Ghost);
        buttons_.add(kBack, {x + 280, 470, 260, 56}, "Done", Icon::Back, ButtonStyle::Primary);
        sync(ctx);
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        appear_ = std::min(1.0f, appear_ + dt * 4.0f);
        confirm_ = std::max(0.0f, confirm_ - dt);
        if (!focused) return;
        if (ctx.input.backPressed()) {
            close(ctx);
            return;
        }
        auto id = buttons_.update(ctx.input, dt, &ctx.audio);
        if (!id) return;
        SaveData& s = ctx.save;
        const auto step = [](float v, float d) {
            return std::round(clampv(v + d, 0.0f, 1.0f) * 10.0f) / 10.0f;
        };
        switch (*id) {
        case kSound:
            s.sound = !s.sound;
            break;
        case kMusic:
            s.music = !s.music;
            break;
        case kHaptics:
            s.haptics = !s.haptics;
            if (s.haptics) haptics::pulse(30); // a sample buzz
            break;
        case kTouch:
            s.touchControls = !s.touchControls;
            break;
        case kSfxDown:
            s.sfxVolume = step(s.sfxVolume, -0.1f);
            break;
        case kSfxUp:
            s.sfxVolume = step(s.sfxVolume, 0.1f);
            break;
        case kMusicDown:
            s.musicVolume = step(s.musicVolume, -0.1f);
            break;
        case kMusicUp:
            s.musicVolume = step(s.musicVolume, 0.1f);
            break;
        case kReset:
            if (confirm_ > 0.0f) { // second tap within 3 s: really reset
                const SaveData fresh;
                s.unlocked = fresh.unlocked;
                s.stars = fresh.stars;
                s.bestTime = fresh.bestTime;
                s.food = fresh.food;
                confirm_ = 0.0f;
            } else {
                confirm_ = 3.0f;
            }
            break;
        case kBack:
            close(ctx);
            return;
        default:
            break;
        }
        ctx.applySettings();
        ctx.persist(); // settings are saved immediately
        sync(ctx);
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        const float a = ease::outCubic(appear_);
        dimBackground(0.6f * a);
        const Rect panel{640 - 310, 60 + (1 - a) * 50, 620, 500};
        Ui::panel(panel, fade(pal::kCream, 0.97f * a), 30, true);
        Ui::kitengeBand({panel.x + 24, panel.y + 18, panel.w - 48, 14}, 1);
        ctx.ui.text("Settings", {640, panel.y + 42}, 46, fade(pal::kInk, a), Align::Center);
        // On/off labels on the toggle buttons
        for (auto& b : buttons_.buttons())
            if (b.id >= kSound && b.id <= kTouch) {
                const char* state = b.toggled ? "ON" : "OFF";
                ctx.ui.text(state, {b.rect.right() - 14, b.rect.y - 18}, 16,
                            fade(b.toggled ? pal::kTeal : pal::kBad, a), Align::Right);
            }
        const auto volumeRow = [&](float y, const char* label, float v) {
            ctx.ui.text(label, {panel.x + 60, y + 16}, 24, fade(pal::kInk, a));
            const Rect bar{panel.x + 320, y + 20, 170, 16};
            DrawRectangleRounded(gfx::rr(bar), 1.0f, 6, fade(pal::kInk, 0.15f * a));
            DrawRectangleRounded({bar.x, bar.y, bar.w * v, bar.h}, 1.0f, 6, fade(pal::kTeal, a));
            char buf[16];
            std::snprintf(buf, sizeof buf, "%d%%", static_cast<int>(std::round(v * 100)));
            ctx.ui.text(buf, {bar.center().x, y - 8}, 16, fade(pal::kInk, 0.7f * a), Align::Center);
        };
        volumeRow(322, "Effects volume", ctx.save.sfxVolume);
        volumeRow(392, "Music volume", ctx.save.musicVolume);
        buttons_.draw(ctx.ui, appear_);
        if (confirm_ > 0.0f)
            ctx.ui.text("Tap again to erase all stars and unlocked levels", {640, 534}, 18,
                        fade(pal::kBad, a), Align::Center);
        if (!haptics::available())
            ctx.ui.text("(vibration works on phones)", {panel.x + 145, 300}, 14,
                        fade(pal::kInk, 0.55f * a), Align::Center);
    }
    [[nodiscard]] bool opaque() const override { return false; }

private:
    void sync(AppContext& ctx) {
        buttons_.find(kSound)->toggled = ctx.save.sound;
        buttons_.find(kMusic)->toggled = ctx.save.music;
        buttons_.find(kHaptics)->toggled = ctx.save.haptics;
        buttons_.find(kTouch)->toggled = ctx.save.touchControls;
    }
    void close(AppContext& ctx) {
        ctx.audio.play(Sfx::Back);
        ctx.go(Pop{});
    }
    ButtonList buttons_;
    float appear_ = 0.0f;
    float confirm_ = 0.0f;
};

// -----------------------------------------------------------------------------
//  Level complete: the card slides up while Nakato and the friend hug below.
// -----------------------------------------------------------------------------
enum CompleteButton { kNext = 1, kReplay, kLevelsBtn };

constexpr std::array<const char*, 8> kWarmWords = {
    "You are not alone. Someone is always glad to see you.",
    "Every small stroke counts. You made it here.",
    "The shadow ate your paint, but not your spirit.",
    "Kindness is food for the heart. Ffene helps too.",
    "Asking a friend for help is a brave thing to do.",
    "A friend's hug makes heavy things feel smaller.",
    "You don't have to light the whole way. Just the next step.",
    "Dawn always comes. Welcome home.",
};

class LevelCompleteScreen final : public Screen {
public:
    explicit LevelCompleteScreen(AppContext& ctx) : result_(ctx.lastResult) {
        const bool last = result_.levelIndex + 1 >= ctx.levels.count();
        buttons_.add(kNext, {640 - 150, 470, 300, 72}, last ? "The end" : "Next", Icon::Next,
                     ButtonStyle::Primary);
        buttons_.add(kReplay, {640 - 150, 556, 145, 58}, "Again", Icon::Restart,
                     ButtonStyle::Secondary);
        buttons_.add(kLevelsBtn, {640 + 5, 556, 145, 58}, "Levels", Icon::Levels,
                     ButtonStyle::Secondary);
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        const int before = static_cast<int>((t_ - 0.6f) / 0.35f);
        t_ += dt;
        const int after = static_cast<int>((t_ - 0.6f) / 0.35f);
        if (t_ > 0.6f && after != before && after >= 1 && after <= result_.stars) {
            ctx.audio.play(Sfx::Star, 1.0f, 0.9f + 0.1f * static_cast<float>(after));
            ctx.haptic(15);
        }
        if (!focused || t_ < 0.5f) return;
        if (auto id = buttons_.update(ctx.input, dt, &ctx.audio)) {
            const int next = result_.levelIndex + 1;
            if (*id == kNext) {
                if (next < ctx.levels.count())
                    ctx.go(startLevel(ctx, next)); // a new chapter opens with its story
                else
                    ctx.go(Goto{ScreenId::Story, story::kEpilogue}); // the ending, then credits
            }
            if (*id == kReplay) ctx.go(Goto{ScreenId::Play, result_.levelIndex});
            if (*id == kLevelsBtn) ctx.go(Goto{ScreenId::LevelSelect});
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        const float a = ease::outBack(clampv(t_ / 0.6f, 0.0f, 1.0f));
        dimBackground(0.35f * clampv(t_ / 0.6f, 0.0f, 1.0f));
        const Rect card{640 - 300, 90 + (1 - a) * 400, 600, 560};
        Ui::panel(card, pal::kCream, 34, true);
        Ui::kitengeBand({card.x + 24, card.y + 18, card.w - 48, 16}, result_.levelIndex % 5, t_);
        const LevelEntry& e = ctx.levels.at(result_.levelIndex);
        char buf[160];
        std::snprintf(buf, sizeof buf, "%s hugged Nakato!",
                      e.level ? e.level->friendName.c_str() : "A friend");
        ctx.ui.text(buf, {640, card.y + 50}, 40, pal::kInk, Align::Center);
        ctx.ui.paragraph(
            kWarmWords[static_cast<std::size_t>(result_.levelIndex) % kWarmWords.size()],
            {card.x + 50, card.y + 106, card.w - 100, 60}, 22, pal::kSoil, Align::Center);
        // Stars land one by one with an elastic bounce.
        for (int k = 0; k < 3; ++k) {
            const float local =
                clampv((t_ - 0.6f - 0.35f * static_cast<float>(k)) / 0.5f, 0.0f, 1.0f);
            const Vec2 c{640 + static_cast<float>(k - 1) * 110,
                         card.y + 238 + (k == 1 ? -14.0f : 0.0f)};
            Ui::star(c, 44, fade(pal::kInk, 0.1f), fade(pal::kInk, 0.2f));
            if (k < result_.stars && local > 0.0f)
                Ui::star(c, 44 * ease::outElastic(local), pal::kFfene, pal::kInk,
                         (1 - local) * 2.0f);
        }
        // Food gathered, beside the stars (it is its own score, not a star).
        if (result_.foodTotal > 0 && t_ > 1.6f) {
            const float fa = clampv((t_ - 1.6f) / 0.4f, 0.0f, 1.0f);
            Art::drawTuber({640 + 205, card.y + 238}, t_, 1.1f * ease::outBack(fa));
            char food[32];
            std::snprintf(food, sizeof food, "%d/%d", result_.food, result_.foodTotal);
            ctx.ui.text(food, {640 + 205, card.y + 258}, 22,
                        fade(result_.food >= result_.foodTotal ? pal::kTeal : pal::kInk, fa),
                        Align::Center);
        }
        const int secs = static_cast<int>(result_.seconds);
        std::snprintf(buf, sizeof buf, "Time %d:%02d   -   Restarts %d", secs / 60, secs % 60,
                      result_.deaths);
        ctx.ui.text(buf, {640, card.y + 300}, 22, fade(pal::kInk, 0.8f), Align::Center);
        if (e.level) {
            std::snprintf(buf, sizeof buf, "Stars: finish  +  no restarts  +  under %d s",
                          static_cast<int>(e.level->parSeconds));
            ctx.ui.text(buf, {640, card.y + 330}, 16, fade(pal::kInk, 0.55f), Align::Center);
        }
        if (result_.newBest)
            ctx.ui.text("New best!", {640, card.y + 352}, 20, pal::kTeal, Align::Center);
        buttons_.draw(ctx.ui, clampv((t_ - 0.4f) * 2.0f, 0.0f, 1.0f));
    }
    [[nodiscard]] bool opaque() const override { return false; }
    [[nodiscard]] bool pausesBelow() const override { return false; } // let the hug play on

private:
    LevelResult result_;
    ButtonList buttons_;
    float t_ = 0.0f;
};

} // namespace

std::unique_ptr<Screen> makePauseScreen(AppContext& ctx) {
    return std::make_unique<PauseScreen>(ctx);
}
std::unique_ptr<Screen> makeSettingsScreen(AppContext& ctx) {
    return std::make_unique<SettingsScreen>(ctx);
}
std::unique_ptr<Screen> makeLevelCompleteScreen(AppContext& ctx) {
    return std::make_unique<LevelCompleteScreen>(ctx);
}

} // namespace alba
