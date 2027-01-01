// =============================================================================
//  game/Umbra.hpp — the shadow creature's brain: a finite state machine.
//
//               block aged >= 0.7 s                reached block
//     ┌────────┐ ─────────────────────▶ ┌──────┐ ──── hungry ─▶ ┌─────┐
//     │ Follow │                        │ Hunt │                │ Eat │
//     └────────┘ ◀──── block gone ───── └──────┘                └─────┘
//      ▲  ▲  ▲                              │ full                 │
//      │  │  │                              ▼                      │
//      │  │  │   hit something /        ┌──────┐                   │
//      │  │  └── dragged 8 tiles ────── │ Drag │                   │
//      │  │                             └──────┘                   │
//      │  └──────────── block fully eaten (1.6 s): now FULL ───────┘
//      │
//      │ sleep timer ends (14 s)        Kato feeds a ffene (any state)
//     ┌───────┐ ◀──────────────────────────────────────────────────────
//     │ Sleep │   heavy + solid: falls under gravity, Kato can stand on it
//     └───────┘
//
//  FULL: for 7 s after finishing a block, Umbra is not hungry. It still
//  goes after fresh paint, but instead of eating it, it DRAGS the block away
//  from Kato until the block bumps into something (or 8 tiles). A dragged
//  block is left alone until Umbra is hungry again. Depression does this
//  too: it is not always "taking"; sometimes it just pushes things out of
//  reach. Clever players use it: let the shadow push a block where Kato
//  cannot reach.
//
//  SIZE: small, medium or large. Someone who listens makes it one size
//  smaller; scolding, pressure and "just cheer up" make it one size bigger.
//    small   too weak to hunt, so paint is safe; asleep, too light for a plate
//    medium  hunts, eats and drags; asleep, a step that holds a plate down
//    large   notices sooner, flies and eats faster; asleep, a tall step that
//            holds down even a heavy plate
//
//  BARRIERS are blocks nobody painted: only a hungry Umbra can clear them.
//
//  C++ concepts: `enum class` for the states, a `switch` per state, and a
//  class that keeps its data private and exposes read-only accessors
//  (const-correctness: the renderer can LOOK at Umbra but not change it).
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Timer.hpp"
#include "core/Vec2.hpp"
#include "game/Events.hpp"
#include "game/Physics.hpp"
#include "game/Tuning.hpp"

#include <functional>
#include <optional>
#include <vector>

namespace lumbra {

/// A painted block. Lives in World::blocks_. `id` is stable, unlike the index,
/// which changes when earlier blocks are erased.
struct PaintBlock {
    int id = 0;
    Rect rect;
    float age = 0.0f;   ///< seconds since painted
    float eaten = 0.0f; ///< 0 = whole, 1 = gone
    bool beingEaten = false;
    int pattern = 0; ///< which kitenge pattern the renderer uses
    int palette = 0; ///< which colour set

    bool eatFromLeft = true; ///< Umbra chews from the end nearest to it
    bool barrier = false;    ///< part of the level: Umbra can eat it, never drag it
    bool onPlate = false;    ///< resting on a plate: Umbra goes for these first
    bool dragged = false;    ///< already dragged once while Umbra was full
    Vec2 delta{};            ///< movement during the last step (to carry Kato)

    /// The part that is still solid. Umbra eats a block from one END, so
    /// a bridge vanishes progressively towards Kato: you can see the danger
    /// coming, and when the bitten edge reaches Kato's feet, Kato falls.
    [[nodiscard]] Rect solidRect() const {
        const float bitten = rect.w * eaten;
        return eatFromLeft ? Rect{rect.x + bitten, rect.y, rect.w - bitten, rect.h}
                           : Rect{rect.x, rect.y, rect.w - bitten, rect.h};
    }
};

enum class UmbraSize { Small, Medium, Large };

enum class UmbraState { Follow, Hunt, Eat, Sleep, Drag };

const char* stateName(UmbraState s);

class Umbra {
public:
    explicit Umbra(Vec2 spawnCenter, UmbraSize size = UmbraSize::Medium);

