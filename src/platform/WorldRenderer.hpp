// =============================================================================
//  platform/WorldRenderer.hpp — draws a game::World, beautifully and cheaply.
//
//  Layers, back to front:
//    1. far burrow wall      (parallax 0.25: moves slower = further away)
//    2. hanging-root layer   (parallax 0.55)
//    3. the level's tiles    (pre-rendered ONCE into a texture at load),
//       with the village's painted homes and the plants growing on the soil
//    4. objects and characters, particles
//    5. dangling roots in front, light map (dark levels), vignette
//
//  Reading the World is const-only: the renderer can never change the game.
//  It keeps its own *presentation* state (camera, squash & stretch, blink
//  timers, particles), which is updated from the World's events.
// =============================================================================
#pragma once

#include "core/Letterbox.hpp"
#include "core/Rect.hpp"
#include "core/Vec2.hpp"
#include "game/Story.hpp"
#include "game/World.hpp"
#include "platform/Particles.hpp"
#include "platform/RaylibHandles.hpp"

#include <raylib.h>

#include <optional>
#include <vector>

namespace lumbra {

class Art;
class Ui;

/// The rectangle being dragged in paint mode (world coordinates).
struct PaintPreview {
    Rect rect;
    bool valid = false;
    float cost = 0.0f;
    const char* reason = "";
};

class WorldRenderer {
public:
    WorldRenderer(const Art& art, const Ui& ui) : art_(art), ui_(ui) {}

    /// Prepare for a (new or restarted) level: pre-render tiles, snap camera.
    void setLevel(const World& world, float pxScale);
    /// Kato's emotional "weather" for this chapter (see game/Story.hpp):
    /// it tints the burrow and sets how big Umbra is drawn.
    void setMood(const story::Mood& mood) { mood_ = mood; }
    /// React to one simulation step's events (dust, splashes, shake…).
    void onEvents(const World& world);
    /// Advance presentation state by one fixed step.
    void update(const World& world, float dt);
    /// Off-screen passes (the dark levels' light map). raylib cannot nest
    /// render textures, so this must run BEFORE the main canvas pass begins.
    void prepare(const World& world, float alpha, const Letterbox& lb);
    /// Draw everything. `alpha` interpolates between the last two sim steps.
    /// `lb` maps the virtual 1280x720 canvas onto the physical screen.
    void draw(const World& world, float alpha, const Letterbox& lb,
              const std::optional<PaintPreview>& preview, bool paintMode);

    [[nodiscard]] Vec2 screenToWorld(Vec2 virt) const;
    [[nodiscard]] Vec2 worldToScreen(Vec2 world) const;
    void addShake(float amount);
    Particles& particles() { return particles_; }

private:
    void prerenderTiles(const World& world, float pxScale);
    void drawBackground(const Letterbox& lb) const;
    void drawTileLayer(const World& world) const;
    void drawGatesAndPlates(const World& world) const;
    void drawPlatforms(const World& world, float alpha) const;
    void drawBlocks(const World& world) const;
    /// `whole` is the barrier as built, `left` is what Umbra has not eaten yet.
    void drawBarrier(const Rect& whole, const Rect& left, bool trembling) const;
    void drawCharacters(const World& world, float alpha) const;
    void drawRoots() const;
    void drawLightMap(const World& world, float alpha, const Letterbox& lb);
    [[nodiscard]] Camera2D worldCamera(float scale, Vec2 offset) const;

    const Art& art_;
    const Ui& ui_;
    Particles particles_;
    rl::RenderTexture tiles_;
    float tileScale_ = 1.0f;
    rl::RenderTexture lightMap_;

    struct Root {
        Vec2 top;
        float length;
        float thick;
        float phase;
    };
    std::vector<Root> roots_;
    struct GateColumn {
        int col;
        int topRow;
        int rows;
        bool hatch = false; ///< part of a horizontal trapdoor in the floor
    };
    std::vector<GateColumn> gates_;

    // Presentation state
    Vec2 cam_{640, 360};
    float shake_ = 0.0f;
    float time_ = 0.0f;
    float squashX_ = 1.0f;
    float squashY_ = 1.0f;
    float squashVel_ = 0.0f;
    float runPhase_ = 0.0f;
    float runAmount_ = 0.0f;
    float blinkTimer_ = 2.0f;
    float blink_ = 0.0f;
    float smokeTimer_ = 0.0f;
    float zedTimer_ = 0.0f;
    float moteTimer_ = 0.0f;
    float deathFlash_ = 0.0f;
    float drain_ = 0.0f; ///< 0 = full colour, 1 = ash grey (follows Umbra's size)
    float upset_ = 0.0f; ///< > 0 while Kato watches the work being eaten or pushed
    float glad_ = 0.0f;  ///< > 0 after something kind happens
    bool paintMode_ = false;
    story::Mood mood_{};
    int lastFruit_ = 0;
};

} // namespace lumbra
