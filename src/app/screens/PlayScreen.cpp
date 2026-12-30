// =============================================================================
//  app/screens/PlayScreen.cpp — playing a level.
//
//  Per fixed step:  controls → InputFrame → World::step → events →
//                   (sounds, haptics, particles, toasts) → renderer update.
//  Per frame:       draw the world interpolated by `alpha`, then the HUD
//                   and the touch controls on top.
// =============================================================================
#include "app/LevelLibrary.hpp"
#include "app/Options.hpp"
#include "app/screens/Common.hpp"
#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "game/Solutions.hpp"
#include "game/Story.hpp"
#include "game/World.hpp"
#include "platform/Art.hpp"
#include "platform/Audio.hpp"
#include "platform/Controls.hpp"
#include "platform/Gfx.hpp"
#include "platform/Input.hpp"
#include "platform/Ui.hpp"
#include "platform/WorldRenderer.hpp"

#include <raylib.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>

namespace lumbra {

using namespace gfx;

namespace {

class PlayScreen final : public Screen {
public:
    PlayScreen(AppContext& ctx, int index) : index_(index), renderer_(ctx.art, ctx.ui) {
        if (!ctx.audio.generated()) ctx.audio.generate(); // started directly with --level
        if (index_ < 0 || index_ >= ctx.levels.count() || !ctx.levels.at(index_).level) index_ = 0;
        ctx.currentLevel = index_;
        restart(ctx);
        ctx.audio.setMusicDuck(1.0f);
    }

    void update(AppContext& ctx, float dt, bool focused) override {
        time_ += dt;
        hintAge_ += dt;
        toastTime_ = std::max(0.0f, toastTime_ - dt);
        restartFade_ = std::max(0.0f, restartFade_ - dt * 2.5f);

        // Leaving the app (home button, phone call) pauses the game.
        if (focused && !IsWindowFocused() && !ctx.options.capturing() &&
            world_->status() == WorldStatus::Playing) {
            ctx.go(Push{ScreenId::Pause});
            return;
        }

        controls_.configure(ctx.touchUi(), level().hasPaint(), !level().fruits.empty());
        if (!focused) controls_.releaseAll();
        ControlState cs = focused ? controls_.update(ctx.input, paintMode_, dt) : ControlState{};

        if (cs.pausePressed && world_->status() == WorldStatus::Playing) {
            ctx.audio.play(Sfx::Click);
            ctx.go(Push{ScreenId::Pause});
            return;
        }
        if (cs.hintPressed) { // toggle the hint banner (skipping the chapter card)
            const float start = story::startsChapter(index_) && deaths_ == 0 ? kCardTime : 0.3f;
            const bool showing = hintAge_ >= start && hintAge_ < start + kHintDuration;
            hintAge_ = showing ? start + kHintDuration : start;
        }
        if (cs.restartPressed && world_->status() == WorldStatus::Playing) {
            restart(ctx);
            return;
        }
        if (cs.paintToggled && level().hasPaint()) {
            paintMode_ = !paintMode_;
            ctx.audio.play(Sfx::Click, 0.7f, paintMode_ ? 1.2f : 0.9f);
        }

        // ---- Build this step's input ---------------------------------------------
        InputFrame in;
        in.moveX = cs.moveX;
        in.jumpHeld = cs.jumpHeld;
        in.jumpPressed = cs.jumpPressed;
        in.feedPressed = cs.feedPressed;
        preview_.reset();
        const auto toWorld = [&](const Rect& v) {
            return Rect::fromCorners(renderer_.screenToWorld({v.x, v.y}),
                                     renderer_.screenToWorld({v.right(), v.bottom()}));
        };
        if (cs.paintDrag) {
            const PaintOutcome o = world_->tryPaint(toWorld(*cs.paintDrag), false);
            preview_ = PaintPreview{o.rect, o.accepted, o.cost, describe(o.reason)};
        }
        if (cs.paintFinished) {
            const Rect r = toWorld(*cs.paintFinished);
            const PaintOutcome o = world_->tryPaint(r, false);
            if (!o.accepted) showToast(describe(o.reason));
            in.paint = r;
        }
        if (pilot_) in = pilot_->next(*world_); // --autoplay: the verified solution plays

        // ---- Simulate -------------------------------------------------------------
        world_->step(in);
        renderer_.onEvents(*world_);
        handleEvents(ctx);
        renderer_.update(*world_, dt);

        // ---- Death and victory --------------------------------------------------------
        if (world_->status() == WorldStatus::Dead && world_->statusTime() > 0.9f) {
            ++deaths_;
            restart(ctx);
        } else if (world_->status() == WorldStatus::Won && !completed_ &&
                   world_->statusTime() > 1.4f) {
            completed_ = true;
            finishLevel(ctx);
        }
    }

