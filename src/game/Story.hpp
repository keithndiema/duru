// =============================================================================
//  game/Story.hpp — Lumbra's story: five acts of two levels each, and the
//  picture-book interludes shown between them.
//
//  The story has NO words. Each interlude is a handful of painted panels
//  (drawn in code by the platform layer), and every beat it shows changes a
//  rule in the levels that follow: Umbra appears, pressure makes it grow,
//  listening makes it shrink, its appetite and weight become tools, and in
//  the end somebody else can finally see it.
//
//  Everything here is plain data + lookup functions (no raylib), so the
//  shape of the story is unit-tested like the rest of the game rules.
// =============================================================================
#pragma once

#include <array>
#include <optional>

namespace lumbra::story {

/// What a panel shows. The platform layer knows how to paint each one.
enum class Scene {
    // Act 1: ordinary days
    GatheringFood, ///< Kato gathers food outside the village
    TwinsPainting, ///< Kato and Nakato paint a wall; the picture becomes real
    StoreRuined,   ///< rain has broken the food store open
    BiggerBaskets, ///< everyone sets off with a far bigger basket
    // Act 2: falling behind
    SmallestPile, ///< Kato's pile is the smallest of four
    Scolded,      ///< Mzee Okello points; Kato looks down
    SmokeRises,   ///< Kato alone at night, and smoke with two embers behind
    // Act 3: twisted thoughts
    HeavyThought, ///< Kato imagines being a stone that the friends must carry
    PullingAway,  ///< the friends by the fire, Kato walking off into the cold
    CheerUp,      ///< Apio bounces and beams; Umbra swells
    Listening,    ///< Mukisa just sits there; Umbra shrinks
    // Act 4: learning its habits
    WatchingIt,   ///< Kato studies Umbra and draws what it does
    ItEatsTheWay, ///< Umbra swallows the brambles that block a tunnel
    StandingOnIt, ///< Kato stands on the sleeping Umbra to reach a ledge
    // Act 5: telling someone
    PaintingUmbra, ///< Kato paints Umbra on the wall
    NakatoSees,    ///< Nakato looks from the picture to Umbra, and sees it
    GoingTogether, ///< the twins set off side by side
    // The ending
    StoreRefilled, ///< everyone carries food to the mended store
    SmallBesideUs, ///< sunrise; Umbra is small, among friends, and still there
};

/// The most panels one interlude can have.
inline constexpr int kMaxPanels = 4;

struct Panel {
    Scene scene;
};

/// The emotional "weather" of an act, used by the renderer.
struct Mood {
    float warmth = 1.0f; ///< 0 = grey and cold … 1 = full murram warmth
    float light = 1.0f;  ///< overall brightness of the burrow
};

struct Chapter {
    const char* title;
    int firstLevel; ///< 0-based level index
    int lastLevel;  ///< inclusive
    Mood mood;
    std::array<std::optional<Panel>, kMaxPanels> opening; ///< interlude before the first level
};

inline constexpr int kChapterCount = 5;

/// All chapters, in order.
const std::array<Chapter, kChapterCount>& chapters();

/// Chapter index (0-based) that contains this level; levels past the last
/// chapter belong to the last one.
int chapterForLevel(int levelIndex);

/// The mood for a level (its chapter's mood).
Mood moodForLevel(int levelIndex);

/// Is this level the first one of its chapter (so its story plays first)?
bool startsChapter(int levelIndex);

/// The epilogue, shown after the final level.
const std::array<Panel, 2>& epilogue();

/// Interlude ids for the Story screen: 0..kChapterCount-1 are chapter
/// openings; kEpilogue is the ending.
inline constexpr int kEpilogue = kChapterCount;

/// Number of panels in an interlude, and one panel of it.
int panelCount(int interlude);
Panel panel(int interlude, int index);

} // namespace lumbra::story
