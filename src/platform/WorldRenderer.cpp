// =============================================================================
//  platform/WorldRenderer.cpp — draws the level, from the back to the front.
//
//  It may look at the World but never change it (everything is const). The ground
//  is drawn once into a texture when the level starts, because drawing one picture
//  is far cheaper than drawing hundreds of tiles sixty times a second.
// =============================================================================
#include "platform/WorldRenderer.hpp"

#include "core/Easing.hpp"
#include "core/Letterbox.hpp"
#include "core/MathUtil.hpp"
#include "core/Rng.hpp"
#include "game/Tuning.hpp"
#include "platform/Art.hpp"
#include "platform/Gfx.hpp"
#include "platform/Ui.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>

namespace lumbra {

using namespace gfx;
using tuning::kTile;

namespace {
// 1.15x: characters read clearly on a 6.7" phone; the camera follows vertically.
constexpr float kWorldZoom = 1.15f;
constexpr float kMaxTexture = 4096.0f;

bool soilAt(const Level& l, int c, int r) {
    if (c < 0 || c >= l.cols) return true;
    if (r < 0) return true;
    if (r >= l.rows) return false;
    return l.at(c, r) == TileType::Soil;
}
} // namespace

// -----------------------------------------------------------------------------
//  Camera
// -----------------------------------------------------------------------------
Camera2D WorldRenderer::worldCamera(float pxScale, Vec2 offset) const {
    Camera2D cam{};
    // Screen shake: smooth pseudo-random offsets, stronger as "trauma" grows
    // (the square makes small shakes subtle and big ones dramatic).
    const float t = shake_ * shake_;
    const float sx = (hash01(static_cast<int>(time_ * 40.0f), 1) - 0.5f) * 2.0f;
    const float sy = (hash01(static_cast<int>(time_ * 40.0f), 2) - 0.5f) * 2.0f;
    cam.target = {std::round((cam_.x + sx * 14.0f * t) * pxScale) / pxScale,
                  std::round((cam_.y + sy * 10.0f * t) * pxScale) / pxScale};
    cam.offset = {offset.x + kVirtualWidth * 0.5f * pxScale,
                  offset.y + kVirtualHeight * 0.5f * pxScale};
    cam.zoom = kWorldZoom * pxScale;
    return cam;
}

Vec2 WorldRenderer::screenToWorld(Vec2 v) const {
    return {cam_.x + (v.x - kVirtualWidth * 0.5f) / kWorldZoom,
            cam_.y + (v.y - kVirtualHeight * 0.5f) / kWorldZoom};
}

Vec2 WorldRenderer::worldToScreen(Vec2 w) const {
    return {(w.x - cam_.x) * kWorldZoom + kVirtualWidth * 0.5f,
            (w.y - cam_.y) * kWorldZoom + kVirtualHeight * 0.5f};
}

void WorldRenderer::addShake(float amount) {
    shake_ = std::min(1.0f, shake_ + amount);
}

// -----------------------------------------------------------------------------
//  Level setup
// -----------------------------------------------------------------------------
void WorldRenderer::setLevel(const World& world, float pxScale) {
    const Level& l = world.level();
    particles_.clear();
    shake_ = 0.0f;
    deathFlash_ = 0.0f;
    upset_ = glad_ = 0.0f;
    lastFruit_ = 0;
    squashX_ = squashY_ = 1.0f;

    // Snap the camera to Kato so a restart does not swoop across the level.
    const float halfW = kVirtualWidth * 0.5f / kWorldZoom;
    const float halfH = kVirtualHeight * 0.5f / kWorldZoom;
    const Vec2 k = world.player().body.box.center();
    cam_.x =
        l.widthPx() <= halfW * 2 ? l.widthPx() * 0.5f : clampv(k.x, halfW, l.widthPx() - halfW);
    cam_.y =
        l.heightPx() <= halfH * 2 ? l.heightPx() * 0.5f : clampv(k.y, halfH, l.heightPx() - halfH);

    // Dangling roots under exposed ceilings, chosen by a stable hash.
    roots_.clear();
    gates_.clear();
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            if (l.at(c, r) == TileType::Soil && !soilAt(l, c, r + 1) &&
                l.at(c, r + 1) == TileType::Empty) {
                for (int k2 = 0; k2 < 2; ++k2)
                    if (hash01(c, r, 40 + k2) < 0.38f)
                        roots_.push_back(
                            {{(static_cast<float>(c) + 0.2f + 0.6f * hash01(c, r, 50 + k2)) * kTile,
                              static_cast<float>(r + 1) * kTile - 2.0f},
                             10.0f + 38.0f * hash01(c, r, 60 + k2),
                             1.5f + 2.0f * hash01(c, r, 70 + k2),
                             hash01(c, r, 80 + k2) * kTau});
            }
            if (l.at(c, r) == TileType::Gate && l.at(c, r - 1) != TileType::Gate) {
                int n = 0;
                while (l.at(c, r + n) == TileType::Gate)
                    ++n;
                // A one-tile-high gate with gate neighbours is a trapdoor in the floor.
                const bool hatch = n == 1 && (l.at(c - 1, r) == TileType::Gate ||
                                              l.at(c + 1, r) == TileType::Gate);
                gates_.push_back({c, r, n, hatch});
            }
        }
    prerenderTiles(world, pxScale);
}

