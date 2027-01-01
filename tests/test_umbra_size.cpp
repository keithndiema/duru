// =============================================================================
//  tests/test_umbra_size.cpp — small, medium, large: what changes Umbra's size
//  and what its size changes. Also the barriers only Umbra can clear.
//
//  STOP 12 of 15 on the C++ trail. Next: src/platform/RaylibHandles.hpp
//
//  A TEST is a tiny program that checks one promise:
//
//      make a world          World w = room("", "# P M ...");
//      do something to it    stepN(w, 25, go(1));
//      check the result      CHECK(w.umbra()->size() == UmbraSize::Small);
//
//  CHECK notes a failure and carries on. REQUIRE stops that test at once: use it
//  when the rest would make no sense. Run them all with `make test`, or one with
//      ./build/lumbra_tests -tc="One long visit*"
//
//  TRY: change a number in a CHECK so that it is wrong, and run it. Reading a
//  failure message calmly is a skill, and this is a safe place to practise.
//
//  The last two tests are waiting for you.
// =============================================================================
#include "TestUtil.hpp"

#include "game/Tuning.hpp"

#include <string>
#include <vector>

using namespace lumbra;
using namespace lumbra::tuning;
using lumbra::test::stepN;

namespace {

constexpr float T = kTile;

World room(const std::string& header, const std::string& floorRow) {
    return World(test::level("name: Room\nink: 10\n" + header +
                             "---\n"
                             "#                        #\n"
                             "#                        #\n"
                             "#  U                     #\n"
                             "#                        #\n" +
                             floorRow + "\n##########################\n"));
}
InputFrame go(float dir) {
    InputFrame in;
    in.moveX = dir;
    return in;
}
InputFrame feed() {
    InputFrame in;
    in.feedPressed = true;
    return in;
}

} // namespace

TEST_CASE("Listening shrinks Umbra one size; pressure grows it one size") {
    World w = room("", "# P M    W             F #");
    CHECK(w.umbra()->size() == UmbraSize::Medium);
    stepN(w, 25, go(1));
    CHECK(w.umbra()->size() == UmbraSize::Small);
    stepN(w, 60, go(1));
    CHECK(w.umbra()->size() == UmbraSize::Medium);
}

TEST_CASE("One long visit counts once") {
    World w = room("umbra: large\n", "# PM                   F #");
    stepN(w, 12, go(1));
    stepN(w, 60 * 8); // stay in the hug
    CHECK(w.umbra()->size() == UmbraSize::Medium);
}

TEST_CASE("Umbra never shrinks away and never grows past large") {
    Umbra u({100, 100}, UmbraSize::Small);
    CHECK_FALSE(u.shrink());
    CHECK(u.size() == UmbraSize::Small);
    CHECK(u.grow());
    CHECK(u.grow());
    CHECK_FALSE(u.grow());
    CHECK(u.size() == UmbraSize::Large);
}

TEST_CASE("A sleeping Umbra hears nothing: visits do not change its size") {
    Umbra u({100, 100});
    REQUIRE(u.feed());
    CHECK_FALSE(u.shrink());
    CHECK_FALSE(u.grow());
    CHECK(u.size() == UmbraSize::Medium);
}

TEST_CASE("Asleep, each size is a bigger step than the one before") {
    float last = 0.0f;
    for (const UmbraSize s : {UmbraSize::Small, UmbraSize::Medium, UmbraSize::Large}) {
        Umbra u({100, 100}, s);
        REQUIRE(u.feed());
        CHECK(u.solidBox()->h > last);
        last = u.solidBox()->h;
    }
}

TEST_CASE("Weight: small holds no plate, medium a normal one, large a heavy one") {
    const auto opens = [](const std::string& size, char plate) {
        const std::string pads(3, plate);
        World w = room("umbra: " + size + "\n", "# J" + pads + "P          G      F #");
        stepN(w, 40, go(-1)); // over the plates to the jackfruit...
        stepN(w, 52, go(1));  // ...and back off to the right
        stepN(w, 60);
        w.step(feed());
        stepN(w, 60 * 2);
        REQUIRE(w.umbra()->asleep());
        REQUIRE(w.umbra()->body().box.left() < 6 * T);
        const bool katoOff = w.player().body.box.left() > 6 * T;
        REQUIRE(katoOff);
        return w.platePressed();
    };
    CHECK_FALSE(opens("small", 'O'));
    CHECK(opens("medium", 'O'));
    CHECK(opens("large", 'O'));
    CHECK_FALSE(opens("medium", 'H'));
    CHECK(opens("large", 'H'));
}

