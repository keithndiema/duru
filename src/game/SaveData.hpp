// =============================================================================
//  game/SaveData.hpp — progress + settings, and their text format.
//
//  The format is deliberately human-readable "key=value" lines, so you can
//  open the save file and see what is in it:
//
//      version=1
//      unlocked=3
//      stars=3,2,0,0,0,0,0,0
//      food=3,1,0,0,0,0,0,0      <- most tubers ever gathered, per level
//      sound=1
//      ...
//
//  Only the *format* lives here (pure C++, unit-tested). WHERE the file is
//  stored (Linux ~/.local/share, Android internal storage…) is the platform
//  layer's job.
// =============================================================================
#pragma once

#include <array>
#include <string>
#include <string_view>

namespace lumbra {

inline constexpr int kMaxLevels = 12;

struct SaveData {
    int unlocked = 1;                    ///< how many levels are playable
    std::array<int, kMaxLevels> stars{}; ///< best star count per level (0..3)
    std::array<float, kMaxLevels> bestTime{};
    std::array<int, kMaxLevels> food{}; ///< most tubers gathered in one run, per level
    bool sound = true;
    bool music = true;
    bool haptics = true;
    float sfxVolume = 0.8f;
    float musicVolume = 0.6f;
    bool touchControls = true; ///< show on-screen buttons on touch devices
    bool seenIntro = false;
    int storySeen = 0; ///< bit i set = story interlude i has been shown

    [[nodiscard]] std::string serialize() const;
    /// Unknown keys and bad values are ignored, so an old or damaged save
    /// never crashes the game; it just falls back to defaults.
    static SaveData parse(std::string_view text);

    /// Record a finished level; returns true if it was a new best
    /// (more stars, a faster time or more food).
    bool recordResult(int levelIndex, int starCount, float seconds, int levelCount,
                      int foodGathered = 0);
};

/// Stars for a finished level: 1 for finishing, +1 for no restarts,
/// +1 for beating the par time.
int computeStars(int deaths, float seconds, float parSeconds);

} // namespace lumbra