void WorldRenderer::prerenderTiles(const World& world, float pxScale) {
    const Level& l = world.level();
    tileScale_ = std::min(pxScale, kMaxTexture / std::max(l.widthPx(), l.heightPx()));
    const int w = static_cast<int>(std::ceil(l.widthPx() * tileScale_));
    const int h = static_cast<int>(std::ceil(l.heightPx() * tileScale_));
    tiles_ = rl::RenderTexture(LoadRenderTexture(w, h));
    SetTextureFilter(tiles_.get().texture, TEXTURE_FILTER_BILINEAR);

    BeginTextureMode(tiles_.get());
    ClearBackground(BLANK);
    Camera2D cam{};
    cam.zoom = tileScale_;
    BeginMode2D(cam);

    // Pass -1: the village's homes, painted on the back wall behind everyone
    // Kato can meet. Soil drawn afterwards neatly covers any overhang.
    {
        int style = 0;
        const auto home = [&](Vec2 foot) { Art::drawVillageHome(foot, style++); };
        for (const auto& m : l.villagers)
            home(m.foot);
        for (const auto& helper : l.helpers)
            home(helper.foot);
        home(l.friendFoot);
    }

    // Pass 0: a soft dark halo around all solid ground (ambient occlusion).
    // It makes the platforms stand out from the back wall: depth for free.
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            if (l.at(c, r) != TileType::Soil) continue;
            for (int k = 3; k >= 1; --k)
                DrawRectangleRounded(
                    rr(Level::tileRect(c, r).expanded(5.0f * static_cast<float>(k))), 0.5f, 6,
                    fade(pal::kNight, 0.13f));
        }
    // Pass 1: murram base colour (deeper rows slightly darker).
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            if (l.at(c, r) != TileType::Soil) continue;
            const float depth = static_cast<float>(r) / static_cast<float>(l.rows);
            DrawRectangleRec(rr(Level::tileRect(c, r).expanded(0.5f)),
                             mix(pal::kSoil, pal::kSoilDark, depth * 0.35f));
        }
    // Pass 2: soil grain, multiplied (keeps the colour, adds texture).
    BeginBlendMode(BLEND_MULTIPLIED);
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            if (l.at(c, r) != TileType::Soil) continue;
            const Rect t = Level::tileRect(c, r);
            const float sx = std::fmod(t.x, 256.0f);
            const float sy = std::fmod(t.y, 256.0f);
            DrawTexturePro(art_.soilNoise(), {sx, sy, kTile, kTile}, rr(t), {0, 0}, 0, WHITE);
        }
    EndBlendMode();
    // Pass 3: nodules, pebbles and organic exposed edges.
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            const TileType tt = l.at(c, r);
            const Rect t = Level::tileRect(c, r);
            if (tt == TileType::Soil) {
                for (int k = 0; k < 3; ++k)
                    if (hash01(c, r, 10 + k) < 0.45f) {
                        const Vec2 p{t.x + 6 + 36 * hash01(c, r, 20 + k),
                                     t.y + 6 + 36 * hash01(c, r, 30 + k)};
                        const float rad = 1.5f + 3.0f * hash01(c, r, 35 + k);
                        DrawCircleV(rv(p), rad + 1, fade(pal::kSoilDark, 0.6f));
                        DrawCircleV(rv(p), rad,
                                    hash01(c, r, 37 + k) < 0.5f ? rgb(0xB65A35) : rgb(0x5A2414));
                    }
                const bool openTop = !soilAt(l, c, r - 1);
                const bool openBottom = !soilAt(l, c, r + 1) && r + 1 < l.rows;
                const bool openLeft = !soilAt(l, c - 1, r);
                const bool openRight = !soilAt(l, c + 1, r);
                if (openTop) {
                    // Sunlit crust: a lighter, bumpy rim with loose pebbles on top.
                    DrawRectangleRec({t.x, t.y, t.w, 9}, pal::kSoilLight);
                    for (int k = 0; k < 6; ++k) {
                        const float x = t.x + static_cast<float>(k) * 8.0f + 4.0f;
                        DrawCircleV({x, t.y + 8.0f}, 4.0f + 2.0f * hash01(c * 7 + k, r, 3),
                                    pal::kSoilLight);
                        DrawCircleV({x, t.y + 1.5f}, 2.5f + 2.5f * hash01(c * 7 + k, r, 4),
                                    mix(pal::kSoilLight, WHITE, 0.12f));
                    }
                    DrawRectangleRec({t.x, t.y - 1.0f, t.w, 2.0f}, pal::kInk);
                    if (hash01(c, r, 90) < 0.5f)
                        DrawCircleV({t.x + 10 + 28 * hash01(c, r, 91), t.y - 2.5f}, 3.0f,
                                    rgb(0x8C7A6A));
                    // Plants on open ground (only where there is room above).
                    if (l.at(c, r - 1) == TileType::Empty) {
                        const float pick = hash01(c, r, 95);
                        if (pick < 0.30f) { // a tuft of grass blades
                            const float x0 = t.x + 8 + 30 * hash01(c, r, 96);
                            for (int k = 0; k < 5; ++k) {
                                const float lean = (static_cast<float>(k) - 2.0f) * 2.5f;
                                const float len = 7.0f + 7.0f * hash01(c * 3 + k, r, 97);
                                DrawLineEx({x0 + static_cast<float>(k) * 2.0f, t.y},
                                           {x0 + static_cast<float>(k) * 2.0f + lean, t.y - len},
                                           1.6f, k % 2 ? rgb(0x5E9A34) : rgb(0x84B53C));
                            }
                        } else if (pick < 0.34f) { // a young matooke plant
                            for (int k = 0; k < 5; ++k)
                                Art::drawBananaLeaf({t.x + 24, t.y - 4},
                                                    34.0f + 8.0f * hash01(c, k, 9),
                                                    -kPi * (0.15f + 0.175f * static_cast<float>(k)),
                                                    k % 2 ? pal::kMatooke : pal::kLeafDark);
                        } else if (pick < 0.40f) { // a sweet-potato vine with heart leaves
                            const float x0 = t.x + 4 + 10 * hash01(c, r, 98);
                            DrawSplineSegmentBezierQuadratic({x0, t.y}, {x0 + 14, t.y - 12},
                                                             {x0 + 34, t.y - 2}, 1.6f,
                                                             rgb(0x6B4E2A));
                            for (int k = 0; k < 3; ++k) {
                                const Vec2 lf{x0 + 8 + static_cast<float>(k) * 10.0f,
                                              t.y - 7.0f - (k == 1 ? 3.0f : 0.0f)};
                                DrawCircleV({lf.x - 2, lf.y}, 3.4f, rgb(0x3F7A33));
                                DrawCircleV({lf.x + 2, lf.y}, 3.4f, rgb(0x3F7A33));
                                DrawTriangle({lf.x - 5, lf.y + 1}, {lf.x, lf.y + 6},
                                             {lf.x + 5, lf.y + 1}, rgb(0x3F7A33));
                            }
                        } else if (pick < 0.46f) { // little pale mushrooms
                            const float x0 = t.x + 10 + 26 * hash01(c, r, 99);
                            for (int k = 0; k < 2; ++k) {
                                const float x = x0 + static_cast<float>(k) * 7.0f;
                                const float hgt = 6.0f + 4.0f * static_cast<float>(1 - k);
                                DrawLineEx({x, t.y}, {x, t.y - hgt}, 2.0f, rgb(0xE8D9C0));
                                DrawCircleSector({x, t.y - hgt}, 4.5f - static_cast<float>(k), 180,
                                                 360, 10, rgb(0xD9A066));
                            }
                        }
                    }
                }
                if (openBottom) {
                    DrawRectangleRec({t.x, t.bottom() - 10, t.w, 10}, pal::kSoilDark);
                    for (int k = 0; k < 6; ++k)
                        DrawCircleV({t.x + static_cast<float>(k) * 8.0f + 4.0f, t.bottom() - 9.0f},
                                    3.5f + 2.5f * hash01(c * 5 + k, r, 6), pal::kSoilDark);
                    DrawRectangleRec({t.x, t.bottom() - 1.0f, t.w, 2.0f}, pal::kInk);
                }
                if (openLeft) {
                    DrawRectangleRec({t.x, t.y, 6, t.h}, mix(pal::kSoil, pal::kSoilDark, 0.5f));
                    DrawRectangleRec({t.x - 1, t.y, 2, t.h}, pal::kInk);
                }
                if (openRight) {
                    DrawRectangleRec({t.right() - 6, t.y, 6, t.h},
                                     mix(pal::kSoil, pal::kSoilDark, 0.5f));
                    DrawRectangleRec({t.right() - 1, t.y, 2, t.h}, pal::kInk);
                }
            } else if (tt == TileType::Thorns) {
                // Amaggwa: a twisted thorny branch lying in the pit.
                const float y0 = t.y + kTile * 0.78f;
                DrawLineEx({t.x - 2, y0 + 3}, {t.right() + 2, y0 - 2}, 5.0f, pal::kThorn);
                DrawLineEx({t.x - 2, y0 + 3}, {t.right() + 2, y0 - 2}, 2.0f, rgb(0x5D6B33));
                for (int k = 0; k < 4; ++k) {
                    const float x = t.x + 6 + static_cast<float>(k) * 11.0f + 4 * hash01(c, k, 5);
                    const float len = 12.0f + 10.0f * hash01(c, k, 6);
                    const float lean = (hash01(c, k, 7) - 0.5f) * 10.0f;
                    const Vector2 a{x - 4, y0};
                    const Vector2 b{x + 4, y0};
                    const Vector2 tip{x + lean, y0 - len};
                    DrawTriangle(a, b, tip, pal::kThorn);
                    DrawTriangle({tip.x - 1.6f + (a.x + b.x) * 0, tip.y + 5},
                                 {tip.x + 1.6f, tip.y + 5}, tip, rgb(0xEDE3C8));
                }
                DrawRectangleRec({t.x, t.y + kTile * 0.85f, t.w, kTile * 0.15f}, rgb(0x3A1A10));
            }
        }
    EndMode2D();
    EndTextureMode();
}

