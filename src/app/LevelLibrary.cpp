// =============================================================================
//  app/LevelLibrary.cpp — loads every level file at start-up.
//
//  A broken level does not stop the game: its error message is kept, and shown on
//  its card in the level menu. Read after LevelParser.cpp (stop 8).
// =============================================================================
#include "app/LevelLibrary.hpp"

#include "game/LevelParser.hpp"
#include "platform/Files.hpp"

#include <raylib.h>

namespace lumbra {

void LevelLibrary::load() {
    entries_.clear();
    const auto index = files::readAsset("levels/levels.txt");
    if (!index) {
        TraceLog(LOG_ERROR, "LUMBRA: levels/levels.txt not found");
        return;
    }
    for (const auto& file : parseLevelIndex(*index)) {
        LevelEntry e;
        e.file = file;
        if (const auto text = files::readAsset("levels/" + file)) {
            auto result = parseLevel(*text);
            if (auto* err = std::get_if<LevelError>(&result))
                e.error = file + ": " + err->toString();
            else
                e.level = std::get<Level>(std::move(result));
        } else {
            e.error = file + ": file not found";
        }
        if (!e.error.empty()) TraceLog(LOG_ERROR, "LUMBRA: %s", e.error.c_str());
        entries_.push_back(std::move(e));
    }
    TraceLog(LOG_INFO, "LUMBRA: loaded %d levels", count());
}

} // namespace lumbra
