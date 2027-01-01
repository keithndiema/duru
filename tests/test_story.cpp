// tests/test_story.cpp — the shape of the story arc.
#include "doctest.h"

#include "game/SaveData.hpp"
#include "game/Story.hpp"

using namespace lumbra;

TEST_CASE("Five acts cover levels 1-10 in order, two levels each") {
    const auto& ch = story::chapters();
    REQUIRE(ch.size() == 5);
    for (std::size_t i = 0; i < ch.size(); ++i) {
        CHECK(ch[i].firstLevel == static_cast<int>(2 * i));
        CHECK(ch[i].lastLevel == static_cast<int>(2 * i + 1));
        CHECK(story::startsChapter(ch[i].firstLevel));
        CHECK_FALSE(story::startsChapter(ch[i].lastLevel));
        CHECK(story::chapterForLevel(ch[i].lastLevel) == static_cast<int>(i));
    }
    CHECK(story::chapterForLevel(42) == story::kChapterCount - 1);
}

TEST_CASE("Every interlude has pictures, and asking past the end is safe") {
    for (int i = 0; i <= story::kEpilogue; ++i) {
        CAPTURE(i);
        REQUIRE(story::panelCount(i) >= 2);
        CHECK(story::panelCount(i) <= story::kMaxPanels);
        const auto last = story::panel(i, story::panelCount(i) - 1).scene;
        CHECK(story::panel(i, 99).scene == last);
    }
    CHECK(story::panelCount(-1) == 0);
}

TEST_CASE("The world is greyest in act 3, and warms again") {
    const auto& ch = story::chapters();
    for (std::size_t i = 0; i < ch.size(); ++i)
        if (i != 2) CHECK(ch[i].mood.warmth > ch[2].mood.warmth);
}

TEST_CASE("Which stories were seen is saved and loaded") {
    SaveData d;
    d.storySeen = 0b110101;
    CHECK(SaveData::parse(d.serialize()).storySeen == 0b110101);
    CHECK(SaveData::parse("story_seen=-3").storySeen == 0);
}

TEST_CASE("Each picture prepares a rule before the levels that need it") {
    const auto at = [](int interlude, story::Scene s) {
        for (int p = 0; p < story::panelCount(interlude); ++p)
            if (story::panel(interlude, p).scene == s) return p;
        return -1;
    };
    CHECK(at(0, story::Scene::TwinsPainting) >= 0);                        // paint becomes solid
    CHECK(at(1, story::Scene::SmokeRises) > at(1, story::Scene::Scolded)); // Umbra arrives
    // "Cheer up" first, listening second: the contrast is the point.
    REQUIRE(at(2, story::Scene::CheerUp) >= 0);
    CHECK(at(2, story::Scene::Listening) > at(2, story::Scene::CheerUp));
    CHECK(at(3, story::Scene::ItEatsTheWay) >= 0); // barriers
    CHECK(at(3, story::Scene::StandingOnIt) >= 0); // its weight
    CHECK(at(4, story::Scene::NakatoSees) > at(4, story::Scene::PaintingUmbra));
    // Umbra is never beaten: the very last picture still has it in.
    CHECK(at(story::kEpilogue, story::Scene::SmallBesideUs) ==
          story::panelCount(story::kEpilogue) - 1);
}