// -----------------------------------------------------------------------------
//  Events -> presentation
// -----------------------------------------------------------------------------
void WorldRenderer::onEvents(const World& world) {
    for (const auto& e : world.events()) {
        switch (e.type) {
        case EventType::Jump:
            squashX_ = 0.72f;
            squashY_ = 1.32f;
            particles_.dust(e.pos, 6, 0.8f);
            break;
        case EventType::Land: {
            const float k = clampv(e.strength / 900.0f, 0.2f, 1.0f);
            squashX_ = 1.0f + 0.4f * k;
            squashY_ = 1.0f - 0.35f * k;
            particles_.dust(e.pos, static_cast<int>(4 + 10 * k), 0.6f + k);
            if (e.strength > tuning::kHardLandingSpeed) addShake(0.35f * k);
            break;
        }
        case EventType::Footstep:
            particles_.dust(e.pos, 1, 0.4f);
            break;
        case EventType::Paint: {
            const auto& b = world.blocks().back();
            const auto& p = pal::kKitenge[b.palette % 5];
            particles_.paintSplash(b.rect.center(), b.rect.w, b.rect.h, p[0], p[1]);
            break;
        }
        case EventType::Chomp: {
            upset_ = 0.6f; // Kato's face falls while the work is eaten
            particles_.crumbs(e.pos, pal::kKitenge[0][0], pal::kKitenge[1][1], 4);
            for (const auto& b : world.blocks())
                if (b.beingEaten) {
                    const auto& p = pal::kKitenge[b.palette % 5];
                    particles_.crumbs(e.pos, p[0], p[1], 3);
                }
            break;
        }
        case EventType::BlockEaten:
            particles_.smoke(e.pos, 1.5f);
            break;
        case EventType::FruitCollected:
            particles_.sparkle(e.pos, pal::kFfene, 14);
            break;
        case EventType::Fed:
            particles_.sparkle(e.pos, pal::kFfene, 10);
            particles_.zed(e.pos + Vec2{10, -20});
            break;
        case EventType::Woke:
            particles_.smoke(e.pos, 2.0f);
            break;
        case EventType::Grew:
            upset_ = 1.4f;
            addShake(0.25f);
            if (world.umbra()) particles_.smoke(world.umbra()->center(), 3.0f);
            break;
        case EventType::Shrunk:
            glad_ = 2.0f;
            particles_.hearts(e.pos + Vec2{0, -40}, 6);
            if (world.umbra()) particles_.sparkle(world.umbra()->center(), rgb(0xE9E2FF), 16);
            break;
        case EventType::Hug:
            particles_.hearts(e.pos + Vec2{-20, -40}, 14);
            glad_ = 3.0f;
            break;
        case EventType::Death:
            addShake(0.8f);
            deathFlash_ = 1.0f;
            particles_.crumbs(e.pos, pal::kKatoSkin, pal::kKatoShade, 18);
            break;
        case EventType::PlatePressed:
            particles_.dust(e.pos + Vec2{0, 20}, 5, 0.5f);
            break;
        case EventType::Full:
            particles_.smoke(e.pos + Vec2{0, -10}, 1.2f); // a satisfied puff
            break;
        case EventType::Shove:
            upset_ = 0.6f;
            particles_.dust(e.pos, 2, 0.5f); // paint scraping along the ground
            break;
        case EventType::FoodCollected:
            particles_.sparkle(e.pos, rgb(0xD06A86), 12);
            glad_ = 0.8f;
            break;
        case EventType::Shared:
            particles_.hearts(e.pos + Vec2{0, -50}, 8);
            if (e.strength > 0.0f) { // paint shared back: a burst of colour at Kato
                const auto& k = pal::kKitenge[2];
                particles_.paintSplash(world.player().body.box.center(), 40, 40, k[0], k[1]);
            }
            glad_ = 2.0f;
            break;
        case EventType::Greet:
            break; // the speech bubble is drawn from the villager's state
        default:
            break;
        }
    }
}

