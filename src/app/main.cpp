// =============================================================================
//  Lumbra: a C++ puzzle-platformer about painting your way through heavy days.
//
//  NEW TO C++? START HERE. This whole program is written to be read. Follow the
//  trail: each stop is one file, explains the C++ it uses the first time you
//  meet it, and names the next file. Later stops build on earlier ones.
//
//      1 main.cpp          how a program starts
//      2 MathUtil.hpp      functions
//      3 Vec2.hpp          making your own type
//      4 Rect.hpp          using one type to build another
//      5 Timer.hpp         classes that protect their data
//      6 SaveData.cpp      decisions, loops and text
//      7 Level.hpp         lists, choices and "maybe" values
//      8 LevelParser.cpp   a real algorithm, and reporting errors
//      9 Physics.cpp       changing things through references
//     10 Umbra.cpp         a state machine, and pointers
//     11 World.cpp         many parts working together
//     12 test_umbra_size.cpp   proving that code works
//     13 RaylibHandles.hpp     who owns this, and who cleans up
//     14 Screen.hpp        one interface, many screens
//     15 App.cpp           the loop that runs it all
//
//  Look for "TRY" in the code: a small change to make, right where it matters.
//  Build, play, see what happens, then undo it. `make test` tells you what broke.
//
//  STOP 1 of 15 on the C++ trail. Next: src/core/MathUtil.hpp
//
//  HOW TO READ THIS FILE
//  Anything after // is a comment: for people, ignored by the compiler.
//  A statement ends with a semicolon. Curly braces { } group statements.
// =============================================================================

// #include pastes another file in here, so that its contents can be used.
// "Quotes" are for our own files, <angle brackets> for libraries.
// A .hpp file (a "header") says WHAT exists. The .cpp file says HOW it works.
#include "app/App.hpp"
#include "app/Options.hpp"

#include <cstdio>
#include <utility>

// Every C++ program starts at a function called main. `int` is the type of its
// answer: a whole number that tells the system how it went (0 = all well).
//
// argc and argv are the words typed after the program's name. For
//     ./build/lumbra --level 3
// argc is 3, and argv holds "./build/lumbra", "--level" and "3".
int main(int argc, char** argv) {
    // Make a variable: first its type, then its name, then its value.
    // lumbra:: is a NAMESPACE, a family name. It keeps our Options apart from
    // anybody else's Options.
    lumbra::Options options = lumbra::Options::parse(argc, argv);

    // `if` runs its block only when the condition is true. ! means "not".
    if (!options.error.empty()) {
        if (options.error != "help") std::fprintf(stderr, "lumbra: %s\n\n", options.error.c_str());
        std::fprintf(stderr,
                     "usage: lumbra [--mobile-preview] [--level N] [--autoplay] [--screen NAME]\n"
                     "            [--screenshot out.png] [--frames K] [--size WxH] [--fps]\n"
                     "screens: splash title levels play pause settings complete credits about\n");
        // condition ? a : b  is a small if: it gives a when true, b when false.
        return options.error == "help" ? 0 : 1;
    }

    // Build the game, then run it until the player quits. std::move hands our
    // options over instead of copying them (stop 13 explains moving).
    lumbra::App app(std::move(options));
    return app.run();

    // `app` ends its life at this closing brace, and closes the window by itself.
    // Nobody has to remember to do it. That is stop 13 too.
}
