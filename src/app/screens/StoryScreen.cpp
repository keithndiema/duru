// =============================================================================
//  app/screens/StoryScreen.cpp — the picture-book interludes between chapters.
//
//  Each panel is painted in code inside a framed "page", with a slow zoom
//  (the "Ken Burns" effect) and one short line of text fading in below it.
//  Tap (or Space/Enter) turns the page; panels also turn by themselves after
//  a while, so the story keeps a calm, steady pace. "Skip" jumps to the game.
//
//  The story content lives in game/Story.cpp; this file only knows how to
//  PAINT each Scene.
// =============================================================================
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

#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace alba {

using namespace gfx;
using story::Scene;

namespace {

constexpr float W = 1000.0f; // panel size (local coordinates)
constexpr float H = 470.0f;
constexpr float kFloor = 400.0f;

// ---- Small painting helpers (local panel coordinates) ---------------------------

/// Burrow interior: soil wall + floor, cold grey when warmth = 0, murram at 1.
void burrow(float warmth, float light) {
    const Color top = mix(rgb(0x2E3140), rgb(0x5A2618), warmth);
    const Color bottom = mix(rgb(0x1A1C26), rgb(0x2A100A), warmth);
    DrawRectangleGradientV(0, 0, static_cast<int>(W), static_cast<int>(H), top, bottom);
    for (int i = 0; i < 40; ++i) // pebbles in the wall
        DrawCircleV({W * hash01(i, 1), kFloor * hash01(i, 2)}, 2 + 4 * hash01(i, 3),
                    fade(mix(rgb(0x4A4E60), rgb(0x7A3A22), warmth), 0.5f));
    for (int i = 0; i < 9; ++i) { // hanging roots
        const float x = 60 + static_cast<float>(i) * 110 + 30 * hash01(i, 4);
        const float len = 40 + 90 * hash01(i, 5);
        DrawLineEx({x, 0}, {x + 8 * hash01(i, 6) - 4, len}, 4, fade(rgb(0x1E120C), 0.8f));
    }
    const Color soil = mix(rgb(0x55586A), pal::kSoil, warmth);
    DrawRectangle(0, static_cast<int>(kFloor), static_cast<int>(W), static_cast<int>(H - kFloor),
                  soil);
    DrawRectangle(0, static_cast<int>(kFloor), static_cast<int>(W), 8,
                  mix(rgb(0x707488), pal::kSoilLight, warmth));
    if (light < 1.0f)
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H),
                      fade(pal::kNight, (1 - light) * 0.8f));
}

/// A soft light pool (e.g. a shaft from above, or a far warm tunnel), drawn
/// additively with the radial-gradient texture: smooth, no banding rings.
void glow(const AppContext& ctx, Vec2 c, float r, Color col, float a) {
    const Texture2D& tex = ctx.art.light();
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(tex.height)},
                   {c.x - r, c.y - r, r * 2, r * 2}, {0, 0}, 0, fade(col, clampv(a, 0.0f, 1.0f)));
    EndBlendMode();
}

void block(const AppContext& ctx, Rect r, int pattern, int palette, bool glowing, float t) {
    if (glowing)
        glow(ctx, r.center(), std::max(r.w, r.h) * 1.4f, pal::kKitenge[palette][1],
             0.9f + 0.1f * std::sin(t * 3));
    DrawRectangleRounded(rr(r.expanded(3)), 0.12f, 4, pal::kInk);
    DrawTexturePro(ctx.art.kitenge(pattern, palette), {r.x, r.y, r.w, r.h}, rr(r), {0, 0}, 0,
                   WHITE);
    DrawRectangleRec({r.x, r.y, r.w, 5}, fade(WHITE, 0.28f));
}

CritterPose pose(float facing, float scale, float t) {
    CritterPose p;
    p.facing = facing;
    p.squashX = p.squashY = scale;
    p.blink = std::fmod(t + facing, 3.6f) < 0.12f ? 1.0f : 0.0f;
    return p;
}

void shadow(Vec2 c, float scale, int mood, float t, float lookX = 0.5f) {
    KizPose k;
    k.scale = scale;
    k.mood = mood;
    k.lookX = lookX;
    k.chew = std::fabs(std::sin(t * 9));
    k.sleepFraction = 1.0f;
    Art::drawKizikiza(c, k, t);
}

