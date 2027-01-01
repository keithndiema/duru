// =============================================================================
//  platform/Particles.cpp — dust, sparks, smoke and hearts.
//
//  A fixed array of particles is used again and again in a circle: when it is full,
//  the newest replaces the oldest. No memory is requested while playing, which
//  keeps the game smooth on a cheap phone.
// =============================================================================
#include "platform/Particles.hpp"

#include "core/MathUtil.hpp"
#include "platform/Gfx.hpp"
#include "platform/Ui.hpp"

#include <cmath>

namespace lumbra {

using namespace gfx;

Particle& Particles::spawn() {
    Particle& p = pool_[static_cast<std::size_t>(next_)];
    next_ = (next_ + 1) % kCapacity; // ring buffer: the oldest particle is recycled
    p = Particle{};
    return p;
}

void Particles::clear() {
    for (auto& p : pool_)
        p.life = 0.0f;
}

void Particles::update(float dt) {
    for (auto& p : pool_) {
        if (p.life <= 0.0f) continue;
        p.life -= dt;
        p.vel.y += p.gravity * dt;
        const float d = 1.0f / (1.0f + p.drag * dt);
        p.vel *= d;
        p.pos += p.vel * dt;
        p.rot += p.spin * dt;
    }
}

void Particles::draw(const Ui* ui) const {
    // Two passes: normal particles first, then glowing additive ones.
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 1) BeginBlendMode(BLEND_ADDITIVE);
        for (const auto& p : pool_) {
            if (p.life <= 0.0f || p.additive != (pass == 1)) continue;
            const float t = 1.0f - p.life / p.maxLife; // 0 → 1 over its life
            const float size = lerpf(p.size, p.sizeEnd, t);
            Color c = mix(p.color, p.colorEnd, t);
            c = fade(c, std::min(1.0f, p.life / (p.maxLife * 0.3f)));
            switch (p.shape) {
            case PShape::Circle:
                DrawCircleV(rv(p.pos), size, c);
                break;
            case PShape::Square:
                DrawRectanglePro({p.pos.x, p.pos.y, size * 2, size * 2}, {size, size},
                                 p.rot * RAD2DEG, c);
                break;
            case PShape::Spark: {
                const Vec2 dir = p.vel.normalized() * (size * 3.0f);
                DrawLineEx(rv(p.pos - dir), rv(p.pos + dir), std::max(1.5f, size * 0.6f), c);
                break;
            }
            case PShape::Heart:
                Ui::icon(Icon::Heart, p.pos, size * 2.0f, c);
                break;
            case PShape::Zed:
                if (ui) ui->text("z", {p.pos.x, p.pos.y}, size * 4.0f, c, Align::Center);
                break;
            case PShape::Leaf:
                ellipse(p.pos, size, size * 0.45f, c, 12);
                break;
            }
        }
        if (pass == 1) EndBlendMode();
    }
}

void Particles::dust(Vec2 at, int count, float strength) {
    for (int i = 0; i < count; ++i) {
        Particle& p = spawn();
        const float dir = (i % 2 == 0) ? -1.0f : 1.0f;
        p.pos = at + Vec2{rng_.range(-10, 10), rng_.range(-3, 0)};
        p.vel = {dir * rng_.range(30, 110) * strength, rng_.range(-60, -10) * strength};
        p.life = p.maxLife = rng_.range(0.35f, 0.7f);
        p.size = rng_.range(3, 6) * (0.7f + 0.3f * strength);
        p.sizeEnd = p.size * 2.2f;
        p.drag = 4.0f;
        p.gravity = -20.0f;
        p.color = fade(rgb(0xD9935F), 0.75f);
        p.colorEnd = fade(rgb(0xB8754A), 0.0f);
    }
}

void Particles::paintSplash(Vec2 c, float w, float h, Color a, Color b) {
    const int count = static_cast<int>(clampv((w + h) / 6.0f, 12.0f, 40.0f));
    for (int i = 0; i < count; ++i) {
        Particle& p = spawn();
        p.pos = c + Vec2{rng_.range(-w * 0.5f, w * 0.5f), rng_.range(-h * 0.5f, h * 0.5f)};
        const float ang = rng_.range(0, kTau);
        const float sp = rng_.range(60, 260);
        p.vel = {std::cos(ang) * sp, std::sin(ang) * sp - 80};
        p.life = p.maxLife = rng_.range(0.4f, 0.8f);
        p.size = rng_.range(2.5f, 6.0f);
        p.sizeEnd = 0.5f;
        p.gravity = 700.0f;
        p.drag = 1.5f;
        p.color = rng_.chance(0.5f) ? a : b;
        p.colorEnd = p.color;
        p.shape = rng_.chance(0.3f) ? PShape::Square : PShape::Circle;
        p.spin = rng_.range(-8, 8);
    }
}

