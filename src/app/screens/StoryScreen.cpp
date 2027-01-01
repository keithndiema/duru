// =============================================================================
//  app/screens/StoryScreen.cpp — the picture-book interludes between acts.
//
//  Each panel is painted in code inside a framed "page", with a slow zoom
//  (the "Ken Burns" effect). There are no words: the pictures must carry it.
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

namespace lumbra {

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
    UmbraPose k;
    k.scale = scale;
    k.mood = mood;
    k.lookX = lookX;
    k.chew = std::fabs(std::sin(t * 9));
    k.sleepFraction = 0.0f; // no countdown ring in the pictures
    Art::drawUmbra(c, k, t);
}

void sky(const AppContext& ctx, float horizon, float t) {
    DrawRectangleGradientV(0, 0, static_cast<int>(W), static_cast<int>(horizon), rgb(0x3B2A5C),
                           rgb(0xF59A55));
    const Vec2 sun{720, horizon + 6 - 8 * std::sin(t * 0.15f)};
    glow(ctx, sun, 260, pal::kDawn, 0.7f);
    DrawCircleV(rv(sun), 62, rgb(0xFFD58A));
    DrawCircleV(rv(sun), 54, rgb(0xFFE7B0));
}

// Who stands where: small wrappers so each scene below reads like a stage plan.
CritterPose feeling(float facing, float scale, float t, Expression e) {
    CritterPose p = pose(facing, scale, t);
    p.expression = e;
    return p;
}
void kato(float x, float facing, float scale, float t, Expression e, int brush = -1,
          float floor = kFloor) {
    CritterPose p = feeling(facing, scale, t, e);
    if (brush >= 0) p.brush = pal::kKitenge[brush % 5][0];
    Art::drawKato({x, floor}, p, t);
}
void friendAt(Friend who, float x, float facing, float scale, float t, Expression e,
              float floor = kFloor) {
    Art::drawFriend({x, floor}, who, feeling(facing, scale, t + x, e), t + x);
}
void basket(float x, float y, float size, int food, float t) {
    for (int i = 0; i < food; ++i) // the food peeps out of the top
        Art::drawTuber({x + (static_cast<float>(i % 4) - 1.5f) * 17.0f * size,
                        y - 46 * size - static_cast<float>(i / 4) * 12.0f * size},
                       t * 0.2f, 1.1f * size);
    for (int i = 0; i < 10; ++i) {
        const float half = (40.0f - 1.4f * static_cast<float>(i)) * size;
        const float yy = y - 44 * size + static_cast<float>(i) * 4.6f * size;
        DrawLineEx({x - half, yy}, {x + half, yy}, 5.4f * size,
                   i == 0 || i % 3 == 0 ? rgb(0x8A6A32) : rgb(0xC9A15A));
    }
}
/// A thought: cloud puffs around `c`, and a trail of smaller ones down to `from`.
void thought(Vec2 c, float w, float h, Vec2 from) {
    for (int pass = 0; pass < 2; ++pass) {
        const float grow = pass == 0 ? 5.0f : 0.0f;
        const Color col = pass == 0 ? rgb(0x15121C) : rgb(0x4A4658);
        for (int i = 0; i < 14; ++i) {
            const float ang = static_cast<float>(i) / 14.0f * kTau;
            ellipse({c.x + std::cos(ang) * w * 0.42f, c.y + std::sin(ang) * h * 0.36f},
                    w * 0.17f + grow, h * 0.22f + grow, col);
        }
        ellipse(c, w * 0.45f + grow, h * 0.42f + grow, col);
        for (int i = 1; i <= 3; ++i)
            DrawCircleV(rv(lerp(c + Vec2{0, h * 0.5f}, from, static_cast<float>(i) * 0.27f)),
                        16.0f - 3.5f * static_cast<float>(i) + grow * 0.6f, col);
    }
}
/// The hillside outside: green terraces with matooke, and the food store.
void hillside(const AppContext& ctx, float t, bool sunrise) {
    if (sunrise) {
        sky(ctx, 270, t);
    } else {
        DrawRectangleGradientV(0, 0, static_cast<int>(W), 300, rgb(0x7FB9D6), rgb(0xE8E3B8));
        glow(ctx, {180, 90}, 190, rgb(0xFFF0B0), 0.28f);
        DrawCircleV({180, 90}, 44, rgb(0xFFF3C4));
    }
    DrawRectangle(0, 268, static_cast<int>(W), 140, rgb(0x6FA04A));
    ellipse({180, 400}, 420, 170, rgb(0x6FA04A));
    ellipse({820, 410}, 470, 190, rgb(0x5B8F3F));
    for (int i = 0; i < 5; ++i) // terraces
        DrawSplineSegmentBezierQuadratic({420, 300.0f + 24.0f * static_cast<float>(i)},
                                         {760, 250.0f + 26.0f * static_cast<float>(i)},
                                         {W, 290.0f + 24.0f * static_cast<float>(i)}, 3.0f,
                                         rgb(0x4B7C34));
    DrawRectangle(0, static_cast<int>(kFloor), static_cast<int>(W), 80, pal::kSoil);
    DrawRectangle(0, static_cast<int>(kFloor), static_cast<int>(W), 9, rgb(0x6FA04A));
    for (const float x : {70.0f, 930.0f}) // matooke at both edges
        for (int k = 0; k < 6; ++k)
            Art::drawBananaLeaf({x, 300}, 130.0f + 14.0f * static_cast<float>(k % 3),
                                -kPi * (0.06f + 0.176f * static_cast<float>(k)) +
                                    0.03f * std::sin(t + static_cast<float>(k)),
                                k % 2 ? pal::kMatooke : pal::kLeafDark);
    for (const float x : {70.0f, 930.0f})
        DrawLineEx({x, 300}, {x, kFloor}, 22, rgb(0x6B7A3A));
}
/// The round food store on its legs; `broken` shows the hole the rain made.
void store(float x, bool broken, int food, float t) {
    for (const float dx : {-60.0f, 0.0f, 60.0f})
        DrawLineEx({x + dx, kFloor - 40}, {x + dx, kFloor}, 11, rgb(0x6A4424));
    DrawRectangleRounded({x - 86, kFloor - 172, 172, 136}, 0.25f, 8, pal::kInk);
    DrawRectangleRounded({x - 82, kFloor - 168, 164, 128}, 0.25f, 8, rgb(0xC4915F));
    for (int i = 0; i < 6; ++i)
        DrawLineEx({x - 78, kFloor - 152 + 20.0f * static_cast<float>(i)},
                   {x + 78, kFloor - 152 + 20.0f * static_cast<float>(i)}, 2.5f, rgb(0x9C6B35));
    for (int i = 0; i < 9; ++i) { // thatch, slipped to one side when broken
        const float u = static_cast<float>(i) / 8.0f;
        const float slip = broken ? 34.0f * u : 0.0f;
        DrawLineEx({x + (broken ? 26.0f : 0.0f), kFloor - 246 + slip * 0.4f},
                   {x - 108 + 216 * u, kFloor - 160 + slip}, 17,
                   i % 2 ? rgb(0xB9923F) : rgb(0xA07C32));
    }
    if (broken) {
        ellipse({x - 12, kFloor - 92}, 52, 40, rgb(0x1C0E0A));
        for (int i = 0; i < 6; ++i)
            DrawLineEx({x - 60 + 18.0f * static_cast<float>(i), kFloor - 130},
                       {x - 54 + 16.0f * static_cast<float>(i), kFloor - 104 + 8 * hash01(i, 3)}, 6,
                       rgb(0x8A5A2B));
    } else {
        for (int i = 0; i < food; ++i)
            Art::drawTuber({x - 54 + 27.0f * static_cast<float>(i % 5),
                            kFloor - 66 - 24.0f * static_cast<float>(i / 5)},
                           t * 0.2f, 1.05f);
    }
}
void fire(const AppContext& ctx, float x, float t) {
    glow(ctx, {x, kFloor - 30}, 230, pal::kDawn, 0.75f + 0.08f * std::sin(t * 9));
    for (int i = 0; i < 3; ++i) {
        const float h = 34.0f + 12.0f * std::sin(t * 8 + static_cast<float>(i) * 2);
        const float fx = x - 14 + 14.0f * static_cast<float>(i);
        ellipse({fx, kFloor - h * 0.45f}, 9, h * 0.5f, i == 1 ? rgb(0xFFD05A) : pal::kEmber);
    }
}
void brambles(Rect r, float t) {
    DrawRectangleRec(rr(r), fade(pal::kShadow, 0.9f));
    for (int i = 0; i < static_cast<int>(r.h / 18); ++i) {
        const float y = r.y + 9 + 18.0f * static_cast<float>(i);
        DrawSplineSegmentBezierQuadratic({r.x, y}, {r.center().x, y - 22 * hash01(i, 5)},
                                         {r.right(), y + 6}, 5, rgb(0x5C5566));
        DrawCircleV({r.x + r.w * (0.2f + 0.6f * hash01(i, 8)), y}, 4,
                    fade(pal::kEmber, 0.6f + 0.3f * std::sin(t * 2 + static_cast<float>(i))));
    }
}

