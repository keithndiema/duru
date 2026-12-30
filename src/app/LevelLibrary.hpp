// =============================================================================
//  app/LevelLibrary.hpp — loads levels.txt and every level file at start-up.
//
//  A broken level file never crashes the game: its parse error is kept and
//  shown on the level-select card, so a designer sees exactly what to fix.
// =============================================================================
#pragma once

#include "game/Level.hpp"

#include <optional>
#include <string>
#include <vector>

namespace lumbra {

struct LevelEntry {
    std::string file;
    std::optional<Level> level; ///< nullopt if it failed to load
    std::string error;
};

class LevelLibrary {
public:
    void load();
    [[nodiscard]] int count() const { return static_cast<int>(entries_.size()); }
    [[nodiscard]] const LevelEntry& at(int index) const {
        return entries_.at(static_cast<std::size_t>(index));
    }
    [[nodiscard]] const std::vector<LevelEntry>& all() const { return entries_; }

private:
    std::vector<LevelEntry> entries_;
};

} // namespace lumbra
