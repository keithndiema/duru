// =============================================================================
//  game/Level.hpp — the immutable description of one level, as loaded from
//  assets/levels/NN_name.txt.
//
//  File format (see docs/LEVEL_FORMAT.md):
//
//      name: First Light            <- header: "key: value" lines
//      show: move, jump             <- the hint, as pictures
//      friend: Nakato
//      ink: 0
//      par: 15
//      ---                          <- separator
//      ########################     <- grid, one char per 48x48 tile
//      #P   K        J       F #
//
//  Grid characters:
//      ' ' or '.'  empty          #  murram soil       ^  thorns (amaggwa)
//      P  Kato's start            U  Umbra's start  F  goal friend (hug!)
//      J  jackfruit (ffene)       =  moving platform   M  helper friend
//      O  pressure plate          G  gate (opens while a plate is pressed)
//      M  a friend who listens (Umbra shrinks)   W  someone who presses (it grows)
//      H  heavy plate (only a large, sleeping Umbra)  B  barrier (only Umbra eats it)
//      T  tuber (food to gather)  C  villager (accepts food, may share paint)
//
//  Optional header keys:  helpers: Mukisa     villagers: Jjajja, Opio
//                         share: 1    (ink a villager gives for one tuber)
//                         need: 3     (food to gather before the exit counts)
//                         umbra: small | medium | large   (its size at the start)
//                         pressers: Okello   (names for W tiles, left to right)
//                         dark: 12    (columns from 12 on are in darkness)
// =============================================================================
//
//  STOP 7 of 15 on the C++ trail. Next: src/game/LevelParser.cpp
//
//  Open assets/levels/03_the_smoke.txt beside this file: this is what that text
//  becomes. There is almost no code here, only a careful description of a level.
//  Choosing good types is half of programming.
//
//      enum class TileType { Empty, Soil, ... }   exactly one of these, by name
//      std::vector<Vec2> food                     a list that can grow
//      std::optional<Vec2> umbraSpawn             a place, or nothing at all
//      std::string name                           text
//
//  <Vec2> says what is inside: a list OF positions. These come from the standard
//  library, and every C++ program uses them.
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"
#include "game/Tuning.hpp"

#include <optional>
#include <string>
#include <vector>

namespace lumbra {

/// `enum class` = a scoped, strongly typed enum: you must write TileType::Soil,
/// and it never silently converts to int. Safer than the old C `enum`.
enum class TileType : unsigned char { Empty, Soil, Thorns, Gate, Plate, HeavyPlate };

struct PlatformSpec {
    Rect rect;      ///< starting rectangle (world px)
    float minX = 0; ///< travel limits for the left edge
    float maxX = 0;
};

/// What a visit does to Umbra. Company that listens makes it smaller. Scolding,
/// pressure and "just cheer up" make it bigger, even when they are meant kindly.
enum class Visit : unsigned char { Listens, Presses };

struct HelperSpec {
    Vec2 foot; ///< bottom-centre where the friend stands
    std::string name;
    Visit visit = Visit::Listens;
};

/// A member of the village. They are not the goal: they are people
/// Kato meets on the way, who are glad of food and may share paint back.
struct VillagerSpec {
    Vec2 foot;
    std::string name;
};

struct Level {
    // --- header -----------------------------------------------------------
    std::string name;
    std::string friendName = "Nakato";
    float ink = 0.0f;              ///< budget in tile-areas
    std::vector<std::string> show; ///< the picture hint: a row of small symbols
    int need = 0;                  ///< food to gather before the exit counts
    float parSeconds = 30.0f;      ///< finish faster than this for the time star
    int darkFromCol = -1;          ///< columns >= this are in darkness (-1 = none)
    float shareInk = 0.0f;         ///< ink each villager gives in return for a tuber

    // --- grid ---------------------------------------------------------------
    int cols = 0;
    int rows = 0;
    std::vector<TileType> tiles; ///< row-major, size cols*rows

    // --- objects (world pixel positions) -------------------------------------
    Vec2 playerFoot;                ///< bottom-centre of Kato at spawn
    int umbraSize = 1;              ///< 0 small, 1 medium, 2 large at the start
    std::vector<Rect> barriers;     ///< only a hungry Umbra can clear these
    std::optional<Vec2> umbraSpawn; ///< centre; nullopt = no Umbra in level
    Vec2 friendFoot;
    std::vector<Vec2> fruits; ///< centres
    std::vector<PlatformSpec> platforms;
    std::vector<HelperSpec> helpers;
    std::vector<Vec2> food; ///< tuber centres (food for the village)
    std::vector<VillagerSpec> villagers;

    /// Can Kato ever paint here? Either the level gives ink up front, or a
    /// villager will share some in return for food.
    [[nodiscard]] bool hasPaint() const {
        return ink > 0.0f || (shareInk > 0.0f && !villagers.empty());
    }

    [[nodiscard]] TileType at(int col, int row) const {
        if (col < 0 || row < 0 || col >= cols || row >= rows) return TileType::Empty;
        return tiles[static_cast<std::size_t>(row * cols + col)];
    }
    [[nodiscard]] float widthPx() const { return static_cast<float>(cols) * tuning::kTile; }
    [[nodiscard]] float heightPx() const { return static_cast<float>(rows) * tuning::kTile; }
    [[nodiscard]] static Rect tileRect(int col, int row) {
        return {static_cast<float>(col) * tuning::kTile, static_cast<float>(row) * tuning::kTile,
                tuning::kTile, tuning::kTile};
    }
};

} // namespace lumbra
