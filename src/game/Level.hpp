// =============================================================================
//  game/Level.hpp — the immutable description of one level, as loaded from
//  assets/levels/NN_name.txt.
//
//  File format (see docs/LEVEL_FORMAT.md):
//
//      name: First Light            <- header: "key: value" lines
//      hint: Hop the gap to Kato.
//      friend: Kato
//      ink: 0
//      par: 15
//      ---                          <- separator
//      ########################     <- grid, one char per 48x48 tile
//      #P   K        J       F #
//
//  Grid characters:
//      ' ' or '.'  empty          #  murram soil       ^  thorns (amaggwa)
//      P  Nakato's start            K  Kizikiza's start  F  goal friend (hug!)
//      J  jackfruit (ffene)       =  moving platform   M  helper friend
//      O  pressure plate          G  gate (opens while a plate is pressed)
//      T  tuber (food to gather)  C  colony member (accepts food, may share paint)
//
//  Optional header keys:  helpers: Mukisa     colony: Jjajja, Opio
//                         share: 1    (ink a colony member gives for one tuber)
//                         dark: 12    (columns from 12 on are in darkness)
//                         moods: on   (rest calms Kizikiza, rushing stirs it up)
// =============================================================================
#pragma once

#include "core/Rect.hpp"
#include "core/Vec2.hpp"
#include "game/Tuning.hpp"

#include <optional>
#include <string>
#include <vector>

namespace alba {

/// `enum class` = a scoped, strongly typed enum: you must write TileType::Soil,
/// and it never silently converts to int. Safer than the old C `enum`.
enum class TileType : unsigned char { Empty, Soil, Thorns, Gate, Plate };

struct PlatformSpec {
    Rect rect;      ///< starting rectangle (world px)
    float minX = 0; ///< travel limits for the left edge
    float maxX = 0;
};

struct HelperSpec {
    Vec2 foot; ///< bottom-centre where the friend stands
    std::string name;
};

/// A member of the mole-rat colony. They are not the goal: they are people
/// Nakato meets on the way, who are glad of food and may share paint back.
struct ColonySpec {
    Vec2 foot;
    std::string name;
};

struct Level {
    // --- header -----------------------------------------------------------
    std::string name;
    std::string hint;
    std::string friendName = "Kato";
    float ink = 0.0f;         ///< budget in tile-areas
    float parSeconds = 30.0f; ///< finish faster than this for the time star
    int darkFromCol = -1;     ///< columns >= this are in darkness (-1 = none)
    bool moods = false;       ///< does how Nakato moves change Kizikiza's mood?
    float shareInk = 0.0f;    ///< ink each colony member gives in return for a tuber

    // --- grid ---------------------------------------------------------------
    int cols = 0;
    int rows = 0;
    std::vector<TileType> tiles; ///< row-major, size cols*rows

    // --- objects (world pixel positions) -------------------------------------
    Vec2 playerFoot;              ///< bottom-centre of Nakato at spawn
    std::optional<Vec2> kizSpawn; ///< centre; nullopt = no Kizikiza in level
    Vec2 friendFoot;
    std::vector<Vec2> fruits; ///< centres
    std::vector<PlatformSpec> platforms;
    std::vector<HelperSpec> helpers;
    std::vector<Vec2> food; ///< tuber centres (food for the colony)
    std::vector<ColonySpec> colony;

    /// Can Nakato ever paint here? Either the level gives ink up front, or a
    /// colony member will share some in return for food.
    [[nodiscard]] bool hasPaint() const {
        return ink > 0.0f || (shareInk > 0.0f && !colony.empty());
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

} // namespace alba
