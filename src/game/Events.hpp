// =============================================================================
//  game/Events.hpp — things that "happened" during one simulation step.
//
//  The game layer must not play sounds or spawn particles (it has no raylib).
//  It writes small GameEvent records into a list, and the platform layer
//  reacts: a Jump event plays the jump sound, puffs dust and buzzes the
//  phone. This is the *observer* idea in its simplest, allocation-free form.
// =============================================================================
#pragma once

#include "core/Vec2.hpp"

namespace lumbra {

enum class EventType {
    Jump,
    Land, ///< strength = impact speed (px/s)
    Footstep,
    Paint, ///< strength = ink spent
    PaintRejected,
    Chomp, ///< Umbra bites a block (crumbs)
    BlockEaten,
    FruitCollected,
    Fed,        ///< Umbra falls asleep
    FeedFailed, ///< too far away / no fruit
    Woke,
    Grew,     ///< someone's pressure made Umbra bigger
    NeedFood, ///< at the exit without enough food (strength = how many are missing)
    Shrunk,   ///< a helper friend shrank Umbra
    PlatePressed,
    PlateReleased,
    Hug, ///< level complete
    Death,
    Full,          ///< Umbra finished a block and is full (drags instead of eating)
    Shove,         ///< Umbra drags a block a little further (strength = block id)
    FoodCollected, ///< strength = food now carried
    Shared,        ///< Kato gave a tuber to a colony member (strength = ink received)
    Greet,         ///< a colony member says hello (strength 1 = already fed)
};

struct GameEvent {
    EventType type;
    Vec2 pos{};
    float strength = 0.0f;
};

} // namespace lumbra
