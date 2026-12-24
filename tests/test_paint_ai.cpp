// tests/test_paint_ai.cpp — painting, ink, Kizikiza's state machine, sleep.
#include "TestUtil.hpp"

#include "game/Autopilot.hpp"
#include "game/Tuning.hpp"

using namespace alba;
using namespace alba::tuning;
using alba::test::stepN;

namespace {
InputFrame paintAt(const Rect& r) {
    InputFrame in;
    in.paint = r;
    return in;
}
/// Kizikiza's state after each of `n` steps, so tests can find transitions.
KizState kizState(const World& w) {
    return w.kizikiza()->state();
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

TEST_CASE("Paint that overlaps Nakato is rejected") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 5);
    const Rect nakato = w.player().body.box;
    const auto out = w.tryPaint({nakato.x - 24, nakato.y, 96, 48});
    CHECK(out.reason == PaintRejection::OverlapsNakato);
}

TEST_CASE("Running out of ink rejects further paint") {
    World w(test::level(test::kFlatLevel));                // 10 ink
    CHECK(w.tryPaint({144, 96, 48 * 4, 48 * 2}).accepted); // 8 ink
    const auto out = w.tryPaint({96, 216, 48 * 3, 48});    // 3 more: too much
    CHECK(out.reason == PaintRejection::NotEnoughInk);
    CHECK(w.inkLeft() == doctest::Approx(2.0f));
}

TEST_CASE("Nakato's brush has a limited reach") {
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
//  Kizikiza: Follow -> Hunt -> Eat -> Follow, and Sleep
// ---------------------------------------------------------------------------
TEST_CASE("Kizikiza follows Nakato with a floating offset") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 180);
    REQUIRE(w.kizikiza().has_value());
    CHECK(kizState(w) == KizState::Follow);
    const Vec2 nakato = w.player().body.box.center();
    const Vec2 kiz = w.kizikiza()->center();
    CHECK(kiz.y < nakato.y - 40); // floats above
    CHECK(kiz.x < nakato.x);      // behind (Nakato faces right)
    CHECK(distance(nakato, kiz) < 120.0f);
}

TEST_CASE("Kizikiza waits ~0.7 s, hunts the block, eats it over ~1.6 s") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 30);
    w.step(paintAt({5 * 48, 5 * 48, 96, 48}));
    REQUIRE(w.blocks().size() == 1);

    // Before the hunt delay it must keep following.
    stepN(w, static_cast<int>(kKizHuntDelay * 60) - 3);
    CHECK(kizState(w) == KizState::Follow);
    stepN(w, 5);
    CHECK(kizState(w) == KizState::Hunt);

    int frames = 0;
    while (kizState(w) == KizState::Hunt && frames < 300) {
        w.step({});
        ++frames;
    }
    CHECK(kizState(w) == KizState::Eat);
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
    CHECK(eatFrames == doctest::Approx(kKizEatTime * 60).epsilon(0.05));
    CHECK(w.blocks().empty());
    CHECK(kizState(w) == KizState::Follow);
}

TEST_CASE("Kizikiza always hunts the nearest block first") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 60);
    const Vec2 kiz = w.kizikiza()->center();
    const Rect nearR{std::floor(kiz.x / 48) * 48 + 96, 5 * 48, 48, 48};
    const Rect farR{6 * 48, 5 * 48, 48, 48};
    // Paint both in the same step so they have the same age.
    REQUIRE(w.tryPaint(farR).accepted);
    REQUIRE(w.tryPaint(nearR).accepted);
    stepN(w, 60);
    REQUIRE(kizState(w) != KizState::Follow);
    const int target = w.kizikiza()->targetBlockId();
    const auto it = std::find_if(w.blocks().begin(), w.blocks().end(),
                                 [&](const PaintBlock& b) { return b.id == target; });
    REQUIRE(it != w.blocks().end());
    CHECK(it->rect == nearR);
}

TEST_CASE("A block being eaten from under Nakato drops her") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 10);
    // A wide, one-tile-high step on the floor to the right of Nakato.
    const Rect step{4 * 48, 6 * 48, 144, 48};
    REQUIRE(w.tryPaint(step).accepted);
    script::Autopilot pilot({script::Jump{1.0f, 20, 10}, script::WalkTo{step.center().x, 10.0f}});
    for (int i = 0; i < 120 && !pilot.finished(); ++i)
        w.step(pilot.next(w));
    REQUIRE(w.player().body.onGround);
    REQUIRE(w.player().body.groundKind == SolidKind::Block);
    CHECK(w.player().body.box.bottom() == doctest::Approx(6 * 48));
    // Stand still while Kizikiza eats it.
    stepN(w, 60 * 5);
    CHECK(w.blocks().empty());
    CHECK(w.player().body.box.bottom() == doctest::Approx(7 * 48)); // fell to the floor
}

