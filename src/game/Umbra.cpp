// =============================================================================
//  game/Umbra.cpp — what Umbra does, one small function per state.
//
//  STOP 10 of 15 on the C++ trail. Next: src/game/World.cpp
//
//  Read the drawing at the top of Umbra.hpp first. Then start at Umbra::update:
//  it looks at the state and calls the one function that handles it. That is a
//  STATE MACHINE, and it is how most game characters think.
//
//  POINTERS. findBlock answers with `PaintBlock*`, the ADDRESS of a block:
//
//      PaintBlock* b = findBlock(...);
//      if (!b) ...        nullptr means "there is none", so always check first
//      b->age             follow the address, then reach inside
//
//  Why does Umbra remember a block's `id` and not its address? Because the list
//  of blocks moves things around when one is removed, and an old address would
//  then point at the wrong block. That bug is hard to find, so we avoid it.
//
//  One function here is left empty for you: Umbra::landedOn.
// =============================================================================
#include "game/Umbra.hpp"

#include "core/MathUtil.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lumbra {

using namespace tuning;

const char* stateName(UmbraState s) {
    switch (s) {
    case UmbraState::Follow:
        return "Follow";
    case UmbraState::Hunt:
        return "Hunt";
    case UmbraState::Eat:
        return "Eat";
    case UmbraState::Sleep:
        return "Sleep";
    case UmbraState::Drag:
        return "Drag";
    }
    return "?";
}

Umbra::Umbra(Vec2 spawnCenter, UmbraSize size)
    : size_(size), pos_(spawnCenter), prevPos_(spawnCenter), scale_(build().drawScale) {}

void Umbra::enter(UmbraState s) {
    state_ = s;
    chompTimer_ = 0.0f;
}

std::optional<Rect> Umbra::solidBox() const {
    if (state_ != UmbraState::Sleep) return std::nullopt;
    return body_.box;
}

bool Umbra::feed() {
    if (state_ == UmbraState::Sleep) return false;
    // Eating is interrupted: the half-eaten block stays (and stays solid).
    releasePending_ = targetId_ >= 0;
    enter(UmbraState::Sleep);
    sleep_.start(kUmbraSleepTime);
    body_ = Body{};
    body_.box = Rect{pos_.x - build().bodyW * 0.5f, pos_.y - build().bodyH * 0.5f, build().bodyW,
                     build().bodyH};
    body_.vel = {0.0f, 0.0f};
    return true;
}

bool Umbra::shrink() {
    if (asleep() || size_ == UmbraSize::Small) return false;
    size_ = size_ == UmbraSize::Large ? UmbraSize::Medium : UmbraSize::Small;
    return true;
}

bool Umbra::grow() {
    if (asleep() || size_ == UmbraSize::Large) return false;
    size_ = size_ == UmbraSize::Small ? UmbraSize::Medium : UmbraSize::Large;
    return true;
}

void Umbra::landedOn(float /*impactSpeed*/) {
    // KEITH: write me. Start by un-commenting the parameter name above.
}

PaintBlock* Umbra::findBlock(std::vector<PaintBlock>& blocks, int id) const {
    // std::find_if + a lambda: "the first element for which this is true".
    auto it = std::find_if(blocks.begin(), blocks.end(),
                           [id](const PaintBlock& b) { return b.id == id; });
    return it == blocks.end() ? nullptr : &*it;
}

PaintBlock* Umbra::nearestHuntable(std::vector<PaintBlock>& blocks) const {
    PaintBlock* best = nullptr;
    float bestD = std::numeric_limits<float>::max();
    for (auto& b : blocks) {
        if (b.age < build().huntDelay || b.eaten >= 1.0f) continue;
        float d = 0.0f;
        if (b.barrier) {
            // Part of the level: only a hungry shadow close enough goes for it.
            const Vec2 nearest{clampv(pos_.x, b.rect.left(), b.rect.right()),
                               clampv(pos_.y, b.rect.top(), b.rect.bottom())};
            if (full() || distance(nearest, pos_) > build().barrierReach) continue;
            d = (nearest - pos_).lengthSq();
        } else {
            d = (b.rect.center() - pos_).lengthSq();
            if (b.onPlate) d *= 0.1f; // it cannot leave things on switches alone
        }
        // A full shadow only cares about paint it has not pushed away yet,
        // and it leaves half-eaten blocks alone until it is hungry again.
        if (full() && (b.dragged || b.eaten > 0.0f)) continue;
        // TRY: make Umbra want the FARTHEST block. You need two changes: this
        // comparison, and the value bestD starts with. Why both?
        if (d < bestD) {
            bestD = d;
            best = &b;
        }
    }
    return best;
}

