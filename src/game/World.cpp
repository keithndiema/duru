// =============================================================================
//  game/World.cpp — one level, alive: everything that happens in 1/60 second.
//
//  STOP 11 of 15 on the C++ trail. Next: tests/test_umbra_size.cpp
//
//  A long file, so do not read it from the top. Find World::step and read it like
//  a table of contents: platforms move, Kato moves, Umbra thinks, eaten blocks go
//  away, gates open. Then follow the one call you are most curious about.
//
//  What to notice:
//   * World::tryPaint asks one question at a time and leaves early with the
//     reason. Early returns keep code flat and easy to read.
//   * std::remove_if with a lambda is "throw out every block that...".
//   * Nothing here draws or plays a sound. It only writes down what happened, as
//     events. That is why the tests can run the whole game without a window.
// =============================================================================
#include "game/World.hpp"

#include "core/MathUtil.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>

namespace lumbra {

using namespace tuning;

const char* describe(PaintRejection r) {
    switch (r) {
    case PaintRejection::None:
        return "";
    case PaintRejection::NoInkInLevel:
        return "No paint in this burrow";
    case PaintRejection::TooSmall:
        return "Too small - drag a bigger shape";
    case PaintRejection::NotEnoughInk:
        return "Not enough ink";
    case PaintRejection::OverlapsKato:
        return "Can't paint on top of Kato";
    case PaintRejection::Blocked:
        return "Something is in the way";
    case PaintRejection::TooMany:
        return "Too many blocks at once";
    case PaintRejection::OutOfBounds:
        return "Paint inside the burrow";
    case PaintRejection::OutOfReach:
        return "Too far for your brush";
    case PaintRejection::InsideWall:
        return "Paint in the open, not inside the soil";
    }
    return "";
}

World::World(Level level) : level_(std::move(level)) {
    player_.body.box = Rect::fromBottomCenter(level_.playerFoot, kPlayerW, kPlayerH);
    player_.prevBox = player_.body.box;
    ink_ = level_.ink;
    inkCapacity_ = level_.ink;
    if (level_.umbraSpawn)
        umbra_.emplace(*level_.umbraSpawn, static_cast<UmbraSize>(level_.umbraSize));

    for (const auto& spec : level_.platforms) {
        MovingPlatform p;
        p.rect = spec.rect;
        p.prevRect = spec.rect;
        p.minX = spec.minX;
        p.maxX = spec.maxX;
        platforms_.push_back(p);
    }
    for (const auto& f : level_.fruits)
        fruits_.push_back({f, false});
    for (const auto& h : level_.helpers)
        helpers_.push_back({h.foot, h.name, h.visit, 0.0f, 0.0f});
    for (const auto& f : level_.food)
        food_.push_back({f, false});
    for (const auto& c : level_.villagers)
        villagers_.push_back({c.foot, c.name});

    // Reserve once so step() never allocates (good for a smooth 60 FPS).
    events_.reserve(64);
    scratchSolids_.reserve(128);
    fitScratch_.reserve(64);
    blocks_.reserve(static_cast<std::size_t>(kMaxBlocks) + level_.barriers.size());
    for (const Rect& rect : level_.barriers) {
        PaintBlock b; // a barrier is a block nobody painted, so every block rule applies
        b.id = nextBlockId_++;
        b.rect = rect;
        b.barrier = true;
        blocks_.push_back(b);
    }
}

Rect World::friendRect() const {
    return Rect::fromBottomCenter(level_.friendFoot, 34.0f, 44.0f);
}

bool World::tileSolid(int col, int row) const {
    // The left and right edges of the map are walls; the bottom is a pit.
    if (col < 0 || col >= level_.cols) return true;
    const TileType t = level_.at(col, row);
    if (t == TileType::Soil) return true;
    if (t == TileType::Gate) return gateOpen_ < 0.95f;
    return false;
}

void World::gatherSolids(const Rect& area, std::vector<Solid>& out, bool includeUmbra) const {
    out.clear();
    const int c0 = static_cast<int>(std::floor(area.left() / kTile)) - 1;
    const int c1 = static_cast<int>(std::floor(area.right() / kTile)) + 1;
    const int r0 = std::max(0, static_cast<int>(std::floor(area.top() / kTile)) - 1);
    const int r1 =
        std::min(level_.rows - 1, static_cast<int>(std::floor(area.bottom() / kTile)) + 1);
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c)
            if (tileSolid(c, r)) {
                const bool gate = level_.at(c, r) == TileType::Gate;
                out.push_back(
                    {Level::tileRect(c, r), gate ? SolidKind::Gate : SolidKind::Tile, -1});
            }
    for (const auto& b : blocks_)
        if (b.eaten < 1.0f && b.rect.overlaps(area))
            out.push_back({b.solidRect(), SolidKind::Block, b.id});
    for (std::size_t i = 0; i < platforms_.size(); ++i)
        if (platforms_[i].rect.overlaps(area))
            out.push_back({platforms_[i].rect, SolidKind::Platform, static_cast<int>(i)});
    if (includeUmbra && umbra_)
        if (auto box = umbra_->solidBox()) out.push_back({*box, SolidKind::Umbra, 0});
}

