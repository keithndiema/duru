#include "game/Story.hpp"

#include "core/MathUtil.hpp"

namespace lumbra::story {

namespace {
// The arc: the shadow starts small and grows each time Kato hides how she
// feels -> it takes what she makes, and kind advice does not help -> someone
// sitting with her does, and she learns she is not the only one -> in the
// darkest part it is Nakato who needs her, and she knows what to do. The shadow
// is never defeated; Kato learns to live alongside it.
const std::array<Chapter, kChapterCount> kChapters = {{
    {"The Heavy Morning",
     0,
     1,
     {1.35f, 0.35f, 0.82f},
     {{Panel{Scene::TwinsPainting,
             "Kato and her twin Nakato used to paint the tunnels all day long."},
       Panel{Scene::WakingHeavy,
             "Then one morning, Kato woke up heavy. Nothing had happened. That was the strange "
             "part."},
       Panel{Scene::SmallShadow,
             "Something small sat beside her nest. It only seemed to want company."},
       Panel{Scene::SayingFine,
             "\"Are you all right?\" asked Nakato. \"I'm fine,\" she said. The shadow grew."},
       Panel{Scene::TakingTheBrush,
             "She did not feel like painting. She picked up her brush anyway."}}}},
    {"Hungry Days",
     2,
     3,
     {1.2f, 0.55f, 0.88f},
     {{Panel{Scene::EatenWork, "Whatever Kato made, the shadow ate."},
       Panel{Scene::PushedAway, "When it was full, it pushed her work out of reach instead."},
       Panel{Scene::WrongWords,
             "\"Just cheer up!\" said Nakato. He meant it kindly. It did not help."},
       Panel{Scene::SweetRest, "But even shadows grow sleepy after something sweet."},
       Panel{Scene::SittingTogether,
             "Nakato came back with no advice at all. He just sat with her. That helped."}}}},
    {"Friends Along the Way",
     4,
     6,
     {1.0f, 0.85f, 0.95f},
     {{Panel{Scene::FriendWaves, "\"You don't have to talk,\" called Mukisa. \"Just come.\""},
       Panel{Scene::JjajjasShadow,
             "\"I have one too,\" said Jjajja. Hers was old, and small enough to sit beside."},
       Panel{Scene::ColonyShares, "The colony had little, and shared it. So did Kato."},
       Panel{Scene::NamingIt,
             "That night she told them its name. \"Umbra.\" Darkness. Nobody ran away."},
       Panel{Scene::HugShrinks, "A hug did not make the shadow go away. It made it smaller."}}}},
    {"Toward Dawn",
     7,
     7,
     {0.85f, 1.0f, 1.0f},
     {{Panel{Scene::DeepDark, "Then came a bad day. The last tunnel was the darkest of all."},
       Panel{Scene::NakatoAlone,
             "Nakato was somewhere in it. Nakato, who always said that he was fine."},
       Panel{Scene::GlowingPath,
             "Kato knew that dark. Her colours still glowed, so she painted a way to him."},
       std::nullopt, std::nullopt}}},
}};

const std::array<Panel, 4> kEnding = {{
    {Scene::TwoShadows,
     "\"Are you all right?\" she asked. \"No,\" said Nakato. So she sat with him."},
    {Scene::DawnTogether,
     "Then they climbed up together. The morning was waiting. So were their friends."},
    {Scene::StillHere,
     "Some mornings are still heavy. Umbra still comes along. It is small enough to sit with."},
    {Scene::PaintingAgain, "And Kato paints. Not to chase it away. She just likes the colours."},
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

const std::array<Panel, 4>& epilogue() {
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
