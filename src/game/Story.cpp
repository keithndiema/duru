// =============================================================================
//  game/Story.cpp — the order of the story, as data.
//
//  No clever code: a table. When something can be a table instead of a pile of
//  ifs, it is easier to read, to change and to test.
// =============================================================================
#include "game/Story.hpp"

#include "core/MathUtil.hpp"

namespace lumbra::story {

namespace {
// Each act opens with its pictures. The comment says which rule they prepare.
const std::array<Chapter, kChapterCount> kChapters = {{
    // Gathering enough food, and paint that becomes solid.
    {"Ordinary Days",
     0,
     1,
     {1.0f, 1.0f},
     {{Panel{Scene::GatheringFood}, Panel{Scene::TwinsPainting}, Panel{Scene::StoreRuined},
       Panel{Scene::BiggerBaskets}}}},
    // Umbra follows and eats paint; being scolded makes it bigger.
    {"Falling Behind",
     2,
     3,
     {0.7f, 0.92f},
     {{Panel{Scene::SmallestPile}, Panel{Scene::Scolded}, Panel{Scene::SmokeRises}, std::nullopt}}},
    // "Cheer up!" grows it, listening shrinks it.
    {"Twisted Thoughts",
     4,
     5,
     {0.4f, 0.85f},
     {{Panel{Scene::HeavyThought}, Panel{Scene::PullingAway}, Panel{Scene::CheerUp},
       Panel{Scene::Listening}}}},
    // Its appetite clears barriers; its weight is a step and a lever.
    {"Learning Its Habits",
     6,
     7,
     {0.65f, 0.92f},
     {{Panel{Scene::WatchingIt}, Panel{Scene::ItEatsTheWay}, Panel{Scene::StandingOnIt},
       std::nullopt}}},
    // Everything together, and not alone.
    {"Telling Someone",
     8,
     9,
     {0.9f, 1.0f},
     {{Panel{Scene::PaintingUmbra}, Panel{Scene::NakatoSees}, Panel{Scene::GoingTogether},
       std::nullopt}}},
}};

// Umbra is never beaten: it is small, and it is still there.
const std::array<Panel, 2> kEnding = {{{Scene::StoreRefilled}, {Scene::SmallBesideUs}}};
} // namespace

const std::array<Chapter, kChapterCount>& chapters() {
    return kChapters;
}

int chapterForLevel(int levelIndex) {
    for (int c = 0; c < kChapterCount; ++c)
        if (levelIndex <= kChapters[static_cast<std::size_t>(c)].lastLevel) return c;
    return kChapterCount - 1;
}

Mood moodForLevel(int levelIndex) {
    return kChapters[static_cast<std::size_t>(chapterForLevel(levelIndex))].mood;
}

bool startsChapter(int levelIndex) {
    for (const auto& c : kChapters)
        if (c.firstLevel == levelIndex) return true;
    return false;
}

const std::array<Panel, 2>& epilogue() {
    return kEnding;
}

int panelCount(int interlude) {
    if (interlude == story::kEpilogue) return static_cast<int>(kEnding.size());
    if (interlude < 0 || interlude >= kChapterCount) return 0;
    int n = 0;
    for (const auto& p : kChapters[static_cast<std::size_t>(interlude)].opening)
        if (p) ++n;
    return n;
}

Panel panel(int interlude, int index) {
    if (interlude == story::kEpilogue)
        return kEnding[static_cast<std::size_t>(
            clampv(index, 0, static_cast<int>(kEnding.size()) - 1))];
    const auto& opening =
        kChapters[static_cast<std::size_t>(clampv(interlude, 0, kChapterCount - 1))].opening;
    index = clampv(index, 0, panelCount(interlude) - 1);
    return *opening[static_cast<std::size_t>(index)];
}

} // namespace lumbra::story