void WorldRenderer::update(const World& world, float dt) {
    time_ += dt;
    particles_.update(dt);
    shake_ = std::max(0.0f, shake_ - dt * 1.6f);
    deathFlash_ = std::max(0.0f, deathFlash_ - dt * 2.0f);
    upset_ = std::max(0.0f, upset_ - dt);
    glad_ = std::max(0.0f, glad_ - dt);

    // Squash & stretch springs back to 1 with a little wobble (a damped spring).
    const float k = 220.0f;
    const float damping = 16.0f;
    const float accel = -k * (squashX_ - 1.0f) - damping * squashVel_;
    squashVel_ += accel * dt;
    squashX_ += squashVel_ * dt;
    squashY_ = 1.0f / std::max(0.5f, squashX_); // keep the "volume" constant

    // Colour drains out of the world as Umbra grows, and returns as it shrinks.
    const float goal = !world.umbra()                               ? 0.0f
                       : world.umbra()->size() == UmbraSize::Large  ? 1.0f
                       : world.umbra()->size() == UmbraSize::Medium ? 0.45f
                                                                    : 0.1f;
    drain_ = damp(drain_, world.status() == WorldStatus::Won ? 0.0f : goal, 1.8f, dt);

    const Player& p = world.player();
    const float speed = std::fabs(p.body.vel.x);
    runAmount_ = approach(
        runAmount_, p.body.onGround ? clampv(speed / tuning::kRunSpeed, 0.0f, 1.0f) : 0.0f, dt * 6);
    runPhase_ += speed * dt * 0.055f;

    blinkTimer_ -= dt;
    if (blinkTimer_ <= 0.0f) {
        blink_ = 1.0f;
        blinkTimer_ = 2.0f + 3.0f * particles_.rng().next01();
    }
    blink_ = std::max(0.0f, blink_ - dt * 7.0f);

    // Camera: follow Kato with look-ahead in the direction of travel.
    const Level& l = world.level();
    const float halfW = kVirtualWidth * 0.5f / kWorldZoom;
    const float halfH = kVirtualHeight * 0.5f / kWorldZoom;
    const Vec2 kc = p.body.box.center();
    const float look =
        static_cast<float>(p.facing) * 90.0f + clampv(p.body.vel.x * 0.25f, -80.0f, 80.0f);
    Vec2 target{kc.x + look, kc.y - 40.0f};
    target.x = l.widthPx() <= halfW * 2 ? l.widthPx() * 0.5f
                                        : clampv(target.x, halfW, l.widthPx() - halfW);
    target.y = l.heightPx() <= halfH * 2 ? l.heightPx() * 0.5f
                                         : clampv(target.y, halfH, l.heightPx() - halfH);
    cam_.x = damp(cam_.x, target.x, 3.5f, dt);
    cam_.y = damp(cam_.y, target.y, 3.0f, dt);

    // Ambient life: Umbra's smoke and sleepy z's, dust motes in the air.
    if (const auto& kz = world.umbra()) {
        smokeTimer_ -= dt;
        if (smokeTimer_ <= 0.0f) {
            smokeTimer_ = kz->asleep() ? 0.35f : 0.09f;
            particles_.smoke(kz->center(), kz->scale());
        }
        if (kz->asleep()) {
            zedTimer_ -= dt;
            if (zedTimer_ <= 0.0f) {
                zedTimer_ = 0.8f;
                particles_.zed(kz->center() + Vec2{18, -26});
            }
        }
    }
    moteTimer_ -= dt;
    if (moteTimer_ <= 0.0f) {
        moteTimer_ = 0.25f;
        particles_.motes(cam_, 620.0f);
    }
    if (p.fruit > lastFruit_) lastFruit_ = p.fruit;
}

// -----------------------------------------------------------------------------
//  Drawing
// -----------------------------------------------------------------------------
void WorldRenderer::drawBackground(const Letterbox& lb) const {
    Camera2D ui{};
    ui.offset = {lb.offset.x, lb.offset.y};
    ui.zoom = lb.scale;
    BeginMode2D(ui);
    DrawRectangleGradientV(0, 0, static_cast<int>(kVirtualWidth), static_cast<int>(kVirtualHeight),
                           rgb(0x5A2618), rgb(0x2A100A));
    // Parallax: the far wall scrolls at 25% of the camera, roots at 55%.
    const auto layer = [&](const Texture2D& tex, float factor, float yOff, Color tint) {
        const float w = static_cast<float>(tex.width);
        float x = -std::fmod(cam_.x * factor, w);
        if (x > 0) x -= w;
        const float y = yOff - (cam_.y - 360.0f) * factor;
        for (; x < kVirtualWidth; x += w)
            DrawTexturePro(tex, {0, 0, w, static_cast<float>(tex.height)},
                           {x, y, w, static_cast<float>(tex.height)}, {0, 0}, 0, tint);
    };
    // Mood: early chapters see the burrow grey and cold; it warms as Kato heals.
    const Color wallTint = mix(rgb(0x8A8FA8), WHITE, mood_.warmth * (1.0f - 0.7f * drain_));
    layer(art_.farWall(), 0.25f, 0.0f, wallTint);
    layer(art_.midLayer(), 0.55f, 0.0f, fade(wallTint, 0.85f));
    EndMode2D();
}

void WorldRenderer::drawTileLayer(const World& world) const {
    const Level& l = world.level();
    const Texture2D& t = tiles_.get().texture;
    // Render textures are stored upside-down in OpenGL: flip with a negative height.
    DrawTexturePro(t, {0, 0, static_cast<float>(t.width), -static_cast<float>(t.height)},
                   {0, 0, l.widthPx(), l.heightPx()}, {0, 0}, 0, WHITE);
}

