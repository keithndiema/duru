# Alba Learning Guide

A guided tour of the code, in the order it was built. For each phase: **what
to read**, **the C++ ideas to notice**, and **2–3 exercises** to try
yourself. Build with `make` and test with `make test` after each change. If
the tests still pass, you didn't break the game.

> Tip: open the folder in VS Code. `CMAKE_EXPORT_COMPILE_COMMANDS` is on, so
> "Go to definition" (F12) works across the whole project.

---

## Phase 1: The skeleton: CMake, window, main loop, RAII

**Read:** `CMakeLists.txt`, `src/app/main.cpp`, `src/app/App.cpp`
(`App::run`), `src/core/FixedTimestep.hpp`, `src/core/Letterbox.hpp`,
`src/platform/RaylibHandles.hpp`.

**Ideas**

* **CMake targets:** `alba_logic` (core + game, no raylib) is a static
  library; `alba` (the game) and `alba_tests` both link to it.
  `FetchContent` downloads raylib and doctest at configure time.
* **RAII:** `rl::Handle<T, Unload>` calls the right `Unload…` function in
  its destructor. Copying is `= delete`; moving transfers ownership with
  `std::exchange`. Read the class slowly. It shows templates, special member
  functions and RAII in about 40 lines.
* **Fixed timestep:** the simulation always steps 1/60 s; drawing
  interpolates with `alpha`.
* **Member order matters:** in `App.hpp` the window is declared first and
  the screens last, so the screens are destroyed first and the window last.

![The game loop](diagrams/gameloop.png)

![The main classes](diagrams/classes.png)

**Exercises**

1. Add a `--fps` style flag, `--slowmo`, that makes `App::run` pass
   `dt * 0.25f` to `timestep_.advance`. Watch how the motion stays smooth
   (interpolation) but slow.
2. In `FixedTimestep`, what happens if you remove the 0.25 s clamp and the
   game freezes for 3 seconds? Write a doctest case in `tests/test_core.cpp`
   that proves the clamp works.
3. Create an `rl::ImageHandle` for `assets/icon.png` in `App::App` and
   notice that you never call `UnloadImage` yourself.

---

## Phase 2: Core and game layers: levels, physics, Nakato's movement

**Read:** `src/core/Vec2.hpp`, `Rect.hpp`, `src/game/Level.hpp`,
`LevelParser.cpp`, `Physics.cpp`, `World::updatePlayer` in `World.cpp`,
`Tuning.hpp`.

**Ideas**

* `constexpr` maths types and **operator overloading** (`a + b * 2.0f`).
* `std::string_view` for zero-copy parsing; `std::variant<Level,
  LevelError>` as a result type; `std::get_if` to check which one you got.
* **Axis-separated AABB collision**: move X, resolve; move Y, resolve.
* **Game feel by numbers:** jump height → launch speed via `v = sqrt(2gh)`;
  coyote time; jump buffer; jump cut; heavier gravity when falling.

### The level file format

```text
name: My Level          <- required
hint: One line that teaches the idea.
friend: Kato            <- Kato, Mukisa, Apio or Wanjala
helpers: Mukisa         <- names for M tiles, left to right
colony: Jjajja, Opio    <- names for C tiles, left to right (Jjajja, Opio, Akello)
share: 1                <- optional: ink each colony member gives for one tuber
ink: 3                  <- paint budget in tile-areas (0 = no painting)
par: 15                 <- seconds for the time star
dark: 20                <- optional: columns >= 20 are dark
moods: on               <- optional: rest calms Kizikiza, rushing stirs it up
---
##########
#P  J   F#
##########
```

`#` soil · `^` thorns · `P` Nakato · `K` Kizikiza · `F` goal friend · `M` helper
· `J` ffene · `T` tuber (food) · `C` colony member · `=` moving platform · `O` plate
· `G` gate (a row of one-tile gates in the floor becomes a trapdoor) · space or `.` empty.
Keep levels **15 rows** tall, with the floor on row 12, so the bottom three
rows stay clear for the touch buttons.

**Exercises**

1. **Add a level.** Copy `assets/levels/01_first_light.txt` to
   `09_my_level.txt`, change it, and add it to `levels.txt`. The test
   "Every shipped level is solved…" will now **fail**: add a solution
   script for it in `src/game/Solutions.cpp` until it passes. (Use
   `ALBA_TRACE=1 ./build/alba_tests -tc="Every*" -sc="09*"` to watch your
   robot.)
