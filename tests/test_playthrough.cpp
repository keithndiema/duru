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
//  (for example, level 6 cannot be finished without making Umbra sleep).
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
    REQUIRE(files.size() == 10);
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
            CHECK(w.foodTotal() >= 1); // every level has food to find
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

namespace {
const auto gateOpen = [](const World& w) { return w.gateOpen() >= 1.0f; };
/// The level's own solution, without its action number `skip`.
Script without(const std::string& file, std::size_t skip) {
    Script s = *solutionFor(file);
    REQUIRE(skip < s.size());
    s.erase(s.begin() + static_cast<std::ptrdiff_t>(skip));
    return s;
}
} // namespace

TEST_CASE("Level 1 negative: walking without jumping falls into the pit") {
    requireNoWin("01_first_harvest.txt", {Hold{1, false, 60 * 10}});
}

TEST_CASE("Level 1 negative: the exit does not count without the food") {
    Level hungry = test::levelFile("01_first_harvest.txt");
    hungry.need = hungry.need + 1; // one more than there is to find
    World w(hungry);
    Autopilot pilot(*solutionFor("01_first_harvest.txt"));
    bool asked = false;
    for (int f = 0; f < 60 * 20 && !pilot.finished(); ++f) {
        w.step(pilot.next(w));
        for (const auto& e : w.events())
            asked = asked || e.type == EventType::NeedFood;
    }
    INFO("food " << w.player().foodGathered << " x " << w.player().body.box.center().x / T);
    CHECK(w.player().foodGathered < w.level().need);
    CHECK(asked);
    CHECK(w.status() == WorldStatus::Playing);
}

TEST_CASE("Level 2 negative: the wall is too high to jump without paint") {
    requireNoWin("02_first_colours.txt",
                 {WalkTo{tileX(9)}, RunJump{10 * T + 10, 1, 30, 30}, JumpTo{tileX(16), 30, {}},
                  JumpTo{tileX(16), 30, {}}, WalkTo{tileX(26)}});
}

TEST_CASE("Level 3 negative: dawdle and Umbra eats the bridge") {
    requireNoWin("03_the_smoke.txt", {WalkTo{tileX(10)}, Paint{{11 * T, 12 * T, 7 * T, 24}},
                                      Wait{60 * 4}, WalkTo{tileX(38)}});
}

TEST_CASE("Level 4 negative: the pause a medium Umbra forgives, a large one does not") {
    const auto cross = [](int wait) {
        return Script{WalkTo{tileX(13), 4.0f}, Paint{{14 * T, 12 * T, 6 * T, 24}}, Wait{wait},
                      WalkTo{tileX(24)}};
    };
    const auto survives = [&](const Level& lvl, int wait) {
        World w(lvl);
        Autopilot pilot(cross(wait));
        for (int f = 0; f < 60 * 20 && !pilot.finished(); ++f)
            w.step(pilot.next(w));
        return w.status() == WorldStatus::Playing && w.player().body.box.center().x > 21 * T;
    };
    const Level scolded = test::levelFile("04_falling_behind.txt");
    Level calm = scolded;
    calm.helpers.clear(); // the same level, without Mzee Okello
    CHECK(survives(calm, 50));
    CHECK_FALSE(survives(scolded, 50));
}

TEST_CASE("Level 5 negative: without Mukisa, the slab is eaten before the gate") {
    Script s = *solutionFor("05_kind_words.txt");
    s[0] = RunJump{4 * T - 10, 1, 20, 4}; // leap over Mukisa
    requireNoWin("05_kind_words.txt", s);
}

TEST_CASE("Level 5 negative: 'just cheer up' undoes the good that listening did") {
    requireNoWin("05_kind_words.txt", without("05_kind_words.txt", 1)); // walk into Apio
}

TEST_CASE("Level 6 negative: Kato alone cannot hold the plate and reach the gate") {
    requireNoWin("06_heavy_heart.txt", {WalkTo{tileX(10)}, WaitUntil{gateOpen}, WalkTo{tileX(45)}});
}

TEST_CASE("Level 7 negative: put Umbra to sleep too early and the barrier stays") {
    requireNoWin("07_its_appetite.txt",
                 {WalkTo{tileX(7), 4.0f}, Paint{{8 * T, 12 * T, 5 * T, 24}}, WalkTo{tileX(28)}});
    Level noUmbra = test::levelFile("07_its_appetite.txt");
    noUmbra.umbraSpawn.reset(); // nobody else can clear it, however long Kato waits
    const RunResult r = run(noUmbra, *solutionFor("07_its_appetite.txt"), 60 * 60);
    CHECK(r.status != WorldStatus::Won);
}

TEST_CASE("Level 9 negative: a medium Umbra is too light for the heavy plate") {
    Script s = *solutionFor("09_its_full_weight.txt");
    s[2] = RunJump{25.7f * T, 1, 20, 6}; // leap over Mzee Okello
    s.insert(s.begin() + 3, WalkTo{tileX(35.2f), 3.0f});
    requireNoWin("09_its_full_weight.txt", s);
}

TEST_CASE("Level 10 negative: leap over Wanjala, and the slab does not stay on the plate") {
    Script s = *solutionFor("10_together.txt");
    s[13] = RunJump{42 * T - 10, 1, 20, 6};
    s.insert(s.begin() + 14, WalkTo{tileX(45)});
    requireNoWin("10_together.txt", s, 60 * 60);
}

TEST_CASE("Level 10 negative: a small Umbra has no appetite, so the way stays shut") {
    Level small = test::levelFile("10_together.txt");
    small.umbraSize = 0;
    const RunResult r = run(small, *solutionFor("10_together.txt"), 60 * 60);
    CHECK(r.status != WorldStatus::Won);
}
