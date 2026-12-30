// tests/test_moods.cpp — how Nakato moves changes how Kizikiza behaves.
//
// Only in levels with `moods: on`: rest and company calm the shadow (slow to
// notice paint, slow to eat it); rushing makes it restless (quick to notice).
#include "TestUtil.hpp"

#include "game/Tuning.hpp"

#include <string>

using namespace alba;
using namespace alba::tuning;
using alba::test::stepN;

namespace {

/// A long flat run with the goal friend far away. `extra` adds header lines.
Level runway(const std::string& extra) {
    const std::string gap(76, ' ');
    return test::level("name: Runway\nink: 30\n" + extra + "---\n" + "#" + std::string(80, ' ') +
                       "#\n" + "#  K" + std::string(77, ' ') + "#\n" + "# P" + gap + "F #\n" +
                       std::string(82, '#') + "\n");
}

InputFrame run(float dir) {
    InputFrame in;
    in.moveX = dir;
    return in;
}

/// Paint a block near Nakato and count the steps until Kizikiza goes for it.
int stepsUntilHunted(World& w, float moveX = 0.0f) {
    InputFrame in = run(moveX);
    const float x = w.player().body.box.center().x;
    in.paint = Rect{x + 2.0f * kTile, 0.0f, kTile, kTile};
    w.step(in);
    REQUIRE(w.blocks().size() == 1);
    in.paint.reset();
    int n = 0;
    while (w.kizikiza()->state() == KizState::Follow && n < 600) {
        w.step(in);
        ++n;
    }
    return n;
}

} // namespace

TEST_CASE("Moods stay off unless the level asks for them") {
    World w(runway(""));
    stepN(w, 60 * 4);
    CHECK(w.kizikiza()->mood() == KizMood::Steady);
    stepN(w, 60 * 5, run(1.0f));
    CHECK(w.kizikiza()->mood() == KizMood::Steady);
    CHECK(w.kizikiza()->huntDelay() == doctest::Approx(kKizHuntDelay));
}

TEST_CASE("Standing still calms Kizikiza, and moving off ends the calm") {
    World w(runway("moods: on\n"));
    stepN(w, 30);
    CHECK(w.kizikiza()->mood() == KizMood::Steady);
    stepN(w, 60 * 2);
    CHECK(w.kizikiza()->mood() == KizMood::Calm);
    stepN(w, 10, run(1.0f));
    CHECK(w.kizikiza()->mood() == KizMood::Steady);
}

TEST_CASE("A long rush makes Kizikiza restless, and rest settles it") {
    World w(runway("moods: on\n"));
    stepN(w, 60 * 2, run(1.0f));
    CHECK(w.kizikiza()->mood() == KizMood::Steady);
    stepN(w, 60 * 2, run(1.0f));
    CHECK(w.kizikiza()->mood() == KizMood::Restless);
    stepN(w, 60 * 3);
    CHECK(w.kizikiza()->mood() == KizMood::Calm);
}

TEST_CASE("Paint lasts longest beside a calm shadow and shortest beside a restless one") {
    World steady(runway(""));
    stepN(steady, 60 * 4);
    World calm(runway("moods: on\n"));
    stepN(calm, 60 * 4);
    World restless(runway("moods: on\n"));
    stepN(restless, 60 * 4, run(1.0f));
    REQUIRE(restless.kizikiza()->mood() == KizMood::Restless);

    const int s = stepsUntilHunted(steady);
    const int c = stepsUntilHunted(calm);
    const int r = stepsUntilHunted(restless, 1.0f);
    CHECK(r < s);
    CHECK(s < c);
    CHECK(c == doctest::Approx(60 * kCalmHuntDelay).epsilon(0.05));
}

TEST_CASE("A calm shadow eats at half speed") {
    const auto eatSteps = [](const std::string& extra) {
        World w(runway(extra));
        stepN(w, 60 * 3);
        stepsUntilHunted(w);
        int n = 0;
        while (!w.blocks().empty() && n < 1200) {
            if (w.kizikiza()->state() == KizState::Eat) ++n;
            w.step({});
        }
        return n;
    };
    CHECK(eatSteps("moods: on\n") == doctest::Approx(2 * eatSteps("")).epsilon(0.05));
}

TEST_CASE("Company calms Kizikiza even while Nakato moves") {
    World w(test::level(R"(name: Company
moods: on
colony: Jjajja
---
#                    #
#  K                 #
# P  C             F #
######################
)"));
    stepN(w, 5, run(1.0f));
    CHECK(w.kizikiza()->mood() == KizMood::Calm);
}

TEST_CASE("The moods line only accepts on or off") {
    const auto parse = [](const std::string& v) {
        return parseLevel("name: M\nmoods: " + v + "\n---\n#    #\n#P F #\n######\n");
    };
    CHECK(std::holds_alternative<Level>(parse("on")));
    CHECK(std::holds_alternative<Level>(parse("off")));
    CHECK(std::holds_alternative<LevelError>(parse("maybe")));
}
