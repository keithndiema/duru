// =============================================================================
//  core/StringUtil.hpp — small text helpers for the level and save parsers.
//
//  C++ concept: std::string_view. A string_view is a (pointer, length) pair
//  that *looks at* characters owned by someone else, so trimming or
//  splitting never copies. Rule: never keep a string_view longer than the
//  string it points into.
// =============================================================================
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lumbra::str {

/// Remove spaces, tabs and '\r' from both ends.
std::string_view trim(std::string_view s);

/// Split into lines; handles both "\n" and "\r\n" endings.
std::vector<std::string_view> splitLines(std::string_view text);

/// Parse a float / int strictly: the whole (trimmed) text must be a number.
std::optional<float> parseFloat(std::string_view s);
std::optional<int> parseInt(std::string_view s);

/// Lower-case copy (ASCII only — enough for our keys).
std::string toLower(std::string_view s);

} // namespace lumbra::str
