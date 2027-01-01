# C++ exercises

Ten small files, each about one idea that Lumbra really uses. They do not
need the game or raylib, so each one builds in a second or two.

```bash
make exercise N=0      # build and run exercise 0
```

A new exercise prints `TODO` next to what is missing. Write the code where it
says `TODO` until every line says `ok`.

| N | Idea | Then read, in the game |
|---|---|---|
| 0 | variables, `if`, loops, text | `computeStars` in `src/game/SaveData.cpp` |
| 1 | functions, references, `const` | `World::paintCost` in `src/game/World.cpp` |
| 2 | classes and private data | `Countdown` in `src/core/Timer.hpp` |
| 3 | `enum class` and `switch` | `Umbra::update` in `src/game/Umbra.cpp` |
| 4 | `std::vector`, loops, lambdas | `World::step` in `src/game/World.cpp` |
| 5 | RAII, destructors, moving | `src/platform/RaylibHandles.hpp` |
| 6 | virtual functions, `std::unique_ptr` | `src/app/Screen.hpp` |
| 7 | `std::optional`, `std::variant` | `parseLevel` in `src/game/LevelParser.cpp` |
| 8 | templates | `clampv` in `src/core/MathUtil.hpp` |
| 9 | finding bugs | `tests/test_physics.cpp` |

These are extra practice. The real course is the code: start at
[src/app/main.cpp](../src/app/main.cpp) and follow its trail.

**How to get the most from them**

1. Try for 20 minutes before looking at the game's version.
2. Read compiler errors from the top: the first one usually explains the rest.
3. Answer the questions in the comments out loud, as if Mr. Buri had asked.
4. Write the code yourself. An AI assistant can explain an error or review your attempt, but if it writes the answer, you have practised nothing.

When all ten are done, you are ready for the two real parts in
[the learning guide](../docs/LEARNING_GUIDE.md): Startle and level 8.

## Can you explain it?

If you can answer these without looking, you understand the program:

1. What is the difference between `Rect r`, `Rect& r` and `const Rect& r` as a parameter?
2. What happens to a `std::unique_ptr` when it goes out of scope?
3. Why is copying a texture handle forbidden, but moving it allowed?
4. Why does `World::step` always use 1/60 s, even on a faster screen?
5. Why is there no raylib in `src/game`?
6. What would go wrong if Umbra kept a pointer to a block instead of its `id`?
7. What does `override` protect you from?
8. Why does the level parser return a variant instead of printing an error?