    void prepare(AppContext& ctx, float alpha) override {
        renderer_.prepare(*world_, alpha, ctx.view);
    }

    void draw(AppContext& ctx, float alpha) override {
        renderer_.draw(*world_, alpha, ctx.view, preview_, paintMode_);
        UiScope ui(ctx.view);
        drawHud(ctx);
        controls_.draw(ctx.ui, paintMode_, world_->canFeed(), world_->player().fruit, time_);
        if (world_->status() == WorldStatus::Dead)
            DrawRectangle(
                0, 0, 1280, 720,
                fade(pal::kNight, clampv(world_->statusTime() / 0.9f, 0.0f, 1.0f) * 0.85f));
        if (restartFade_ > 0.0f)
            DrawRectangle(0, 0, 1280, 720, fade(pal::kNight, restartFade_ * 0.85f));
    }

private:
    static constexpr float kHintDuration = 7.0f;
    static constexpr float kCardTime = 2.6f; ///< chapter title card length

    [[nodiscard]] const Level& level() const { return world_->level(); }

    void restart(AppContext& ctx) {
        world_ = std::make_unique<World>(*ctx.levels.at(index_).level);
        renderer_.setLevel(*world_, ctx.view.scale);
        renderer_.setMood(story::moodForLevel(index_));
        paintMode_ = false;
        preview_.reset();
        completed_ = false;
        if (deaths_ > 0) restartFade_ = 1.0f;
        if (ctx.options.autoplay)
            if (auto s = script::solutionFor(ctx.levels.at(index_).file))
                pilot_.emplace(std::move(*s));
    }

    void showToast(std::string msg) {
        if (msg.empty()) return;
        toast_ = std::move(msg);
        toastTime_ = 2.2f;
    }

