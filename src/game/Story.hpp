// =============================================================================
//  game/Story.hpp — Alba's story arc: chapters and the picture-book
//  interludes shown between them.
//
//  The story is told in few words: each interlude is a handful of painted
//  "panels" (drawn in code by the platform layer) with a line or two under
//  each. The shadow grows when Nakato hides how she feels ("I'm fine") and
//  shrinks when someone sits with her; in the end she does the same for Kato.
// Nakato's mood shows in the presentation: early on Kizikiza looks big
//  and the burrow is grey and cold; as Nakato finds rest and friends, the
//  shadow is drawn smaller and the colours warm towards dawn.
//
//  Everything here is plain data + lookup functions (no raylib), so the
//  shape of the story is unit-tested like the rest of the game rules.
// =============================================================================
#pragma once

#include <array>
#include <optional>

namespace alba::story {

/// What a panel shows. The platform layer knows how to paint each one.
enum class Scene {
    WakingHeavy,     ///< Nakato curled up in her nest, morning light grey
    ShadowArrives,   ///< a big Kizikiza looming at the foot of the nest
    TakingTheBrush,  ///< Nakato picks up her brush and looks down the tunnel
    EatenWork,       ///< Nakato paints; the shadow eats it
    SweetRest,       ///< a jackfruit, and a shadow dozing after something sweet
    PushedAway,      ///< a round, full shadow shoving a painted block out of reach
    FriendWaves,     ///< Mukisa waving from down the tunnel
    HugShrinks,      ///< a hug, and the shadow drawn smaller
    ColonyShares,    ///< the colony's gathering place: tubers passed from paw to paw
    DeepDark,        ///< the darkest tunnel; only Nakato's paint glows
    GlowingPath,     ///< a trail of glowing blocks leading upwards
    DawnTogether,    ///< everyone on the surface at sunrise, a small shadow too
    StillHere,       ///< Nakato and the little shadow, side by side, looking at the sun
    TwinsPainting,   ///< before: Nakato and Kato painting a wall together
    SmallShadow,     ///< a tiny, almost friendly Kizikiza beside the nest
    SayingFine,      ///< "I'm fine", and the shadow behind Nakato grows
    WrongWords,      ///< Kato bouncing with cheerful advice; Nakato looks down
    SittingTogether, ///< the twins side by side, saying nothing
    JjajjasShadow,   ///< Jjajja with her own old, small shadow beside her
    NamingIt,        ///< by the fire, Nakato says the shadow's name aloud
    KatoAlone,       ///< Kato in the dark tunnel with a shadow of his own
    TwoShadows,      ///< the twins together, two small shadows behind them
    PaintingAgain,   ///< after: Nakato painting, the small shadow watching
};

/// The most panels one interlude can have.
inline constexpr int kMaxPanels = 5;

struct Panel {
    Scene scene;
    const char* caption;
};

/// The emotional "weather" of a chapter, used by the renderer.
struct Mood {
    float shadowScale = 1.0f; ///< how big Kizikiza is drawn (gameplay unchanged)
    float warmth = 1.0f;      ///< 0 = grey and cold … 1 = full murram warmth
    float light = 1.0f;       ///< overall brightness of the burrow
};

struct Chapter {
    const char* title;
    int firstLevel; ///< 0-based level index
    int lastLevel;  ///< inclusive
    Mood mood;
    std::array<std::optional<Panel>, kMaxPanels> opening; ///< interlude before the first level
};

inline constexpr int kChapterCount = 4;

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
const std::array<Panel, 4>& epilogue();

/// Interlude ids for the Story screen: 0..kChapterCount-1 are chapter
/// openings; kEpilogue is the ending.
inline constexpr int kEpilogue = kChapterCount;

/// Number of panels in an interlude, and one panel of it.
int panelCount(int interlude);
Panel panel(int interlude, int index);

} // namespace alba::story