Rect World::snapPaintRect(const Rect& raw) {
    // Snap both corners to the 12 px grid so blocks line up neatly with tiles.
    const auto snap = [](float v) { return std::round(v / kPaintGrid) * kPaintGrid; };
    const float l = snap(raw.left());
    const float t = snap(raw.top());
    const float r = snap(raw.right());
    const float b = snap(raw.bottom());
    return {l, t, r - l, b - t};
}

float World::paintCost(const Rect& r) {
    // TRY: make paint cost twice as much. Which levels can still be finished?
    return r.area() * kInkPerPixelArea;
}

PaintOutcome World::tryPaint(const Rect& raw, bool commit) {
    PaintOutcome out;
    out.rect = snapPaintRect(raw);
    out.cost = paintCost(out.rect);
    const Rect& r = out.rect;

    const auto reject = [&](PaintRejection why) {
        out.reason = why;
        if (commit) events_.push_back({EventType::PaintRejected, r.center(), 0.0f});
        return out;
    };

    if (!level_.hasPaint()) return reject(PaintRejection::NoInkInLevel);
    if (r.w < kPaintMinSide || r.h < kPaintMinSide || r.area() < kPaintMinArea)
        return reject(PaintRejection::TooSmall);
    if (r.left() < 0 || r.right() > level_.widthPx() || r.top() < 0 ||
        r.bottom() > level_.heightPx())
        return reject(PaintRejection::OutOfBounds);
    if (r.overlaps(player_.body.box.expanded(2.0f))) return reject(PaintRejection::OverlapsKato);
    {
        // Brush reach: distance from Kato's centre to the nearest point of the block.
        const Vec2 c = player_.body.box.center();
        const float nx = clampv(c.x, r.left(), r.right());
        const float ny = clampv(c.y, r.top(), r.bottom());
        if ((Vec2{nx, ny} - c).length() > kPaintReach) return reject(PaintRejection::OutOfReach);
    }
    {
        // Paint goes in open burrow, never inside solid soil or a closed gate.
        // (Thorns are fine: a block can lie over them as a bridge.)
        const int c0 = static_cast<int>(std::floor(r.left() / kTile));
        const int c1 = static_cast<int>(std::ceil(r.right() / kTile)) - 1;
        const int r0 = static_cast<int>(std::floor(r.top() / kTile));
        const int r1 = static_cast<int>(std::ceil(r.bottom() / kTile)) - 1;
        for (int row = r0; row <= r1; ++row)
            for (int col = c0; col <= c1; ++col) {
                const TileType t = level_.at(col, row);
                if ((t == TileType::Soil || t == TileType::Gate) && tileSolid(col, row) &&
                    Level::tileRect(col, row).overlaps(r))
                    return reject(PaintRejection::InsideWall);
            }
    }
    const auto painted = std::count_if(blocks_.begin(), blocks_.end(),
                                       [](const PaintBlock& b) { return !b.barrier; });
    if (painted >= kMaxBlocks) return reject(PaintRejection::TooMany);
    for (const auto& b : blocks_)
        if (r.overlaps(b.rect)) return reject(PaintRejection::Blocked);
    for (const auto& p : platforms_)
        if (r.overlaps(p.rect)) return reject(PaintRejection::Blocked);
    if (umbra_)
        if (auto box = umbra_->solidBox(); box && r.overlaps(*box))
            return reject(PaintRejection::Blocked);
    if (r.overlaps(friendRect())) return reject(PaintRejection::Blocked);
    if (out.cost > ink_ + 1e-4f) return reject(PaintRejection::NotEnoughInk);

    out.accepted = true;
    if (commit) {
        ink_ = std::max(0.0f, ink_ - out.cost);
        PaintBlock b;
        b.id = nextBlockId_++;
        b.rect = r;
        b.pattern = b.id % 3;
        b.palette = (b.id * 7) % 5;
        blocks_.push_back(b);
        events_.push_back({EventType::Paint, r.center(), out.cost});
    }
    return out;
}

