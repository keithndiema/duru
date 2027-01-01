// =============================================================================
//  platform/Files.hpp — reading game assets and the save file, everywhere.
//
//  Where do files live?
//    Desktop: assets/ next to the executable; save in the user's data folder
//             (~/.local/share/lumbra on Linux, %APPDATA%\Lumbra on Windows).
//    Android: assets are INSIDE the APK; raylib reads them through Android's
//             AAssetManager. The save goes to the app's private internal
//             storage (no permission needed, deleted on uninstall).
//    Web:     assets are preloaded into a virtual file system. That file
//             system is wiped on page reload, so the save is kept in the
//             browser's localStorage instead.
//
//  The rest of the game only calls these functions and never cares which
//  platform it is on.
// =============================================================================
#pragma once

#include <optional>
#include <string>

namespace lumbra::files {

/// Call once after the window exists (Android needs the activity first).
void init();

/// Read an asset such as "levels/01_first_harvest.txt". std::nullopt if missing.
std::optional<std::string> readAsset(const std::string& relativePath);

/// Full path usable by raylib loaders (LoadFontEx etc.).
std::string assetPath(const std::string& relativePath);

std::optional<std::string> readSave();
bool writeSave(const std::string& contents);

/// Human-readable location of the save file (shown in Settings / docs).
std::string savePathForDisplay();

} // namespace lumbra::files
