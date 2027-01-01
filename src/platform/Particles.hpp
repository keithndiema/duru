// =============================================================================
//  platform/Particles.hpp — a fixed-size particle pool.
//
//  Paint splashes, landing dust, crumbs when Umbra eats, smoke wisps,
//  sleepy "z"s, hug hearts… all come from this one pool.
//
//  Performance idea: the pool is a std::array allocated ONCE. Spawning a
//  particle reuses the oldest slot (a ring buffer), so there are zero heap
//  allocations per frame, which matters for a steady 60 FPS on a budget phone.
// =============================================================================
#pragma once

#include "core/Rng.hpp"
#include "core/Vec2.hpp"

#include <raylib.h>

#include <array>

namespace lumbra {

class Ui;

enum class PShape : unsigned char { Circle, Square, Spark, Heart, Zed, Leaf };

struct Particle {
    Vec2 pos;
    Vec2 vel;
    float life = 0.0f; ///< seconds left (<= 0 = dead)
    float maxLife = 1.0f;
    float size = 4.0f;
    float sizeEnd = 0.0f;
    float rot = 0.0f;
    float spin = 0.0f;
    float gravity = 0.0f;
    float drag = 0.0f;
    Color color{};
    Color colorEnd{};
    PShape shape = PShape::Circle;
    bool additive = false; ///< glowing particles add light instead of covering
};

class Particles {
public:
    static constexpr int kCapacity = 900;

    Particle& spawn();
    void update(float dt);
    void draw(const Ui* ui) const;
    void clear();

    // ---- ready-made effects ---------------------------------------------------
    void dust(Vec2 at, int count, float strength);
    void paintSplash(Vec2 center, float w, float h, Color a, Color b);
    void crumbs(Vec2 at, Color a, Color b, int count);
    void smoke(Vec2 at, float scale);
    void zed(Vec2 at);
    void hearts(Vec2 at, int count);
    void sparkle(Vec2 at, Color c, int count);
    void motes(Vec2 at, float spread);

    Rng& rng() { return rng_; }

private:
    std::array<Particle, kCapacity> pool_{};
    int next_ = 0;
    Rng rng_{2025};
};

} // namespace lumbra
