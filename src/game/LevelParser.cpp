// =============================================================================
//  game/LevelParser.cpp — turns a level text file into a Level.
//
//  The parser is strict on purpose: a typo in a level file should give the
//  level designer (you!) a precise message such as
//      "line 9, col 14: unknown tile character 'x'"
//  rather than a mysteriously broken level.
// =============================================================================
//
//  STOP 8 of 15 on the C++ trail. Next: src/game/Physics.cpp
//
//  The longest function so far, but it is only six steps, numbered below. Read
//  the numbers first, then one step at a time.
//
//      switch (c) { case '#': ... break; }   jump to the line that matches
//      const auto x = ...                    let the compiler work out the type
//      [&](int c) { ... }                    a LAMBDA: a small function without a
//                                            name, made on the spot. [&] lets it
//                                            use the variables around it.
//
//  It answers with a std::variant: EITHER a Level OR a LevelError. The caller has
//  to look which one came back, so a mistake cannot be ignored by accident.
//
//  TRY: put a letter Z in a level file and start the game. Who noticed, and did
//  the message tell you where to look? Then find the line below that wrote it.
// =============================================================================
#include "game/LevelParser.hpp"

#include "core/StringUtil.hpp"

#include <algorithm>
#include <sstream>

namespace lumbra {

namespace {

/// Words allowed in a level's `show:` line. PlayScreen draws a picture for each.
constexpr std::string_view kHintSymbols[] = {
    "move",  "jump",  "food",  "exit",    "brush", "block",   "umbra",   "big",
    "small", "ffene", "sleep", "barrier", "plate", "listens", "presses", "fast"};

constexpr int kMaxCols = 120;
constexpr int kMaxRows = 40;

LevelError makeError(int line, int column, std::string msg) {
    return LevelError{line, column, std::move(msg)};
}

/// Split "a, b ,c" into trimmed names.
std::vector<std::string> splitNames(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start <= s.size()) {
        const std::size_t comma = s.find(',', start);
        const auto part = str::trim(s.substr(
            start, comma == std::string_view::npos ? std::string_view::npos : comma - start));
        if (!part.empty()) out.emplace_back(part);
        if (comma == std::string_view::npos) break;
        start = comma + 1;
    }
    return out;
}

} // namespace

std::string LevelError::toString() const {
    std::ostringstream os;
    if (line > 0) {
        os << "line " << line;
        if (column > 0) os << ", col " << column;
        os << ": ";
    }
    os << message;
    return os.str();
}

