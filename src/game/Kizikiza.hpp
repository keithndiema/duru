// =============================================================================
//  game/Kizikiza.hpp — the shadow creature's brain: a finite state machine.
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
//      │ sleep timer ends (14 s)        Nakato feeds a ffene (any state)
//     ┌───────┐ ◀──────────────────────────────────────────────────────
//     │ Sleep │   heavy + solid: falls under gravity, Nakato can stand on it
//     └───────┘
//
//  FULL: for 7 s after finishing a block, Kizikiza is not hungry. It still
//  goes after fresh paint, but instead of eating it, it DRAGS the block away
//  from Nakato until the block bumps into something (or 8 tiles). A dragged
//  block is left alone until Kizikiza is hungry again. Depression does this
//  too: it is not always "taking"; sometimes it just pushes things out of
//  reach. Clever players use it: let the shadow push a block where Nakato
//  cannot reach.
//
//  Extra: shrink() (a friend's kindness) makes Kizikiza small for 16 s.
//  While small it is too weak to hunt or drag, so painted blocks are safe.
//
//  C++ concepts: `enum class` for the states, a `switch` per state, and a
//  class that keeps its data private and exposes read-only accessors
//  (const-correctness: the renderer can LOOK at Kizikiza but not change it).
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Timer.hpp"
#include "core/Vec2.hpp"
#include "game/Events.hpp"
#include "game/Physics.hpp"

#include <functional>
#include <optional>
#include <vector>

namespace alba {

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

    bool eatFromLeft = true; ///< Kizikiza chews from the end nearest to it
    bool dragged = false;    ///< already dragged once while Kizikiza was full
    Vec2 delta{};            ///< movement during the last step (to carry Nakato)

    /// The part that is still solid. Kizikiza eats a block from one END, so
    /// a bridge vanishes progressively towards Nakato: you can see the danger
    /// coming, and when the bitten edge reaches her feet, she falls.
    [[nodiscard]] Rect solidRect() const {
        const float bitten = rect.w * eaten;
        return eatFromLeft ? Rect{rect.x + bitten, rect.y, rect.w - bitten, rect.h}
                           : Rect{rect.x, rect.y, rect.w - bitten, rect.h};
    }
};

enum class KizState { Follow, Hunt, Eat, Sleep, Drag };

const char* stateName(KizState s);

/// How Kizikiza feels, which follows how Nakato moves. The state says what it
/// is doing; the mood says how eagerly it does it.
enum class KizMood {
    Steady,  ///< the usual shadow
    Calm,    ///< Nakato rests, or a friend is near: slow to notice, slow to eat
    Restless ///< Nakato has been rushing: quick to notice, quick to arrive
};

class Kizikiza {
public:
    explicit Kizikiza(Vec2 spawnCenter);

    /// Everything Kizikiza needs to know about the world for one step.
    struct View {
        Vec2 nakatoCenter;
        int nakatoFacing = 1; ///< +1 right, -1 left
        std::vector<PaintBlock>* blocks = nullptr;
        const std::vector<Solid>* solids = nullptr; ///< for falling while asleep
        float levelBottom = 0.0f;
        KizMood mood = KizMood::Steady;
        Vec2 groundCarry{}; ///< platform movement under the sleeping body
        /// Would a dragged block fit at this rectangle? The World answers
        /// (walls, gates, other objects, Nakato). std::function holds any
        /// callable: here a lambda written in World.cpp. Empty = never blocked.
        std::function<bool(const Rect& where, int blockId)> blockFits;
    };

    void update(float dt, const View& view, std::vector<GameEvent>& events);

    /// Nakato offers a ffene. Returns true if Kizikiza fell asleep.
    bool feed();
    void shrink();
    /// Move the sleeping body (used to push it out of walls when it falls asleep).
    void placeBody(Vec2 center);

    // ---- read-only accessors (const member functions) ------------------------
    [[nodiscard]] KizState state() const { return state_; }
    [[nodiscard]] KizMood mood() const { return mood_; }
    /// How old a block must be before Kizikiza notices it, in its current mood.
    [[nodiscard]] float huntDelay() const;
    [[nodiscard]] Vec2 center() const { return pos_; }
    [[nodiscard]] Vec2 prevCenter() const { return prevPos_; }
    [[nodiscard]] bool asleep() const { return state_ == KizState::Sleep; }
    [[nodiscard]] bool shrunk() const { return shrink_.running(); }
    [[nodiscard]] bool full() const { return full_.running(); }
    [[nodiscard]] float fullSecondsLeft() const { return full_.remaining(); }
    [[nodiscard]] int dragDir() const { return dragDir_; }
    [[nodiscard]] float sleepFractionLeft() const { return sleep_.fractionLeft(); }
    [[nodiscard]] float sleepSecondsLeft() const { return sleep_.remaining(); }
    [[nodiscard]] float shrinkSecondsLeft() const { return shrink_.remaining(); }
    [[nodiscard]] float scale() const { return scale_; }
    [[nodiscard]] int targetBlockId() const { return targetId_; }
    [[nodiscard]] const Body& body() const { return body_; }

    /// The solid rectangle while asleep, std::nullopt otherwise.
    [[nodiscard]] std::optional<Rect> solidBox() const;

private:
    void enter(KizState s);
    void updateFollow(float dt, const View& view);
    void updateHunt(float dt, const View& view);
    void updateEat(float dt, const View& view, std::vector<GameEvent>& events);
    void updateSleep(float dt, const View& view, std::vector<GameEvent>& events);
    void updateDrag(float dt, const View& view, std::vector<GameEvent>& events);
    PaintBlock* findBlock(std::vector<PaintBlock>& blocks, int id) const;
    PaintBlock* nearestHuntable(std::vector<PaintBlock>& blocks) const;
    void releaseTarget(std::vector<PaintBlock>* blocks);

    KizState state_ = KizState::Follow;
    KizMood mood_ = KizMood::Steady;
    Vec2 pos_;
    Vec2 prevPos_;
    float bobPhase_ = 0.0f;
    float chompTimer_ = 0.0f;
    float scale_ = 1.0f;
    int targetId_ = -1;
    Countdown sleep_;
    Countdown shrink_;
    Countdown full_;
    int dragDir_ = 1; ///< +1 drags right, -1 left (always away from Nakato)
    float dragDistance_ = 0.0f;
    Body body_; ///< only used while asleep
    bool releasePending_ = false;
};

} // namespace alba