void Umbra::releaseTarget(std::vector<PaintBlock>* blocks) {
    if (blocks && targetId_ >= 0)
        if (PaintBlock* b = findBlock(*blocks, targetId_)) b->beingEaten = false;
    targetId_ = -1;
}

// `dt` is the time since the last step, in seconds (1/60). Everything that moves
// or counts down is multiplied by it.
void Umbra::update(float dt, const View& view, std::vector<GameEvent>& events) {
    prevPos_ = pos_;
    bobPhase_ += dt;
    if (releasePending_) {
        releaseTarget(view.blocks);
        releasePending_ = false;
    }

    full_.tick(dt);
    scale_ = damp(scale_, build().drawScale, 6.0f, dt); // ease the drawn size to its goal

    switch (state_) {
    case UmbraState::Follow:
        updateFollow(dt, view);
        break;
    case UmbraState::Hunt:
        updateHunt(dt, view);
        break;
    case UmbraState::Eat:
        updateEat(dt, view, events);
        break;
    case UmbraState::Sleep:
        updateSleep(dt, view, events);
        break;
    case UmbraState::Drag:
        updateDrag(dt, view, events);
        break;
    }
}

void Umbra::updateFollow(float dt, const View& view) {
    // Float behind and above Kato, with a gentle bob, and swing to the other
    // side when Kato turns around.
    const Vec2 target{view.katoCenter.x - static_cast<float>(view.katoFacing) * kUmbraFollowDX,
                      view.katoCenter.y + kUmbraFollowDY + std::sin(bobPhase_ * 2.2f) * 6.0f};
    pos_.x = damp(pos_.x, target.x, kUmbraFollowRate, dt);
    pos_.y = damp(pos_.y, target.y, kUmbraFollowRate, dt);

    // Hungry? Only when full-size: a small Umbra is too weak to hunt.
    if (!isSmall() && view.blocks) {
        if (PaintBlock* b = nearestHuntable(*view.blocks)) {
            targetId_ = b->id;
            enter(UmbraState::Hunt);
        }
    }
}

void Umbra::updateHunt(float dt, const View& view) {
    PaintBlock* b = view.blocks ? findBlock(*view.blocks, targetId_) : nullptr;
    if (!b || isSmall()) {
        releaseTarget(view.blocks);
        enter(UmbraState::Follow);
        return;
    }
    // Fly to the end of the block nearest to us.
    const float endX =
        pos_.x <= b->rect.center().x ? b->rect.left() + 10.0f : b->rect.right() - 10.0f;
    const Vec2 goal{endX, b->rect.top() - 18.0f};
    const Vec2 to = goal - pos_;
    const float dist = to.length();
    const float stepLen = build().huntSpeed * dt;
    if (dist <= stepLen + 2.0f) {
        pos_ = goal;
        if (full() && !b->dragged && b->eaten <= 0.0f) {
            // Not hungry: grab the block and pull it AWAY from Kato.
            dragDir_ = b->rect.center().x >= view.katoCenter.x ? 1 : -1;
            dragDistance_ = 0.0f;
            enter(UmbraState::Drag);
            return;
        }
        if (full()) { // a block it already pushed: leave it for later
            releaseTarget(view.blocks);
            enter(UmbraState::Follow);
            return;
        }
        if (!b->beingEaten && b->eaten <= 0.0f) b->eatFromLeft = pos_.x <= b->rect.center().x;
        b->beingEaten = true;
        enter(UmbraState::Eat);
        return;
    }
    pos_ += to * (build().huntSpeed / dist) * dt;
}