// ---- The scenes ------------------------------------------------------------------
void paintScene(const AppContext& ctx, Scene scene, float t) {
    using E = Expression;
    switch (scene) {
    case Scene::GatheringFood: {
        hillside(ctx, t, false);
        store(770, false, 12, t);
        for (int i = 0; i < 3; ++i)
            Art::drawTuber({210 + 62.0f * static_cast<float>(i), kFloor - 16}, t, 1.3f);
        kato(440, -1, 1.9f, t, E::Happy);
        basket(540, kFloor, 1.0f, 4, t);
        friendAt(Friend::Mukisa, 630, -1, 1.6f, t, E::Happy);
        break;
    }
    case Scene::TwinsPainting: {
        burrow(1.0f, 1.0f);
        glow(ctx, {500, 220}, 380, pal::kDawn, 0.6f);
        const float grown = clampv(t * 0.5f, 0.15f, 1.0f); // painted... and then it is real
        block(ctx, {430, kFloor - 90, 150 * grown, 90}, 1, 1, true, t);
        block(ctx, {180, 130, 90, 90}, 0, 0, false, t);
        block(ctx, {300, 150, 90, 90}, 2, 3, false, t);
        kato(350, 1, 2.0f, t, E::Happy, 1);
        friendAt(Friend::Nakato, 700, -1, 2.0f, t, E::Surprised);
        break;
    }
    case Scene::StoreRuined: {
        hillside(ctx, t, false);
        DrawRectangle(0, 0, static_cast<int>(W), static_cast<int>(H), fade(rgb(0x3A4660), 0.55f));
        store(560, true, 0, t);
        ellipse({520, kFloor + 14}, 210, 13, rgb(0x5B7C96)); // the flood it left behind
        for (int i = 0; i < 4; ++i)
            Art::drawTuber({430 + 66.0f * static_cast<float>(i), kFloor + 10}, t, 0.9f);
        for (int i = 0; i < 46; ++i) { // rain
            const float x = W * hash01(i, 1);
            const float y = std::fmod(H * hash01(i, 2) + t * 620, H);
            DrawLineEx({x, y}, {x - 6, y + 24}, 2, fade(rgb(0xC8DCEC), 0.55f));
        }
        kato(260, 1, 1.8f, t, E::Surprised);
        friendAt(Friend::Wanjala, 810, -1, 1.7f, t, E::Sad);
        break;
    }
    case Scene::BiggerBaskets: {
        hillside(ctx, t, false);
        const Friend who[] = {Friend::Mukisa, Friend::Apio, Friend::Wanjala};
        for (int i = 0; i < 3; ++i) {
            const float x = 430 + 170.0f * static_cast<float>(i);
            basket(x - 48, kFloor - 6, 1.5f, 0, t);
            friendAt(who[i], x + 30, 1, 1.5f, t, E::Determined);
        }
        basket(150, kFloor, 2.3f, 0, t); // one bigger than Kato
        kato(290, -1, 1.7f, t, E::Surprised);
        break;
    }
    case Scene::SmallestPile: {
        burrow(0.75f, 0.95f);
        glow(ctx, {640, 200}, 330, pal::kDawn, 0.5f);
        const int piles[] = {2, 10, 12, 9};
        for (int i = 0; i < 4; ++i)
            basket(190 + 220.0f * static_cast<float>(i), kFloor, 1.35f, piles[i], t);
        kato(96, 1, 1.7f, t, E::Sad);
        friendAt(Friend::Mukisa, 505, -1, 1.4f, t, E::Happy);
        friendAt(Friend::Apio, 725, -1, 1.4f, t, E::Happy);
        friendAt(Friend::Wanjala, 930, -1, 1.4f, t, E::Neutral);
        break;
    }
    case Scene::Scolded: {
        burrow(0.55f, 0.85f);
        friendAt(Friend::Okello, 330, 1, 2.5f, t, E::Determined);
        for (int i = 0; i < 7; ++i) { // sharp words, without the words
            const float a = -0.75f + 0.25f * static_cast<float>(i);
            const float d = 150 + 14 * std::sin(t * 12 + static_cast<float>(i) * 2);
            DrawLineEx({400 + std::cos(a) * 110, 270 + std::sin(a) * 110},
                       {400 + std::cos(a) * (d + 24), 270 + std::sin(a) * (d + 24)}, 9, pal::kBad);
        }
        CritterPose p = feeling(-1, 1.7f, t, E::Sad);
        p.squashY = 1.4f; // shrinking under it
        Art::drawKato({700, kFloor}, p, t);
        basket(800, kFloor, 0.9f, 1, t);
        break;
    }
    case Scene::SmokeRises: {
        burrow(0.15f, 0.7f);
        glow(ctx, {250, 30}, 260, rgb(0xA8B4D8), 0.5f);
        const float rise = clampv(t * 0.35f, 0.0f, 1.0f);
        shadow({690, 330 - 120 * rise}, 0.8f + 2.0f * rise, 0, t, -0.8f);
        Art::drawTether({440, kFloor - 50}, {680, 350 - 110 * rise}, t, rise);
        kato(400, -1, 1.9f, t, E::Sad);
        break;
    }
    case Scene::HeavyThought: {
        burrow(0.2f, 0.75f);
        thought({610, 165}, 620, 270, {300, 320});
        // In the thought, Kato is a stone, and the friends must carry it.
        ellipse({610, 118}, 126, 56, pal::kNight);
        ellipse({610, 115}, 120, 51, rgb(0x7C7A86));
        kato(610, 1, 0.9f, t, E::Sad, -1, 78);
        friendAt(Friend::Mukisa, 520, 1, 1.05f, t, E::Sad, 214);
        friendAt(Friend::Apio, 610, 1, 1.05f, t, E::Sad, 220);
        friendAt(Friend::Nakato, 700, -1, 1.05f, t, E::Sad, 214);
        shadow({130, 235}, 2.4f, 0, t, 0.8f);
        kato(260, 1, 1.9f, t, E::Sad);
        break;
    }
    case Scene::PullingAway: {
        burrow(0.45f, 0.85f);
        fire(ctx, 760, t);
        friendAt(Friend::Mukisa, 640, 1, 1.5f, t, E::Neutral);
        friendAt(Friend::Wanjala, 880, -1, 1.5f, t, E::Neutral);
        friendAt(Friend::Nakato, 540, -1, 1.5f, t, E::Sad); // the one who looks back
        DrawRectangleGradientH(0, 0, 480, static_cast<int>(H), fade(rgb(0x1A2034), 0.85f),
                               fade(rgb(0x1A2034), 0.0f));
        kato(230, -1, 1.7f, t, E::Sad);
        shadow({130, 210}, 2.6f, 0, t, 0.7f);
        break;
    }
    case Scene::CheerUp: {
        burrow(0.45f, 0.9f);
        const float hop = std::fabs(std::sin(t * 4)) * 40;
        for (int i = 0; i < 10; ++i) { // a very bright sun, held far too close
            const float a = static_cast<float>(i) / 10.0f * kTau + t * 0.6f;
            DrawLineEx({690 + std::cos(a) * 62, 170 + std::sin(a) * 62},
                       {690 + std::cos(a) * 92, 170 + std::sin(a) * 92}, 9, pal::kFfene);
        }
        DrawCircleV({690, 170}, 52, pal::kFfene);
        friendAt(Friend::Apio, 690, -1, 1.9f, t, E::Happy, kFloor - hop);
        kato(430, -1, 1.9f, t, E::Sad);
        shadow({230, 220}, 2.3f + 0.5f * clampv(t * 0.4f, 0.0f, 1.0f), 0, t, 0.9f);
        break;
    }
    case Scene::Listening: {
        burrow(0.8f, 0.95f);
        glow(ctx, {530, 330}, 260, pal::kDawn, 0.65f);
        kato(470, 1, 1.9f, t, E::Neutral);
        friendAt(Friend::Mukisa, 600, 1, 1.9f, t, E::Neutral); // side by side, saying nothing
        shadow({250, 330}, 1.9f - 1.1f * clampv(t * 0.35f, 0.0f, 1.0f), 0, t, 0.8f);
        break;
    }
    case Scene::WatchingIt: {
        burrow(0.65f, 0.95f);
        shadow({210, 230 + 6 * std::sin(t * 2)}, 2.0f, 0, t, 0.9f);
        kato(420, 1, 1.9f, t, E::Determined, 2);
        // What Kato has learned, painted on the wall as little pictures.
        DrawRectangleRounded({560, 70, 380, 290}, 0.08f, 6, pal::kInk);
        DrawRectangleRounded({566, 76, 368, 278}, 0.08f, 6, pal::kCream);
        const auto arrow = [](float x, float y) {
            DrawLineEx({x, y}, {x + 34, y}, 6, pal::kInk);
            DrawLineEx({x + 36, y}, {x + 22, y - 11}, 6, pal::kInk);
            DrawLineEx({x + 36, y}, {x + 22, y + 11}, 6, pal::kInk);
        };
        block(ctx, {600, 108, 84, 42}, 0, 0, false, t); // paint -> it eats
        arrow(712, 130);
        shadow({830, 134}, 1.0f, 2, t, 0);
        Art::drawFfene({642, 222}, t, 1.6f); // jackfruit -> it sleeps
        arrow(712, 222);
        shadow({830, 222}, 1.0f, 3, t, 0);
        friendAt(Friend::Mukisa, 642, 1, 1.0f, t, E::Neutral, 336); // company -> it shrinks
        arrow(712, 314);
        shadow({830, 316}, 0.5f, 0, t, 0);
        break;
    }
    case Scene::ItEatsTheWay: {
        burrow(0.75f, 0.95f);
        glow(ctx, {900, 260}, 300, pal::kDawn, 0.9f);
        DrawRectangle(560, 0, 110, 180, pal::kSoilDark);
        brambles({568 + 40 * clampv(t * 0.2f, 0.0f, 1.0f), 180,
                  94 - 40 * clampv(t * 0.2f, 0.0f, 1.0f), kFloor - 180},
                 t);
        shadow({540, 270}, 2.0f, 2, t, 0.8f);
        kato(300, 1, 1.9f, t, E::Surprised);
        break;
    }
    case Scene::StandingOnIt: {
        burrow(0.8f, 0.95f);
        glow(ctx, {840, 120}, 280, pal::kDawn, 0.8f);
        DrawRectangle(660, 190, 340, 290, pal::kSoil);
        DrawRectangle(660, 190, 340, 9, pal::kSoilLight);
        Art::drawTuber({820, 168}, t, 1.5f);
        shadow({520, kFloor - 42}, 2.5f, 3, t, 0);
        kato(520, 1, 1.8f, t, E::Determined, -1, kFloor - 76);
        break;
    }
    case Scene::PaintingUmbra: {
        burrow(0.75f, 0.95f);
        glow(ctx, {560, 200}, 320, pal::kDawn, 0.55f);
        DrawRectangleRounded({450, 60, 240, 250}, 0.06f, 6, pal::kInk);
        DrawRectangleRounded({456, 66, 228, 238}, 0.06f, 6, rgb(0xE8D7B0)); // barkcloth
        shadow({570, 190}, 2.5f, 0, 0.0f, 0); // time 0: a painting holds still
        kato(370, 1, 1.9f, t, E::Determined, 0);
        shadow({170, 260 + 6 * std::sin(t * 2)}, 1.8f, 0, t, 0.9f);
        break;
    }
    case Scene::NakatoSees: {
        burrow(0.85f, 1.0f);
        DrawRectangleRounded({70, 80, 180, 190}, 0.06f, 6, pal::kInk);
        DrawRectangleRounded({75, 85, 170, 180}, 0.06f, 6, rgb(0xE8D7B0));
        shadow({160, 180}, 1.8f, 0, 0.0f, 0);
        glow(ctx, {560, 300}, 280, pal::kDawn, 0.6f);
        shadow({600, 190 + 6 * std::sin(t * 2)}, 1.7f, 0, t, t > 2 ? 0.8f : -0.4f);
        kato(400, 1, 1.9f, t, E::Neutral);
        friendAt(Friend::Nakato, 780, -1, 1.9f, t, E::Surprised);
        for (int i = 0; i < 3; ++i) // seeing it, for the first time
            DrawLineEx({744, 262.0f - 16.0f * static_cast<float>(i)},
                       {690, 236.0f - 22.0f * static_cast<float>(i)}, 4, fade(pal::kCream, 0.7f));
        break;
    }
    case Scene::GoingTogether: {
        burrow(0.9f, 0.95f);
        glow(ctx, {880, 250}, 360, pal::kDawn, 0.9f);
        CritterPose walk = feeling(1, 1.9f, t, E::Determined);
        walk.runAmount = 0.5f;
        walk.runPhase = t * 8;
        Art::drawKato({430, kFloor}, walk, t);
        walk.runPhase += 1.5f;
        Art::drawFriend({600, kFloor}, Friend::Nakato, walk, t);
        shadow({270, 280 + 5 * std::sin(t * 2)}, 1.2f, 0, t, 0.9f);
        break;
    }
    case Scene::StoreRefilled: {
        hillside(ctx, t, true);
        store(700, false, 20, t);
        friendAt(Friend::Okello, 860, -1, 1.7f, t, E::Happy);
        friendAt(Friend::Mukisa, 520, 1, 1.5f, t, E::Happy);
        basket(590, kFloor, 1.1f, 8, t);
        friendAt(Friend::Nakato, 400, 1, 1.6f, t, E::Happy);
        kato(270, 1, 1.6f, t, E::Happy);
        shadow({185, 330}, 0.6f, 0, t, 0.8f);
        break;
    }
    case Scene::SmallBesideUs: {
        sky(ctx, 300, t);
        DrawRectangle(0, 300, static_cast<int>(W), static_cast<int>(H) - 300, rgb(0x426E2E));
        ellipse({500, 560}, 900, 260, rgb(0x4B7C34));
        friendAt(Friend::Apio, 150, 1, 1.4f, t, E::Happy, 350);
        friendAt(Friend::Mukisa, 270, 1, 1.4f, t, E::Happy, 334);
        kato(400, 1, 1.6f, t, E::Happy, -1, 326);
        shadow({487, 300 + 3 * std::sin(t * 2)}, 0.55f, 0, t, 0.5f); // small, and still there
        friendAt(Friend::Nakato, 580, 1, 1.6f, t, E::Happy, 326);
        friendAt(Friend::Wanjala, 850, -1, 1.4f, t, E::Happy, 352);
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
            std::snprintf(buf, sizeof buf, "The end");
        else
            std::snprintf(buf, sizeof buf, "Act %d", interlude_ + 1);
        ctx.ui.text(buf, {640, 22}, 22, fade(pal::kDawn, 0.9f), Align::Center);
        const char* title = interlude_ == story::kEpilogue
                                ? "Not Alone"
                                : story::chapters()[static_cast<std::size_t>(interlude_)].title;
        ctx.ui.text(title, {640, 48}, 34, pal::kCream, Align::Center);

        // The page: fades in, then slowly zooms (Ken Burns).
        const float in = ease::outCubic(clampv(pageTime_ / 0.9f, 0.0f, 1.0f));
        const Rect frame{140, 140, W, H};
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

} // namespace lumbra