2. **Add a tile type:** springy mushrooms `S` that bounce Nakato up. Add
   `TileType::Spring`, parse `'S'`, and in `World::updatePlayer`, if Nakato
   lands on a spring tile, set `vel.y = -kJumpVelocity * 1.4f`. Write a test
   first: Nakato dropped on a spring must go higher than a normal jump.
3. Change `kCoyoteTime` to `0.0f` and play level 1. Feel the difference.
   Then run the tests: which one fails, and why?

---

## Phase 3: Painting, ink, Kizikiza's AI, fruit and sleep

**Read:** `World::tryPaint`, `src/game/Kizikiza.hpp/.cpp`,
`World::tryFeed`, `tests/test_paint_ai.cpp`, `src/game/Autopilot.cpp`,
`tests/test_playthrough.cpp`.

**Ideas**

* A **finite state machine** with `enum class KizState` and a `switch`.
  It has five states: Follow, Hunt, Eat, Sleep and **Drag**. After eating a
  block Kizikiza is *full* (a `Countdown`); a full shadow drags fresh paint
  away from Nakato instead of eating it. See the diagram at the top of
  `Kizikiza.hpp` and `docs/diagrams/kizikiza.png`.
* **`std::function` and a capturing lambda:** Kizikiza asks the World "does a
  block fit here?" through `View::blockFits`, so the shadow's code never needs
  to know about tiles, gates or Nakato. That keeps the two classes loosely
  coupled.
* **`mutable`:** `World::blockFits` is `const` but reuses a scratch vector,
  so dragging never allocates memory per frame.
* **Stable ids vs indices:** blocks are erased from a vector, so Kizikiza
  remembers a block's `id`, not its position in the vector.
* The **erase–remove idiom** with `std::remove_if` and a lambda.
* `std::optional<Kizikiza>`: some levels have no shadow.
* The **autopilot**: `std::variant` of action structs plus `std::visit` with
  the "overloaded lambdas" trick. It gives polymorphism without inheritance.

**Exercises**

1. **A new AI state, `Sulk`:** when a dragged block bumps into a wall,
   Kizikiza sulks for 1 s (it floats in place, eyes down) before following.
   Add `KizState::Sulk`, update `stateName`, the renderer's `KizPose::mood`
   and the diagram in `docs/diagrams/kizikiza.mmd`, and add a test to
   `tests/test_drag.cpp` that it does not move during that second.
2. Read `Kizikiza::updateDrag`. Change `kKizDragMax` to 3 tiles and run the
   tests. Which ones fail? Why does level 3 still need at least 6 tiles?
3. Make **ink refill slowly** (0.1 ink per second, up to the budget). Which
   negative test should now fail, and is that a problem for the level's
   lesson?
4. Painted blocks currently cost area. Try "cost = perimeter / 4". Which
   levels still pass their tests?

---

## Phase 4: Touch controls, menus, saving and settings

**Read:** `src/platform/Input.cpp`, `src/platform/Controls.cpp`,
`src/app/Screen.hpp`, `src/app/screens/*.cpp`, `src/game/SaveData.cpp`,
`src/platform/Files.cpp`.

**Ideas**

* **Pointer ownership** for multi-touch, and **latched edges** so no tap is
  lost.
* The **screen stack** of `std::unique_ptr<Screen>` and **virtual functions**
  (`update`, `draw`, `opaque`, `pausesBelow`).
* Commands as `std::variant<Goto, Push, Pop, Quit>`, applied with
  `std::visit` and `if constexpr`.
* Platform-specific code behind `#if defined(PLATFORM_ANDROID)`.
* Safe saving: write to a `.tmp` file, then rename.

![The screens](diagrams/screens.png)

**Exercises**

1. Add a **"Left-handed controls"** toggle in Settings that mirrors the
   button layout in `Controls::configure`. Save it in `SaveData`
   (serialize, parse, and a round-trip test).
2. Add a new screen, **"Gallery"**, that shows all the characters (Nakato,
   Kato, Mukisa, Apio, Wanjala, Jjajja, Opio, Akello and Kizikiza) with
   their names. Add `ScreenId::Gallery`, a factory function, and a button on
   the title screen.