bool World::canFeed() const {
    if (!umbra_ || umbra_->asleep() || player_.fruit <= 0) return false;
    return distance(player_.body.box.center(), umbra_->center()) <= kUmbraFeedRange;
}

void World::tryFeed() {
    if (!canFeed()) {
        events_.push_back({EventType::FeedFailed, player_.body.box.center(), 0.0f});
        return;
    }
    if (umbra_->feed()) {
        --player_.fruit;
        // Awake, Umbra is a shadow and may drift through walls. Asleep it is
        // solid, so if it fell asleep inside the ground, slide it towards Kato
        // (who is always standing in open space) until it fits.
        Rect box = *umbra_->solidBox();
        const float dir = player_.body.box.center().x < box.center().x ? -1.0f : 1.0f;
        const auto blocked = [this](const Rect& r) {
            gatherSolids(r, scratchSolids_, false);
            for (const Solid& s : scratchSolids_)
                if (s.kind == SolidKind::Tile || s.kind == SolidKind::Gate)
                    if (s.rect.overlaps(r)) return true;
            return false;
        };
        for (int i = 0; i < 64 && blocked(box); ++i)
            box.x += dir * 4.0f;
        umbra_->placeBody(box.center());
        events_.push_back({EventType::Fed, umbra_->center(), 0.0f});
    }
}

Vec2 World::carryFor(const Body& body) const {
    if (!body.onGround) return {};
    if (body.groundKind == SolidKind::Platform && body.groundIndex >= 0 &&
        body.groundIndex < static_cast<int>(platforms_.size()))
        return platforms_[static_cast<std::size_t>(body.groundIndex)].delta;
    if (body.groundKind == SolidKind::Block) // a block Umbra is dragging carries its rider
        for (const auto& b : blocks_)
            if (b.id == body.groundIndex) return b.delta;
    if (body.groundKind == SolidKind::Umbra) return umbraCarry_;
    return {};
}

void World::die() {
    if (status_ != WorldStatus::Playing) return;
    status_ = WorldStatus::Dead;
    statusTime_ = 0.0f;
    events_.push_back({EventType::Death, player_.body.box.center(), 0.0f});
}

// -----------------------------------------------------------------------------
//  One fixed step
// -----------------------------------------------------------------------------
void World::step(const InputFrame& input) {
    const float dt = kStep;
    events_.clear();
    statusTime_ += dt;
    player_.prevBox = player_.body.box;

    updatePlatforms(dt);

    if (status_ == WorldStatus::Playing) {
        time_ += dt;
        if (input.paint) tryPaint(*input.paint, true);
        if (input.feedPressed) tryFeed();
        updatePlayer(input, dt);
    } else if (status_ == WorldStatus::Won) {
        // Let Kato settle into the hug: no input, just gravity.
        updatePlayer(InputFrame{}, dt);
    }

    // Each block's movement is measured afresh every step (Umbra may drag one).
    // Kato already used last step's movement above, to ride along.
    for (auto& b : blocks_) {
        b.age += dt;
        b.delta = {};
    }
    updateUmbra(dt);

    // Remove fully eaten blocks: the classic erase-remove idiom.
    const auto firstGone =
        std::remove_if(blocks_.begin(), blocks_.end(), [this](const PaintBlock& b) {
            if (b.eaten >= 1.0f) {
                events_.push_back({EventType::BlockEaten, b.rect.center(), 0.0f});
                return true;
            }
            return false;
        });
    blocks_.erase(firstGone, blocks_.end());

    updateGates(dt);
    if (status_ == WorldStatus::Playing) updateInteractions(dt);
}