TEST_CASE("Feeding needs fruit and closeness; then Kizikiza sleeps ~14 s") {
    World w(test::level(test::kFlatLevel));
    stepN(w, 30);
    InputFrame feed;
    feed.feedPressed = true;
    w.step(feed);
    CHECK(kizState(w) == KizState::Follow); // no fruit yet
    CHECK(std::any_of(w.events().begin(), w.events().end(),
                      [](const GameEvent& e) { return e.type == EventType::FeedFailed; }));

    // Walk right over the jackfruit at column 4.
    InputFrame right;
    right.moveX = 1;
    for (int i = 0; i < 60 && w.player().fruit == 0; ++i)
        w.step(right);
    REQUIRE(w.player().fruit == 1);
    stepN(w, 60); // let Kizikiza catch up
    CHECK(w.canFeed());
    w.step(feed);
    CHECK(kizState(w) == KizState::Sleep);
    CHECK(w.player().fruit == 0);

    int frames = 0;
    while (kizState(w) == KizState::Sleep && frames < 60 * 30) {
        w.step({});
        ++frames;
    }
    CHECK(frames == doctest::Approx(kKizSleepTime * 60).epsilon(0.02));
    CHECK(kizState(w) == KizState::Follow);
}

TEST_CASE("While asleep Kizikiza is heavy and solid: it falls, and Nakato can stand on it") {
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
    REQUIRE(w.kizikiza()->asleep());
    const auto box = w.kizikiza()->solidBox();
    REQUIRE(box.has_value());

    stepN(w, 60); // it drops to the floor
    const Rect rest = *w.kizikiza()->solidBox();
    CHECK(rest.bottom() == doctest::Approx(7 * 48));
    CHECK(w.kizikiza()->body().onGround);

    // Paint cannot be placed on the sleeping body.
    CHECK(w.tryPaint(rest, false).reason == PaintRejection::Blocked);

    // Walk to it and jump on top: Nakato's ground becomes Kizikiza.
    bool stoodOnIt = false;
    for (int i = 0; i < 240 && !stoodOnIt; ++i) {
        InputFrame in;
        const float dx = rest.center().x - w.player().body.box.center().x;
        in.moveX = dx > 8 ? 1.0f : (dx < -8 ? -1.0f : 0.0f);
        in.jumpPressed = (i % 40 == 0);
        in.jumpHeld = (i % 40) < 20; // hold for a full jump
        w.step(in);
        stoodOnIt = w.player().body.onGround && w.player().body.groundKind == SolidKind::Kizikiza;
    }
    CHECK(stoodOnIt);
}

TEST_CASE("Sleeping Kizikiza does not eat; it hunts again after waking") {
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
    CHECK(kizState(w) != KizState::Sleep);
    stepN(w, 60 * 4);
    CHECK(w.blocks().empty());
}

TEST_CASE("A friend's visit shrinks Kizikiza; a small Kizikiza cannot hunt") {
    World w(test::level(R"(name: Helper
ink: 6
---




  K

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
    CHECK(w.kizikiza()->shrunk());
    w.step(paintAt({9 * 48, 5 * 48, 48, 48}));
    stepN(w, 60 * 5);
    CHECK(w.blocks().size() == 1); // safe while Kizikiza is small
    stepN(w, 60 * 14);             // shrink wears off after 16 s
    CHECK_FALSE(w.kizikiza()->shrunk());
    stepN(w, 60 * 4);
    CHECK(w.blocks().empty());
}

TEST_CASE("Pressure plate: Nakato holds the gate open; it closes when she leaves") {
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

TEST_CASE("Kizikiza falling asleep inside a wall is pushed out towards Nakato") {
    World w(test::level(R"(name: Wall
---
          
          
 K        
     ##   
 PJ  ##  F
##########
)"));
    // Collect the fruit, walk up to the wall, then turn LEFT so Kizikiza floats
    // over the wall on Nakato's right.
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
    REQUIRE(w.kizikiza()->asleep());
    const Rect wall{5 * 48, 3 * 48, 96, 96};
    CHECK_FALSE(w.kizikiza()->solidBox()->overlaps(wall));
    stepN(w, 60);
    CHECK(w.kizikiza()->body().onGround);
    CHECK(w.kizikiza()->solidBox()->bottom() == doctest::Approx(5 * 48));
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
