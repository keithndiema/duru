#include "game/Story.hpp"

#include "core/MathUtil.hpp"

namespace alba::story {

namespace {
// The arc: heaviness arrives -> what Nakato makes is taken -> rest helps ->
// friends help -> the darkest part -> dawn, with the shadow still there but
// smaller. The shadow is never defeated; Nakato learns to live alongside it.
const std::array<Chapter, kChapterCount> kChapters = {{
    {"The Heavy Morning",
     0,
     1,
     {1.35f, 0.35f, 0.82f},
     {{Panel{Scene::WakingHeavy, "One morning, Nakato woke up heavy."},
       Panel{Scene::ShadowArrives, "Something had followed her out of sleep."},
       Panel{Scene::TakingTheBrush, "Kato would know what to do. She picked up her brush."}}}},
    {"Hungry Days",
     2,
     3,
     {1.2f, 0.55f, 0.88f},
     {{Panel{Scene::EatenWork, "Whatever Nakato made, the shadow ate."},
       Panel{Scene::PushedAway, "When it was full, it pushed her work out of reach instead."},
       Panel{Scene::SweetRest, "But even shadows grow sleepy after something sweet."}}}},
    {"Friends Along the Way",
     4,
     6,
     {1.0f, 0.85f, 0.95f},
     {{Panel{Scene::FriendWaves, "Nakato's friends had been wondering where she was."},
       Panel{Scene::ColonyShares, "The colony had little, and shared it. So did Nakato."},
       Panel{Scene::HugShrinks, "A hug did not make the shadow go away. It made it smaller."}}}},
    {"Toward Dawn",
     7,
     7,
     {0.85f, 1.0f, 1.0f},
     {{Panel{Scene::DeepDark, "The last tunnel was the darkest of all."},
       Panel{Scene::GlowingPath, "But her colours still glowed."}, std::nullopt}}},
}};

const std::array<Panel, 2> kEnding = {{
    {Scene::DawnTogether, "At the top, the morning was waiting. So were her friends."},
    {Scene::StillHere, "The shadow was still there. Smaller now. And that was okay."},
}};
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

} // namespace alba::story
