// =============================================================================
//  app/screens/TextScreens.cpp — Credits and "About Alba".
// =============================================================================
#include "app/screens/Common.hpp"
#include "core/Easing.hpp"
#include "core/MathUtil.hpp"
#include "platform/Art.hpp"
#include "platform/Audio.hpp"
#include "platform/Gfx.hpp"
#include "platform/Input.hpp"
#include "platform/Ui.hpp"

#include <cmath>
#include <string>

namespace alba {

using namespace gfx;

namespace {

constexpr int kBackButton = 1;

/// A page of text on a cream card, optionally scrolling, with a back button.
class TextPage : public Screen {
public:
    TextPage(std::string title, std::string body, bool scrolls)
        : title_(std::move(title)), body_(std::move(body)), scrolls_(scrolls) {
        buttons_.add(kBackButton, {36, 30, 64, 64}, "", Icon::Back, ButtonStyle::Round);
    }
    void update(AppContext& ctx, float dt, bool focused) override {
        t_ += dt;
        if (!focused) return;
        // Drag (or arrow keys) to scroll manually; otherwise it drifts slowly.
        for (const auto& p : ctx.input.pointers())
            if (p.id >= 0 && p.down && !p.pressed) {
                const float dy = p.pos.y - lastY_;
                if (lastY_ > -1000.0f) scroll_ -= dy;
                lastY_ = p.pos.y;
                held_ = 2.0f;
            }
        bool anyDown = false;
        for (const auto& p : ctx.input.pointers())
            anyDown = anyDown || (p.id >= 0 && p.down);
        if (!anyDown) lastY_ = -10000.0f;
        if (ctx.input.keyDown(KEY_DOWN)) scroll_ += 300 * dt;
        if (ctx.input.keyDown(KEY_UP)) scroll_ -= 300 * dt;
        held_ = std::max(0.0f, held_ - dt);
        if (scrolls_ && held_ <= 0.0f) scroll_ += 28.0f * dt;
        scroll_ = clampv(scroll_, 0.0f, std::max(0.0f, contentH_ - 380.0f));
        if (ctx.input.backPressed() || buttons_.update(ctx.input, dt, &ctx.audio)) {
            ctx.audio.play(Sfx::Back);
            ctx.go(Goto{ScreenId::Title});
        }
    }
    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        drawMenuBackdrop(ctx, t_, t_ * 10.0f);
        dimBackground(0.25f);
        const Rect card{190, 110, 900, 560};
        Ui::panel(card, fade(pal::kCream, 0.97f), 30, true);
        Ui::kitengeBand({card.x + 24, card.y + 18, card.w - 48, 14}, 3, t_ * 0.3f);
        ctx.ui.text(title_.c_str(), {640, 34}, 52, pal::kCream, Align::Center, true);
        const Rect textBox{card.x + 40, card.y + 44, card.w - 80, card.h - 64};
        ctx.clip(textBox);
        contentH_ =
            ctx.ui.paragraph(body_, {textBox.x + 20, textBox.y + 6 - scroll_, textBox.w - 40, 2000},
                             22, pal::kInk, Align::Center);
        ctx.unclip();
        buttons_.draw(ctx.ui);
        drawExtras(ctx, card);
    }

protected:
    virtual void drawExtras(AppContext&, const Rect&) {}
    float t_ = 0.0f;

private:
    std::string title_;
    std::string body_;
    bool scrolls_;
    ButtonList buttons_;
    float scroll_ = 0.0f;
    float contentH_ = 0.0f;
    float held_ = 0.0f;
    float lastY_ = -10000.0f;
};

const char* const kCredits =
    "ALBA\n"
    "a puzzle-platformer about keeping your omwoyo up\n\n"
    "An open project for anyone learning C++\n\n"
    "Characters\nNakato, her twin brother Kato, Mukisa, Apio, Wanjala,\n"
    "Jjajja, Opio and Akello of the colony, and Kizikiza\n\n"
    "Built with\nC++17, raylib 5.5 (zlib licence), CMake, doctest\n\n"
    "Font\nComfortaa by Johan Aakerlund (SIL Open Font License 1.1)\n\n"
    "Art and sound\nAll drawn and synthesised in code. No image or audio files.\n"
    "Music inspired by the tones of the adungu (Ugandan harp).\n"
    "Colony sounds inspired by the balafon (West African xylophone).\n"
    "The colony's painted homes borrow from West African earth architecture: "
    "the painted walls of Tiebele and the wooden beams of Sahelian mud-brick buildings.\n\n"
    "Inspiration\nDuru, by Twisted Ramble Games, inspired the idea of a companion shadow. "
    "Alba is not affiliated with Duru or its makers; Alba's characters, art, levels, "
    "story and code are its own.\n\n"
    "Development assistance\nAI pair-programming with Claude (Anthropic) as a coding mentor\n\n"
    "Thank you for playing.\nWebale nnyo!";

const char* const kAbout =
    "Nakato carries a brush and a shadow. Kizikiza follows her everywhere. "
    "It eats what she makes, and when it is full, it pushes her work out of reach.\n\n"
    "Many people carry a shadow like this: sadness that sticks around, worry "
    "that will not sleep, tiredness that feels heavy. It is common, it is not "
    "your fault, and it is not forever.\n\n"
    "In Alba, the shadow never wins by fighting it. Nakato finds sweet ffene, "
    "rests, shares food with the colony, and visits friends. A hug makes the shadow smaller. "
    "Even a sleeping shadow can become a step to stand on.\n\n"
    "If you are struggling, talk to someone you trust: a friend, a family "
    "member, a teacher, or your university counselling service. "
    "If you feel unsafe, contact a doctor or local emergency services right away.\n\n"
    "And check on your friends. Your kindness is someone's dawn.\n\n"
    "Omwoyo gwo gwa muwendo. Your spirit is precious.";

class AboutScreen final : public TextPage {
public:
    AboutScreen() : TextPage("About Alba", kAbout, false) {}

protected:
    void drawExtras(AppContext&, const Rect& card) override {
        // A small hug scene in the corner: Nakato and Kato together.
        CritterPose a;
        a.hug = 0.8f + 0.2f * std::sin(t_ * 2.0f);
        CritterPose b = a;
        b.facing = -1.0f;
        // Drawn in the margin to the right of the card.
        const float x = card.right() + 95;
        const float y = card.bottom() - 10;
        a.squashX = a.squashY = b.squashX = b.squashY = 1.3f;
        Art::drawNakato({x - 40, y}, a, t_);
        Art::drawFriend({x + 40, y}, Friend::Kato, b, t_);
        Ui::icon(Icon::Heart, {x, y - 100 + std::sin(t_ * 3) * 5}, 34, pal::kDawnPink);
    }
};

} // namespace

std::unique_ptr<Screen> makeCreditsScreen(AppContext&) {
    return std::make_unique<TextPage>("Credits", kCredits, true);
}
std::unique_ptr<Screen> makeAboutScreen(AppContext&) {
    return std::make_unique<AboutScreen>();
}

} // namespace alba
