// =============================================================================
//  game/World.hpp — the whole simulation of one level.
//
//  World::step() advances everything by exactly 1/60 s given one InputFrame.
//  It is completely deterministic: the same level + the same inputs always
//  produce the same result. That is what lets tests/test_playthrough.cpp
//  prove that every level can be solved.
//
//  The World never draws, plays sound, or reads the keyboard. It reports what
//  happened through events() and exposes read-only state for the renderer.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Timer.hpp"
#include "game/Events.hpp"
#include "game/Kizikiza.hpp"
#include "game/Level.hpp"
#include "game/Physics.hpp"

#include <optional>
#include <string>
#include <vector>

namespace alba {

/// What the player is asking for on this step: the "controller state".
/// Keyboard, touch buttons and the test autopilot all produce one of these.
struct InputFrame {
    float moveX = 0.0f; ///< -1 left … +1 right
    bool jumpHeld = false;
    bool jumpPressed = false; ///< true only on the step the button went down
    bool feedPressed = false;
    std::optional<Rect> paint; ///< a finished drag, in world pixels
};

enum class PaintRejection {
    None,
    NoInkInLevel,
    TooSmall,
    NotEnoughInk,
    OverlapsNakato,
    Blocked,
    TooMany,
    OutOfBounds,
    OutOfReach,
    InsideWall,
};
const char* describe(PaintRejection r);

struct PaintOutcome {
    bool accepted = false;
    PaintRejection reason = PaintRejection::None;
    Rect rect;         ///< the snapped rectangle
    float cost = 0.0f; ///< ink it costs (or would have cost)
};

struct Player {
    Body body;
    Rect prevBox;
    int facing = 1;
    Countdown coyote;
    Countdown jumpBuffer;
    bool jumpCutAvailable = false;
    int fruit = 0;
    int food = 0;         ///< tubers carried right now
    int foodGathered = 0; ///< tubers picked up in this level (for the food score)
    float airTime = 0.0f;
    float stepTimer = 0.0f;
};

struct MovingPlatform {
    Rect rect;
    Rect prevRect;
    float minX = 0.0f;
    float maxX = 0.0f;
    float dir = 1.0f;
    float dwell = 0.0f; ///< > 0 while pausing at an end
    Vec2 delta{};       ///< movement during the last step (used to carry riders)
};

struct Fruit {
    Vec2 pos;
    bool collected = false;
};

struct Helper {
    Vec2 foot;
    std::string name;
    float cooldown = 0.0f;
    float hugTime = 0.0f; ///< > 0 while the visit animation plays
};

/// A tuber lying in the tunnels: food for the colony.
struct Food {
    Vec2 pos;
    bool collected = false;
};

/// A colony member, as the simulation sees them.
struct ColonyMember {
    Vec2 foot;
    std::string name;
    bool fed = false;           ///< has Nakato shared a tuber with them?
    float greetCooldown = 0.0f; ///< so "hello" is not repeated every frame
    float cheer = 0.0f;         ///< > 0 while the thank-you animation plays
};

enum class WorldStatus { Playing, Won, Dead };

class World {
public:
    explicit World(Level level);

    void step(const InputFrame& input);

    /// Validate and (if allowed) create a painted block. Public so the touch UI
    /// can preview whether a drag would be accepted.
    PaintOutcome tryPaint(const Rect& raw, bool commit = true);
    [[nodiscard]] static Rect snapPaintRect(const Rect& raw);
    [[nodiscard]] static float paintCost(const Rect& r);

    // ---- read-only state for the renderer, HUD and tests -------------------------
    [[nodiscard]] const Level& level() const { return level_; }
    [[nodiscard]] const Player& player() const { return player_; }
    [[nodiscard]] const std::optional<Kizikiza>& kizikiza() const { return kiz_; }
    [[nodiscard]] const std::vector<PaintBlock>& blocks() const { return blocks_; }
    [[nodiscard]] const std::vector<MovingPlatform>& platforms() const { return platforms_; }
    [[nodiscard]] const std::vector<Fruit>& fruits() const { return fruits_; }
    [[nodiscard]] const std::vector<Helper>& helpers() const { return helpers_; }
    [[nodiscard]] const std::vector<Food>& food() const { return food_; }
    [[nodiscard]] const std::vector<ColonyMember>& colony() const { return colony_; }
    [[nodiscard]] int foodTotal() const { return static_cast<int>(food_.size()); }
    /// Total ink this level has handed out so far (start + shared): the ink meter's full length.
    [[nodiscard]] float inkCapacity() const { return inkCapacity_; }
    [[nodiscard]] const std::vector<GameEvent>& events() const { return events_; }
    [[nodiscard]] Rect friendRect() const;
    [[nodiscard]] WorldStatus status() const { return status_; }
    [[nodiscard]] float time() const { return time_; }
    [[nodiscard]] float statusTime() const { return statusTime_; }
    [[nodiscard]] float inkLeft() const { return ink_; }
    [[nodiscard]] float gateOpen() const { return gateOpen_; }
    [[nodiscard]] bool platePressed() const { return platePressed_; }
    [[nodiscard]] bool canFeed() const;
    [[nodiscard]] bool tileSolid(int col, int row) const;

    /// Collect every solid rectangle overlapping `area`. Public for tests.
    void gatherSolids(const Rect& area, std::vector<Solid>& out, bool includeKizikiza) const;

private:
    void updatePlatforms(float dt);
    void updatePlayer(const InputFrame& in, float dt);
    void updateKizikiza(float dt);
    [[nodiscard]] KizMood shadowMood(float dt);
    [[nodiscard]] bool hasCompany() const;
    void updateGates(float dt);
    void updateInteractions(float dt);
    void tryFeed();
    void updateColony(float dt);
    [[nodiscard]] bool blockFits(const Rect& r, int blockId) const;
    void die();
    Vec2 carryFor(const Body& body) const;

    Level level_;
    Player player_;
    std::optional<Kizikiza> kiz_; ///< std::optional: some levels have no Kizikiza
    std::vector<PaintBlock> blocks_;
    std::vector<MovingPlatform> platforms_;
    std::vector<Fruit> fruits_;
    std::vector<Helper> helpers_;
    std::vector<Food> food_;
    std::vector<ColonyMember> colony_;
    std::vector<GameEvent> events_;
    std::vector<Solid> scratchSolids_; ///< reused every step: no per-frame allocation
    /// Scratch space for blockFits(). `mutable` lets a const member function
    /// reuse it: it is a cache, not part of the World's observable state.
    mutable std::vector<Solid> fitScratch_;
    WorldStatus status_ = WorldStatus::Playing;
    float time_ = 0.0f;
    float statusTime_ = 0.0f;
    float ink_ = 0.0f;
    float inkCapacity_ = 0.0f;
    float gateOpen_ = 0.0f;
    bool platePressed_ = false;
    int nextBlockId_ = 1;
    Vec2 kizCarry_{};
    float restTime_ = 0.0f; ///< seconds Nakato has stood still
    float rushTime_ = 0.0f; ///< seconds she has been running, with little pause
};

} // namespace alba
