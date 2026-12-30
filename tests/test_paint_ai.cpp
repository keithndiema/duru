// tests/test_paint_ai.cpp — painting, ink, Umbra's state machine, sleep.
#include "TestUtil.hpp"

#include "game/Autopilot.hpp"
#include "game/Tuning.hpp"

using namespace lumbra;
using namespace lumbra::tuning;
using lumbra::test::stepN;

namespace {
InputFrame paintAt(const Rect& r) {
    InputFrame in;
    in.paint = r;
    return in;
}
/// Umbra's state after each of `n` steps, so tests can find transitions.
UmbraState umbraState(const World& w) {
    return w.umbra()->state();
}
} // namespace

// ---------------------------------------------------------------------------
//  Painting and ink
// ---------------------------------------------------------------------------
TEST_CASE("Painting a block spends ink by area and creates a solid") {
    World w(test::level(test::kFlatLevel));
    const float before = w.inkLeft();
    const Rect r{3 * 48, 4 * 48, 96, 48}; // 2 tiles of area
    w.step(paintAt(r));
    REQUIRE(w.blocks().size() == 1);
    CHECK(w.blocks()[0].rect == r);
    CHECK(before - w.inkLeft() == doctest::Approx(2.0f));
    std::vector<Solid> solids;
    w.gatherSolids(r, solids, false);
    CHECK(std::any_of(solids.begin(), solids.end(),
                      [](const Solid& s) { return s.kind == SolidKind::Block; }));
}

TEST_CASE("Painted rectangles snap to the 12 px grid") {
    const Rect s = World::snapPaintRect({101, 49, 50, 45});
    CHECK(s == Rect{96, 48, 60, 48});
}

TEST_CASE("Tiny scribbles are rejected and cost nothing") {
    World w(test::level(test::kFlatLevel));
    const auto out = w.tryPaint({480, 200, 12, 60});
    CHECK_FALSE(out.accepted);
    CHECK(out.reason == PaintRejection::TooSmall);
    CHECK(w.blocks().empty());
    CHECK(w.inkLeft() == doctest::Approx(10.0f));
}

TEST_CASE("Paint that overlaps Kato is rejected") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 5);
    const Rect kato = w.player().body.box;
    const auto out = w.tryPaint({kato.x - 24, kato.y, 96, 48});
    CHECK(out.reason == PaintRejection::OverlapsKato);
}

TEST_CASE("Running out of ink rejects further paint") {
    World w(test::level(test::kFlatLevel));                // 10 ink
    CHECK(w.tryPaint({144, 96, 48 * 4, 48 * 2}).accepted); // 8 ink
    const auto out = w.tryPaint({96, 216, 48 * 3, 48});    // 3 more: too much
    CHECK(out.reason == PaintRejection::NotEnoughInk);
    CHECK(w.inkLeft() == doctest::Approx(2.0f));
}

TEST_CASE("Kato's brush has a limited reach") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 5);
    CHECK(w.tryPaint({20 * 48, 5 * 48, 48, 48}).reason == PaintRejection::OutOfReach);
    CHECK(w.tryPaint({4 * 48, 5 * 48, 48, 48}).accepted);
}

TEST_CASE("Levels with no ink refuse to paint") {
    World w(test::level("name: n\n---\n P   F\n######\n"));
    CHECK(w.tryPaint({96, 0, 96, 48}).reason == PaintRejection::NoInkInLevel);
}

// ---------------------------------------------------------------------------
//  Umbra: Follow -> Hunt -> Eat -> Follow, and Sleep
// ---------------------------------------------------------------------------
TEST_CASE("Umbra follows Kato with a floating offset") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 180);
    REQUIRE(w.umbra().has_value());
    CHECK(umbraState(w) == UmbraState::Follow);
    const Vec2 kato = w.player().body.box.center();
    const Vec2 umbra = w.umbra()->center();
    CHECK(umbra.y < kato.y - 40); // floats above
    CHECK(umbra.x < kato.x);      // behind (Kato faces right)
    CHECK(distance(kato, umbra) < 120.0f);
}

TEST_CASE("Umbra waits ~0.7 s, hunts the block, eats it over ~1.6 s") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 30);
    w.step(paintAt({5 * 48, 5 * 48, 96, 48}));
    REQUIRE(w.blocks().size() == 1);

    // Before the hunt delay it must keep following.
    stepN(w, static_cast<int>(kUmbraHuntDelay * 60) - 3);
    CHECK(umbraState(w) == UmbraState::Follow);
    stepN(w, 5);
    CHECK(umbraState(w) == UmbraState::Hunt);

    int frames = 0;
    while (umbraState(w) == UmbraState::Hunt && frames < 300) {
        w.step({});
        ++frames;
    }
    CHECK(umbraState(w) == UmbraState::Eat);
    CHECK(w.blocks()[0].beingEaten);

    int eatFrames = 0;
    bool sawCrumbs = false;
    bool eaten = false;
    while (!eaten && eatFrames < 300) {
        w.step({});
        ++eatFrames;
        for (const auto& e : w.events()) {
            sawCrumbs = sawCrumbs || e.type == EventType::Chomp;
            eaten = eaten || e.type == EventType::BlockEaten;
        }
    }
    CHECK(eaten);
    CHECK(sawCrumbs);
    CHECK(eatFrames == doctest::Approx(kUmbraEatTime * 60).epsilon(0.05));
    CHECK(w.blocks().empty());
    CHECK(umbraState(w) == UmbraState::Follow);
}