    /// Everything Umbra needs to know about the world for one step.
    struct View {
        Vec2 katoCenter;
        int katoFacing = 1; ///< +1 right, -1 left
        std::vector<PaintBlock>* blocks = nullptr;
        const std::vector<Solid>* solids = nullptr; ///< for falling while asleep
        float levelBottom = 0.0f;
        Vec2 groundCarry{}; ///< platform movement under the sleeping body
        /// Would a dragged block fit at this rectangle? The World answers
        /// (walls, gates, other objects, Kato). std::function holds any
        /// callable: here a lambda written in World.cpp. Empty = never blocked.
        std::function<bool(const Rect& where, int blockId)> blockFits;
    };

    void update(float dt, const View& view, std::vector<GameEvent>& events);

    /// Kato offers a ffene. Returns true if Umbra fell asleep.
    bool feed();
    /// One size smaller / bigger. Returns false if nothing changed (it is
    /// already at the limit, or asleep: a sleeping shadow hears nothing).
    bool shrink();
    bool grow();
    /// Something landed on the sleeping Umbra at `impactSpeed` px/s. Does that
    /// wake it? KEITH: this behaviour is yours to write; see exercise "Startle"
    /// in docs/LEARNING_GUIDE.md. Until then nothing ever wakes it early.
    void landedOn(float impactSpeed);
    /// Move the sleeping body (used to push it out of walls when it falls asleep).
    void placeBody(Vec2 center);

    // ---- read-only accessors (const member functions) ------------------------
    [[nodiscard]] UmbraState state() const { return state_; }
    [[nodiscard]] Vec2 center() const { return pos_; }
    [[nodiscard]] Vec2 prevCenter() const { return prevPos_; }
    [[nodiscard]] bool asleep() const { return state_ == UmbraState::Sleep; }
    [[nodiscard]] UmbraSize size() const { return size_; }
    [[nodiscard]] const tuning::UmbraBuild& build() const {
        return tuning::kUmbraBuilds[static_cast<std::size_t>(size_)];
    }
    [[nodiscard]] bool isSmall() const { return size_ == UmbraSize::Small; }
    [[nodiscard]] bool full() const { return full_.running(); }
    [[nodiscard]] float fullSecondsLeft() const { return full_.remaining(); }
    [[nodiscard]] int dragDir() const { return dragDir_; }
    [[nodiscard]] float sleepFractionLeft() const { return sleep_.fractionLeft(); }
    [[nodiscard]] float sleepSecondsLeft() const { return sleep_.remaining(); }
    [[nodiscard]] float scale() const { return scale_; }
    [[nodiscard]] int targetBlockId() const { return targetId_; }
    [[nodiscard]] const Body& body() const { return body_; }

    /// The solid rectangle while asleep, std::nullopt otherwise.
    [[nodiscard]] std::optional<Rect> solidBox() const;

private:
    void enter(UmbraState s);
    void updateFollow(float dt, const View& view);
    void updateHunt(float dt, const View& view);
    void updateEat(float dt, const View& view, std::vector<GameEvent>& events);
    void updateSleep(float dt, const View& view, std::vector<GameEvent>& events);
    void updateDrag(float dt, const View& view, std::vector<GameEvent>& events);
    PaintBlock* findBlock(std::vector<PaintBlock>& blocks, int id) const;
    PaintBlock* nearestHuntable(std::vector<PaintBlock>& blocks) const;
    void releaseTarget(std::vector<PaintBlock>* blocks);

    UmbraState state_ = UmbraState::Follow;
    UmbraSize size_ = UmbraSize::Medium;
    Vec2 pos_;
    Vec2 prevPos_;
    float bobPhase_ = 0.0f;
    float chompTimer_ = 0.0f;
    float scale_ = 1.0f;
    int targetId_ = -1;
    Countdown sleep_;
    Countdown full_;
    int dragDir_ = 1; ///< +1 drags right, -1 left (always away from Kato)
    float dragDistance_ = 0.0f;
    Body body_; ///< only used while asleep
    bool releasePending_ = false;
};

} // namespace lumbra
