// tests/test_drag.cpp — a FULL Kizikiza drags paint away instead of eating it.
//
// The rule (game/Kizikiza.hpp): after finishing a block, Kizikiza is full for
// kKizFullTime seconds. A full shadow still goes after fresh paint, but it
// pulls the block AWAY from Nakato until it bumps into something (or has
// dragged it kKizDragMax pixels). Once hungry again it eats as before.
#include "TestUtil.hpp"

#include "game/Autopilot.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>

using namespace alba;
using namespace alba::tuning;
using namespace alba::script;
using alba::test::stepN;

namespace {

// A wide, flat room. Nakato starts on the left, Kizikiza floats above her.
const char* kRoom = R"(name: Room
ink: 30
---
#                              #
#                              #
#                              #
#  K                           #
#                              #
# P                          F #
################################
)";

// The same room with a wall in the middle, 4 tiles right of the block.
const char* kRoomWithWall = R"(name: Wall
ink: 30
---
#                              #
#                              #
#                              #
#  K                           #
#          #                   #
# P        #                 F #
################################
)";

constexpr float T = kTile;

InputFrame paintAt(const Rect& r) {
    InputFrame in;
    in.paint = r;
    return in;
}

/// Step until `pred` is true (or give up after `limit` steps). Returns success.
template <typename Pred> bool stepUntil(World& w, Pred pred, int limit = 60 * 20) {
    for (int i = 0; i < limit; ++i) {
        if (pred(w)) return true;
        w.step({});
    }
    return pred(w);
}

/// Feed Kizikiza a block high above Nakato and wait until it has eaten it:
/// now it is full.
void makeFull(World& w) {
    const float above = std::floor(w.player().body.box.center().x / T) * T;
    w.step(paintAt({above, 0, T, T}));
    REQUIRE(w.blocks().size() == 1);
    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->full(); }));
    REQUIRE(w.blocks().empty());
}

const PaintBlock* blockById(const World& w, int id) {
    for (const auto& b : w.blocks())
        if (b.id == id) return &b;
    return nullptr;
}

} // namespace

TEST_CASE("Finishing a block makes Kizikiza full, and says so with an event") {
    World w(test::level(kRoom));
    w.step(paintAt({3 * T, 0, T, T}));
    bool sawFull = false;
    for (int i = 0; i < 60 * 10 && !sawFull; ++i) {
        w.step({});
        for (const auto& e : w.events())
            sawFull = sawFull || e.type == EventType::Full;
    }
    CHECK(sawFull);
    CHECK(w.kizikiza()->full());
    CHECK(w.kizikiza()->fullSecondsLeft() == doctest::Approx(kKizFullTime).epsilon(0.05));
}

TEST_CASE("A full Kizikiza drags fresh paint AWAY from Nakato instead of eating it") {
    World w(test::level(kRoom));
    makeFull(w);
    const Rect start{4 * T, 5 * T, 2 * T, T}; // on the floor, right of Nakato
    w.step(paintAt(start));
    const int id = w.blocks().back().id;

    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->state() == KizState::Drag; }));
    CHECK(w.kizikiza()->dragDir() == 1); // Nakato is on the left, so it pulls right
    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->state() == KizState::Follow; }));

    const PaintBlock* b = blockById(w, id);
    REQUIRE(b != nullptr);
    CHECK(b->dragged);
    CHECK(b->eaten == 0.0f); // not a bite taken
    // It gave up after kKizDragMax pixels (nothing was in the way).
    CHECK(b->rect.x == doctest::Approx(start.x + kKizDragMax).epsilon(0.01));
    CHECK(b->rect.y == start.y); // dragged sideways only
}

TEST_CASE("A dragged block is left alone while Kizikiza stays full") {
    World w(test::level(kRoom));
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    const int id = w.blocks().back().id;
    REQUIRE(stepUntil(w, [id](const World& x) {
        const PaintBlock* b = blockById(x, id);
        return b && b->dragged;
    }));
    // A couple more seconds of being full: it must not go back for it.
    const float left = w.kizikiza()->fullSecondsLeft();
    stepN(w, static_cast<int>((left - 0.5f) * 60.0f));
    REQUIRE(blockById(w, id) != nullptr);
    CHECK(blockById(w, id)->eaten == 0.0f);
    CHECK(w.kizikiza()->state() == KizState::Follow);
}

