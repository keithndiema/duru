// =============================================================================
//  tests/test_playthrough.cpp — every level is PROVEN solvable.
//
//  For each level listed in assets/levels/levels.txt there must be a scripted
//  "robot player" (src/game/Solutions.cpp) that completes it using only the
//  controls a person has: move, jump, paint, feed. The World runs exactly as
//  in the real game, at 60 steps per second. If you add a level without a
//  solution, this test fails, so no unsolvable level can ever ship.
//
//  Each level also has a NEGATIVE test: the obvious attempt WITHOUT that
//  level's new idea must fail. That shows the level really teaches the idea
//  (for example, level 4 cannot be finished without making Umbra sleep).
//
//  Debugging tip:  LUMBRA_TRACE=1 ./build/lumbra_tests -tc="*Level 5*"
// =============================================================================
#include "TestUtil.hpp"

#include "game/Solutions.hpp"

#include <cstdlib>
#include <iostream>

using namespace lumbra;
using namespace lumbra::script;

namespace {

constexpr float T = tuning::kTile;

std::ostream* traceStream() {
    return std::getenv("LUMBRA_TRACE") ? &std::cout : nullptr;
}

void requireNoWin(const std::string& file, const Script& s, int maxFrames = 60 * 40) {
    const RunResult r = run(test::levelFile(file), s, maxFrames, traceStream());
    INFO(file << " -> " << r.log);
    CHECK(r.status != WorldStatus::Won);
}

} // namespace

namespace {
/// Run a script and hand back the World as it ended (not just the status).
World playOut(const Level& lvl, const Script& script, int maxFrames) {
    World w(lvl);
    Autopilot pilot(script);
    for (int f = 0; f < maxFrames && w.status() != WorldStatus::Won; ++f)
        w.step(pilot.next(w));
    return w;
}
} // namespace

TEST_CASE("Every shipped level is solved by its scripted playthrough") {
    const auto files =
        parseLevelIndex(test::readFile(std::string(LUMBRA_LEVEL_DIR) + "/levels.txt"));
    REQUIRE(files.size() >= 8);
    for (const auto& file : files) {
        SUBCASE(file.c_str()) {
            const auto solution = solutionFor(file);
            REQUIRE_MESSAGE(solution.has_value(), "no solution script for " << file);
            const Level lvl = test::levelFile(file);
            const RunResult r = run(lvl, *solution, 60 * 60, traceStream());
            INFO(file << " -> " << r.log);
            CHECK_FALSE(r.scriptTimedOut);
            CHECK(r.status == WorldStatus::Won);
            MESSAGE(file << " solved in " << r.frames / 60.0 << " s (par " << lvl.parSeconds
                         << " s)");
        }
    }
}

TEST_CASE("Every tuber in every level can be gathered (the solutions collect them all)") {
    const auto files =
        parseLevelIndex(test::readFile(std::string(LUMBRA_LEVEL_DIR) + "/levels.txt"));
    for (const auto& file : files) {
        SUBCASE(file.c_str()) {
            const Level lvl = test::levelFile(file);
            const World w = playOut(lvl, *solutionFor(file), 60 * 60);
            INFO(file);
            CHECK(w.status() == WorldStatus::Won);
            CHECK(w.foodTotal() >= 1); // every level has food to find now
            CHECK(w.player().foodGathered == w.foodTotal());
            for (std::size_t i = 0; i < w.food().size(); ++i) {
                INFO("tuber " << i << " at x=" << w.food()[i].pos.x / T
                              << " tiles, y=" << w.food()[i].pos.y / T);
                CHECK(w.food()[i].collected);
            }
        }
    }
}

TEST_CASE("Every colony member who is offered food receives it in the solutions") {
    // Kato meets the colony carrying food, so sharing is never a dead end.
    const auto files =
        parseLevelIndex(test::readFile(std::string(LUMBRA_LEVEL_DIR) + "/levels.txt"));
    for (const auto& file : files) {
        const Level lvl = test::levelFile(file);
        const World w = playOut(lvl, *solutionFor(file), 60 * 60);
        for (const auto& m : w.colony()) {
            INFO(file << ": " << m.name);
            CHECK(m.fed);
        }
    }
}

// ---- Negative tests: the level's idea is REQUIRED -------------------------------

TEST_CASE("Level 1 negative: walking without jumping falls into the pit") {
    requireNoWin("01_first_light.txt", {Hold{1, false, 60 * 10}});
}

TEST_CASE("Level 2 negative: the wall is too high to jump without paint") {
    requireNoWin("02_first_stroke.txt", {
                                            WalkTo{tileX(9)},
                                            RunJump{10 * T + 10, 1, 30, 30},
                                            JumpTo{tileX(16), 30, {}},
                                            JumpTo{tileX(16), 30, {}},
                                            WalkTo{tileX(26)},
                                        });
}