void World::updatePlatforms(float dt) {
    for (auto& p : platforms_) {
        p.prevRect = p.rect;
        if (p.dwell > 0.0f) {
            p.dwell -= dt;
            p.delta = {};
            continue;
        }
        float nx = p.rect.x + p.dir * kPlatformSpeed * dt;
        if (nx <= p.minX) {
            nx = p.minX;
            p.dir = 1.0f;
            p.dwell = kPlatformDwell;
        } else if (nx >= p.maxX) {
            nx = p.maxX;
            p.dir = -1.0f;
            p.dwell = kPlatformDwell;
        }
        p.delta = {nx - p.rect.x, 0.0f};
        p.rect.x = nx;
    }
}

void World::updatePlayer(const InputFrame& in, float dt) {
    Body& body = player_.body;
    const bool wasGrounded = body.onGround;

    // ---- Timers: coyote time and jump buffer --------------------------------
    // Coyote time: for 0.1 s after walking off a ledge you can still jump,
    // like the cartoon coyote who hangs in the air before falling.
    if (body.onGround)
        player_.coyote.start(kCoyoteTime);
    else
        player_.coyote.tick(dt);
    // Jump buffer: a press up to 0.12 s BEFORE landing is remembered and
    // fires on touchdown, so the game never "eats" an early tap.
    if (in.jumpPressed)
        player_.jumpBuffer.start(kJumpBufferTime);
    else
        player_.jumpBuffer.tick(dt);

    // ---- Horizontal: accelerate towards the target speed ------------------------
    const float move = clampv(in.moveX, -1.0f, 1.0f);
    const float target = move * kRunSpeed;
    const bool accelerating = std::fabs(move) > 0.01f;
    const float rate = body.onGround ? (accelerating ? kGroundAccel : kGroundDecel)
                                     : (accelerating ? kAirAccel : kAirDecel);
    body.vel.x = approach(body.vel.x, target, rate * dt);
    if (move > 0.01f) player_.facing = 1;
    if (move < -0.01f) player_.facing = -1;

    // ---- Jump ----------------------------------------------------------------------
    if (player_.jumpBuffer.running() && (body.onGround || player_.coyote.running())) {
        body.vel.y = -kJumpVelocity;
        body.onGround = false;
        player_.jumpBuffer.stop();
        player_.coyote.stop();
        player_.jumpCutAvailable = true;
        events_.push_back({EventType::Jump, body.box.bottomCenter(), 0.0f});
    }
    // Variable jump height: let go early and you keep only 45% of the
    // upward speed, so a tap is a hop and a hold is a full jump.
    if (player_.jumpCutAvailable && !in.jumpHeld && body.vel.y < 0.0f) {
        body.vel.y *= kJumpCutMul;
        player_.jumpCutAvailable = false;
    }
    if (body.vel.y >= 0.0f) player_.jumpCutAvailable = false;

    // ---- Gravity (heavier when falling: snappier, less floaty) -----------------
    const float g = body.vel.y < 0.0f ? kGravity : kGravity * kFallGravityMul;
    body.vel.y = std::min(body.vel.y + g * dt, kMaxFallSpeed);

    // ---- Move and collide -------------------------------------------------------------
    const Vec2 carry = carryFor(body);
    const Vec2 delta = body.vel * dt + carry;
    gatherSolids(body.box.translated(delta).expanded(kTile), scratchSolids_, true);
    const MoveResult res = moveAndCollide(body, delta, scratchSolids_);

    if (res.landed) {
        events_.push_back({EventType::Land, body.box.bottomCenter(), res.impactSpeed});
        player_.airTime = 0.0f;
        if (umbra_ && body.groundKind == SolidKind::Umbra) umbra_->landedOn(res.impactSpeed);
    }
    if (!body.onGround) player_.airTime += dt;

    // Footsteps (dust puffs and soft sounds) while running on the ground.
    if (body.onGround && wasGrounded && std::fabs(body.vel.x) > 60.0f) {
        player_.stepTimer -= dt;
        if (player_.stepTimer <= 0.0f) {
            player_.stepTimer = 0.24f;
            events_.push_back(
                {EventType::Footstep, body.box.bottomCenter(), std::fabs(body.vel.x)});
        }
    }
}