void sky(const AppContext& ctx, float horizon, float t) {
    DrawRectangleGradientV(0, 0, static_cast<int>(W), static_cast<int>(horizon), rgb(0x3B2A5C),
                           rgb(0xF59A55));
    const Vec2 sun{720, horizon + 6 - 8 * std::sin(t * 0.15f)};
    glow(ctx, sun, 260, pal::kDawn, 0.7f);
    DrawCircleV(rv(sun), 62, rgb(0xFFD58A));
    DrawCircleV(rv(sun), 54, rgb(0xFFE7B0));
}

// ---- The scenes ------------------------------------------------------------------
void paintScene(const AppContext& ctx, Scene scene, float t) {
    switch (scene) {
    case Scene::WakingHeavy: {
        burrow(0.2f, 0.75f);
        glow(ctx, {300, 40}, 260, rgb(0xA8B4D8), 0.5f);     // grey morning light from above
        ellipse({500, kFloor + 6}, 170, 34, rgb(0x6E5A3A)); // a nest of dry grass
        for (int i = 0; i < 26; ++i)
            DrawLineEx({340 + 12.0f * static_cast<float>(i), kFloor + 18},
                       {350 + 12.0f * static_cast<float>(i) + 10 * hash01(i, 9), kFloor - 8}, 2,
                       rgb(0x9A8458));
        CritterPose p = pose(1, 1.9f, t);
        p.squashX = 2.2f; // curled up: wider and lower
        p.squashY = 1.45f;
        p.blink = 1.0f; // eyes shut
        Art::drawNakato({500, kFloor + 2}, p, t);
        break;
    }
    case Scene::ShadowArrives: {
        burrow(0.15f, 0.7f);
        ellipse({420, kFloor + 6}, 170, 34, rgb(0x5E4A30));
        Art::drawNakato({400, kFloor}, pose(1, 1.9f, t), t);
        shadow({720, 230 + 8 * std::sin(t * 1.5f)}, 3.2f, 0, t, -0.8f); // looming, huge
        break;
    }
    case Scene::TakingTheBrush: {
        burrow(0.3f, 0.85f);
        glow(ctx, {960, 330}, 160, pal::kDawn, 0.8f); // Kato's warm burrow, far away
        CritterPose p = pose(1, 2.0f, t);
        p.brush = pal::kKitenge[0][0];
        Art::drawTether({390, kFloor - 40}, {230, 220}, t, 1.0f);
        shadow({230, 220 + 6 * std::sin(t * 2)}, 2.2f, 0, t, 0.7f);
        Art::drawNakato({420, kFloor}, p, t);
        break;
    }
    case Scene::EatenWork: {
        burrow(0.45f, 0.9f);
        block(ctx, {560, kFloor - 70, 140, 70}, 1, 1, false, t);
        block(ctx, {740, kFloor - 70, 70 * (0.6f + 0.4f * std::cos(t * 0.6f)), 70}, 0, 0, false, t);
        shadow({790, 270}, 1.9f, 2, t, -0.4f); // chomping
        CritterPose p = pose(1, 1.9f, t);
        p.brush = pal::kKitenge[2][0];
        Art::drawNakato({330, kFloor}, p, t);
        break;
    }
    case Scene::SweetRest: {
        burrow(0.6f, 0.95f);
        glow(ctx, {520, 330}, 200, pal::kFfene, 0.5f);
        Art::drawFfene({460, kFloor - 30}, t, 2.4f);
        shadow({660, kFloor - 30}, 1.8f, 3, t); // asleep after something sweet
        for (int i = 0; i < 3; ++i) {
            const float k = std::fmod(t * 0.4f + static_cast<float>(i) / 3.0f, 1.0f);
            ctx.ui.text("z", {700 + 40 * k, 300 - 120 * k}, 30 + 20 * k, fade(rgb(0xE9E2FF), 1 - k),
                        Align::Center);
        }
        CritterPose p = pose(1, 1.9f, t);
        p.squashX = 2.05f; // sitting down to rest: a little lower
        p.squashY = 1.7f;
        Art::drawNakato({280, kFloor}, p, t);
        break;
    }
    case Scene::PushedAway: {
        burrow(0.5f, 0.9f);
        // A thorny gap, Nakato on one side, and her block sliding away from her.
        DrawRectangle(520, static_cast<int>(kFloor), 300, static_cast<int>(H - kFloor),
                      rgb(0x2A100A));
        for (int i = 0; i < 9; ++i) {
            const float x = 530 + 32.0f * static_cast<float>(i);
            DrawTriangle({x, kFloor + 40}, {x + 16, kFloor + 40}, {x + 8, kFloor + 12},
                         pal::kThorn);
        }
        const float slide = std::fmod(t * 0.35f, 1.0f); // loops: pushed away, again and again
        const float bx = 420 + 330 * ease::outCubic(slide);
        block(ctx, {bx, kFloor - 36, 120, 36}, 1, 3, false, t);
        KizPose k;
        k.scale = 1.7f;
        k.mood = 4;
        k.full = true;
        k.lookX = -0.6f;
        Art::drawKizikiza({bx + 150, kFloor - 40}, k, t);
        CritterPose p = pose(1, 1.9f, t);
        p.brush = pal::kKitenge[3][0];
        p.expression = Expression::Sad;
        p.hug = 0.6f; // reaching after it
        Art::drawNakato({300, kFloor}, p, t);
        break;
    }
    case Scene::ColonyShares: {
        burrow(0.85f, 1.0f);
        // The colony's gathering place: two painted homes and everyone together.
        Art::drawColonyHome({250, kFloor}, 0);
        Art::drawColonyHome({760, kFloor}, 2);
        glow(ctx, {500, kFloor - 30}, 200, pal::kDawn, 0.45f);
        for (int i = 0; i < 3; ++i) { // a little fire in the middle
            const float f = std::sin(t * 7.0f + static_cast<float>(i) * 2.0f);
            DrawTriangle({480.0f + static_cast<float>(i) * 14.0f, kFloor - 4},
                         {494.0f + static_cast<float>(i) * 14.0f, kFloor - 4},
                         {487.0f + static_cast<float>(i) * 14.0f, kFloor - 30 - 8 * f}, pal::kDawn);
        }
        CritterPose j = pose(1, 1.7f, t);
        j.expression = Expression::Happy;
        Art::drawFriend({330, kFloor}, Friend::Jjajja, j, t);
        CritterPose o = pose(-1, 1.7f, t + 1);
        o.hug = 0.7f; // handing a tuber across
        o.expression = Expression::Happy;
        Art::drawFriend({680, kFloor}, Friend::Opio, o, t);
        CritterPose a = pose(1, 1.7f, t + 2);
        a.expression = Expression::Happy;
        Art::drawFriend({420, kFloor + 6}, Friend::Akello, a, t);
        CritterPose n = pose(-1, 1.8f, t + 3);
        n.hug = 0.7f;
        n.expression = Expression::Happy;
        Art::drawNakato({580, kFloor}, n, t);
        // The tuber passing from paw to paw, back and forth.
        const float pass = 0.5f + 0.5f * std::sin(t * 1.2f);
        Art::drawTuber({555 + 70 * pass, kFloor - 75 - 20 * std::sin(pass * kPi)}, t, 1.4f);
        shadow({820, 140 + 6 * std::sin(t * 1.4f)}, 1.1f, 0, t, -0.7f); // further off now
        break;
    }
    case Scene::FriendWaves: {
        burrow(0.8f, 1.0f);
        glow(ctx, {780, 300}, 220, pal::kDawn, 0.5f);
        CritterPose m = pose(-1, 2.0f, t);
        m.hug = 0.45f + 0.35f * std::sin(t * 5); // waving
        Art::drawFriend({780, kFloor}, Friend::Mukisa, m, t);
        Art::drawTether({300, kFloor - 40}, {170, 250}, t, 0.8f);
        shadow({170, 250}, 1.5f, 0, t, 0.6f);
        Art::drawNakato({320, kFloor}, pose(1, 2.0f, t), t);
        break;
    }
    case Scene::HugShrinks: {
        burrow(0.9f, 1.0f);
        glow(ctx, {500, 300}, 240, pal::kDawnPink, 0.6f);
        CritterPose a = pose(1, 2.1f, t);
        a.hug = 1.0f;
        CritterPose b = pose(-1, 2.1f, t);
        b.hug = 1.0f;
        Art::drawNakato({450, kFloor}, a, t);
        Art::drawFriend({560, kFloor}, Friend::Mukisa, b, t);
        for (int i = 0; i < 4; ++i) {
            const float k = std::fmod(t * 0.3f + static_cast<float>(i) * 0.25f, 1.0f);
            Ui::icon(Icon::Heart, {470 + 60.0f * static_cast<float>(i) - 60, 230 - 150 * k}, 30,
                     fade(pal::kDawnPink, 1 - k));
        }
        shadow({220, 300 + 5 * std::sin(t * 2)}, 0.8f, 0, t, 0.8f); // small now
        break;
    }
    case Scene::DeepDark: {
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), rgb(0x0C080E));
        glow(ctx, {480, 360}, 150, rgb(0xB89070), 0.55f);
        block(ctx, {560, kFloor - 48, 96, 48}, 2, 2, true, t);
        Art::drawNakato({460, kFloor}, pose(1, 1.8f, t), t);
        break;
    }
    case Scene::GlowingPath: {
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), rgb(0x0C080E));
        glow(ctx, {940, 30}, 220, pal::kDawn, 0.6f); // the way out, far above
        for (int i = 0; i < 5; ++i)
            block(ctx,
                  {260 + 140.0f * static_cast<float>(i),
                   kFloor - 50 - 62.0f * static_cast<float>(i), 110, 40},
                  i % 3, (i * 2) % 5, true, t + static_cast<float>(i));
        Art::drawNakato({200, kFloor}, pose(1, 1.8f, t), t);
        break;
    }
    case Scene::DawnTogether: {
        sky(ctx, 300, t);
        for (int i = 0; i < 5; ++i)
            drawBananaPlant({60 + 220.0f * static_cast<float>(i), 312}, 90 + 30 * hash01(i, 7), t,
                            42);
        DrawRectangle(0, 300, static_cast<int>(W), static_cast<int>(H - 300), rgb(0x3E6B2A));
        DrawRectangle(0, 300, static_cast<int>(W), 6, rgb(0x5E9A3A));
        const float y = 430;
        Art::drawFriend({170, y}, Friend::Wanjala, pose(1, 1.6f, t), t);
        Art::drawFriend({300, y}, Friend::Apio, pose(1, 1.6f, t + 1), t);
        Art::drawNakato({450, y}, pose(1, 1.7f, t + 2), t);
        Art::drawFriend({600, y}, Friend::Kato, pose(-1, 1.6f, t + 3), t);
        Art::drawFriend({740, y}, Friend::Mukisa, pose(-1, 1.6f, t + 4), t);
        Art::drawFriend({860, y}, Friend::Jjajja, pose(-1, 1.5f, t + 5), t);
        Art::drawFriend({920, y + 4}, Friend::Akello, pose(-1, 1.5f, t + 6), t);
        Art::drawFriend({60, y}, Friend::Opio, pose(1, 1.5f, t + 7), t);
        shadow({380, y - 40}, 0.6f, 0, t, 0.5f); // still there, but small
        break;
    }
    case Scene::StillHere: {
        sky(ctx, 330, t);
        DrawRectangle(0, 330, static_cast<int>(W), static_cast<int>(H - 330), rgb(0x3E6B2A));
        DrawRectangle(0, 330, static_cast<int>(W), 6, rgb(0x5E9A3A));
        CritterPose p = pose(1, 2.4f, t);
        p.squashX = 2.55f; // sitting, looking at the sun
        p.squashY = 2.15f;
        Art::drawNakato({430, 440}, p, t);
        KizPose k;
        k.scale = 0.75f;
        k.lookX = 1.0f;
        Art::drawKizikiza({300, 400 + 3 * std::sin(t * 1.5f)}, k, t);
        break;
    }
    case Scene::TwinsPainting: {
        burrow(0.95f, 1.0f);
        glow(ctx, {500, 200}, 300, pal::kDawn, 0.45f);
        for (int i = 0; i < 4; ++i) // the mural they are working on
            block(ctx,
                  {290 + 110.0f * static_cast<float>(i), 150 + 14.0f * static_cast<float>(i % 2),
                   96, 96},
                  i % 3, i % 5, false, t);
        CritterPose n = pose(1, 1.9f, t);
        n.brush = pal::kKitenge[0][0];
        n.expression = Expression::Happy;
        n.hug = 0.35f + 0.25f * std::sin(t * 4); // brush strokes
        Art::drawNakato({330, kFloor}, n, t);
        CritterPose k = pose(-1, 1.9f, t + 1);
        k.expression = Expression::Happy;
        k.hug = 0.35f + 0.25f * std::sin(t * 4 + 2);
        Art::drawFriend({680, kFloor}, Friend::Kato, k, t);
        break;
    }
    case Scene::SmallShadow: {
        burrow(0.22f, 0.78f);
        glow(ctx, {300, 40}, 260, rgb(0xA8B4D8), 0.45f);
        ellipse({430, kFloor + 6}, 170, 34, rgb(0x6E5A3A));
        CritterPose p = pose(1, 1.9f, t);
        p.squashX = 2.05f; // sitting up in the nest
        p.squashY = 1.7f;
        Art::drawNakato({420, kFloor}, p, t);
        shadow({660, kFloor - 26 + 4 * std::sin(t * 2)}, 0.7f, 0, t,
               -0.9f); // small, looking up at her
        break;
    }
    case Scene::SayingFine: {
        burrow(0.28f, 0.8f);
        glow(ctx, {860, 300}, 200, pal::kDawn, 0.6f); // Kato's lamplight at the door
        const float grow = ease::outCubic(clampv((std::fmod(t, 7.0f) - 1.2f) / 2.5f, 0.0f, 1.0f));
        shadow({250, 300 - 70 * grow}, 0.8f + 2.0f * grow, 0, t, 0.7f); // grows behind her back
        CritterPose n = pose(1, 1.9f, t);
        n.expression = Expression::Happy; // a brave face
        Art::drawNakato({440, kFloor}, n, t);
        CritterPose k = pose(-1, 1.9f, t + 1);
        k.expression = Expression::Surprised;
        Art::drawFriend({760, kFloor}, Friend::Kato, k, t);
        break;
    }
    case Scene::WrongWords: {
        burrow(0.5f, 0.88f);
        shadow({200, 230 + 6 * std::sin(t * 1.4f)}, 2.3f, 0, t, 0.6f);
        CritterPose n = pose(-1, 1.9f, t); // turned away
        n.expression = Expression::Sad;
        Art::drawNakato({400, kFloor}, n, t);
        CritterPose k = pose(-1, 1.9f, t + 1);
        k.expression = Expression::Happy;
        k.hug = 0.8f;
        Art::drawFriend({680, kFloor - 34 * std::fabs(std::sin(t * 4))}, Friend::Kato, k, t);
        break;
    }
    case Scene::SittingTogether: {
        burrow(0.65f, 0.92f);
        glow(ctx, {500, 340}, 230, pal::kDawn, 0.45f);
        CritterPose n = pose(1, 1.9f, t);
        n.squashX = 2.05f; // both sitting low, shoulder to shoulder
        n.squashY = 1.65f;
        Art::drawNakato({430, kFloor}, n, t);
        CritterPose k = pose(1, 1.9f, t + 1);
        k.squashX = 2.05f;
        k.squashY = 1.65f;
        Art::drawFriend({580, kFloor}, Friend::Kato, k, t);
        shadow({210, 300 + 4 * std::sin(t * 1.2f)}, 1.5f, 0, t, 0.6f);
        break;
    }
    case Scene::JjajjasShadow: {
        burrow(0.85f, 1.0f);
        Art::drawColonyHome({780, kFloor}, 1);
        glow(ctx, {600, kFloor - 40}, 220, pal::kDawn, 0.5f);
        CritterPose j = pose(-1, 1.9f, t);
        j.expression = Expression::Happy;
        Art::drawFriend({590, kFloor}, Friend::Jjajja, j, t);
        shadow({700, kFloor - 22 + 2 * std::sin(t * 1.1f)}, 0.5f, 3, t); // old, small and dozing
        CritterPose n = pose(1, 1.9f, t + 1);
        n.expression = Expression::Surprised;
        Art::drawNakato({380, kFloor}, n, t);
        shadow({190, 280 + 5 * std::sin(t * 1.5f)}, 1.35f, 0, t, 0.9f); // hers peers over at it
        break;
    }
    case Scene::NamingIt: {
        burrow(0.75f, 0.7f); // night
        glow(ctx, {500, kFloor - 30}, 260, pal::kDawn, 0.75f);
        for (int i = 0; i < 3; ++i) { // the colony's fire
            const float f = std::sin(t * 7.0f + static_cast<float>(i) * 2.0f);
            const float x = 470.0f + static_cast<float>(i) * 20.0f;
            DrawTriangle({x, kFloor - 2}, {x + 22, kFloor - 2}, {x + 11, kFloor - 44 - 10 * f},
                         i == 1 ? pal::kFfene : pal::kDawn);
        }
        Art::drawFriend({640, kFloor}, Friend::Jjajja, pose(-1, 1.6f, t), t);
        Art::drawFriend({770, kFloor}, Friend::Mukisa, pose(-1, 1.6f, t + 1), t);
        Art::drawFriend({880, kFloor + 4}, Friend::Akello, pose(-1, 1.6f, t + 2), t);
        CritterPose n = pose(1, 1.8f, t + 3);
        n.expression = Expression::Determined;
        Art::drawNakato({360, kFloor}, n, t);
        shadow({190, 270 + 5 * std::sin(t * 1.3f)}, 1.3f, 0, t, 0.9f);
        break;
    }
    case Scene::KatoAlone: {
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), rgb(0x0C080E));
        glow(ctx, {520, 340}, 230, rgb(0x8A93B8), 0.6f);
        shadow({690, 270 + 6 * std::sin(t * 1.2f)}, 1.9f, 0, t, -0.8f); // a shadow of his own
        CritterPose k = pose(-1, 1.9f, t);
        k.expression = Expression::Sad;
        k.squashX = 2.05f;
        k.squashY = 1.6f;
        Art::drawFriend({500, kFloor}, Friend::Kato, k, t);
        break;
    }
    case Scene::TwoShadows: {
        burrow(0.8f, 0.85f);
        glow(ctx, {500, 340}, 260, pal::kDawnPink, 0.55f);
        shadow({220, 320 + 4 * std::sin(t * 1.5f)}, 0.75f, 0, t, 0.8f);
        shadow({790, 320 + 4 * std::sin(t * 1.5f + 2)}, 0.95f, 0, t, -0.8f);
        CritterPose n = pose(1, 1.95f, t);
        n.squashX = 2.1f;
        n.squashY = 1.7f;
        n.hug = 0.8f; // an arm around him
        Art::drawNakato({440, kFloor}, n, t);
        CritterPose k = pose(-1, 1.95f, t + 1);
        k.squashX = 2.1f;
        k.squashY = 1.7f;
        k.expression = Expression::Sad;
        Art::drawFriend({560, kFloor}, Friend::Kato, k, t);
        break;
    }
    case Scene::PaintingAgain: {
        burrow(1.0f, 1.0f);
        glow(ctx, {560, 200}, 320, pal::kDawn, 0.55f);
        const int shown = 1 + static_cast<int>(std::fmod(t * 0.9f, 5.0f)); // the wall fills up
        for (int i = 0; i < std::min(shown, 5); ++i)
            block(ctx,
                  {330 + 110.0f * static_cast<float>(i), 150 + 14.0f * static_cast<float>(i % 2),
                   96, 96},
                  (i + 1) % 3, i % 5, true, t + static_cast<float>(i));
        CritterPose n = pose(1, 2.0f, t);
        n.brush = pal::kKitenge[1][0];
        n.expression = Expression::Happy;
        n.hug = 0.35f + 0.25f * std::sin(t * 4);
        Art::drawNakato({430, kFloor}, n, t);
        shadow({250, kFloor - 28 + 3 * std::sin(t * 1.5f)}, 0.6f, 0, t, 0.9f); // watching
        break;
    }
    }
}