TEST_CASE("A large Umbra eats faster than a medium one; a small one does not eat") {
    const auto stepsToEat = [](const std::string& size) {
        World w = room("umbra: " + size + "\n", "# P                    F #");
        InputFrame in;
        in.paint = Rect{5 * T, 2 * T, 2 * T, T};
        w.step(in);
        REQUIRE(w.blocks().size() == 1);
        int n = 0;
        while (!w.blocks().empty() && n < 60 * 10) {
            w.step({});
            ++n;
        }
        return n;
    };
    CHECK(stepsToEat("large") < stepsToEat("medium"));
    CHECK(stepsToEat("small") == 60 * 10);
}

TEST_CASE("Barriers: solid to Kato, eaten by a hungry Umbra, ignored by a small one") {
    const std::string wall = "# P     B              F #";
    World w = room("", wall);
    REQUIRE(w.blocks().size() == 1);
    CHECK(w.blocks()[0].barrier);
    stepN(w, 60, go(1));
    CHECK(w.player().body.box.right() <= 8 * T + 0.01f); // it stops Kato
    stepN(w, 60 * 4);
    CHECK(w.blocks().empty()); // Umbra followed, smelled it and ate it

    World small = room("umbra: small\n", wall);
    stepN(small, 60 * 8, go(1));
    CHECK(small.blocks().size() == 1);
}

TEST_CASE("Barriers: Umbra leaves one alone until Kato leads it close") {
    World w = room("", "# P               B    F #");
    stepN(w, 60 * 8);
    CHECK(w.blocks().size() == 1);
}

TEST_CASE("Barriers do not use up the painted-block limit") {
    World w = room("ink: 40\n", "# P       BBBBBBB      F #");
    CHECK(w.blocks().size() == 7);
    CHECK(w.tryPaint({4 * T, T, T, T}, false).accepted);
}

TEST_CASE("Umbra goes for things left on switches first") {
    World w = room("", "# P    O               F #");
    InputFrame near;
    near.paint = Rect{4 * T, T, T, T}; // closer to Umbra
    w.step(near);
    InputFrame plate;
    plate.paint = Rect{7 * T, 4 * T + 24, T, 24};
    w.step(plate);
    REQUIRE(w.blocks().size() == 2);
    const int onPlate = w.blocks()[1].id;
    while (w.umbra()->state() == UmbraState::Follow)
        w.step({});
    // The first to age past the delay is the nearer one; once both are old
    // enough, the one on the plate wins.
    World v = room("umbra: small\n", "# P    O               F #");
    v.step(near);
    v.step(plate);
    CHECK(v.blocks()[1].onPlate);
    CHECK_FALSE(v.blocks()[0].onPlate);
    CHECK(onPlate > 0);
}

TEST_CASE("Level file: the new keys give clear errors") {
    const auto parse = [](const std::string& header, const std::string& row) {
        return parseLevel("name: X\n" + header + "---\n#        #\n" + row + "\n##########\n");
    };
    const auto message = [&](const std::string& header, const std::string& row) {
        const auto r = parse(header, row);
        const auto* e = std::get_if<LevelError>(&r);
        return e ? e->toString() : std::string();
    };
    CHECK(message("need: 2\n", "#P T   F #").find("need") != std::string::npos);
    CHECK(message("need: x\n", "#P T   F #").find("line 2") != std::string::npos);
    CHECK(message("umbra: huge\n", "#P U   F #").find("small, medium or large") !=
          std::string::npos);
    CHECK(message("", "#P  B  F #").find("barrier") != std::string::npos);
    CHECK(std::holds_alternative<Level>(parse("need: 1\numbra: Large\n", "#PUT B F #")));
}

// KEITH: these two describe your behaviour. Delete "* doctest::skip()" and make
// them pass by writing Umbra::landedOn in src/game/Umbra.cpp.
TEST_CASE("Startle: a hard landing wakes the sleeping Umbra" * doctest::skip()) {
    Umbra u({100, 100});
    REQUIRE(u.feed());
    u.landedOn(kHardLandingSpeed + 1.0f);
    std::vector<GameEvent> events;
    u.update(kStep, {}, events);
    CHECK_FALSE(u.asleep());
}

TEST_CASE("Startle: a soft landing lets it sleep" * doctest::skip()) {
    Umbra u({100, 100});
    REQUIRE(u.feed());
    u.landedOn(200.0f);
    std::vector<GameEvent> events;
    Umbra::View view;
    view.levelBottom = 10000.0f;
    u.update(kStep, view, events);
    CHECK(u.asleep());
}
