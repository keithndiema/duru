// =============================================================================
//  game/SaveData.cpp — turning progress into text, and text back into progress.
//
//  STOP 6 of 15 on the C++ trail. Next: src/game/Level.hpp
//
//  START AT THE BOTTOM of this file, with computeStars: six lines, and the whole
//  of decision-making is in them. Then read upwards: recordResult, serialize, and
//  parse last.
//
//      int s = 1;                 a variable: it can change later
//      if (deaths == 0) ++s;      == asks "equal?", ++ adds one
//      for (int i = 0; i < n; ++i)   start at 0; while i < n; then add one
//
//  Counting starts at 0 in C++: a list of 12 things has places 0 to 11.
//  `SaveData::` before a name means "this is the one that belongs to SaveData".
// =============================================================================
#include "game/SaveData.hpp"

#include "core/MathUtil.hpp"
#include "core/StringUtil.hpp"

#include <algorithm>
#include <sstream>
#include <type_traits>

namespace lumbra {

std::string SaveData::serialize() const {
    // An ostringstream is a text you build piece by piece: << adds to the end.
    std::ostringstream os;
    os << "version=1\n"; // \n is "new line"
    os << "unlocked=" << unlocked << "\n";
    os << "stars=";
    for (int i = 0; i < kMaxLevels; ++i)
        os << (i ? "," : "") << stars[static_cast<std::size_t>(i)];
    os << "\nbest=";
    for (int i = 0; i < kMaxLevels; ++i)
        os << (i ? "," : "") << bestTime[static_cast<std::size_t>(i)];
    os << "\nfood=";
    for (int i = 0; i < kMaxLevels; ++i)
        os << (i ? "," : "") << food[static_cast<std::size_t>(i)];
    os << "\nsound=" << (sound ? 1 : 0) << "\n";
    os << "music=" << (music ? 1 : 0) << "\n";
    os << "haptics=" << (haptics ? 1 : 0) << "\n";
    os << "sfx_volume=" << sfxVolume << "\n";
    os << "music_volume=" << musicVolume << "\n";
    os << "touch=" << (touchControls ? 1 : 0) << "\n";
    os << "seen_intro=" << (seenIntro ? 1 : 0) << "\n";
    os << "story_seen=" << storySeen << "\n";
    return os.str();
}

SaveData SaveData::parse(std::string_view text) {
    SaveData d; // starts with every default, so a damaged file still gives a playable game
    const auto parseList = [](std::string_view v, auto& arr, auto lo, auto hi) {
        std::size_t i = 0;
        std::size_t start = 0;
        while (start <= v.size() && i < arr.size()) {
            const std::size_t comma = v.find(',', start);
            const auto part = v.substr(
                start, comma == std::string_view::npos ? std::string_view::npos : comma - start);
            // Clamp while still a float, THEN convert: casting a huge float
            // (e.g. "1e30") straight to int is undefined behaviour in C++.
            if (auto f = str::parseFloat(part))
                arr[i] = static_cast<std::decay_t<decltype(arr[i])>>(
                    clampv(*f, static_cast<float>(lo), static_cast<float>(hi)));
            ++i;
            if (comma == std::string_view::npos) break;
            start = comma + 1;
        }
    };
    for (const auto rawLine : str::splitLines(text)) {
        const auto line = str::trim(rawLine);
        const auto eq = line.find('=');
        if (eq == std::string_view::npos) continue;
        const auto key = str::trim(line.substr(0, eq));
        const auto val = str::trim(line.substr(eq + 1));
        const auto asBool = [&](bool& out) {
            if (auto v = str::parseInt(val)) out = *v != 0;
        };
        const auto asVol = [&](float& out) {
            if (auto v = str::parseFloat(val)) out = clampv(*v, 0.0f, 1.0f);
        };
        if (key == "unlocked") {
            if (auto v = str::parseInt(val)) d.unlocked = clampv(*v, 1, kMaxLevels);
        } else if (key == "stars") {
            parseList(val, d.stars, 0, 3);
        } else if (key == "food") {
            parseList(val, d.food, 0, 99);
        } else if (key == "best") {
            parseList(val, d.bestTime, 0.0f, 99999.0f);
        } else if (key == "sound") {
            asBool(d.sound);
        } else if (key == "music") {
            asBool(d.music);
        } else if (key == "haptics") {
            asBool(d.haptics);
        } else if (key == "touch") {
            asBool(d.touchControls);
        } else if (key == "seen_intro") {
            asBool(d.seenIntro);
        } else if (key == "story_seen") {
            if (auto v = str::parseInt(val); v && *v >= 0 && *v < 1024) d.storySeen = *v;
        } else if (key == "sfx_volume") {
            asVol(d.sfxVolume);
        } else if (key == "music_volume") {
            asVol(d.musicVolume);
        }
    }
    return d;
}

bool SaveData::recordResult(int levelIndex, int starCount, float seconds, int levelCount,
                            int foodGathered) {
    if (levelIndex < 0 || levelIndex >= kMaxLevels) return false;
    const auto i = static_cast<std::size_t>(levelIndex);
    bool improved = false;
    if (starCount > stars[i]) {
        stars[i] = starCount;
        improved = true;
    }
    if (foodGathered > food[i]) {
        food[i] = std::min(foodGathered, 99);
        improved = true;
    }
    if (bestTime[i] <= 0.0f || seconds < bestTime[i]) {
        bestTime[i] = seconds;
        improved = true;
    }
    unlocked = clampv(std::max(unlocked, levelIndex + 2), 1, std::min(levelCount, kMaxLevels));
    return improved;
}

// TRY: give a star for two restarts or fewer. Which test in tests/test_save.cpp
// notices? Should the test change, or your idea?
int computeStars(int deaths, float seconds, float parSeconds) {
    int s = 1;                      // one star for finishing
    if (deaths == 0) ++s;           // one more for no restarts
    if (seconds <= parSeconds) ++s; // one more for being quick
    return s;
}

} // namespace lumbra
