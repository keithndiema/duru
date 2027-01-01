// =============================================================================
//  game/LevelParser.hpp — text -> Level, with clear error messages.
//
//  C++ concept: std::variant as a "result" type. parseLevel() returns EITHER
//  a Level OR a LevelError, never both, never neither. The caller must
//  check which one it got:
//
//      auto result = parseLevel(text);
//      if (auto* err = std::get_if<LevelError>(&result)) { show(err->toString()); }
//      else { const Level& lvl = std::get<Level>(result); ... }
//
//  This is safer than returning a half-filled Level plus a bool. It is the
//  same idea as Rust's Result<T, E> or C++23's std::expected.
// =============================================================================
#pragma once

#include "game/Level.hpp"

#include <string>
#include <string_view>
#include <variant>

namespace lumbra {

struct LevelError {
    int line = 0;   ///< 1-based line in the file (0 = whole file)
    int column = 0; ///< 1-based column in the line (0 = whole line)
    std::string message;

    [[nodiscard]] std::string toString() const;
};

using LevelParseResult = std::variant<Level, LevelError>;

/// Parse a complete level file. `sourceName` only decorates error messages.
LevelParseResult parseLevel(std::string_view text);

/// Parse the level index (assets/levels/levels.txt): one file name per line,
/// '#' starts a comment. Returns the file names in play order.
std::vector<std::string> parseLevelIndex(std::string_view text);

} // namespace lumbra
