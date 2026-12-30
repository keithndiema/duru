// tests/test_drag.cpp — a FULL Umbra drags paint away instead of eating it.
//
// The rule (game/Umbra.hpp): after finishing a block, Umbra is full for
// kUmbraFullTime seconds. A full shadow still goes after fresh paint, but it
// pulls the block AWAY from Kato until it bumps into something (or has
// dragged it kUmbraDragMax pixels). Once hungry again it eats as before.
#include "TestUtil.hpp"

#include "game/Autopilot.hpp"
#include "game/Tuning.hpp"

#include <algorithm>
#include <cmath>

using namespace lumbra;
using namespace lumbra::tuning;
using namespace lumbra::script;
using lumbra::test::stepN;

namespace {

// A wide, flat room. Kato starts on the left, Umbra floats above her.
const char* kRoom = R"(name: Room
ink: 30
---
#                              #
#                              #
#                              #
#  U                           #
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
#  U                           #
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

/// Feed Umbra a block high above Kato and wait until it has eaten it:
/// now it is full.
void makeFull(World& w) {
    const float above = std::floor(w.player().body.box.center().x / T) * T;
    w.step(paintAt({above, 0, T, T}));
    REQUIRE(w.blocks().size() == 1);
    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->full(); }));
    REQUIRE(w.blocks().empty());
}

const PaintBlock* blockById(const World& w, int id) {
    for (const auto& b : w.blocks())
        if (b.id == id) return &b;
    return nullptr;
}

} // namespace

TEST_CASE("Finishing a block makes Umbra full, and says so with an event") {
    World w(test::level(kRoom));
    w.step(paintAt({3 * T, 0, T, T}));
    bool sawFull = false;
    for (int i = 0; i < 60 * 10 && !sawFull; ++i) {
        w.step({});
        for (const auto& e : w.events())
            sawFull = sawFull || e.type == EventType::Full;
    }
    CHECK(sawFull);
    CHECK(w.umbra()->full());
    CHECK(w.umbra()->fullSecondsLeft() == doctest::Approx(kUmbraFullTime).epsilon(0.05));
}

TEST_CASE("A full Umbra drags fresh paint AWAY from Kato instead of eating it") {
    World w(test::level(kRoom));
    makeFull(w);
    const Rect start{4 * T, 5 * T, 2 * T, T}; // on the floor, right of Kato
    w.step(paintAt(start));
    const int id = w.blocks().back().id;

    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->state() == UmbraState::Drag; }));
    CHECK(w.umbra()->dragDir() == 1); // Kato is on the left, so it pulls right
    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->state() == UmbraState::Follow; }));

    const PaintBlock* b = blockById(w, id);
    REQUIRE(b != nullptr);
    CHECK(b->dragged);
    CHECK(b->eaten == 0.0f); // not a bite taken
    // It gave up after kUmbraDragMax pixels (nothing was in the way).
    CHECK(b->rect.x == doctest::Approx(start.x + kUmbraDragMax).epsilon(0.01));
    CHECK(b->rect.y == start.y); // dragged sideways only
}

TEST_CASE("A dragged block is left alone while Umbra stays full") {
    World w(test::level(kRoom));
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    const int id = w.blocks().back().id;
    REQUIRE(stepUntil(w, [id](const World& x) {
        const PaintBlock* b = blockById(x, id);
        return b && b->dragged;
    }));
    // A couple more seconds of being full: it must not go back for it.
    const float left = w.umbra()->fullSecondsLeft();
    stepN(w, static_cast<int>((left - 0.5f) * 60.0f));
    REQUIRE(blockById(w, id) != nullptr);
    CHECK(blockById(w, id)->eaten == 0.0f);
    CHECK(w.umbra()->state() == UmbraState::Follow);
}

TEST_CASE("Once hungry again, Umbra eats the block it dragged") {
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
    CHECK(b->rect.right() <= 11 * T + 0.01f); // pressed up against the wall…
    CHECK(b->rect.right() > 11 * T - kUmbraDragSpeed * kStep - 0.01f); // …but not inside it
}

TEST_CASE("Paint on Kato's RIGHT is pulled right; paint on her LEFT is pulled left") {
    // Start Kato in the middle so there is room on both sides.
    const char* mid = R"(name: Mid
ink: 30
---
#                              #
#                              #
#                              #
#              U               #
#                              #
#              P             F #
################################
)";
    World w(test::level(mid));
    makeFull(w);
    const float katoX = w.player().body.box.center().x;
    w.step(paintAt({katoX - 4 * T, 5 * T, 2 * T, T})); // to her left
    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->state() == UmbraState::Drag; }));
    CHECK(w.umbra()->dragDir() == -1);
}

TEST_CASE("A block being dragged carries Kato along if she stands on it") {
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
    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->state() == UmbraState::Drag; }));
    stepN(w, 60); // one second of dragging
    CHECK(w.player().body.box.x > before + 0.8f * kUmbraDragSpeed);
    CHECK(w.player().body.onGround); // still standing on it, not slid off
    CHECK(blockById(w, id)->rect.x > 3 * T + 100.0f);
}

TEST_CASE("A block is never dragged into Kato") {
    // She chases the block while it is dragged away, and keeps bumping into
    // it. The block must stop rather than end up overlapping her.
    World w(test::level(kRoom));
    makeFull(w);
    w.step(paintAt({4 * T, 5 * T, 2 * T, T}));
    REQUIRE(stepUntil(w, [](const World& x) { return x.umbra()->state() == UmbraState::Drag; }));
    for (int i = 0; i < 60 * 4; ++i) {
        InputFrame in;
        in.moveX = 1.0f; // she runs after the block, into its path
        w.step(in);
        for (const auto& b : w.blocks())
            CHECK_FALSE(b.solidRect().overlaps(w.player().body.box.expanded(-1.0f)));
    }
}

TEST_CASE("A shrunken (comforted) Umbra is too weak to drag") {
    const char* withHelper = R"(name: Hug
ink: 30
---
#                              #
#                              #
#                              #
#  U                           #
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
    REQUIRE(w.umbra()->isSmall());
    w.step(paintAt({5 * T, 5 * T, 2 * T, T}));
    stepN(w, 60 * 3);
    CHECK(w.umbra()->state() == UmbraState::Follow);
    CHECK(w.blocks().back().rect.x == 5 * T); // not moved
}

TEST_CASE("Umbra's state names include Drag (used by the debug trace)") {
    CHECK(std::string(stateName(UmbraState::Drag)) == "Drag");
}
