# Learn C++ from this game

A path from "I have never written C++" to "I can change a real C++ program".
Each lesson takes about an evening: **read** a little real code, **do** one
exercise, then **change** the game itself and see what happens.

You need a computer with a C++ compiler (`sudo dnf install gcc-c++ make cmake
ninja-build` on Fedora) and an editor. You do not need to know any C++.

## How to use it

1. Type the code yourself. Copying teaches very little.
2. Expect errors. Read the **first** one, fix it, build again.
3. Get stuck for 20 minutes before asking for help. Then ask for a hint, not the answer.
4. After every change to the game, run the tests: `make test`.
5. Undo an experiment with `git restore src assets`. This throws away **all** unsaved changes in those folders, so commit work you want to keep first.

## What happens when you build

A `.cpp` file is text. The **compiler** turns each one into machine code. The
**linker** joins them into one program. A `.hpp` file (a header) says what
exists, such as "there is a function called `paintCost`". The matching `.cpp`
says how it works. That is why two error families exist:

| Message | Means |
|---|---|
| `'x' was not declared in this scope` | the compiler never heard of `x`: a typo, or a missing `#include` |
| `expected ';' before ...` | look at the end of the line **above** |
| `cannot convert 'A' to 'B'` | the value has the wrong type |
| `undefined reference to ...` | the linker: it was declared, but nobody wrote it |
| `Segmentation fault` when running | the program used memory it does not own, often a null pointer |

## The lessons

### 1. Values, decisions and loops
- **Read:** `computeStars` in `src/game/SaveData.cpp`. Seven or so lines; say aloud what each does.
- **Do:** `make exercise N=0`
- **Change:** in `src/game/Tuning.hpp`, set `kRunSpeed` to `500.0f`. Build and play. Then undo it. Why would the robot player's tests complain?

### 2. Functions and references
- **Read:** `World::paintCost` and `World::snapPaintRect` in `src/game/World.cpp`.
- **Idea:** `const Rect& r` borrows a rectangle without copying or changing it. `float& ink` borrows something you **do** mean to change.
- **Do:** `make exercise N=1`
- **Change:** make paint cost twice as much. Which levels can no longer be finished?

### 3. Your own types
- **Read:** `src/core/Vec2.hpp`, then `src/core/Rect.hpp`.
- **Idea:** a `struct` groups values. `operator+` lets you write `a + b` for your own type. A `class` can also hide its data, so nobody breaks it by accident.
- **Do:** `make exercise N=2`, then compare with `src/core/Timer.hpp`.
- **Change:** remove `const` from `Countdown::running`, then run `make test`. Read the errors: who needed that promise?

### 4. State machines
- **Read:** the picture at the top of `src/game/Umbra.hpp`, then `Umbra::update` in `src/game/Umbra.cpp`.
- **Idea:** `enum class` lists every state. A `switch` handles each one, and the compiler warns if you forget one.
- **Do:** `make exercise N=3`
- **Change:** make Umbra sleep for 5 seconds: `kUmbraSleepTime`. Which level breaks first, and why?

### 5. Lists and lambdas
- **Read:** `World::step` (the part that removes eaten blocks) and `Umbra::nearestHuntable`.
- **Idea:** `std::vector` grows as needed. A lambda, `[](const PaintBlock& b) { ... }`, is a small function you can hand to another function.
- **Do:** `make exercise N=4`
- **Change:** make Umbra hunt the **farthest** block. It takes two small changes: the comparison, and the value `bestD` starts with. Why both?

### 6. Finding bugs
- **Do:** `make exercise N=9`. Everyone writes these five bugs.
- **Read:** one test in `tests/test_physics.cpp`. A test is a bug-catcher that never gets tired.
- **Change:** break something on purpose in `src/game/Physics.cpp`, and see which test notices.

### 7. Who owns this?
- **Read:** `src/platform/RaylibHandles.hpp`, slowly.
- **Idea:** the **destructor** runs when an object's life ends, even after an error. So give each resource one owner whose destructor cleans up. This is called RAII, and it is the most important idea in C++.
- **Do:** `make exercise N=5`
- **Think:** C needs `free()` and Python has a garbage collector. What does C++ do instead?

### 8. One interface, many screens
- **Read:** `src/app/Screen.hpp`, and `AboutScreen` in `src/app/screens/TextScreens.cpp`.
- **Idea:** a `virtual` function lets the main loop call `update()` on any screen without knowing which one it is. `std::unique_ptr` owns each screen.
- **Do:** `make exercise N=6`
- **Change:** add a line of your own to the About screen.

### 9. Answers that can fail
- **Read:** `parseLevel` in `src/game/LevelParser.cpp`.
- **Idea:** `std::optional` is "a value, or nothing". `std::variant` is "one of these types". The caller cannot forget that it might have failed.
- **Do:** `make exercise N=7`
- **Change:** misspell a key in a level file, then run the game. Who found the mistake, and how clear was the message?

### 10. Templates
- **Read:** `clampv` in `src/core/MathUtil.hpp`, then look at `Handle` again.
- **Do:** `make exercise N=8`
- **Idea:** you have used templates since lesson 5: `std::vector<int>` is one.

### 11. Make something
Now write the two parts that were left for you:
[Startle and level 8](LEARNING_GUIDE.md#your-two-parts). After that, the
[learning guide](LEARNING_GUIDE.md) has bigger exercises for every part of the
program.

## Where to look things up

- [cppreference.com](https://en.cppreference.com): exact and complete. Best when you know the name.
- [learncpp.com](https://www.learncpp.com): a free course from the very beginning.
- [raylib cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html): every drawing function on one page.

## Keep track

- [ ] 1 Values and loops
- [ ] 2 Functions and references
- [ ] 3 Your own types
- [ ] 4 State machines
- [ ] 5 Lists and lambdas
- [ ] 6 Finding bugs
- [ ] 7 Who owns this?
- [ ] 8 Many screens
- [ ] 9 Answers that can fail
- [ ] 10 Templates
- [ ] 11 Startle
- [ ] 11 Level 8
