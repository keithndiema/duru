// =============================================================================
//  core/StringUtil.cpp — small helpers for text: trim, split into lines, read a
//  number.
//
//  parseInt and parseFloat answer with std::optional: a number, or nothing when the
//  text was not one. A std::string_view looks at text without copying it.
// =============================================================================
#include "core/StringUtil.hpp"

#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>

namespace lumbra::str {

std::string_view trim(std::string_view s) {
    const auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && isSpace(s.front()))
        s.remove_prefix(1);
    while (!s.empty() && isSpace(s.back()))
        s.remove_suffix(1);
    return s;
}

std::vector<std::string_view> splitLines(std::string_view text) {
    std::vector<std::string_view> lines;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t end = text.find('\n', start);
        std::string_view line = text.substr(
            start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        lines.push_back(line);
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    // A trailing newline produces one empty last element; drop it.
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

std::optional<float> parseFloat(std::string_view s) {
    s = trim(s);
    if (s.empty()) return std::nullopt;
    // std::from_chars for float is not available on every Android NDK libc++,
    // so we copy into a small std::string and use strtof, then check that it
    // consumed every character ("12abc" is an error, not 12).
    const std::string tmp(s);
    char* end = nullptr;
    errno = 0;
    const float v = std::strtof(tmp.c_str(), &end);
    if (end != tmp.c_str() + tmp.size()) return std::nullopt;
    // Reject "nan", "inf" and out-of-range values: a hand-edited save file
    // must never feed a non-finite number into the game.
    if (errno == ERANGE || !std::isfinite(v)) return std::nullopt;
    return v;
}

std::optional<int> parseInt(std::string_view s) {
    s = trim(s);
    if (s.empty()) return std::nullopt;
    const std::string tmp(s);
    char* end = nullptr;
    errno = 0;
    const long v = std::strtol(tmp.c_str(), &end, 10);
    if (end != tmp.c_str() + tmp.size()) return std::nullopt;
    if (errno == ERANGE || v < INT_MIN || v > INT_MAX) return std::nullopt; // would not fit in int
    return static_cast<int>(v);
}

std::string toLower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

} // namespace lumbra::str