void WorldRenderer::drawGatesAndPlates(const World& world) const {
    const Level& l = world.level();
    const float open = ease::inOutSine(world.gateOpen());
    for (const auto& g : gates_) {
        if (g.hatch) {
            // A trapdoor: two wooden flaps that swing down out of sight.
            const Rect t = Level::tileRect(g.col, g.topRow);
            const float h = 14.0f * (1.0f - open);
            if (h < 0.5f) continue;
            DrawRectangleRec({t.x - 1, t.y, t.w + 2, h + 2}, pal::kInk);
            DrawRectangleRec({t.x + 1, t.y + 1, t.w - 2, h}, rgb(0x9C6B35));
            for (float x = t.x + 8; x < t.right() - 4; x += 12)
                DrawRectangleRec({x, t.y + 1, 2, h}, fade(pal::kInk, 0.35f));
            DrawRectangleRec({t.x + 1, t.y + 1, t.w - 2, 2}, fade(WHITE, 0.25f));
            continue;
        }
        const float fullH = static_cast<float>(g.rows) * kTile;
        const float h = fullH * (1.0f - open);
        const Rect r{static_cast<float>(g.col) * kTile + 6, static_cast<float>(g.topRow) * kTile,
                     kTile - 12, h};
        if (h < 1.0f) continue;
        DrawRectangleRec(rr(r.expanded(2)), pal::kInk);
        for (int k = 0; k < 3; ++k) { // three wooden poles
            const float x = r.x + static_cast<float>(k) * (r.w / 3.0f);
            DrawRectangleRec({x + 1, r.y, r.w / 3.0f - 2, r.h},
                             k % 2 ? rgb(0x8A5A2B) : rgb(0x9C6B35));
            DrawRectangleRec({x + 3, r.y, 2, r.h}, fade(WHITE, 0.15f));
        }
        for (float y = r.y + 14; y < r.bottom() - 6; y += 40) // rope lashings
            DrawRectangleRec({r.x - 2, y, r.w + 4, 5}, rgb(0xC9A15A));
        // The bottom tip of the gate: sharpened stakes.
        for (int k = 0; k < 3; ++k) {
            const float x = r.x + static_cast<float>(k) * (r.w / 3.0f);
            DrawTriangle({x + 1, r.bottom()}, {x + r.w / 6.0f, r.bottom() + 8},
                         {x + r.w / 3.0f - 1, r.bottom()}, rgb(0x7A4A24));
        }
    }
    for (int r = 0; r < l.rows; ++r)
        for (int c = 0; c < l.cols; ++c) {
            const bool heavy = l.at(c, r) == TileType::HeavyPlate;
            if (l.at(c, r) != TileType::Plate && !heavy) continue;
            const Rect t = Level::tileRect(c, r);
            if (heavy) { // stone, on thick springs: it looks like it needs real weight
                const float down = world.platePressed() ? 6.0f : 0.0f;
                DrawRectangleRec({t.x, t.bottom() - 10, t.w, 10}, pal::kInk);
                for (int k = 0; k < 3; ++k)
                    DrawRectangleRec({t.x + 8 + static_cast<float>(k) * 13.0f,
                                      t.bottom() - 14 + down, 6, 12 - down},
                                     rgb(0x8A8F98));
                DrawRectangleRounded({t.x, t.bottom() - 26 + down, t.w, 16}, 0.3f, 4, pal::kInk);
                DrawRectangleRounded({t.x + 2, t.bottom() - 24 + down, t.w - 4, 12}, 0.3f, 4,
                                     world.platePressed() ? pal::kGood : rgb(0x7C8088));
                continue;
            }
            const float press = world.platePressed() ? 5.0f : 0.0f;
            DrawRectangleRounded({t.x + 2, t.bottom() - 12, t.w - 4, 12}, 0.4f, 4, pal::kInk);
            DrawRectangleRounded({t.x + 5, t.bottom() - 16 + press, t.w - 10, 10}, 0.4f, 4,
                                 rgb(0xB87333));
            DrawRectangleRec({t.x + 8, t.bottom() - 15 + press, t.w - 16, 2}, fade(WHITE, 0.4f));
            DrawCircleV({t.center().x, t.bottom() - 11 + press}, 3.0f,
                        world.platePressed() ? pal::kGood : rgb(0x5A3A22));
        }
}

void WorldRenderer::drawPlatforms(const World& world, float alpha) const {
    for (const auto& p : world.platforms()) {
        const Rect r = lerp(p.prevRect, p.rect, alpha);
        DrawRectangleRounded(rr(r.expanded(2)), 0.4f, 6, pal::kInk);
        DrawRectangleRounded(rr(r), 0.4f, 6, rgb(0x9C6B35));
        DrawRectangleRec({r.x + 4, r.y + 3, r.w - 8, 4}, fade(WHITE, 0.25f));
        for (float x = r.x + 20; x < r.right() - 10; x += 34) // plank seams
            DrawRectangleRec({x, r.y + 2, 2, r.h - 4}, fade(pal::kInk, 0.4f));
        const auto& k = pal::kKitenge[1];
        DrawRectangleRec({r.x + 6, r.bottom() - 6, r.w - 12, 4}, k[0]);
        for (float x = r.x + 8; x < r.right() - 8; x += 10)
            DrawCircleV({x, r.bottom() - 4}, 1.5f, k[1]);
        // Ropes holding the ledge up into the darkness.
        DrawLineEx({r.x + 12, r.y}, {r.x + 12, r.y - 600}, 2.0f, fade(rgb(0xC9A15A), 0.6f));
        DrawLineEx({r.right() - 12, r.y}, {r.right() - 12, r.y - 600}, 2.0f,
                   fade(rgb(0xC9A15A), 0.6f));
    }
}

void WorldRenderer::drawBarrier(const Rect& whole, const Rect& left, bool trembling) const {
    // A knot of dry, grey brambles with ember seeds: the same colours as Umbra,
    // so it looks like something only Umbra would want.
    if (left.w < 2.0f) return;
    const float shiver = trembling ? std::sin(time_ * 45.0f) * 1.5f : 0.0f;
    DrawRectangleRec({left.x + shiver, left.y, left.w, left.h}, fade(pal::kShadow, 0.85f));
    const int n = static_cast<int>(whole.h / 16.0f);
    for (int i = 0; i < n; ++i) {
        const float y = whole.y + 8.0f + static_cast<float>(i) * 16.0f;
        const float a = 10.0f * (hash01(i, 3) - 0.5f);
        const float x0 = left.x + shiver;
        DrawSplineSegmentBezierQuadratic({x0, y + a},
                                         {left.center().x + shiver, y - 14.0f * hash01(i, 5)},
                                         {left.right() + shiver, y - a}, 4.0f, rgb(0x5C5566));
        DrawSplineSegmentBezierQuadratic({x0, y - 6},
                                         {left.center().x + shiver, y + 16.0f * hash01(i, 6)},
                                         {left.right() + shiver, y + 6}, 3.0f, pal::kShadowEdge);
        const float ex = whole.x + whole.w * (0.2f + 0.6f * hash01(i, 8));
        if (ex > left.x && ex < left.right())
            DrawCircleV(
                {ex + shiver, y}, 2.6f,
                fade(pal::kEmber, 0.55f + 0.35f * std::sin(time_ * 2.0f + static_cast<float>(i))));
    }
    DrawRectangleLinesEx({left.x + shiver, left.y, left.w, left.h}, 2.0f, pal::kNight);
}

