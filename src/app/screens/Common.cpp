// =============================================================================
//  app/screens/Common.cpp — pieces that several screens share: the factory that
//  makes a screen from its id, the logo and the dawn backdrop.
//
//  A FACTORY is a function that decides which class to create. Read after
//  Screen.hpp (stop 14).
// =============================================================================
#include "app/screens/Common.hpp"

#include "core/MathUtil.hpp"
#include "core/Rng.hpp"
#include "platform/Art.hpp"
#include "platform/Gfx.hpp"
#include "platform/Ui.hpp"

#include <cmath>

namespace lumbra {

using namespace gfx;

std::unique_ptr<Screen> makeScreen(ScreenId id, int arg, AppContext& ctx) {
    switch (id) {
    case ScreenId::Splash:
        return makeSplashScreen(ctx);
    case ScreenId::Title:
        return makeTitleScreen(ctx);
    case ScreenId::LevelSelect:
        return makeLevelSelectScreen(ctx);
    case ScreenId::Play:
        return makePlayScreen(ctx, arg);
    case ScreenId::Pause:
        return makePauseScreen(ctx);
    case ScreenId::Settings:
        return makeSettingsScreen(ctx);
    case ScreenId::LevelComplete:
        return makeLevelCompleteScreen(ctx);
    case ScreenId::Credits:
        return makeCreditsScreen(ctx);
    case ScreenId::Story:
        return makeStoryScreen(ctx, arg);
    case ScreenId::About:
        return makeAboutScreen(ctx);
    }
    return makeTitleScreen(ctx);
}

void dimBackground(float amount) {
    DrawRectangle(-10, -10, 1300, 740, fade(pal::kNight, amount));
}

void drawBananaPlant(Vec2 base, float height, float time, unsigned char shade) {
    const Color c{static_cast<unsigned char>(shade / 3), shade,
                  static_cast<unsigned char>(shade / 4), 255};
    // Pseudo-stem: a thick, slightly tapered trunk made of leaf sheaths.
    const float w = height * 0.09f;
    DrawTriangle({base.x - w, base.y}, {base.x + w, base.y}, {base.x + w * 0.6f, base.y - height},
                 mix(c, BLACK, 0.15f));
    DrawTriangle({base.x - w, base.y}, {base.x + w * 0.6f, base.y - height},
                 {base.x - w * 0.6f, base.y - height}, mix(c, BLACK, 0.15f));
    const Vec2 top{base.x, base.y - height};
    // Leaves fan out mostly sideways, long and drooping, one still unfurling upright.
    const float angles[] = {-0.25f, kPi + 0.25f, -0.75f, kPi + 0.7f, 0.1f};
    for (int i = 0; i < 5; ++i) {
        const float a = angles[i] + std::sin(time * 0.8f + static_cast<float>(i) * 1.3f) * 0.04f;
        Art::drawBananaLeaf(top, height * (1.05f - 0.1f * static_cast<float>(i / 2)), a, c);
    }
    DrawLineEx(rv(top), {top.x + 2, top.y - height * 0.35f}, w * 0.7f,
               mix(c, WHITE, 0.08f)); // new rolled leaf
}

void drawMenuBackdrop(const AppContext& ctx, float time, float scroll, bool showGround) {
    constexpr float kGround = 250.0f;
    // Dawn sky: deep indigo above, glowing orange at the horizon (lumbra = dawn).
    DrawRectangleGradientV(0, 0, 1280, static_cast<int>(kGround), rgb(0x2B1D4A), rgb(0xF28A4B));
    // The rising sun with a soft halo
    const Vec2 sun{900.0f, kGround - 30.0f + std::sin(time * 0.2f) * 4.0f};
    for (int i = 6; i > 0; --i)
        DrawCircleV(rv(sun), 40.0f + static_cast<float>(i) * 22.0f, fade(pal::kDawn, 0.06f));
    DrawCircleV(rv(sun), 46.0f, rgb(0xFFD58A));
    DrawCircleV(rv(sun), 40.0f, rgb(0xFFE7B0));
    // Far hills
    for (int i = 0; i < 9; ++i) {
        const float x = std::fmod(static_cast<float>(i) * 190.0f - scroll * 0.1f, 1710.0f) - 200.0f;
        ellipse({x, kGround + 10}, 170, 60, rgb(0x6B3A4A));
    }
    // Banana plants on the surface (parallax)
    for (int i = 0; i < 7; ++i) {
        float x = std::fmod(static_cast<float>(i) * 247.0f + hash01(i, 1) * 60.0f - scroll * 0.35f,
                            1730.0f);
        if (x < 0) x += 1730.0f;
        x -= 200.0f;
        drawBananaPlant({x, kGround + 4}, 60.0f + 45.0f * hash01(i, 2), time,
                        static_cast<unsigned char>(46 + 30 * hash01(i, 3)));
    }
    // Soil cross-section below the surface
    const Texture2D& wall = ctx.art.farWall();
    const float w = static_cast<float>(wall.width);
    float x = -std::fmod(scroll * 0.6f, w);
    for (; x < 1280; x += w)
        DrawTexturePro(wall, {0, 120, w, 600}, {x, kGround, w, 470}, {0, 0}, 0, WHITE);
    const Texture2D& roots = ctx.art.midLayer();
    x = -std::fmod(scroll * 0.8f, static_cast<float>(roots.width));
    for (; x < 1280; x += static_cast<float>(roots.width))
        DrawTexturePro(roots, {0, 0, static_cast<float>(roots.width), 300},
                       {x, kGround, static_cast<float>(roots.width), 300}, {0, 0}, 0,
                       fade(WHITE, 0.8f));
    if (showGround) {
        // Grass edge where the sky meets the murram
        DrawRectangle(0, static_cast<int>(kGround) - 4, 1280, 10, rgb(0x3E6B2A));
        for (int i = 0; i < 90; ++i) {
            float gx = std::fmod(static_cast<float>(i) * 14.3f - scroll * 0.6f, 1287.0f);
            if (gx < 0) gx += 1287.0f;
            const float h = 6.0f + 10.0f * hash01(i, 9);
            DrawTriangle({gx - 3, kGround}, {gx + 3, kGround},
                         {gx + std::sin(time + static_cast<float>(i)) * 2, kGround - h},
                         rgb(0x4F8A32));
        }
    }
    // Vignette
    const Texture2D& v = ctx.art.vignette();
    DrawTexturePro(v, {0, 0, static_cast<float>(v.width), static_cast<float>(v.height)},
                   {0, 0, 1280, 720}, {0, 0}, 0, WHITE);
}

void drawLogo(const AppContext& ctx, Vec2 c, float scale, float time) {
    const float bob = std::sin(time * 1.6f) * 4.0f;
    const float size = 150.0f * scale;
    ctx.ui.text("Lumbra", {c.x + 5, c.y + 8 + bob}, size, fade(pal::kNight, 0.55f), Align::Center);
    ctx.ui.text("Lumbra", {c.x, c.y + bob}, size, pal::kCream, Align::Center);
    Ui::kitengeBand({c.x - 170 * scale, c.y + size * 0.98f + bob, 340 * scale, 16 * scale}, 0,
                    time);
    ctx.ui.text("paint your way through", {c.x, c.y + size * 1.12f + bob}, 30 * scale, pal::kCream,
                Align::Center, true);
}

} // namespace lumbra
