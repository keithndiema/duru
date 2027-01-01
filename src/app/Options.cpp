// =============================================================================
//  app/Options.cpp — reads the words after the program's name, such as --level 3.
//
//  A good early read after main.cpp (stop 1): one loop, and a chain of ifs.
// =============================================================================
#include "app/Options.hpp"

#include "core/StringUtil.hpp"

#include <string_view>
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
#include <filesystem>
#endif

namespace lumbra {

Options Options::parse(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        const auto next = [&]() -> std::optional<std::string_view> {
            if (i + 1 < argc) return std::string_view(argv[++i]);
            o.error = std::string("missing value after ") + std::string(a);
            return std::nullopt;
        };
        if (a == "--mobile-preview") {
            o.mobilePreview = true;
        } else if (a == "--autoplay") {
            o.autoplay = true;
        } else if (a == "--fps") {
            o.showFps = true;
        } else if (a == "--fullscreen") {
            o.fullscreen = true;
        } else if (a == "--level") {
            if (auto v = next()) {
                if (auto n = str::parseInt(*v); n && *n >= 1)
                    o.level = *n;
                else
                    o.error = "--level needs a number >= 1";
            }
        } else if (a == "--screen") {
            if (auto v = next()) o.screen = std::string(*v);
        } else if (a == "--screenshot") {
            if (auto v = next()) o.screenshot = std::string(*v);
        } else if (a == "--frames") {
            if (auto v = next()) {
                if (auto n = str::parseInt(*v); n && *n > 0)
                    o.frames = *n;
                else
                    o.error = "--frames needs a number > 0";
            }
        } else if (a == "--size") {
            if (auto v = next()) {
                const auto x = v->find('x');
                const auto w =
                    x == std::string_view::npos ? std::nullopt : str::parseInt(v->substr(0, x));
                const auto h =
                    x == std::string_view::npos ? std::nullopt : str::parseInt(v->substr(x + 1));
                if (w && h && *w >= 320 && *h >= 180) {
                    o.width = *w;
                    o.height = *h;
                } else {
                    o.error = "--size expects WIDTHxHEIGHT, e.g. 1600x720";
                }
            }
        } else if (a == "--help" || a == "-h") {
            o.error = "help";
        } else {
            o.error = "unknown option: " + std::string(a);
        }
    }
    if (o.capturing() && o.frames == 0) o.frames = 120;
#if !defined(PLATFORM_ANDROID) && !defined(__EMSCRIPTEN__)
    // The game later changes directory to find its assets, so remember the
    // screenshot path relative to where the user ran the command.
    if (o.screenshot) o.screenshot = std::filesystem::absolute(*o.screenshot).string();
#endif
    return o;
}

} // namespace lumbra
