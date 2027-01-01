// =============================================================================
//  Lumbra — a C++ puzzle-platformer about painting your way through heavy days.
//  Entry point. On Android, raylib's NativeActivity glue calls this main().
// =============================================================================
#include "app/App.hpp"
#include "app/Options.hpp"

#include <cstdio>

int main(int argc, char** argv) {
    lumbra::Options options = lumbra::Options::parse(argc, argv);
    if (!options.error.empty()) {
        if (options.error != "help") std::fprintf(stderr, "lumbra: %s\n\n", options.error.c_str());
        std::fprintf(stderr,
                     "usage: lumbra [--mobile-preview] [--level N] [--autoplay] [--screen NAME]\n"
                     "            [--screenshot out.png] [--frames K] [--size WxH] [--fps]\n"
                     "screens: splash title levels play pause settings complete credits about\n");
        return options.error == "help" ? 0 : 1;
    }
    lumbra::App app(std::move(options));
    return app.run();
}
