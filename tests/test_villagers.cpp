// tests/test_villagers.cpp — gathering food and sharing it with the village.
//
// Tubers ('T') are picked up by walking into them. A villager ('C')
// accepts ONE tuber; in return they share `share:` ink with Kato. A level
// can start with no ink at all and still be paintable, if someone will share.
#include "TestUtil.hpp"

#include "game/Tuning.hpp"

#include <string>

using namespace lumbra;
using namespace lumbra::tuning;
using lumbra::test::stepN;

namespace {

constexpr float T = kTile;

// Kato, two tubers, then Opio, then the friend. No ink until Opio shares.
const char* kSharing = R"(name: Sharing
villagers: Opio
share: 1.5
---
#                              #
#                              #
# P  T  T     C              F #
################################
)";

InputFrame run(float dir) {
    InputFrame in;
    in.moveX = dir;
    return in;
}

/// Walk right until Kato's centre passes x.
void walkTo(World& w, float x) {
    for (int i = 0; i < 60 * 10 && w.player().body.box.center().x < x; ++i)
        w.step(run(1.0f));
}

bool sawEvent(const World& w, EventType t) {
    for (const auto& e : w.events())
        if (e.type == t) return true;
    return false;
}

} // namespace

TEST_CASE("Parser: 'T' is a tuber and 'C' a villager, named left to right") {
    const Level l = test::level(R"(name: c
villagers: Jjajja, Akello
share: 2
---
 P T C  C F
###########
)");
    REQUIRE(l.food.size() == 1);
    REQUIRE(l.villagers.size() == 2);
    CHECK(l.villagers[0].name == "Jjajja");
    CHECK(l.villagers[1].name == "Akello");
    CHECK(l.shareInk == doctest::Approx(2.0f));
    CHECK(l.hasPaint()); // no ink up front, but someone will share
}

TEST_CASE("Parser: villager without names get the default villagers names") {
    const Level l = test::level("name: c\n---\n P C C C F\n###########\n");
    REQUIRE(l.villagers.size() == 3);
    CHECK(l.villagers[0].name == "Jjajja");
    CHECK(l.villagers[1].name == "Opio");
    CHECK(l.villagers[2].name == "Akello");
    CHECK_FALSE(l.hasPaint()); // nobody shares ink here
}

TEST_CASE("Parser: 'share' needs someone to share") {
    const auto r = parseLevel("name: c\nshare: 1\n---\n P  F\n#####\n");
    REQUIRE(std::holds_alternative<LevelError>(r));
    CHECK(std::get<LevelError>(r).message.find("villagers") != std::string::npos);
}

TEST_CASE("Parser: 'share' must be a number >= 0") {
    const auto r = parseLevel("name: c\nshare: lots\n---\n PC F\n#####\n");
    CHECK(std::holds_alternative<LevelError>(r));
}

TEST_CASE("Walking into a tuber picks it up") {
    World w(test::level(kSharing));
    CHECK(w.foodTotal() == 2);
    walkTo(w, 6.5f * T);
    CHECK(w.player().food == 1);
    CHECK(w.player().foodGathered == 1);
    CHECK(w.food()[0].collected);
    CHECK_FALSE(w.food()[1].collected);
}

TEST_CASE("Picking up a tuber reports FoodCollected with the count carried") {
    World w(test::level(kSharing));
    float carried = -1.0f;
    for (int i = 0; i < 60 * 3 && carried < 0.0f; ++i) {
        w.step(run(1.0f));
        for (const auto& e : w.events())
            if (e.type == EventType::FoodCollected) carried = e.strength;
    }
    CHECK(carried == doctest::Approx(1.0f));
}

TEST_CASE("Sharing a tuber with a villager gives Kato ink") {
    World w(test::level(kSharing));
    CHECK(w.inkLeft() == 0.0f);
    bool shared = false;
    for (int i = 0; i < 60 * 6 && !shared; ++i) {
        w.step(run(1.0f));
        shared = sawEvent(w, EventType::Shared);
    }
    REQUIRE(shared);
    CHECK(w.villagers()[0].fed);
    CHECK(w.player().food == 1);         // gave one of the two
    CHECK(w.player().foodGathered == 2); // the score still counts both
    CHECK(w.inkLeft() == doctest::Approx(1.5f));
    CHECK(w.inkCapacity() == doctest::Approx(1.5f));
}

TEST_CASE("A villager only takes one tuber") {
    World w(test::level(kSharing));
    walkTo(w, 14.5f * T);     // through Opio and a little beyond
    stepN(w, 30, run(-1.0f)); // back through Opio again
    stepN(w, 30, run(1.0f));
    CHECK(w.player().food == 1);
    CHECK(w.inkLeft() == doctest::Approx(1.5f));
}

TEST_CASE("Without food, a villager only says hello (and not every frame)") {
    World w(test::level("name: c\n---\n PC          F\n##############\n"));
    int greets = 0;
    for (int i = 0; i < 60 * 3; ++i) {
        w.step(run(i < 10 ? 1.0f : 0.0f)); // step up to them, then stand still
        for (const auto& e : w.events())
            if (e.type == EventType::Greet) ++greets;
    }
    CHECK(greets == 1); // Kato stays beside them: one hello, not 170
    CHECK_FALSE(w.villagers()[0].fed);
}

TEST_CASE("No ink yet, but someone could share: 'not enough ink', not 'no paint here'") {
    World w(test::level(kSharing));
    const auto out = w.tryPaint({3 * T, 0, T, T});
    CHECK(out.reason == PaintRejection::NotEnoughInk);
}

TEST_CASE("After sharing, the shared ink paints like any other") {
    World w(test::level(kSharing));
    walkTo(w, 14.5f * T);
    REQUIRE(w.inkLeft() > 0.0f);
    const auto out = w.tryPaint({17 * T, T, T, T});
    CHECK(out.accepted);
}