TEST_CASE("Level 3 negative: the plate is out of brush reach, so Kato cannot paint it herself") {
    World w(test::levelFile("03_hungry_shadow.txt"));
    Autopilot pilot({WalkTo{tileX(9)}, Paint{{10 * T, 12 * T, 8 * T, 24}}, WalkTo{tileX(26.0f)}});
    for (int f = 0; f < 60 * 15 && !pilot.finished(); ++f)
        w.step(pilot.next(w));
    INFO("status " << static_cast<int>(w.status()) << " x " << w.player().body.box.center().x / T);
    REQUIRE(pilot.finished());
    // From the closest spot she can stand, a slab on the plate is too far away.
    CHECK(w.tryPaint({34 * T, 12 * T - 24, T, 24}, false).reason == PaintRejection::OutOfReach);
}

TEST_CASE("Level 3 negative: wait until Umbra is hungry again and it EATS the slab") {
    requireNoWin("03_hungry_shadow.txt",
                 {
                     WalkTo{tileX(9)},
                     Paint{{10 * T, 12 * T, 8 * T, 24}},
                     WalkTo{tileX(24.5f)},
                     Wait{60 * 12}, // full wears off
                     Paint{{27 * T, 12 * T - 24, 2 * T, 24}},
                     WaitUntil{[](const World& w) { return w.gateOpen() >= 1.0f; }, 0.0f, 60 * 10},
                     WalkTo{tileX(38)},
                 });
}

TEST_CASE("Level 3 negative: dawdle and Umbra eats the bridge") {
    requireNoWin("03_hungry_shadow.txt", {
                                             WalkTo{tileX(9)},
                                             Paint{{10 * T, 12 * T, 8 * T, 24}},
                                             Wait{60 * 4},
                                             WalkTo{tileX(32)},
                                         });
}

TEST_CASE("Level 4 negative: without a sleeping Umbra the wall cannot be climbed") {
    requireNoWin("04_sweet_ffene.txt", {
                                           WalkTo{tileX(13)},
                                           JumpTo{tileX(14.5f), 30, {}},
                                           JumpTo{tileX(14.5f), 30, {}},
                                           WalkTo{tileX(26)},
                                       });
}

TEST_CASE("Level 5 negative: the thorn pit is too wide to jump") {
    requireNoWin("05_rolling_ledges.txt", {
                                              RunJump{5 * T - 10, 1, 12, 6},
                                              WalkTo{tileX(7)},
                                              RunJump{10 * T - 16, 1, 30, 60},
                                              WalkTo{tileX(39)},
                                          });
}

TEST_CASE("Level 6 negative: Kato alone cannot hold the plate and reach the gate") {
    requireNoWin("06_heavy_heart.txt",
                 {
                     WalkTo{tileX(9)},
                     WaitUntil{[](const World& w) { return w.gateOpen() >= 1.0f; }},
                     WalkTo{tileX(32)},
                 });
}

TEST_CASE("Level 7 negative: without sharing a tuber with Opio there is no paint") {
    requireNoWin("07_friends_nearby.txt", {
                                              WalkTo{tileX(5.2f)},
                                              RunJump{6 * T, 1, 20, 0}, // leap over Opio
                                              WalkTo{tileX(8.6f)},
                                              Paint{{10 * T, 12 * T - 24, T, 24}},
                                              Jump{1, 14, 10},
                                              RunJump{16 * T - 30, 1, 14, 4},
                                              RunJump{24 * T - 30, 1, 14, 4},
                                              RunJump{30 * T - 40, 1, 20, 6},
                                              WalkTo{tileX(42)},
                                          });
}

TEST_CASE("Level 7 negative: skip Mukisa and the block is eaten before the gate") {
    requireNoWin("07_friends_nearby.txt", {
                                              RunJump{4 * T - 10, 1, 20, 4}, // leap over Mukisa
                                              WalkTo{tileX(8.6f)},
                                              Paint{{10 * T, 12 * T - 24, T, 24}},
                                              Jump{1, 14, 10},
                                              RunJump{16 * T - 30, 1, 14, 4},
                                              RunJump{24 * T - 30, 1, 14, 4},
                                              RunJump{30 * T - 40, 1, 20, 6},
                                              WalkTo{tileX(42)},
                                          });
}

TEST_CASE("Level 8 negative: without feeding, the last wall stops Kato") {
    requireNoWin("08_night_burrow.txt", {
                                            WalkTo{tileX(15)},
                                            Paint{{16 * T, 12 * T, 8 * T, 24}},
                                            WalkTo{tileX(32)},
                                            JumpTo{tileX(33.5f), 30, {}},
                                            JumpTo{tileX(33.5f), 30, {}},
                                            WalkTo{tileX(44)},
                                        });
}
