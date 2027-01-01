// tests/test_level.cpp — level parsing, including clear errors for bad files.
#include "TestUtil.hpp"

using namespace lumbra;

namespace {
std::string errorOf(const std::string& text) {
    auto r = parseLevel(text);
    const auto* e = std::get_if<LevelError>(&r);
    REQUIRE_MESSAGE(e != nullptr, "expected a parse error");
    return e->toString();
}
} // namespace

TEST_CASE("A valid level parses header, grid and objects") {
    const Level l = test::level(R"(name: Test Burrow
show: move, jump
friend: Apio
helpers: Mukisa
ink: 4.5
par: 12
---
#        #
#P U J MF#
#====    #
##########
)");
    CHECK(l.name == "Test Burrow");
    CHECK(l.show.size() == 2);
    CHECK(l.friendName == "Apio");
    CHECK(l.ink == doctest::Approx(4.5f));
    CHECK(l.parSeconds == doctest::Approx(12.0f));
    CHECK(l.cols == 10);
    CHECK(l.rows == 4);
    CHECK(l.at(0, 0) == TileType::Soil);
    CHECK(l.at(1, 1) == TileType::Empty); // 'P' cell itself is empty space
    CHECK(l.playerFoot.x == doctest::Approx(1.5f * 48));
    CHECK(l.playerFoot.y == doctest::Approx(2 * 48));
    REQUIRE(l.umbraSpawn.has_value());
    CHECK(l.fruits.size() == 1);
    REQUIRE(l.helpers.size() == 1);
    CHECK(l.helpers[0].name == "Mukisa");
    REQUIRE(l.platforms.size() == 1);
    CHECK(l.platforms[0].rect.w == doctest::Approx(4 * 48));
    // The platform slides between the walls at columns 0 and 9.
    CHECK(l.platforms[0].minX == doctest::Approx(48));
    CHECK(l.platforms[0].maxX == doctest::Approx(9 * 48 - 4 * 48));
}

TEST_CASE("Malformed level files give clear, located errors") {
    CHECK(errorOf("name: x\nink: 2\n").find("missing '---'") != std::string::npos);
    CHECK(errorOf("---\n#P F#\n").find("missing 'name:'") != std::string::npos);
    CHECK(errorOf("name: x\ncolour: red\n---\n#PF#\n").find("unknown header key 'colour'") !=
          std::string::npos);
    CHECK(errorOf("name: x\nink: lots\n---\n#PF#\n") == "line 2: ink must be a number >= 0");
    CHECK(errorOf("name: x\n---\n#P F#\n#  x#\n") == "line 4, col 4: unknown tile character 'x'");
    CHECK(errorOf("name: x\n---\n#  F#\n").find("no 'P'") != std::string::npos);
    CHECK(errorOf("name: x\n---\n#PP F#\n").find("more than one 'P'") != std::string::npos);
    CHECK(errorOf("name: x\n---\n#P  #\n").find("no 'F'") != std::string::npos);
    CHECK(errorOf("name: x\n---\n").find("grid is empty") != std::string::npos);
    CHECK(errorOf("name: x\nthis is not a header\n---\n#PF#\n").find("line 2") == 0);
}

TEST_CASE("Windows line endings and ragged rows are accepted") {
    const Level l = test::level("name: CRLF\r\n---\r\n#P  F#\r\n###\r\n");
    CHECK(l.cols == 6);
    CHECK(l.rows == 2);
    CHECK(l.at(5, 1) == TileType::Empty); // short row padded with empty
}

TEST_CASE("The level index lists files in order, skipping comments") {
    const auto files = parseLevelIndex("# levels\n01_a.txt\n\n02_b.txt\n");
    REQUIRE(files.size() == 2);
    CHECK(files[1] == "02_b.txt");
}

TEST_CASE("Every shipped level parses") {
    const auto files =
        parseLevelIndex(test::readFile(std::string(LUMBRA_LEVEL_DIR) + "/levels.txt"));
    CHECK(files.size() >= 10);
    for (const auto& f : files) {
        CAPTURE(f);
        auto r = parseLevel(test::readFile(std::string(LUMBRA_LEVEL_DIR) + "/" + f));
        if (auto* e = std::get_if<LevelError>(&r)) FAIL(f << ": " << e->toString());
        const Level& l = std::get<Level>(r);
        CHECK(l.need >= 1);          // every level asks for some food
        CHECK_FALSE(l.show.empty()); // and hints with pictures
    }
}