void World::updateUmbra(float dt) {
    if (!umbra_) return;
    Umbra::View view;
    view.katoCenter = player_.body.box.center();
    view.katoFacing = player_.facing;
    view.blocks = &blocks_;
    view.levelBottom = level_.heightPx() + kFallDeathMargin;
    // A lambda that captures `this`: Umbra can ask "does a block fit
    // here?" without knowing anything about tiles, gates or Kato.
    view.blockFits = [this](const Rect& r, int id) { return blockFits(r, id); };

    const Vec2 before = umbra_->center();
    if (umbra_->asleep()) {
        const Body& kb = umbra_->body();
        view.groundCarry = carryFor(kb);
        gatherSolids(kb.box.expanded(kTile), scratchSolids_, false);
        view.solids = &scratchSolids_;
    }
    umbra_->update(dt, view, events_);
    umbraCarry_ = umbra_->asleep() ? umbra_->center() - before : Vec2{};
}

bool World::blockFits(const Rect& r, int blockId) const {
    if (r.left() < 0.0f || r.right() > level_.widthPx()) return false;
    // Walls and closed gates. (Tiles the block already overlapped when it was
    // painted do not count, the same rule as for bodies in Physics.hpp.)
    std::vector<Solid>& solids = fitScratch_;
    gatherSolids(r, solids, true);
    Rect before = r;
    for (const auto& b : blocks_)
        if (b.id == blockId) before = b.rect;
    for (const Solid& s : solids) {
        if (s.kind == SolidKind::Block && s.index == blockId) continue;
        if (s.rect.overlaps(r) && !s.rect.overlaps(before)) return false;
    }
    // Never shove a block into Kato or onto a friend.
    if (r.overlaps(player_.body.box.expanded(-1.0f))) return false;
    if (r.overlaps(friendRect())) return false;
    return true;
}

void World::updateGates(float dt) {
    // A plate is pressed while Kato, the (heavy, sleeping) Umbra or a painted
    // block rests on it.
    bool pressed = false;
    const Rect katoBox = player_.body.box;
    const std::optional<Rect> umbraBox = umbra_ ? umbra_->solidBox() : std::nullopt;
    for (auto& b : blocks_)
        b.onPlate = false;
    for (int r = 0; r < level_.rows; ++r)
        for (int c = 0; c < level_.cols; ++c) {
            const TileType plate = level_.at(c, r);
            if (plate != TileType::Plate && plate != TileType::HeavyPlate) continue;
            const Rect cell = Level::tileRect(c, r);
            const Rect sensor{cell.x + 4.0f, cell.y + kTile * 0.6f, kTile - 8.0f,
                              kTile * 0.4f + 1.0f};
            const bool umbraOn = umbraBox && umbraBox->overlaps(sensor);
            if (plate == TileType::HeavyPlate) { // only the full weight of a large Umbra
                pressed = pressed || (umbraOn && umbra_->size() == UmbraSize::Large);
                continue;
            }
            if (katoBox.overlaps(sensor) || (umbraOn && !umbra_->isSmall())) pressed = true;
            // Painted blocks are solid paint: they can hold a plate down too.
            for (auto& b : blocks_)
                if (b.eaten < 1.0f && b.solidRect().overlaps(sensor)) pressed = b.onPlate = true;
        }
    if (pressed != platePressed_)
        events_.push_back(
            {pressed ? EventType::PlatePressed : EventType::PlateReleased, katoBox.center(), 0.0f});
    platePressed_ = pressed;

    float target = pressed ? 1.0f : 0.0f;
    // Never close a gate on top of Kato.
    if (!pressed) {
        const int c0 = static_cast<int>(katoBox.left() / kTile);
        const int c1 = static_cast<int>(katoBox.right() / kTile);
        const int r0 = static_cast<int>(katoBox.top() / kTile);
        const int r1 = static_cast<int>(katoBox.bottom() / kTile);
        for (int r = r0; r <= r1; ++r)
            for (int c = c0; c <= c1; ++c)
                if (level_.at(c, r) == TileType::Gate && Level::tileRect(c, r).overlaps(katoBox))
                    target = gateOpen_;
    }
    gateOpen_ = approach(gateOpen_, target, kGateSpeed * dt);
}

