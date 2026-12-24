// tests/test_physics.cpp — collision, landing, jump height and game feel.
#include "TestUtil.hpp"

#include "game/Physics.hpp"
#include "game/Tuning.hpp"

using namespace alba;
using namespace alba::tuning;
using alba::test::stepN;

TEST_CASE("A falling body lands on a tile and reports the impact") {
    std::vector<Solid> solids{{{0, 100, 100, 20}, SolidKind::Tile, -1}};
    Body b;
    b.box = {40, 50, 20, 20};
    b.vel = {0, 600};
    MoveResult r = moveAndCollide(b, {0, 40}, solids); // would sink 10 px into the tile
    CHECK(r.landed);
    CHECK(r.impactSpeed == doctest::Approx(600));
    CHECK(b.onGround);
    CHECK(b.box.bottom() == doctest::Approx(100)); // flush on top
    CHECK(b.vel.y == 0);
    // Resting on it next step is not a new "landing".
    b.vel.y = 10;
    r = moveAndCollide(b, {0, 1}, solids);
    CHECK_FALSE(r.landed);
    CHECK(b.onGround);
}

TEST_CASE("Horizontal moves stop flush against walls; ceilings stop jumps") {
    std::vector<Solid> solids{{{100, 0, 20, 100}, SolidKind::Tile, -1},
                              {{0, -20, 200, 20}, SolidKind::Tile, -1}};
    Body b;
    b.box = {70, 50, 20, 20};
    b.vel = {300, 0};
    moveAndCollide(b, {25, 0}, solids);
    CHECK(b.box.right() == doctest::Approx(100));
    CHECK(b.hitWall);
    CHECK(b.vel.x == 0);

    b.box = {10, 5, 20, 20};
    b.vel = {0, -500};
    moveAndCollide(b, {0, -10}, solids);
    CHECK(b.hitCeiling);
    CHECK(b.box.top() == doctest::Approx(0));
}

TEST_CASE("Axis separation slides along floors instead of sticking at seams") {
    // Two floor tiles side by side: moving diagonally down-right across the
    // seam must not catch on the second tile's corner.
    std::vector<Solid> solids{{{0, 100, 48, 48}, SolidKind::Tile, -1},
                              {{48, 100, 48, 48}, SolidKind::Tile, -1}};
    Body b;
    b.box = {30, 60, 30, 40};
    b.vel = {200, 50};
    b.onGround = true;
    moveAndCollide(b, {10, 2}, solids);
    CHECK(b.box.x == doctest::Approx(40));
    CHECK(b.onGround);
}

TEST_CASE("Solids that already overlap the body are ignored (no getting stuck)") {
    std::vector<Solid> solids{{{0, 0, 50, 50}, SolidKind::Kizikiza, 0}};
    Body b;
    b.box = {10, 10, 20, 20};
    moveAndCollide(b, {5, 5}, solids);
    CHECK(b.box.x == doctest::Approx(15));
}

TEST_CASE("Jump height maths: full jump reaches ~2.6 tiles, tap jump is much lower") {
    // v = sqrt(2gh) should give exactly the designed height.
    CHECK(kJumpVelocity * kJumpVelocity / (2 * kGravity) == doctest::Approx(kMaxJumpHeight));

    const auto peak = [](int holdFrames) {
        World w(test::level(test::kFlatLevel));
        stepN(w, 5); // settle on the floor
        const float startFoot = w.player().body.box.bottom();
        float best = 0;
        InputFrame in;
        in.jumpPressed = true;
        for (int f = 0; f < 90; ++f) {
            in.jumpHeld = f < holdFrames;
            w.step(in);
            in.jumpPressed = false;
            best = std::max(best, startFoot - w.player().body.box.bottom());
        }
        return best;
    };
    const float full = peak(60);
    const float tap = peak(3);
    CHECK(full == doctest::Approx(kMaxJumpHeight).epsilon(0.05));
    CHECK(full > 2.0f * kTile); // clears a 2-tile wall...
    CHECK(full < 3.0f * kTile); // ...but never a 3-tile wall
    CHECK(tap < full * 0.5f);   // variable jump height works
}