void Umbra::updateEat(float dt, const View& view, std::vector<GameEvent>& events) {
    PaintBlock* b = view.blocks ? findBlock(*view.blocks, targetId_) : nullptr;
    if (!b || isSmall()) {
        releaseTarget(view.blocks);
        enter(UmbraState::Follow);
        return;
    }
    b->beingEaten = true;
    b->eaten = std::min(1.0f, b->eaten + dt / build().eatTime);
    // Hover over the bitten edge as it moves along the block.
    const Rect solid = b->solidRect();
    const float edgeX = b->eatFromLeft ? solid.left() + 10.0f : solid.right() - 10.0f;
    const Vec2 goal{edgeX, solid.top() - 18.0f};
    pos_.x = damp(pos_.x, goal.x, 14.0f, dt);
    pos_.y = damp(pos_.y, goal.y, 14.0f, dt);

    chompTimer_ -= dt;
    if (chompTimer_ <= 0.0f) {
        chompTimer_ = kUmbraChompInterval;
        events.push_back({EventType::Chomp, {edgeX, solid.top()}, b->eaten});
    }
    if (b->eaten >= 1.0f) {
        // The World removes fully eaten blocks after this update.
        targetId_ = -1;
        full_.start(kUmbraFullTime);
        events.push_back({EventType::Full, pos_, 0.0f});
        enter(UmbraState::Follow);
    }
}

void Umbra::updateDrag(float dt, const View& view, std::vector<GameEvent>& events) {
    PaintBlock* b = view.blocks ? findBlock(*view.blocks, targetId_) : nullptr;
    if (!b || isSmall() || b->beingEaten) {
        releaseTarget(view.blocks);
        enter(UmbraState::Follow);
        return;
    }
    // Try to move the block one step further. Stop when it would bump into
    // something, or after kUmbraDragMax pixels.
    const float step = std::min(kUmbraDragSpeed * dt, kUmbraDragMax - dragDistance_);
    Rect next = b->rect;
    next.x += static_cast<float>(dragDir_) * step;
    const bool fits = !view.blockFits || view.blockFits(next, b->id);
    if (step <= 0.0f || !fits) {
        b->dragged = true; // pushed away: it is left alone until Umbra is hungry
        releaseTarget(view.blocks);
        enter(UmbraState::Follow);
        return;
    }
    b->delta = {next.x - b->rect.x, 0.0f};
    b->rect = next;
    dragDistance_ += step;

    // Umbra sits at the far end of the block, pulling it along.
    const float endX = dragDir_ > 0 ? b->rect.right() + 16.0f : b->rect.left() - 16.0f;
    const Vec2 goal{endX, b->rect.center().y - 10.0f};
    pos_.x = damp(pos_.x, goal.x, 16.0f, dt);
    pos_.y = damp(pos_.y, goal.y, 16.0f, dt);

    chompTimer_ -= dt;
    if (chompTimer_ <= 0.0f) {
        chompTimer_ = kUmbraShoveInterval;
        events.push_back({EventType::Shove,
                          {dragDir_ > 0 ? b->rect.left() : b->rect.right(), b->rect.bottom()},
                          static_cast<float>(b->id)});
    }
}

void Umbra::updateSleep(float dt, const View& view, std::vector<GameEvent>& events) {
    // Heavy and asleep: a real physics body that falls and rests on things.
    if (view.solids) {
        body_.vel.y = std::min(body_.vel.y + kGravity * 1.3f * dt, kMaxFallSpeed);
        const Vec2 delta = Vec2{0.0f, body_.vel.y * dt} + view.groundCarry;
        moveAndCollide(body_, delta, *view.solids);
    }
    pos_ = body_.box.center();

    const bool fellOut = body_.box.top() > view.levelBottom;
    if (sleep_.tick(dt) || fellOut) {
        sleep_.stop();
        enter(UmbraState::Follow);
        events.push_back({EventType::Woke, pos_, 0.0f});
    }
}

} // namespace lumbra

namespace lumbra {

void Umbra::placeBody(Vec2 center) {
    body_.box.x = center.x - body_.box.w * 0.5f;
    body_.box.y = center.y - body_.box.h * 0.5f;
    pos_ = prevPos_ = center;
}

} // namespace lumbra