void WorldRenderer::drawBlocks(const World& world) const {
    const auto& kz = world.umbra();
    for (const auto& b : world.blocks()) {
        Rect s = b.solidRect();
        if (b.barrier) {
            drawBarrier(b.rect, s, b.beingEaten);
            continue;
        }
        // Pop in with a little overshoot when freshly painted.
        const float pop = ease::outBack(clampv(b.age / 0.25f, 0.0f, 1.0f));
        const Vec2 c = s.center();
        s = {c.x - s.w * 0.5f * pop, c.y - s.h * 0.5f * pop, s.w * pop, s.h * pop};
        if (b.beingEaten) s.x += std::sin(time_ * 45.0f) * 1.5f; // trembling while eaten

        const bool hunted = kz && kz->targetBlockId() == b.id && kz->state() == UmbraState::Hunt;
        const Color outline =
            hunted ? mix(pal::kInk, rgb(0xFF5A3D), 0.5f + 0.5f * std::sin(time_ * 18)) : pal::kInk;
        DrawRectangleRounded(rr(s.expanded(3)), 0.12f, 4, outline);
        DrawTexturePro(art_.kitenge(b.pattern, b.palette), {s.x, s.y, s.w, s.h}, rr(s), {0, 0}, 0,
                       WHITE);
        DrawRectangleRec({s.x, s.y, s.w, std::min(5.0f, s.h * 0.2f)},
                         fade(WHITE, 0.28f));                                      // top light
        DrawRectangleRec({s.x, s.bottom() - 4, s.w, 4}, fade(pal::kNight, 0.25f)); // bottom shade

        if (b.eaten > 0.0f && s.w > 2.0f) { // ragged bite marks along the eaten edge
            const float ex = b.eatFromLeft ? s.left() : s.right();
            for (float y = s.y; y < s.bottom(); y += 9.0f)
                DrawCircleV({ex, y + 4.5f}, 5.0f + 2.0f * hash01(static_cast<int>(y), b.id),
                            fade(pal::kNight, 0.85f));
        }
        // Fresh paint shows how long until Umbra notices it.
        if (!b.barrier && kz && b.age < kz->build().huntDelay && !kz->asleep() && !kz->isSmall()) {
            const float f = 1.0f - b.age / kz->build().huntDelay;
            DrawRing({s.right() - 9, s.y + 9}, 4.0f, 7.0f, -90, -90 + 360 * f, 16,
                     fade(WHITE, 0.85f));
        }
    }
}

void WorldRenderer::drawCharacters(const World& world, float alpha) const {
    const Player& p = world.player();
    const Rect kbox = lerp(p.prevBox, p.body.box, alpha);
    const Vec2 kfoot = kbox.bottomCenter();
    const bool won = world.status() == WorldStatus::Won;
    const float hugT = won ? clampv(world.statusTime() / 0.4f, 0.0f, 1.0f) : 0.0f;

    // Friends (goal + helpers) and the village face Kato and wave when Kato is near.
    const auto drawPal = [&](Vec2 foot, Friend who, float hugAmount, float cheer) {
        CritterPose pose;
        pose.facing = kfoot.x < foot.x ? -1.0f : 1.0f;
        const float near = clampv(1.0f - std::fabs(kfoot.x - foot.x) / (4 * kTile), 0.0f, 1.0f);
        pose.hug = std::max(hugAmount, near * (0.35f + 0.25f * std::sin(time_ * 6.0f)));
        pose.squashY = 1.0f + 0.03f * std::sin(time_ * 2.0f);
        pose.squashX = 1.0f / pose.squashY;
        pose.blink = std::fmod(time_ + foot.x * 0.01f, 3.7f) < 0.12f ? 1.0f : 0.0f;
        pose.expression = (hugAmount > 0.0f || cheer > 0.0f || near > 0.5f) ? Expression::Happy
                                                                            : Expression::Neutral;
        // A little hop of joy when thanked.
        const float hop = cheer > 0.0f ? std::fabs(std::sin(cheer * 7.0f)) * 10.0f : 0.0f;
        ellipse({foot.x, foot.y - 1}, 26, 5, fade(pal::kNight, 0.3f)); // contact shadow
        Art::drawFriend({foot.x, foot.y - hop}, who, pose, time_);
        return near;
    };
    const Level& l = world.level();
    for (const auto& h : world.helpers()) {
        const bool listens = h.visit == Visit::Listens;
        const float near = drawPal(h.foot, friendFromName(h.name.c_str()),
                                   listens && h.hugTime > 0 ? 1.0f : 0.0f, 0.0f);
        const float show = h.hugTime > 0 ? 1.0f : clampv(near * 1.8f - 0.2f, 0.0f, 1.0f);
        Art::drawBubble({h.foot.x, h.foot.y - 74}, listens ? Bubble::Listens : Bubble::Presses,
                        show, time_ + h.foot.x);
    }
    // The village: each one "says" what they would like, in a picture bubble.
    for (const auto& m : world.villagers()) {
        const float near = drawPal(m.foot, friendFromName(m.name.c_str()), 0.0f, m.cheer);
        Bubble what = Bubble::Hello;
        if (m.fed)
            what = Bubble::Thanks;
        else if (l.shareInk > 0.0f)
            what = Bubble::Trade;
        else if (p.food > 0 || !world.food().empty())
            what = Bubble::WantsFood;
        const float show = m.cheer > 0.0f ? 1.0f : clampv(near * 1.8f - 0.2f, 0.0f, 1.0f);
        Art::drawBubble({m.foot.x, m.foot.y - 92}, what, show, time_ + m.foot.x);
    }
    drawPal(l.friendFoot, friendFromName(l.friendName.c_str()), hugT, 0.0f);
    if (!won && !world.hasEnoughFood()) { // the exit asks for food, in a picture
        const float near = std::fabs(kfoot.x - l.friendFoot.x) / (5 * kTile);
        Art::drawBubble({l.friendFoot.x, l.friendFoot.y - 74}, Bubble::NeedFood,
                        clampv(1.5f - near, 0.0f, 1.0f), time_);
    }

    // Food for the village
    for (const auto& f : world.food())
        if (!f.collected) Art::drawTuber(f.pos, time_ + f.pos.x * 0.013f);

    // Fruit
    for (const auto& f : world.fruits())
        if (!f.collected) Art::drawFfene(f.pos, time_ + f.pos.x * 0.01f);

    // Umbra and its tether
    if (const auto& kz = world.umbra()) {
        const Vec2 kc = lerp(kz->prevCenter(), kz->center(), alpha);
        if (!kz->asleep())
            Art::drawTether(
                {kbox.center().x - static_cast<float>(p.facing) * 10.0f, kbox.center().y - 4}, kc,
                time_, kz->isSmall() ? 0.5f : 1.0f);
        UmbraPose kp;
        kp.scale = kz->scale(); // its size is a rule of the game now, not only a mood
        kp.mood = static_cast<int>(kz->state()); // the enum order matches UmbraPose::mood
        kp.full = kz->full();
        kp.lookX = clampv((kbox.center().x - kc.x) / 80.0f, -1.0f, 1.0f);
        kp.chew = std::fabs(std::sin(time_ * 14.0f));
        kp.sleepFraction = kz->sleepFractionLeft();
        if (kz->asleep()) ellipse({kc.x, kz->body().box.bottom()}, 34, 5, fade(pal::kNight, 0.35f));
        Art::drawUmbra(kc, kp, time_);
    }

    // Kato
    if (world.status() == WorldStatus::Dead && world.statusTime() > 0.15f)
        return; // burst into crumbs
    CritterPose pose;
    pose.facing = won ? (l.friendFoot.x >= kfoot.x ? 1.0f : -1.0f) : static_cast<float>(p.facing);
    pose.runAmount = runAmount_;
    pose.runPhase = runPhase_;
    pose.airborne = !p.body.onGround;
    pose.blink = blink_;
    pose.hug = hugT;
    pose.lean = clampv(p.body.vel.x / tuning::kRunSpeed, -1.0f, 1.0f) * 0.07f *
                (p.body.onGround ? 1.0f : 0.4f);
    float sx = squashX_;
    float sy = squashY_;
    if (!p.body.onGround) { // stretch with vertical speed while flying
        const float st = clampv(std::fabs(p.body.vel.y) / 1200.0f, 0.0f, 0.18f);
        sx *= 1.0f - st;
        sy *= 1.0f + st;
    }
    pose.squashX = sx;
    pose.squashY = sy;
    // Kato's face: what is happening right now matters most, then the
    // chapter's mood (heavy chapters leave Kato looking a little low).
    if (won || glad_ > 0.0f)
        pose.expression = Expression::Happy;
    else if (world.status() == WorldStatus::Dead)
        pose.expression = Expression::Surprised;
    else if (upset_ > 0.0f)
        pose.expression = Expression::Sad;
    else if (paintMode_)
        pose.expression = Expression::Determined;
    else if (mood_.warmth < 0.5f && runAmount_ < 0.2f)
        pose.expression = Expression::Sad;
    if (l.hasPaint()) {
        const int nextPalette = static_cast<int>(world.blocks().size() + 1) * 7 % 5;
        pose.brush = pal::kKitenge[nextPalette][0];
    }
    ellipse({kfoot.x, kfoot.y - 1}, 20 * sx, 4.5f,
            fade(pal::kNight, p.body.onGround ? 0.3f : 0.12f));
    Art::drawKato(kfoot, pose, time_);
}

