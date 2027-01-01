// Exercise 7 — std::optional and std::variant: answers that can fail.
// Real code: parseLevel in src/game/LevelParser.cpp
#include "check.hpp"

#include <optional>
#include <string>
#include <variant>

// TODO 1: "medium" -> 1, "small" -> 0, "large" -> 2, anything else -> nothing.
std::optional<int> umbraSize(const std::string& word) {
    (void)word;
    return 7;
}

struct Error {
    int line;
    std::string message;
};

// TODO 2: return the size as an int, or an Error that names the line and the
// bad word, for example {4, "unknown size 'huge'"}.
std::variant<int, Error> parseSize(int line, const std::string& word) {
    (void)word;
    return Error{line, ""};
}

int main() {
    check(umbraSize("small") == 0 && umbraSize("medium") == 1 && umbraSize("large") == 2,
          "the three sizes are known");
    check(!umbraSize("huge").has_value(), "an unknown word gives no value");
    const auto good = parseSize(4, "large");
    check(std::holds_alternative<int>(good) && std::get<int>(good) == 2,
          "a good line gives a size");
    const auto bad = parseSize(4, "huge");
    const Error* e = std::get_if<Error>(&bad);
    check(e && e->line == 4, "a bad line says where");
    check(e && e->message == "unknown size 'huge'", "...and what was wrong");
    return finish();
}