void World::updateVillagers(float dt) {
    const Rect box = player_.body.box;
    for (auto& m : villagers_) {
        m.greetCooldown = std::max(0.0f, m.greetCooldown - dt);
        m.cheer = std::max(0.0f, m.cheer - dt);
        const Rect mr = Rect::fromBottomCenter(m.foot, 44.0f, 44.0f);
        if (!mr.overlaps(box)) continue;
        if (!m.fed && player_.food > 0) {
            // Sharing: one tuber each. Kindness comes back: they share paint.
            --player_.food;
            m.fed = true;
            m.cheer = 1.6f;
            ink_ += level_.shareInk;
            inkCapacity_ += level_.shareInk;
            events_.push_back({EventType::Shared, m.foot, level_.shareInk});
        } else if (m.greetCooldown <= 0.0f) {
            events_.push_back({EventType::Greet, m.foot, m.fed ? 1.0f : 0.0f});
        }
        m.greetCooldown = kVillagerGreetGap; // stays "just greeted" while Kato is near
    }
}

void World::updateInteractions(float dt) {
    const Rect box = player_.body.box;

    // Fruit
    for (auto& f : fruits_) {
        if (f.collected) continue;
        const float dx = std::max({box.left() - f.pos.x, 0.0f, f.pos.x - box.right()});
        const float dy = std::max({box.top() - f.pos.y, 0.0f, f.pos.y - box.bottom()});
        if (dx * dx + dy * dy <= kFruitRadius * kFruitRadius) {
            f.collected = true;
            ++player_.fruit;
            events_.push_back(
                {EventType::FruitCollected, f.pos, static_cast<float>(player_.fruit)});
        }
    }

    // Tubers: food for the village. Kato carries them until Kato meets someone.
    for (auto& f : food_) {
        if (f.collected) continue;
        const float dx = std::max({box.left() - f.pos.x, 0.0f, f.pos.x - box.right()});
        const float dy = std::max({box.top() - f.pos.y, 0.0f, f.pos.y - box.bottom()});
        if (dx * dx + dy * dy <= kFoodRadius * kFoodRadius) {
            f.collected = true;
            ++player_.food;
            ++player_.foodGathered;
            events_.push_back({EventType::FoodCollected, f.pos, static_cast<float>(player_.food)});
        }
    }
    updateVillagers(dt);

    // Visits: someone who listens shrinks Umbra, someone who presses makes it grow.
    // Each visit counts once: Kato has to walk away before the next one counts.
    for (auto& h : helpers_) {
        h.cooldown = std::max(0.0f, h.cooldown - dt);
        h.hugTime = std::max(0.0f, h.hugTime - dt);
        const Rect hr = Rect::fromBottomCenter(h.foot, 40.0f, 44.0f);
        if (!hr.overlaps(box)) continue;
        if (h.cooldown <= 0.0f) {
            const bool listens = h.visit == Visit::Listens;
            h.hugTime = 1.2f;
            if (umbra_) listens ? umbra_->shrink() : umbra_->grow();
            events_.push_back({listens ? EventType::Shrunk : EventType::Grew, h.foot, 0.0f});
        }
        h.cooldown = kHelperCooldown;
    }

    // Thorns (amaggwa): the hurt zone is the lower part of the tile.
    const Rect hurt = box.expanded(-3.0f);
    const int c0 = static_cast<int>(std::floor(hurt.left() / kTile));
    const int c1 = static_cast<int>(std::floor(hurt.right() / kTile));
    const int r0 = static_cast<int>(std::floor(hurt.top() / kTile));
    const int r1 = static_cast<int>(std::floor(hurt.bottom() / kTile));
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c)
            if (level_.at(c, r) == TileType::Thorns) {
                const Rect t = Level::tileRect(c, r);
                const Rect spikes{t.x + 6.0f, t.y + kTile * 0.45f, kTile - 12.0f, kTile * 0.55f};
                if (hurt.overlaps(spikes)) {
                    die();
                    return;
                }
            }

    // Falling out of the burrow.
    if (box.top() > level_.heightPx() + kFallDeathMargin * 0.25f) {
        die();
        return;
    }

    // The exit: a friend waits there with a basket that must have enough food.
    needFoodCooldown_ = std::max(0.0f, needFoodCooldown_ - dt);
    if (!box.overlaps(friendRect())) return;
    if (!hasEnoughFood()) {
        if (needFoodCooldown_ <= 0.0f)
            events_.push_back({EventType::NeedFood, level_.friendFoot,
                               static_cast<float>(level_.need - player_.foodGathered)});
        needFoodCooldown_ = 1.0f; // stays quiet while Kato keeps standing there
    } else {
        status_ = WorldStatus::Won;
        statusTime_ = 0.0f;
        events_.push_back({EventType::Hug, level_.friendFoot, 0.0f});
    }
}

} // namespace lumbra