void WorldRenderer::drawRoots() const {
    for (const auto& r : roots_) {
        Vec2 prev = r.top;
        constexpr int kSegs = 6;
        for (int i = 1; i <= kSegs; ++i) {
            const float t = static_cast<float>(i) / kSegs;
            const float sway = std::sin(time_ * 1.3f + r.phase + t * 2.0f) * 4.0f * t * t;
            const Vec2 p{r.top.x + sway, r.top.y + r.length * t};
            DrawLineEx(rv(prev), rv(p), r.thick * (1.0f - t * 0.7f), rgb(0x3A1A0E));
            prev = p;
        }
    }
}

void WorldRenderer::prepare(const World& world, float alpha, const Letterbox& lb) {
    drawLightMap(world, alpha, lb);
}

void WorldRenderer::drawLightMap(const World& world, float alpha, const Letterbox& lb) {
    const float pxScale = lb.scale;
    const Level& l = world.level();
    if (l.darkFromCol < 0) return;
    // Low-resolution light map (half size): lighting is soft, so nobody can
    // tell, and it costs a quarter of the pixels, which matters on phones.
    const int w = static_cast<int>(kVirtualWidth * pxScale * 0.5f);
    const int h = static_cast<int>(kVirtualHeight * pxScale * 0.5f);
    if (!lightMap_ || lightMap_.get().texture.width != w || lightMap_.get().texture.height != h) {
        lightMap_ = rl::RenderTexture(LoadRenderTexture(w, h));
        SetTextureFilter(lightMap_.get().texture, TEXTURE_FILTER_BILINEAR);
    }
    Camera2D cam = worldCamera(pxScale * 0.5f, {0, 0});

    BeginTextureMode(lightMap_.get());
    ClearBackground(WHITE);
    BeginMode2D(cam);
    const float x0 = static_cast<float>(l.darkFromCol) * kTile;
    const Color dark = rgb(0x120A16);
    DrawRectangleGradientH(static_cast<int>(x0 - 3 * kTile), -200, static_cast<int>(3 * kTile),
                           static_cast<int>(l.heightPx() + 400), WHITE, dark);
    DrawRectangle(static_cast<int>(x0), -200, static_cast<int>(l.widthPx() - x0 + 400),
                  static_cast<int>(l.heightPx() + 400), dark);

    BeginBlendMode(BLEND_ADDITIVE);
    const Texture2D& lt = art_.light();
    const auto light = [&](Vec2 c, float radius, Color col) {
        DrawTexturePro(lt, {0, 0, static_cast<float>(lt.width), static_cast<float>(lt.height)},
                       {c.x - radius, c.y - radius, radius * 2, radius * 2}, {0, 0}, 0, col);
    };
    const Rect kbox = lerp(world.player().prevBox, world.player().body.box, alpha);
    light(kbox.center(), 170.0f, rgb(0xB89070));
    // Kato's paint glows: each block lights its surroundings in its own colours.
    for (const auto& b : world.blocks()) {
        const Rect s = b.solidRect();
        const auto& k = pal::kKitenge[b.palette % 5];
        const float rad = std::max(s.w, s.h) * 0.6f + 110.0f;
        light(s.center(), rad, mix(k[0], WHITE, 0.35f));
        if (s.w > 150.0f) { // long bridges glow along their length
            light({s.x + s.w * 0.2f, s.center().y}, 120.0f, mix(k[1], WHITE, 0.3f));
            light({s.x + s.w * 0.8f, s.center().y}, 120.0f, mix(k[1], WHITE, 0.3f));
        }
    }
    for (const auto& f : world.fruits())
        if (!f.collected) light(f.pos, 70.0f, fade(pal::kFfene, 0.8f));
    for (const auto& f : world.food())
        if (!f.collected) light(f.pos, 60.0f, fade(rgb(0xE07A96), 0.7f));
    for (const auto& m : world.villagers()) // every home's fire is a light in the dark
        light(m.foot + Vec2{0, -30}, 130.0f, rgb(0xF0A060));
    light(l.friendFoot + Vec2{0, -30}, 150.0f, rgb(0xFFB070)); // the friend's warm welcome
    if (const auto& kz = world.umbra()) light(kz->center(), 50.0f, rgb(0x403060));
    EndBlendMode();
    EndMode2D();
    EndTextureMode();
}