    void handleEvents(AppContext& ctx) {
        Audio& a = ctx.audio;
        auto& rng = renderer_.particles().rng();
        for (const auto& e : world_->events()) {
            switch (e.type) {
            case EventType::Jump:
                a.play(Sfx::Jump, 0.8f, rng.range(0.95f, 1.06f));
                ctx.haptic(12);
                break;
            case EventType::Land:
                a.play(Sfx::Land, clampv(e.strength / 900.0f, 0.3f, 1.0f), rng.range(0.9f, 1.1f));
                if (e.strength > 500.0f) ctx.haptic(18);
                break;
            case EventType::Footstep:
                a.play(Sfx::Step, 0.35f, rng.range(0.85f, 1.2f));
                break;
            case EventType::Paint:
                a.play(Sfx::Paint);
                ctx.haptic(10);
                break;
            case EventType::PaintRejected:
                a.play(Sfx::PaintFail, 0.6f);
                break;
            case EventType::Chomp:
                a.play(Sfx::Chomp, 0.7f, rng.range(0.85f, 1.15f));
                ctx.haptic(8);
                break;
            case EventType::BlockEaten:
                a.play(Sfx::Gulp);
                ctx.haptic(25);
                break;
            case EventType::FruitCollected:
                a.play(Sfx::Fruit);
                if (!toldFeed_) showToast("A ffene! Press FEED near Umbra");
                toldFeed_ = true;
                break;
            case EventType::Fed:
                a.play(Sfx::Sleep);
                ctx.haptic(20);
                showToast("Umbra is asleep - heavy and solid!");
                break;
            case EventType::FeedFailed:
                a.play(Sfx::PaintFail, 0.4f);
                showToast(world_->player().fruit == 0 ? "Find a ffene (jackfruit) first"
                                                      : "Get closer to Umbra");
                break;
            case EventType::Woke:
                a.play(Sfx::Wake);
                break;
            case EventType::Shrunk:
                a.play(Sfx::Shrink);
                for (const auto& h : world_->helpers())
                    if (h.hugTime > 1.0f) showToast("A hug from " + h.name + "! Umbra shrinks");
                break;
            case EventType::Grew:
                a.play(Sfx::Wake, 0.8f, 0.7f);
                ctx.haptic(30);
                break;
            case EventType::NeedFood:
                a.play(Sfx::Greet, 0.6f, 0.8f);
                break;
            case EventType::PlatePressed:
                a.play(Sfx::Plate);
                break;
            case EventType::PlateReleased:
                a.play(Sfx::Plate, 0.5f, 0.8f);
                break;
            case EventType::Hug:
                a.play(Sfx::Hug);
                ctx.haptic(40);
                break;
            case EventType::Death:
                a.play(Sfx::Hurt);
                ctx.haptic(60);
                break;
            case EventType::Full:
                a.play(Sfx::Full, 0.7f);
                if (!toldFull_ && !world_->blocks().empty())
                    showToast("Umbra is full - now it pushes paint away");
                toldFull_ = true;
                break;
            case EventType::Shove:
                a.play(Sfx::Shove, 0.5f, rng.range(0.9f, 1.1f));
                ctx.haptic(6);
                if (!toldShove_) showToast("Umbra is full - it pushes your paint away!");
                toldShove_ = true;
                break;
            case EventType::FoodCollected:
                a.play(Sfx::Tuber, 0.8f, rng.range(0.97f, 1.04f));
                ctx.haptic(10);
                if (!toldFood_ && !world_->colony().empty())
                    showToast("A tuber! Someone in the colony would love it");
                toldFood_ = true;
                break;
            case EventType::Shared:
                a.play(Sfx::Share);
                ctx.haptic(30);
                for (const auto& m : world_->colony())
                    if (m.cheer > 1.5f) {
                        char msg[96];
                        if (e.strength > 0.0f)
                            std::snprintf(msg, sizeof msg, "%s shares %.1f paint with you",
                                          m.name.c_str(), static_cast<double>(e.strength));
                        else
                            std::snprintf(msg, sizeof msg, "You shared a tuber with %s",
                                          m.name.c_str());
                        showToast(msg);
                    }
                break;
            case EventType::Greet:
                a.play(Sfx::Greet, 0.5f);
                break;
            }
        }
    }

    void finishLevel(AppContext& ctx) {
        LevelResult r;
        r.levelIndex = index_;
        r.seconds = world_->time();
        r.deaths = deaths_;
        r.stars = computeStars(deaths_, r.seconds, level().parSeconds);
        r.food = world_->player().foodGathered;
        r.foodTotal = world_->foodTotal();
        if (!ctx.options.autoplay) { // a robot's run should not unlock or score anything
            r.newBest =
                ctx.save.recordResult(index_, r.stars, r.seconds, ctx.levels.count(), r.food);
            ctx.persist();
        }
        ctx.lastResult = r;
        ctx.go(Push{ScreenId::LevelComplete, index_});
    }