3. Run `./build/alba --mobile-preview` and hold the ▶ button with the mouse.
   Why can't you paint at the same time with one mouse? Explain how
   `Controls::update` would handle two real fingers.

---

## Phase 5: Art, polish and audio

**Read:** `src/platform/Art.cpp`, `WorldRenderer.cpp`, `Particles.cpp`,
`src/core/Synth.cpp`, `src/platform/Audio.cpp`.

**Ideas**

* **Procedural textures:** pixels computed by maths (noise, distance
  fields).
* **Pre-rendering** static tiles once into a `RenderTexture`.
* **Pooled particles** in a `std::array` ring buffer, with no allocations
  per frame.
* **Squash and stretch** with a damped spring; **parallax** by scrolling
  layers at different speeds.
* **Karplus–Strong** synthesis: a delay line plus an averaging filter make a
  plucked string.

**Exercises**

1. Add a fourth kitenge pattern, *stripes with dots*, in `Art::build`
   (`pattern == 3`), and make blocks use `id % 4`.
2. Give Kizikiza a gentle **purple glow** when it is small: in
   `WorldRenderer::drawCharacters`, draw an additive circle when
   `kz->shrunk()`.
3. Compose your own 2-bar melody in `makeMusicLoop` (`kPhrases`) using
   scale degrees 0–7. The `Synth` tests will tell you if it no longer loops
   cleanly.

---

## Phase 6: Later mechanics (levels 5–8)

**Read:** `World::updatePlatforms`, `World::updateGates`, helpers in
`World::updateInteractions`, `WorldRenderer::drawLightMap`, levels 5–8.

**Exercises**

1. Add **vertical lifts**: a `|` run of tiles that moves up and down. Start
   from `PlatformSpec` and the parser's `'='` case.
2. Make gates open **only while Kizikiza is asleep on the plate** (not
   Nakato). Which level would this change, and how would you rewrite its
   hint?
3. Make the dark level's light around Nakato **shrink while Kizikiza is
   awake**, and grow while it sleeps. That is a nice metaphor; try it.

### Food and the colony

**Read:** `World::updateColony`, the tuber loop in `World::updateInteractions`,
`tests/test_colony.cpp`, `Art::drawBubble`, `Art::drawColonyHome`.

* Tubers (`T`) are picked up by walking into them. A colony member (`C`)
  takes **one** tuber and gives back `share:` ink. `Level::hasPaint()` is a
  tiny function with a big effect: a level can start with no ink and still be
  paintable.
* The colony "talks" only in pictures (`enum class Bubble`), so the game
  needs no translation.
* The playthrough tests prove every tuber can be reached and every colony
  member gets fed (`tests/test_playthrough.cpp`).

**Exercises**

1. Give each colony member their **own** share amount: change `share:` to
   allow `share: 1, 0.5` (one number per member, like `colony:`). Update the
   parser, `ColonySpec`, and add a parser test.
2. Add a **fourth star** for gathering all the food. Where do you change
   `computeStars`, the level-complete screen and the save format? Which
   save test protects old save files?
3. Make a colony member who gives a **ffene** instead of ink. What should
   their speech bubble show?

---

## Phase 7: Android, haptics, back button and CI

**Read:** `android/app/build.gradle`, `AndroidManifest.xml`,
`src/platform/Haptics.cpp`, `.github/workflows/*.yml`.

**Ideas**

* The **NDK** compiles the same C++ into `libalba.so`; **NativeActivity**
  loads it with no Java code.
* **JNI:** `FindClass`, `GetMethodID`, `CallVoidMethod`, global references,
  and checking for exceptions after every call.
* **CI:** every push builds and tests on clean machines.

**Exercises**

1. Make the "land" vibration stronger for harder landings (scale `ms` by
   `e.strength`) in `PlayScreen::handleEvents`.
2. Change `versionCode`/`versionName` and push a `v1.0.1` tag. Watch the
   release workflow attach a new APK.
3. Read `adb logcat -s raylib Alba` while playing on the phone. Find the
   line that says whether haptics are ready.

---

## Phase 8 and beyond

* The web build (`web.yml`) uses the same code with Emscripten. Look at how
  `platform/Files.cpp` saves to the browser's localStorage with `EM_JS`: a
  few lines of JavaScript called straight from C++. Try showing a small
  "progress saved" toast when `writeSave` succeeds.