void WorldRenderer::draw(const World& world, float alpha, const Letterbox& lb,
                         const std::optional<PaintPreview>& preview, bool paintMode) {
    rlDisableBackfaceCulling();
    paintMode_ = paintMode;
    drawBackground(lb);

    const Camera2D cam = worldCamera(lb.scale, lb.offset);
    BeginMode2D(cam);
    drawTileLayer(world);
    drawGatesAndPlates(world);
    drawPlatforms(world, alpha);
    drawBlocks(world);
    drawCharacters(world, alpha);
    particles_.draw(&ui_);
    drawRoots();

    if (paintMode) { // brush reach: a soft dashed circle around Kato
        const Vec2 kc = lerp(world.player().prevBox, world.player().body.box, alpha).center();
        for (int i = 0; i < 48; i += 2)
            DrawRing(rv(kc), tuning::kPaintReach - 1.5f, tuning::kPaintReach + 1.5f,
                     static_cast<float>(i) * 7.5f, static_cast<float>(i) * 7.5f + 5.0f, 2,
                     fade(pal::kCream, 0.35f));
    }
    if (preview) {
        const Rect r = preview->rect;
        const Color c = preview->valid ? pal::kGood : pal::kBad;
        DrawRectangleRec(rr(r), fade(c, 0.25f));
        // Marching-ants dashed outline
        const float dash = 10.0f;
        const float off = std::fmod(time_ * 40.0f, dash * 2);
        for (float x = r.x - off; x < r.right(); x += dash * 2) {
            const float a = std::max(x, r.x);
            const float b = std::min(x + dash, r.right());
            if (b > a) {
                DrawRectangleRec({a, r.y - 1.5f, b - a, 3}, c);
                DrawRectangleRec({a, r.bottom() - 1.5f, b - a, 3}, c);
            }
        }
        for (float y = r.y - off; y < r.bottom(); y += dash * 2) {
            const float a = std::max(y, r.y);
            const float b = std::min(y + dash, r.bottom());
            if (b > a) {
                DrawRectangleRec({r.x - 1.5f, a, 3, b - a}, c);
                DrawRectangleRec({r.right() - 1.5f, a, 3, b - a}, c);
            }
        }
    }
    EndMode2D();

    // The light map (rendered earlier in prepare()) is composited with MULTIPLY:
    // white = unchanged, dark = darkened.
    if (world.level().darkFromCol >= 0 && lightMap_) {
        const Texture2D& t = lightMap_.get().texture;
        BeginBlendMode(BLEND_MULTIPLIED);
        DrawTexturePro(t, {0, 0, static_cast<float>(t.width), -static_cast<float>(t.height)},
                       rr(lb.destination), {0, 0}, 0, WHITE);
        EndBlendMode();
        // Bloom-ish glow on painted blocks inside the dark (additive, cheap).
        BeginMode2D(cam);
        BeginBlendMode(BLEND_ADDITIVE);
        for (const auto& b : world.blocks()) {
            const Rect s = b.solidRect();
            if (s.right() < static_cast<float>(world.level().darkFromCol) * kTile) continue;
            const auto& k = pal::kKitenge[b.palette % 5];
            DrawRectangleRounded(rr(s.expanded(4)), 0.3f, 4,
                                 fade(k[1], 0.18f + 0.06f * std::sin(time_ * 3)));
        }
        EndBlendMode();
        EndMode2D();
    }

    // Foreground: dark root tendrils hanging close to the "camera" (parallax
    // 1.3x), then the vignette, then a red flash when Kato is hurt.
    Camera2D ui{};
    ui.offset = {lb.offset.x, lb.offset.y};
    ui.zoom = lb.scale;
    BeginMode2D(ui);
    const float fx = -cam_.x * 1.3f;
    constexpr float kSpan = 9 * 431.0f;
    for (int i = 0; i < 9; ++i) {
        float x = std::fmod(fx + static_cast<float>(i) * 431.0f, kSpan);
        if (x < -100) x += kSpan;
        if (x > kVirtualWidth + 100) continue;
        const float len = 60.0f + 110.0f * hash01(i, 3);
        Vec2 prev{x, -10};
        for (int k = 1; k <= 8; ++k) {
            const float t = static_cast<float>(k) / 8.0f;
            const Vec2 p{x + std::sin(time_ * 0.9f + static_cast<float>(i) + t * 3.0f) * 6.0f * t,
                         -10 + len * t};
            DrawLineEx(rv(prev), rv(p), 9.0f * (1.0f - t * 0.8f), fade(rgb(0x120806), 0.9f));
            prev = p;
        }
    }
    // Mood overlays: a cold blue-grey wash and a little dimness in the heavy chapters.
    if (mood_.warmth < 1.0f)
        DrawRectangle(0, 0, 1280, 720, fade(rgb(0x3A4660), (1.0f - mood_.warmth) * 0.28f));
    if (drain_ > 0.01f) // a grey veil pulls every colour towards ash
        DrawRectangle(
            0, 0, 1280, 720,
            fade(rgb(0x5E5C62), drain_ * (world.level().darkFromCol >= 0 ? 0.10f : 0.30f)));
    if (mood_.light < 1.0f)
        DrawRectangle(0, 0, 1280, 720, fade(pal::kNight, (1.0f - mood_.light) * 0.9f));
    const Texture2D& v = art_.vignette();
    DrawTexturePro(v, {0, 0, static_cast<float>(v.width), static_cast<float>(v.height)},
                   {0, 0, kVirtualWidth, kVirtualHeight}, {0, 0}, 0, WHITE);
    if (deathFlash_ > 0.0f)
        DrawRectangle(0, 0, 1280, 720, fade(rgb(0xC0392B), deathFlash_ * 0.35f));
    EndMode2D();
}

} // namespace lumbra