// ---- The screen ---------------------------------------------------------------------
constexpr int kSkip = 1;
constexpr float kAutoTurn = 7.0f; ///< a page turns by itself after this long

class StoryScreen final : public Screen {
public:
    StoryScreen(AppContext& ctx, int interlude) : interlude_(interlude) {
        if (!ctx.audio.generated()) ctx.audio.generate();
        ctx.audio.setMusicDuck(0.75f); // softer music while the story is told
        buttons_.add(kSkip, {1104, 24, 150, 52}, "Skip", Icon::Next, ButtonStyle::Ghost);
        // Remember it was seen (stories play automatically only the first time).
        if (interlude_ >= 0 && interlude_ < 31) {
            ctx.save.storySeen |= 1 << interlude_;
            ctx.persist();
        }
        if (ctx.options.capturing()) autoTurn_ = 4.0f; // screenshots step through quickly
    }

    void update(AppContext& ctx, float dt, bool focused) override {
        t_ += dt;
        pageTime_ += dt;
        if (!focused || leaving_) return;
        const bool next = ctx.input.anyPressed() || ctx.input.keyPressed(KEY_SPACE) ||
                          ctx.input.keyPressed(KEY_ENTER) || ctx.input.keyPressed(KEY_RIGHT);
        if (auto id = buttons_.update(ctx.input, dt, &ctx.audio);
            (id && *id == kSkip) || ctx.input.backPressed()) {
            finish(ctx);
            return;
        }
        if ((next && pageTime_ > 0.8f) || pageTime_ > autoTurn_) turnPage(ctx);
    }

