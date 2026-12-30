// tests/TestUtil.hpp — shared helpers for the doctest suites.
#pragma once

#include "doctest.h"
#include "game/LevelParser.hpp"
#include "game/World.hpp"

#include <fstream>
#include <sstream>
#include <string>

namespace lumbra::test {

/// Parse a level from an inline string; fails the current test on error.
inline Level level(const std::string& text) {
    auto result = parseLevel(text);
    if (auto* err = std::get_if<LevelError>(&result)) {
        FAIL("level failed to parse: " << err->toString());
    }
    return std::get<Level>(std::move(result));
}

inline std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    REQUIRE_MESSAGE(in.good(), "cannot open " << path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

/// Load assets/levels/<file> through the real parser.
inline Level levelFile(const std::string& file) {
    return level(readFile(std::string(LUMBRA_LEVEL_DIR) + "/" + file));
}

/// Step the world `n` times with the same input.
inline void stepN(World& w, int n, InputFrame in = {}) {
    for (int i = 0; i < n; ++i) {
        w.step(in);
        in.jumpPressed = false; // a press only lasts one step
        in.feedPressed = false;
        in.paint.reset();
    }
}

/// Flat floor with Kato on the left, the friend far right, Umbra above.
inline const char* kFlatLevel = R"(name: Flat
ink: 10
---




  U

 P  J                       F
##############################
)";

} // namespace lumbra::test