TEST_CASE("Coyote time: you can still jump just after walking off a ledge") {
    const char* ledge = R"(name: Ledge
---


 P        F
####
)";
    // Run right off the ledge, then press jump a few frames late.
    const auto tryJumpAfter = [&](int lateFrames) {
        World w(test::level(ledge));
        stepN(w, 3);
        InputFrame run;
        run.moveX = 1;
        int airborne = -1;
        for (int f = 0; f < 120 && airborne < 0; ++f) {
            w.step(run);
            if (!w.player().body.onGround) airborne = f;
        }
        stepN(w, lateFrames, run);
        InputFrame jump = run;
        jump.jumpPressed = true;
        jump.jumpHeld = true;
        w.step(jump);
        return w.player().body.vel.y < -kJumpVelocity * 0.8f; // took off
    };
    CHECK(tryJumpAfter(2));       // 2 frames ≈ 0.033 s: inside coyote time
    CHECK(tryJumpAfter(4));       // 0.067 s: still inside 0.1 s
    CHECK_FALSE(tryJumpAfter(9)); // 0.15 s: too late, just falling
}

TEST_CASE("Jump buffer: pressing jump just before landing still jumps") {
    const auto landsAndJumps = [](int framesBeforeLanding) {
        World w(test::level(test::kFlatLevel));
        stepN(w, 5);
        // Do a full jump, then press again on the way down.
        InputFrame in;
        in.jumpPressed = true;
        in.jumpHeld = true;
        w.step(in);
        in.jumpPressed = false;
        // Simulate ahead to find the landing frame.
        World probe = w;
        int landFrame = 0;
        for (int f = 1; f < 120; ++f) {
            probe.step(in);
            if (probe.player().body.onGround) {
                landFrame = f;
                break;
            }
        }
        REQUIRE(landFrame > 0);
        for (int f = 1; f < landFrame - framesBeforeLanding; ++f)
            w.step(in);
        InputFrame press = in;
        press.jumpPressed = true;
        w.step(press);
        bool jumpedAgain = false;
        for (int f = 0; f < framesBeforeLanding + 3; ++f) {
            w.step(in);
            for (const auto& e : w.events())
                if (e.type == EventType::Jump) jumpedAgain = true;
        }
        return jumpedAgain;
    };
    CHECK(landsAndJumps(4));        // 0.067 s early: buffered
    CHECK_FALSE(landsAndJumps(12)); // 0.2 s early: forgotten
}

TEST_CASE("Nakato collides with tiles: cannot walk through a wall") {
    World w(test::level(R"(name: Wall
---

   #
 P #     F
##########
)"));
    InputFrame in;
    in.moveX = 1;
    stepN(w, 120, in);
    CHECK(w.player().body.box.right() <= 3 * 48 + 0.01f);
    CHECK(w.status() == WorldStatus::Playing);
}

TEST_CASE("Thorns and falling off the map end the attempt") {
    World thorns(test::level(R"(name: Thorns
---

 P  ^^    F
###########
)"));
    InputFrame in;
    in.moveX = 1;
    stepN(thorns, 120, in);
    CHECK(thorns.status() == WorldStatus::Dead);

    World pit(test::level(R"(name: Pit
---

 P        F
###    ####
)"));
    stepN(pit, 240, in);
    CHECK(pit.status() == WorldStatus::Dead);
}

TEST_CASE("Reaching the friend wins the level with a Hug event") {
    World w(test::level(R"(name: Hug
---

 P   F
#######
)"));
    InputFrame in;
    in.moveX = 1;
    bool hugged = false;
    for (int f = 0; f < 120 && w.status() == WorldStatus::Playing; ++f) {
        w.step(in);
        for (const auto& e : w.events())
            hugged = hugged || e.type == EventType::Hug;
    }
    CHECK(w.status() == WorldStatus::Won);
    CHECK(hugged);
}

TEST_CASE("Moving platforms travel between walls and carry Nakato") {
    World w(test::level(R"(name: Ride
---
#           #
#P          #
#===        #
#          F#
############
)"));
    stepN(w, 5);
    const float x0 = w.player().body.box.x;
    stepN(w, 60);
    // Carried right by the platform at 100 px/s for one second.
    CHECK(w.player().body.box.x - x0 == doctest::Approx(100).epsilon(0.05));
    CHECK(w.player().body.groundKind == SolidKind::Platform);
}