    void draw(AppContext& ctx, float) override {
        UiScope ui(ctx.view);
        DrawRectangleGradientV(0, 0, 1280, 720, rgb(0x1E1218), rgb(0x0E0A0C));
        // Chapter heading
        char buf[64];
        if (interlude_ == story::kEpilogue)
            std::snprintf(buf, sizeof buf, "Epilogue");
        else
            std::snprintf(buf, sizeof buf, "Chapter %d", interlude_ + 1);
        ctx.ui.text(buf, {640, 22}, 22, fade(pal::kDawn, 0.9f), Align::Center);
        const char* title = interlude_ == story::kEpilogue
                                ? "Dawn"
                                : story::chapters()[static_cast<std::size_t>(interlude_)].title;
        ctx.ui.text(title, {640, 48}, 34, pal::kCream, Align::Center);

        // The page: fades in, then slowly zooms (Ken Burns).
        const float in = ease::outCubic(clampv(pageTime_ / 0.9f, 0.0f, 1.0f));
        const Rect frame{140, 104, W, H};
        Ui::panel(frame.expanded(14), fade(pal::kCream, in), 18, true);
        ctx.clip(frame);
        rlPushMatrix();
        const float zoom = 1.0f + 0.05f * clampv(pageTime_ / kAutoTurn, 0.0f, 1.0f);
        rlTranslatef(frame.x + W * 0.5f, frame.y + H * 0.5f, 0);
        rlScalef(zoom, zoom, 1);
        rlTranslatef(-W * 0.5f, -H * 0.5f, 0);
        paintScene(ctx, story::panel(interlude_, page_).scene, t_);
        rlPopMatrix();
        DrawRectangle(0, 0, 1280, 720, fade(rgb(0x0E0A0C), 1.0f - in)); // fade the picture in
        ctx.unclip();

        // Caption, fading in after the picture.
        const float ca = clampv((pageTime_ - 0.6f) / 0.8f, 0.0f, 1.0f);
        ctx.ui.paragraph(story::panel(interlude_, page_).caption, {100, 602, 1080, 60}, 30,
                         fade(pal::kCream, ca), Align::Center);

        // Page dots
        const int n = story::panelCount(interlude_);
        for (int i = 0; i < n; ++i)
            DrawCircleV(
                {640 + (static_cast<float>(i) - (static_cast<float>(n) - 1) * 0.5f) * 26, 700},
                i == page_ ? 7.0f : 5.0f, fade(pal::kCream, i == page_ ? 0.9f : 0.35f));
        buttons_.draw(ctx.ui);
    }

private:
    void turnPage(AppContext& ctx) {
        if (page_ + 1 < story::panelCount(interlude_)) {
            ++page_;
            pageTime_ = 0.0f;
            ctx.audio.play(Sfx::Click, 0.5f, 0.8f);
        } else {
            finish(ctx);
        }
    }
    void finish(AppContext& ctx) {
        leaving_ = true;
        ctx.audio.setMusicDuck(1.0f);
        if (interlude_ == story::kEpilogue) {
            ctx.go(Goto{ScreenId::Credits});
        } else {
            const int c = clampv(interlude_, 0, story::kChapterCount - 1);
            ctx.go(Goto{ScreenId::Play, story::chapters()[static_cast<std::size_t>(c)].firstLevel});
        }
    }

    int interlude_;
    int page_ = 0;
    float t_ = 0.0f;
    float pageTime_ = 0.0f;
    float autoTurn_ = kAutoTurn;
    bool leaving_ = false;
    ButtonList buttons_;
};

} // namespace

std::unique_ptr<Screen> makeStoryScreen(AppContext& ctx, int interlude) {
    return std::make_unique<StoryScreen>(ctx, interlude);
}

Command startLevel(const AppContext& ctx, int levelIndex) {
    if (story::startsChapter(levelIndex)) {
        const int c = story::chapterForLevel(levelIndex);
        if ((ctx.save.storySeen & (1 << c)) == 0) return Goto{ScreenId::Story, c};
    }
    return Goto{ScreenId::Play, levelIndex};
}

} // namespace alba