TEST_CASE("Umbra always hunts the nearest block first") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 60);
    const Vec2 umbra = w.umbra()->center();
    const Rect nearR{std::floor(umbra.x / 48) * 48 + 96, 5 * 48, 48, 48};
    const Rect farR{6 * 48, 5 * 48, 48, 48};
    // Paint both in the same step so they have the same age.
    REQUIRE(w.tryPaint(farR).accepted);
    REQUIRE(w.tryPaint(nearR).accepted);
    stepN(w, 60);
    REQUIRE(umbraState(w) != UmbraState::Follow);
    const int target = w.umbra()->targetBlockId();
    const auto it = std::find_if(w.blocks().begin(), w.blocks().end(),
                                 [&](const PaintBlock& b) { return b.id == target; });
    REQUIRE(it != w.blocks().end());
    CHECK(it->rect == nearR);
}

TEST_CASE("A block being eaten from under Kato drops her") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 10);
    // A wide, one-tile-high step on the floor to the right of Kato.
    const Rect step{4 * 48, 6 * 48, 144, 48};
    REQUIRE(w.tryPaint(step).accepted);
    script::Autopilot pilot({script::Jump{1.0f, 20, 10}, script::WalkTo{step.center().x, 10.0f}});
    for (int i = 0; i < 120 && !pilot.finished(); ++i)
        w.step(pilot.next(w));
    REQUIRE(w.player().body.onGround);
    REQUIRE(w.player().body.groundKind == SolidKind::Block);
    CHECK(w.player().body.box.bottom() == doctest::Approx(6 * 48));
    // Stand still while Umbra eats it.
    stepN(w, 60 * 5);
    CHECK(w.blocks().empty());
    CHECK(w.player().body.box.bottom() == doctest::Approx(7 * 48)); // fell to the floor
}

TEST_CASE("Feeding needs fruit and closeness; then Umbra sleeps ~14 s") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 30);
    InputFrame feed;
    feed.feedPressed = true;
    w.step(feed);
    CHECK(umbraState(w) == UmbraState::Follow); // no fruit yet
    CHECK(std::any_of(w.events().begin(), w.events().end(),
                      [](const GameEvent& e) { return e.type == EventType::FeedFailed; }));

    // Walk right over the jackfruit at column 4.
    InputFrame right;
    right.moveX = 1;
    for (int i = 0; i < 60 && w.player().fruit == 0; ++i)
        w.step(right);
    REQUIRE(w.player().fruit == 1);
    stepN(w, 60); // let Umbra catch up
    CHECK(w.canFeed());
    w.step(feed);
    CHECK(umbraState(w) == UmbraState::Sleep);
    CHECK(w.player().fruit == 0);

    int frames = 0;
    while (umbraState(w) == UmbraState::Sleep && frames < 60 * 30) {
        w.step({});
        ++frames;
    }
    CHECK(frames == doctest::Approx(kUmbraSleepTime * 60).epsilon(0.02));
    CHECK(umbraState(w) == UmbraState::Follow);
}

TEST_CASE("While asleep Umbra is heavy and solid: it falls, and Kato can stand on it") {
    World w(test::level(test::kFlatLevel));
    // Collect the fruit, then feed.
    InputFrame right;
    right.moveX = 1;
    for (int i = 0; i < 90 && w.player().fruit == 0; ++i)
        w.step(right);
    stepN(w, 60);
    InputFrame feed;
    feed.feedPressed = true;
    w.step(feed);
    REQUIRE(w.umbra()->asleep());
    const auto box = w.umbra()->solidBox();
    REQUIRE(box.has_value());

    stepN(w, 60); // it drops to the floor
    const Rect rest = *w.umbra()->solidBox();
    CHECK(rest.bottom() == doctest::Approx(7 * 48));
    CHECK(w.umbra()->body().onGround);

    // Paint cannot be placed on the sleeping body.
    CHECK(w.tryPaint(rest, false).reason == PaintRejection::Blocked);

    // Walk to it and jump on top: Kato's ground becomes Umbra.
    bool stoodOnIt = false;
    for (int i = 0; i < 240 && !stoodOnIt; ++i) {
        InputFrame in;
        const float dx = rest.center().x - w.player().body.box.center().x;
        in.moveX = dx > 8 ? 1.0f : (dx < -8 ? -1.0f : 0.0f);
        in.jumpPressed = (i % 40 == 0);
        in.jumpHeld = (i % 40) < 20; // hold for a full jump
        w.step(in);
        stoodOnIt = w.player().body.onGround && w.player().body.groundKind == SolidKind::Umbra;
    }
    CHECK(stoodOnIt);
}