TEST_CASE("Once hungry again, Kizikiza eats the block it dragged") {
    World w(test::level(kRoom));
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    const int id = w.blocks().back().id;
    REQUIRE(stepUntil(w, [id](const World& x) { return blockById(x, id) == nullptr; }, 60 * 30));
}

TEST_CASE("Dragging stops when the block bumps into a wall") {
    World w(test::level(kRoomWithWall)); // wall at column 11
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    const int id = w.blocks().back().id;
    REQUIRE(stepUntil(w, [id](const World& x) {
        const PaintBlock* b = blockById(x, id);
        return b && b->dragged;
    }));
    const PaintBlock* b = blockById(w, id);
    CHECK(b->rect.right() <= 11 * T + 0.01f);                        // pressed up against the wall…
    CHECK(b->rect.right() > 11 * T - kKizDragSpeed * kStep - 0.01f); // …but not inside it
}

TEST_CASE("Paint on Nakato's RIGHT is pulled right; paint on her LEFT is pulled left") {
    // Start Nakato in the middle so there is room on both sides.
    const char* mid = R"(name: Mid
ink: 30
---
#                              #
#                              #
#                              #
#              K               #
#                              #
#              P             F #
################################
)";
    World w(test::level(mid));
    makeFull(w);
    const float nakatoX = w.player().body.box.center().x;
    w.step(paintAt({nakatoX - 4 * T, 5 * T, 2 * T, T})); // to her left
    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->state() == KizState::Drag; }));
    CHECK(w.kizikiza()->dragDir() == -1);
}

TEST_CASE("A block being dragged carries Nakato along if she stands on it") {
    World w(test::level(kRoom));
    makeFull(w);
    // A low slab just ahead of her, then she hops onto it.
    w.step(paintAt({3 * T, 5 * T + 24, 3 * T, 24}));
    const int id = w.blocks().back().id;
    Autopilot pilot({JumpTo{4.5f * T, 12, {}}});
    for (int i = 0; i < 120 && !pilot.finished(); ++i)
        w.step(pilot.next(w));
    REQUIRE(w.player().body.onGround);
    REQUIRE(w.player().body.groundKind == SolidKind::Block);

    const float before = w.player().body.box.x;
    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->state() == KizState::Drag; }));
    stepN(w, 60); // one second of dragging
    CHECK(w.player().body.box.x > before + 0.8f * kKizDragSpeed);
    CHECK(w.player().body.onGround); // still standing on it, not slid off
    CHECK(blockById(w, id)->rect.x > 3 * T + 100.0f);
}

TEST_CASE("A block is never dragged into Nakato") {
    // She chases the block while it is dragged away, and keeps bumping into
    // it. The block must stop rather than end up overlapping her.
    World w(test::level(kRoom));
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    REQUIRE(stepUntil(w, [](const World& x) { return x.kizikiza()->state() == KizState::Drag; }));
    for (int i = 0; i < 60 * 4; ++i) {
        InputFrame in;
        in.moveX = 1.0f; // she runs after the block, into its path
        w.step(in);
        for (const auto& b : w.blocks())
            CHECK_FALSE(b.solidRect().overlaps(w.player().body.box.expanded(-1.0f)));
    }
}

TEST_CASE("A shrunken (comforted) Kizikiza is too weak to drag") {
    const char* withHelper = R"(name: Hug
ink: 30
---
#                              #
#                              #
#                              #
#  K                           #
#                              #
# PM                         F #
################################
)";
    World w(test::level(withHelper));
    // A few steps right and she is hugging the helper.
    InputFrame right;
    right.moveX = 1.0f;
    stepN(w, 12, right);
    stepN(w, 30);
    REQUIRE(w.kizikiza()->shrunk());
    w.step(paintAt({5 * T, 5 * T, 2 * T, T}));
    stepN(w, 60 * 3);
    CHECK(w.kizikiza()->state() == KizState::Follow);
    CHECK(w.blocks().back().rect.x == 5 * T); // not moved
}

TEST_CASE("Kizikiza's state names include Drag (used by the debug trace)") {
    CHECK(std::string(stateName(KizState::Drag)) == "Drag");
}