LevelParseResult parseLevel(std::string_view text) {
    const auto lines = str::splitLines(text);
    Level level;
    std::vector<std::string> helperNames;
    std::vector<std::string> villagerNames;
    std::vector<std::string> presserNames;

    // ---- 1. Header --------------------------------------------------------
    std::size_t i = 0;
    bool sawSeparator = false;
    for (; i < lines.size(); ++i) {
        const int lineNo = static_cast<int>(i) + 1;
        const auto raw = str::trim(lines[i]);
        if (raw.empty() || raw.front() == ';') continue; // blank or comment
        if (raw == "---") {
            sawSeparator = true;
            ++i;
            break;
        }
        const auto colon = raw.find(':');
        if (colon == std::string_view::npos)
            return makeError(lineNo, 0,
                             "expected 'key: value' in the header (or '---' to start the grid)");

        const std::string key = str::toLower(str::trim(raw.substr(0, colon)));
        const auto value = str::trim(raw.substr(colon + 1));

        if (key == "name") {
            level.name = std::string(value);
        } else if (key == "friend") {
            level.friendName = std::string(value);
        } else if (key == "helpers") {
            helperNames = splitNames(value);
        } else if (key == "pressers") {
            presserNames = splitNames(value);
        } else if (key == "show") {
            level.show = splitNames(value);
            for (const auto& word : level.show)
                if (std::find(std::begin(kHintSymbols), std::end(kHintSymbols), word) ==
                    std::end(kHintSymbols))
                    return makeError(lineNo, 0, "unknown hint symbol '" + word + "'");
        } else if (key == "need") {
            const auto v = str::parseInt(value);
            if (!v || *v < 0) return makeError(lineNo, 0, "need must be a whole number >= 0");
            level.need = *v;
        } else if (key == "umbra") {
            const std::string size = str::toLower(value);
            if (size == "small")
                level.umbraSize = 0;
            else if (size == "medium")
                level.umbraSize = 1;
            else if (size == "large")
                level.umbraSize = 2;
            else
                return makeError(lineNo, 0, "umbra must be small, medium or large");
        } else if (key == "villagers") {
            villagerNames = splitNames(value);
        } else if (key == "share") {
            const auto v = str::parseFloat(value);
            if (!v || *v < 0.0f) return makeError(lineNo, 0, "share must be a number >= 0");
            level.shareInk = *v;
        } else if (key == "ink") {
            const auto v = str::parseFloat(value);
            if (!v || *v < 0.0f) return makeError(lineNo, 0, "ink must be a number >= 0");
            level.ink = *v;
        } else if (key == "par") {
            const auto v = str::parseFloat(value);
            if (!v || *v <= 0.0f)
                return makeError(lineNo, 0, "par must be a number of seconds > 0");
            level.parSeconds = *v;
        } else if (key == "dark") {
            const auto v = str::parseInt(value);
            if (!v || *v < 0) return makeError(lineNo, 0, "dark must be a column number >= 0");
            level.darkFromCol = *v;
        } else {
            return makeError(lineNo, 0, "unknown header key '" + key + "'");
        }
    }
    if (!sawSeparator) return makeError(0, 0, "missing '---' line between header and grid");
    if (level.name.empty()) return makeError(0, 0, "header is missing 'name:'");

    // ---- 2. Grid size -------------------------------------------------------
    const std::size_t gridStart = i;
    std::size_t gridEnd = lines.size();
    while (gridEnd > gridStart && str::trim(lines[gridEnd - 1]).empty())
        --gridEnd; // trailing blanks
    const int rows = static_cast<int>(gridEnd - gridStart);
    if (rows <= 0) return makeError(0, 0, "the grid is empty");
    if (rows > kMaxRows) return makeError(0, 0, "grid has too many rows (max 40)");

    int cols = 0;
    for (std::size_t r = gridStart; r < gridEnd; ++r) {
        // Ignore trailing spaces/'\r' when measuring width.
        auto line = lines[r];
        while (!line.empty() && (line.back() == ' ' || line.back() == '\r'))
            line.remove_suffix(1);
        cols = std::max(cols, static_cast<int>(line.size()));
    }
    if (cols <= 0) return makeError(0, 0, "the grid is empty");
    if (cols > kMaxCols) return makeError(0, 0, "grid is too wide (max 120 columns)");

    level.cols = cols;
    level.rows = rows;
    level.tiles.assign(static_cast<std::size_t>(cols * rows), TileType::Empty);

    // ---- 3. Grid contents ----------------------------------------------------
    int players = 0;
    int friends = 0;
    int umbras = 0;
    constexpr float T = tuning::kTile;

    for (int row = 0; row < rows; ++row) {
        const auto line = lines[gridStart + static_cast<std::size_t>(row)];
        const int lineNo = static_cast<int>(gridStart) + row + 1;
        for (int col = 0; col < static_cast<int>(line.size()) && col < cols; ++col) {
            const char c = line[static_cast<std::size_t>(col)];
            auto& tile = level.tiles[static_cast<std::size_t>(row * cols + col)];
            const float cx = (static_cast<float>(col) + 0.5f) * T;
            const float bottom = static_cast<float>(row + 1) * T;
            switch (c) {
            case ' ':
            case '.':
            case '\r':
                break;
            case '#':
                tile = TileType::Soil;
                break;
            case '^':
                tile = TileType::Thorns;
                break;
            case 'G':
                tile = TileType::Gate;
                break;
            case 'O':
                tile = TileType::Plate;
                break;
            case 'H':
                tile = TileType::HeavyPlate;
                break;
            case 'B': {
                // A vertical run of 'B' is ONE barrier; only its top tile starts it.
                const auto isB = [&](int r) {
                    if (r < 0 || r >= rows) return false;
                    const auto l = lines[gridStart + static_cast<std::size_t>(r)];
                    return col < static_cast<int>(l.size()) &&
                           l[static_cast<std::size_t>(col)] == 'B';
                };
                if (isB(row - 1)) break;
                int len = 1;
                while (isB(row + len))
                    ++len;
                level.barriers.push_back({static_cast<float>(col) * T, static_cast<float>(row) * T,
                                          T, static_cast<float>(len) * T});
                break;
            }
            case 'W':
                level.helpers.push_back({{cx, bottom}, "", Visit::Presses});
                break;
            case 'P':
                ++players;
                level.playerFoot = {cx, bottom};
                break;
            case 'U':
                ++umbras;
                level.umbraSpawn = Vec2{cx, bottom - T * 0.5f};
                break;
            case 'F':
                ++friends;
                level.friendFoot = {cx, bottom};
                break;
            case 'J':
                level.fruits.push_back({cx, bottom - T * 0.5f});
                break;
            case 'M':
                level.helpers.push_back({{cx, bottom}, ""});
                break;
            case 'T':
                level.food.push_back({cx, bottom - T * 0.35f});
                break;
            case 'C':
                level.villagers.push_back({{cx, bottom}, ""});
                break;
            case '=': {
                // A run of '=' is ONE platform. Only start a platform on the
                // first '=' of a run.
                if (col > 0 && line[static_cast<std::size_t>(col - 1)] == '=') break;
                int len = 0;
                while (col + len < static_cast<int>(line.size()) &&
                       line[static_cast<std::size_t>(col + len)] == '=')
                    ++len;
                PlatformSpec p;
                p.rect = {static_cast<float>(col) * T, static_cast<float>(row) * T,
                          static_cast<float>(len) * T, tuning::kPlatformH};
                level.platforms.push_back(p);
                break;
            }
            default: {
                std::string msg = "unknown tile character '";
                msg += c;
                msg += "'";
                return makeError(lineNo, col + 1, msg);
            }
            }
        }
    }

    if (players == 0) return makeError(0, 0, "the grid has no 'P' (Kato's start)");
    if (players > 1) return makeError(0, 0, "the grid has more than one 'P'");
    if (friends == 0) return makeError(0, 0, "the grid has no 'F' (the friend to hug)");
    if (friends > 1) return makeError(0, 0, "the grid has more than one 'F'");
    if (umbras > 1) return makeError(0, 0, "the grid has more than one 'U'");

    // ---- 4. Moving platform travel limits ------------------------------------
    // A platform slides left/right until the next solid tile in its row.
    for (auto& p : level.platforms) {
        const int row = static_cast<int>(p.rect.y / T);
        int left = static_cast<int>(p.rect.x / T);
        int right = static_cast<int>((p.rect.x + p.rect.w) / T) - 1;
        const auto solidAt = [&](int c) {
            const auto t = level.at(c, row);
            return c < 0 || c >= cols || t == TileType::Soil || t == TileType::Gate;
        };
        while (!solidAt(left - 1))
            --left;
        while (!solidAt(right + 1))
            ++right;
        p.minX = static_cast<float>(left) * T;
        p.maxX = static_cast<float>(right + 1) * T - p.rect.w;
    }

    // ---- 5. Helper friend names (left-to-right order) -------------------------
    std::sort(level.helpers.begin(), level.helpers.end(),
              [](const HelperSpec& a, const HelperSpec& b) { return a.foot.x < b.foot.x; });
    std::size_t listeners = 0;
    std::size_t pressers = 0;
    for (auto& h : level.helpers) {
        if (h.visit == Visit::Listens) {
            h.name = listeners < helperNames.size() ? helperNames[listeners] : "Mukisa";
            ++listeners;
        } else {
            h.name = pressers < presserNames.size() ? presserNames[pressers] : "Okello";
            ++pressers;
        }
    }
    if (level.need > static_cast<int>(level.food.size()))
        return makeError(0, 0, "'need' asks for more food than the grid has 'T' tiles");
    if (!level.barriers.empty() && !level.umbraSpawn)
        return makeError(0, 0, "the grid has a 'B' (barrier) but no 'U' to eat it");

    // ---- 6. villager names (left-to-right order, like helpers) -------------
    std::sort(level.villagers.begin(), level.villagers.end(),
              [](const VillagerSpec& a, const VillagerSpec& b) { return a.foot.x < b.foot.x; });
    static const char* const kDefaultVillagers[] = {"Jjajja", "Opio", "Akello"};
    for (std::size_t m = 0; m < level.villagers.size(); ++m)
        level.villagers[m].name =
            m < villagerNames.size() ? villagerNames[m] : kDefaultVillagers[m % 3];
    if (level.shareInk > 0.0f && level.villagers.empty())
        return makeError(0, 0, "'share' is set but the grid has no 'C' (villager)");

    if (level.darkFromCol >= cols) return makeError(0, 0, "dark column is beyond the grid width");

    return level;
}

std::vector<std::string> parseLevelIndex(std::string_view text) {
    std::vector<std::string> files;
    for (const auto rawLine : str::splitLines(text)) {
        const auto line = str::trim(rawLine);
        if (line.empty() || line.front() == '#') continue;
        files.emplace_back(line);
    }
    return files;
}

} // namespace lumbra