TEST_CASE("Sleeping Umbra does not eat; it hunts again after waking") {
    World w(test::level(test::kFlatLevel));
    InputFrame right;
    right.moveX = 1;
    for (int i = 0; i < 90 && w.player().fruit == 0; ++i)
        w.step(right);
    stepN(w, 60);
    InputFrame feed;
    feed.feedPressed = true;
    w.step(feed);
    w.step(paintAt({8 * 48, 4 * 48, 48, 48}));
    stepN(w, 60 * 10);
    CHECK(w.blocks().size() == 1);
    CHECK(w.blocks()[0].eaten == 0.0f);
    stepN(w, 60 * 5); // wakes at 14 s
    CHECK(umbraState(w) != UmbraState::Sleep);
    stepN(w, 60 * 4);
    CHECK(w.blocks().empty());
}

TEST_CASE("A friend's visit shrinks Umbra; a small Umbra cannot hunt") {
    World w(test::level(R"(name: Helper
ink: 6
---




  U

 P M                        F
##############################
)"));
    InputFrame right;
    right.moveX = 1;
    bool shrunkEvent = false;
    for (int i = 0; i < 60; ++i) {
        w.step(right);
        for (const auto& e : w.events())
            shrunkEvent = shrunkEvent || e.type == EventType::Shrunk;
    }
    CHECK(shrunkEvent);
    CHECK(w.umbra()->shrunk());
    w.step(paintAt({9 * 48, 5 * 48, 48, 48}));
    stepN(w, 60 * 5);
    CHECK(w.blocks().size() == 1); // safe while Umbra is small
    stepN(w, 60 * 14);             // shrink wears off after 16 s
    CHECK_FALSE(w.umbra()->shrunk());
    stepN(w, 60 * 4);
    CHECK(w.blocks().empty());
}

TEST_CASE("Pressure plate: Kato holds the gate open; it closes when she leaves") {
    World w(test::level(R"(name: Gate
---

     G
 P O G   F
##########
)"));
    CHECK_FALSE(w.platePressed());
    InputFrame right;
    right.moveX = 1;
    for (int i = 0; i < 60 && !w.platePressed(); ++i)
        w.step(right);
    CHECK(w.platePressed());
    stepN(w, 30);
    CHECK(w.gateOpen() == doctest::Approx(1.0f));
    InputFrame left;
    left.moveX = -1;
    stepN(w, 30, left);
    CHECK_FALSE(w.platePressed());
    stepN(w, 30);
    CHECK(w.gateOpen() == doctest::Approx(0.0f));
}

TEST_CASE("Umbra falling asleep inside a wall is pushed out towards Kato") {
    World w(test::level(R"(name: Wall
---
          
          
 U        
     ##   
 PJ  ##  F
##########
)"));
    // Collect the fruit, walk up to the wall, then turn LEFT so Umbra floats
    // over the wall on Kato's right.
    InputFrame right;
    right.moveX = 1;
    stepN(w, 50, right);
    InputFrame left;
    left.moveX = -0.1f;
    w.step(left);
    stepN(w, 90);
    REQUIRE(w.player().fruit == 1);
    InputFrame feed;
    feed.feedPressed = true;
    w.step(feed);
    REQUIRE(w.umbra()->asleep());
    const Rect wall{5 * 48, 3 * 48, 96, 96};
    CHECK_FALSE(w.umbra()->solidBox()->overlaps(wall));
    stepN(w, 60);
    CHECK(w.umbra()->body().onGround);
    CHECK(w.umbra()->solidBox()->bottom() == doctest::Approx(5 * 48));
}

TEST_CASE("Paint must go in open burrow, not inside soil (thorns are fine)") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 5);
    const float floorY = w.player().body.box.bottom(); // top of the soil
    // Sinking into the floor by even 12 px is refused...
    CHECK(w.tryPaint({4 * 48, floorY - 36, 96, 48}).reason == PaintRejection::InsideWall);
    // ...but resting exactly on it is fine.
    CHECK(w.tryPaint({4 * 48, floorY - 48, 96, 48}).accepted);
    // A bridge lying over thorns is allowed.
    World t(test::level("name: t\nink: 9\n---\n           \n P       F \n###^^^#####\n"));
    CHECK(t.tryPaint({3 * 48, 2 * 48, 3 * 48, 24}).accepted);
}
