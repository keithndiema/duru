// tests/test_story.cpp — the shape of the story arc.
#include "doctest.h"

#include "game/SaveData.hpp"
#include "game/Story.hpp"

#include <string>

using namespace lumbra;

TEST_CASE("Chapters cover levels 1-8 in order, without gaps or overlaps") {
    const auto& ch = story::chapters();
    CHECK(ch.front().firstLevel == 0);
    CHECK(ch.back().lastLevel == 7);
    for (std::size_t i = 1; i < ch.size(); ++i)
        CHECK(ch[i].firstLevel == ch[i - 1].lastLevel + 1);
    for (int level = 0; level < 8; ++level) {
        const int c = story::chapterForLevel(level);
        CHECK(level >= ch[static_cast<std::size_t>(c)].firstLevel);
        CHECK(level <= ch[static_cast<std::size_t>(c)].lastLevel);
    }
    CHECK(story::chapterForLevel(42) == story::kChapterCount - 1);
}

TEST_CASE("Every interlude has panels with captions") {
    for (int i = 0; i <= story::kEpilogue; ++i) {
        CAPTURE(i);
        REQUIRE(story::panelCount(i) >= 2);
        for (int p = 0; p < story::panelCount(i); ++p) {
            const char* caption = story::panel(i, p).caption;
            REQUIRE(caption != nullptr);
            CHECK(caption[0] != '\0');
            CHECK(std::string(caption).size() <= 100); // two lines at most under the picture
        }
    }
    CHECK(story::panelCount(-1) == 0);
}

TEST_CASE("Kato's mood lifts across the arc: the shadow shrinks, the burrow warms") {
    const auto& ch = story::chapters();
    for (std::size_t i = 1; i < ch.size(); ++i) {
        CHECK(ch[i].mood.shadowScale < ch[i - 1].mood.shadowScale);
        CHECK(ch[i].mood.warmth > ch[i - 1].mood.warmth);
    }
    CHECK(story::startsChapter(0));
    CHECK(story::startsChapter(4));
    CHECK_FALSE(story::startsChapter(5));
}

TEST_CASE("Which stories were seen is saved and loaded") {
    SaveData d;
    d.storySeen = 0b10101;
    CHECK(SaveData::parse(d.serialize()).storySeen == 0b10101);
    CHECK(SaveData::parse("story_seen=-3").storySeen == 0);
}

TEST_CASE("The story shows each new idea before the levels that need it") {
    // Chapter 2 (levels 3-4) introduces the full shadow pushing paint away;
    // chapter 3 (levels 5-7) introduces the colony sharing food.
    const auto has = [](int interlude, story::Scene s) {
        for (int p = 0; p < story::panelCount(interlude); ++p)
            if (story::panel(interlude, p).scene == s) return true;
        return false;
    };
    CHECK(has(1, story::Scene::PushedAway));
    CHECK(has(2, story::Scene::ColonyShares));
    CHECK(story::panelCount(1) == story::kMaxPanels);
    CHECK(story::panelCount(2) == story::kMaxPanels);
}

TEST_CASE("Kato does for Nakato what he learned to do for her") {
    const auto at = [](int interlude, story::Scene s) {
        for (int p = 0; p < story::panelCount(interlude); ++p)
            if (story::panel(interlude, p).scene == s) return p;
        return -1;
    };
    // Advice first, company second: the order is the point.
    REQUIRE(at(1, story::Scene::WrongWords) >= 0);
    CHECK(at(1, story::Scene::SittingTogether) > at(1, story::Scene::WrongWords));
    // Nakato is alone in the dark before the last level; the ending answers it.
    CHECK(at(3, story::Scene::NakatoAlone) >= 0);
    CHECK(at(story::kEpilogue, story::Scene::TwoShadows) == 0);
    // The shadow is never beaten: it is still there near the end.
    CHECK(at(story::kEpilogue, story::Scene::StillHere) >= 0);
}