    void drawHud(AppContext& ctx) {
        const Ui& ui = ctx.ui;
        char buf[128];
        // Level name pill
        std::snprintf(buf, sizeof buf, "%d  %s", index_ + 1, level().name.c_str());
        const Vec2 m = ui.measure(buf, 26);
        Ui::panel({20, 16, m.x + 36, 48}, fade(pal::kCream, 0.92f), 24, true);
        ui.text(buf, {38, 27}, 26, pal::kInk);
        float y = 74;
        // Ink meter (its full length grows when someone shares paint)
        if (level().hasPaint()) {
            const float cap = world_->inkCapacity();
            const float f = cap > 0.0f ? world_->inkLeft() / cap : 0.0f;
            Ui::panel({20, y, 250, 40}, fade(pal::kNight, 0.55f), 20, false);
            Ui::icon(Icon::Brush, {44, y + 20}, 26, pal::kCream);
            DrawRectangleRounded({66, y + 13, 150, 14}, 1.0f, 6, fade(pal::kNight, 0.6f));
            if (f > 0.0f)
                DrawRectangleRounded({66, y + 13, 150 * f, 14}, 1.0f, 6,
                                     f > 0.25f ? pal::kTeal : pal::kBad);
            std::snprintf(buf, sizeof buf, "%.1f", static_cast<double>(world_->inkLeft()));
            ui.text(buf, {226, y + 9}, 20, pal::kCream);
            y += 48;
        }
        // Fruit count
        if (!level().fruits.empty()) {
            Ui::panel({20, y, 110, 40}, fade(pal::kNight, 0.55f), 20, false);
            Ui::icon(Icon::Ffene, {46, y + 20}, 28, pal::kFfene);
            std::snprintf(buf, sizeof buf, "x %d", world_->player().fruit);
            ui.text(buf, {66, y + 9}, 22, pal::kCream);
            y += 48;
        }
        // Food: carried now, and gathered out of the level's total
        if (world_->foodTotal() > 0) {
            Ui::panel({20, y, 170, 40}, fade(pal::kNight, 0.55f), 20, false);
            Art::drawTuber({44, y + 20}, time_, 0.8f);
            std::snprintf(buf, sizeof buf, "%d/%d", world_->player().foodGathered,
                          world_->foodTotal());
            ui.text(buf, {68, y + 9}, 22, pal::kCream);
            if (world_->player().food > 0) { // what she is carrying, as little dots
                for (int i = 0; i < world_->player().food && i < 5; ++i)
                    DrawCircleV({130.0f + static_cast<float>(i) * 11.0f, y + 20}, 4.0f,
                                rgb(0xD06A86));
            }
            y += 48;
        }
        // Umbra status chip
        if (const auto& kz = world_->umbra()) {
            if (kz->state() == UmbraState::Drag)
                std::snprintf(buf, sizeof buf, "Umbra is pushing your paint");
            else if (kz->full() && !kz->asleep())
                std::snprintf(buf, sizeof buf, "Umbra is full  %ds",
                              static_cast<int>(std::ceil(kz->fullSecondsLeft())));
            else if (kz->asleep())
                std::snprintf(buf, sizeof buf, "Umbra sleeps  %ds",
                              static_cast<int>(std::ceil(kz->sleepSecondsLeft())));
            else
                buf[0] = '\0';
            if (buf[0]) {
                const Vec2 mm = ui.measure(buf, 20);
                Ui::panel({20, y, mm.x + 28, 36}, fade(rgb(0x2A1838), 0.8f), 18, false);
                ui.text(buf, {34, y + 8}, 20, rgb(0xE9E2FF));
            }
        }

        // Paint mode: a glowing frame and a reminder
        if (paintMode_) {
            const float p = 0.5f + 0.5f * std::sin(time_ * 4.0f);
            DrawRectangleLinesEx({4, 4, 1272, 712}, 5, fade(pal::kTeal, 0.45f + 0.3f * p));
            const char* tip = controls_.touchVisible()
                                  ? "Paint mode - drag on the burrow to paint a block"
                                  : "Paint mode - drag with the mouse to paint a block";
            ui.text(tip, {640, 86}, 22, pal::kCream, Align::Center, true);
            if (preview_) {
                if (preview_->valid)
                    std::snprintf(buf, sizeof buf, "ink %.1f", static_cast<double>(preview_->cost));
                else
                    std::snprintf(buf, sizeof buf, "%s", preview_->reason);
                ui.text(buf, {640, 116}, 22, preview_->valid ? pal::kGood : pal::kBad,
                        Align::Center, true);
            }
        }

        // Chapter card: a quiet title at the start of each chapter, then the hint.
        // (Slower pacing on purpose: the game lets the player breathe first.)
        const bool chapterStart = story::startsChapter(index_) && deaths_ == 0;
        if (chapterStart && hintAge_ < kCardTime) {
            const float a = std::min(clampv(hintAge_ / 0.6f, 0.0f, 1.0f),
                                     clampv((kCardTime - hintAge_) / 0.6f, 0.0f, 1.0f));
            const int c = story::chapterForLevel(index_);
            std::snprintf(buf, sizeof buf, "Chapter %d", c + 1);
            ui.text(buf, {640, 250}, 26, fade(pal::kDawn, a), Align::Center, true);
            ui.text(story::chapters()[static_cast<std::size_t>(c)].title, {640, 286}, 56,
                    fade(pal::kCream, a), Align::Center, true);
            Ui::kitengeBand({640 - 160, 360, 320, 10}, c, time_);
        }
        const float hintStart = chapterStart ? kCardTime : 0.3f;

        // Hint banner: slides down at the start, tucks away after a few seconds.
        const float show =
            ease::outCubic(clampv((hintAge_ - hintStart) / 0.5f, 0.0f, 1.0f)) *
            (1.0f -
             ease::inCubic(clampv((hintAge_ - hintStart - kHintDuration) / 0.5f, 0.0f, 1.0f)));
        if (show > 0.01f && !level().hint.empty()) {
            const float w = 640;
            const float h = controls_.touchVisible() ? 96.0f : 120.0f;
            const Rect r{640 - w * 0.5f, -h + (h + 22) * show, w, h};
            Ui::panel(r, fade(pal::kCream, 0.95f), 22, true);
            Ui::kitengeBand({r.x + 16, r.y + 8, r.w - 32, 8}, index_ % 5);
            ctx.ui.paragraph(level().hint, {r.x + 24, r.y + 24, r.w - 48, 60}, 22, pal::kInk,
                             Align::Center, 1.3f);
            if (!controls_.touchVisible())
                ui.text("Arrows move - Space jump - Q paint - E feed - R restart - P pause",
                        {640, r.y + 90}, 15, fade(pal::kInk, 0.7f), Align::Center);
        }
        // Toast
        if (toastTime_ > 0.0f) {
            const float a = std::min(1.0f, toastTime_ / 0.3f);
            const Vec2 tm = ui.measure(toast_.c_str(), 24);
            const Rect r{640 - tm.x * 0.5f - 22, 196, tm.x + 44,
                         46}; // under the banner, above the action
            Ui::panel(r, fade(pal::kNight, 0.8f * a), 23, false);
            ui.text(toast_.c_str(), {640, r.y + 11}, 24, fade(pal::kCream, a), Align::Center);
        }
        if (pilot_) {
            ui.text("AUTOPLAY - the verified solution", {640, 150}, 18, fade(pal::kCream, 0.8f),
                    Align::Center, true);
        }
    }

    int index_ = 0;
    std::unique_ptr<World> world_;
    WorldRenderer renderer_;
    Controls controls_;
    std::optional<script::Autopilot> pilot_;
    std::optional<PaintPreview> preview_;
    std::string toast_;
    float toastTime_ = 0.0f;
    float time_ = 0.0f;
    float hintAge_ = 0.0f;
    float restartFade_ = 0.0f;
    int deaths_ = 0;
    bool paintMode_ = false;
    bool completed_ = false;
    bool toldFeed_ = false;
    bool toldFull_ = false;
    bool toldShove_ = false;
    bool toldFood_ = false;
};

} // namespace

std::unique_ptr<Screen> makePlayScreen(AppContext& ctx, int levelIndex) {
    return std::make_unique<PlayScreen>(ctx, levelIndex);
}

} // namespace lumbra
