// =============================================================================
//  platform/Files.cpp — reading levels, and saving progress, on every system.
//
//  #if defined(...) chooses code while COMPILING: the phone, the browser and the
//  desktop each get only their own version. Saving writes a second file first and
//  then renames it, so a crash half-way cannot destroy your progress.
// =============================================================================
#include "platform/Files.hpp"

#include <raylib.h>

#include <cstdlib>
#include <string>

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
#include <filesystem>
#include <fstream>
#include <sstream>
#endif

namespace lumbra::files {

namespace {

#if defined(PLATFORM_ANDROID)
// raylib maps relative paths to the APK's assets (read) and to the app's
// internal storage (write), so plain relative names are all we need.
constexpr const char* kAssetPrefix = "";
std::string savePath() {
    return "save.txt";
}
#elif defined(__EMSCRIPTEN__)
constexpr const char* kAssetPrefix = "assets/";

// The browser's virtual file system lives in memory and is wiped on reload,
// so the save goes to localStorage instead. It is small, synchronous and
// kept per site. If storage is blocked (some private modes), the game still
// runs; it just cannot remember progress.
//
// This part is JavaScript inside C++. clang-format does not know that and would
// break it (it once turned === into == =), so it is switched off here.
// clang-format off
EM_JS_DEPS(lumbra_save, "$stringToNewUTF8");

EM_JS(char*, lumbra_read_save, (), {
    try {
        const text = window.localStorage.getItem("lumbra.save");
        return text === null ? 0 : stringToNewUTF8(text);
    } catch (e) {
        return 0;
    }
});

EM_JS(int, lumbra_write_save, (const char* text), {
    try {
        window.localStorage.setItem("lumbra.save", UTF8ToString(text));
        return 1;
    } catch (e) {
        return 0;
    }
});
// clang-format on
#else
constexpr const char* kAssetPrefix = "assets/";
std::string savePath() {
    namespace fs = std::filesystem;
    fs::path dir;
#if defined(_WIN32)
    if (const char* appData = std::getenv("APPDATA")) dir = fs::path(appData) / "Lumbra";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
        dir = fs::path(xdg) / "lumbra";
    else if (const char* home = std::getenv("HOME"))
        dir = fs::path(home) / ".local" / "share" / "lumbra";
#endif
    if (dir.empty()) dir = fs::current_path();
    std::error_code ec; // never throw: a read-only home just means no saving
    fs::create_directories(dir, ec);
    return (dir / "save.txt").string();
}
#endif

} // namespace

void init() {
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
    // Run from anywhere: look for assets next to the executable.
    ChangeDirectory(GetApplicationDirectory());
#endif
}

std::string assetPath(const std::string& relativePath) {
    return kAssetPrefix + relativePath;
}

std::optional<std::string> readAsset(const std::string& relativePath) {
    const std::string path = assetPath(relativePath);
    char* text = LoadFileText(path.c_str());
    if (!text) return std::nullopt;
    std::string out(text);
    UnloadFileText(text);
    return out;
}

std::optional<std::string> readSave() {
#if defined(__EMSCRIPTEN__)
    char* text = lumbra_read_save();
    if (!text) return std::nullopt;
    std::string out(text);
    std::free(text); // allocated with malloc by stringToNewUTF8
    return out;
#elif defined(PLATFORM_ANDROID)
    const std::string path = savePath();
    char* text = LoadFileText(path.c_str());
    if (!text) return std::nullopt;
    std::string out(text);
    UnloadFileText(text);
    return out;
#else
    std::ifstream in(savePath());
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
#endif
}

bool writeSave(const std::string& contents) {
#if defined(__EMSCRIPTEN__)
    return lumbra_write_save(contents.c_str()) != 0;
#elif defined(PLATFORM_ANDROID)
    return SaveFileText(savePath().c_str(), const_cast<char*>(contents.c_str()));
#else
    // Write to a temporary file, then rename: a crash mid-write can never
    // leave a half-written (corrupt) save behind.
    const std::string path = savePath();
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) return false;
        out << contents;
        if (!out) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    return !ec;
#endif
}

std::string savePathForDisplay() {
#if defined(PLATFORM_ANDROID)
    return "app internal storage/save.txt";
#elif defined(__EMSCRIPTEN__)
    return "browser storage (localStorage)";
#else
    return savePath();
#endif
}

} // namespace lumbra::files