void Particles::crumbs(Vec2 at, Color a, Color b, int count) {
    for (int i = 0; i < count; ++i) {
        Particle& p = spawn();
        p.pos = at + Vec2{rng_.range(-8, 8), rng_.range(-4, 4)};
        p.vel = {rng_.range(-120, 120), rng_.range(-220, -40)};
        p.life = p.maxLife = rng_.range(0.5f, 0.9f);
        p.size = rng_.range(2, 4.5f);
        p.sizeEnd = p.size * 0.6f;
        p.gravity = 900.0f;
        p.color = rng_.chance(0.5f) ? a : b;
        p.colorEnd = p.color;
        p.shape = PShape::Square;
        p.spin = rng_.range(-12, 12);
    }
}

void Particles::smoke(Vec2 at, float scale) {
    Particle& p = spawn();
    p.pos = at + Vec2{rng_.range(-14, 14) * scale, rng_.range(-8, 8) * scale};
    p.vel = {rng_.range(-15, 15), rng_.range(-40, -15)};
    p.life = p.maxLife = rng_.range(0.6f, 1.2f);
    p.size = rng_.range(6, 10) * scale;
    p.sizeEnd = p.size * 1.8f;
    p.drag = 1.0f;
    p.color = fade(gfx::pal::kShadowEdge, 0.45f);
    p.colorEnd = fade(gfx::pal::kShadow, 0.0f);
}

void Particles::zed(Vec2 at) {
    Particle& p = spawn();
    p.pos = at;
    p.vel = {rng_.range(10, 30), -38};
    p.life = p.maxLife = 1.6f;
    p.size = rng_.range(4.0f, 5.5f);
    p.sizeEnd = p.size * 1.6f;
    p.color = rgb(0xE9E2FF);
    p.colorEnd = fade(rgb(0xE9E2FF), 0.0f);
    p.shape = PShape::Zed;
}

void Particles::hearts(Vec2 at, int count) {
    for (int i = 0; i < count; ++i) {
        Particle& p = spawn();
        p.pos = at + Vec2{rng_.range(-20, 20), rng_.range(-10, 10)};
        p.vel = {rng_.range(-50, 50), rng_.range(-140, -70)};
        p.life = p.maxLife = rng_.range(1.0f, 1.8f);
        p.size = rng_.range(5, 9);
        p.sizeEnd = p.size * 1.3f;
        p.drag = 1.2f;
        p.color = rng_.chance(0.5f) ? gfx::pal::kDawnPink : rgb(0xFF5D73);
        p.colorEnd = fade(p.color, 0.0f);
        p.shape = PShape::Heart;
    }
}

void Particles::sparkle(Vec2 at, Color c, int count) {
    for (int i = 0; i < count; ++i) {
        Particle& p = spawn();
        p.pos = at;
        const float ang = rng_.range(0, kTau);
        const float sp = rng_.range(80, 240);
        p.vel = {std::cos(ang) * sp, std::sin(ang) * sp};
        p.life = p.maxLife = rng_.range(0.3f, 0.6f);
        p.size = rng_.range(2, 3.5f);
        p.drag = 5.0f;
        p.color = c;
        p.colorEnd = fade(WHITE, 0.0f);
        p.shape = PShape::Spark;
        p.additive = true;
    }
}

void Particles::motes(Vec2 at, float spread) {
    Particle& p = spawn();
    p.pos = at + Vec2{rng_.range(-spread, spread), rng_.range(-spread * 0.5f, spread * 0.5f)};
    p.vel = {rng_.range(-8, 8), rng_.range(-12, -3)};
    p.life = p.maxLife = rng_.range(3.0f, 6.0f);
    p.size = rng_.range(1.0f, 2.2f);
    p.sizeEnd = p.size;
    p.color = fade(gfx::pal::kDawn, 0.55f);
    p.colorEnd = fade(gfx::pal::kDawn, 0.0f);
    p.additive = true;
}

} // namespace lumbra
