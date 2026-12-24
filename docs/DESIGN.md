# Alba: Design Overview

How the game is put together, how it is tested, and what is left to do.

## 1. Summary

Alba is a 2D puzzle-platformer written in C++17 with the raylib library. It
runs on Android, Linux, Windows and in a web browser from a single code base.
The player controls Nakato, a young naked mole rat who paints blocks to climb
and cross gaps. A shadow creature, Kizikiza, eats those blocks; when it is
full, it drags them out of her reach instead. If Nakato feeds it jackfruit it
falls asleep and becomes a solid step. Along the way she gathers tubers and
shares them with the mole-rat colony, who share paint back. The game uses the
"heavy shadow" as a gentle picture of low mood: rest, kindness, sharing and
friends make it smaller.

**Characters:** Nakato (the hero) and her twin brother Kato; her friends
Mukisa, Apio and Wanjala; Jjajja (the colony's grandmother), Opio (a digger)
and Akello (the youngest) of the colony; and Kizikiza. The names and words
are Ugandan (Luganda twin names: Nakato is the second-born twin girl, Kato
the second-born boy). The colony's painted homes borrow from West African
earth architecture, and its sounds from the balafon.

## 2. Goals

The project has three aims:

1. **Written in C++**, so it can be used to learn C++.
2. **Runs smoothly on Android phones.**
3. **Looks and feels polished**, like a good mobile game.

| Goal | Result |
|---|---|
| Learn modern C++ | Uses classes, RAII, smart pointers, templates, `std::variant` and the STL, with no compiler warnings |
| One code base, many platforms | Android, Linux, Windows and web builds, all checked automatically on every push |
| Polished feel | Smooth jumping, squash-and-stretch, particles, screen shake, eased menus, steady 60 FPS |
| Good levels | 8 levels, each one tested to prove it can be solved |

## 3. How it is built

The code is split into four layers. Each layer only uses the ones below it.

![Architecture](diagrams/architecture.png)

- **core**: maths, timers and the sound synthesiser.
- **game**: all the rules (physics, painting, Kizikiza). It has no graphics,
  so it can be tested without opening a window.
- **platform**: drawing, touch input, audio, files, vibration.
- **app**: the main loop and the screens (title, levels, play, pause, etc.).

The game updates exactly 60 times a second, whatever the screen's frame rate,
so the physics behaves the same on every device. Everything is drawn on a
1280×720 canvas and scaled to fit the phone's screen.

Kizikiza's behaviour is a state machine with five states:

![Kizikiza states](diagrams/kizikiza.png)

**Follow** Nakato → **Hunt** a painted block → **Eat** it, which leaves it
*full* for 7 seconds. A full Kizikiza still hunts fresh paint, but **Drags**
it away from Nakato until it bumps into something (carrying her if she is
standing on it). When fed, it **Sleeps** for 14 seconds as a solid block.

The colony is plain data in the World: each member takes one tuber and gives
back the level's `share:` amount of ink. The game layer reports what happened
with events (`FoodCollected`, `Shared`, `Greet`); the renderer turns them into
picture speech bubbles, hearts and balafon sounds.

## 4. Testing

- **92 automated tests (1,369 checks), all passing.** They cover maths,
  physics, painting, Kizikiza's states (including dragging), food and the
  colony, level loading, the story and saving.
- **Playthrough tests:** a scripted "robot player" completes every level,
  **gathers every tuber** and **feeds every colony member**. Each level also
  has a test showing it *cannot* be solved without its key idea (for example,
  level 3 cannot be finished if Kizikiza is hungry when the slab is painted,
  and level 7 has no paint unless Nakato shares a tuber with Opio).
- **Performance:** about 59–60 FPS on a laptop with Intel HD 520 graphics.
- **Automatic builds:** every push builds and tests the game on Linux and
  Windows, and builds the Android app and web version.

| Level | Idea it teaches |
|---|---|
| 1 First Light | walk and jump (hold for higher); gather tubers; meet Jjajja |
| 2 First Stroke | paint a step |
| 3 Hungry Shadow | Kizikiza eats paint, so hurry; then, full, it drags a slab onto an out-of-reach plate and a trapdoor opens |
| 4 Sweet Ffene | feed it to make a solid step |
| 5 Rolling Ledges | moving platforms; share food with Akello on the island |
| 6 Heavy Heart | Kizikiza's weight holds down a plate |
| 7 Friends Nearby | no paint until Nakato shares a tuber with Opio; a friend's hug shrinks Kizikiza |
| 8 Night Burrow | darkness; everything combined; the colony waits at the end |

The levels are grouped into four chapters. Each chapter opens with a
picture-book interlude (two or three painted panels, one short line each),
and the burrow gets warmer and lighter as Nakato heals.

## 5. Results

![Level 4: standing on the sleeping shadow](screenshots/level_4.jpg)

The finished game has 8 levels, 9 screens, 9 original characters, 22 sound
effects and a looping harp tune. All art and sound are generated in code, so
the download is small and there are no copyright issues.

## 6. Problems and fixes

| Problem | Fix |
|---|---|
| Physics changed with frame rate | Fixed 60-updates-per-second loop |
| A sleeping Kizikiza could appear inside a wall | Push it out towards Nakato, and add a test |
| Textures showed black on phones | Use texture settings that older phone GPUs support |
| The Android build failed with an older CMake | Only use the newer option on CMake 3.24 and later |
| Limited mobile data | Large Android tools run in the cloud (GitHub Actions), not on the laptop |
| Nakato could paint inside solid soil and reach a plate through a wall | Paint must be in open space; a test checks it |
| Edited level files did not reach the game until a C++ file changed | Assets are now copied on every build |

## 7. Limitations and next steps

- **Not yet tested on a real phone.** The Android app builds in CI, but
  still needs to be played on a real phone.
- The new art (colony homes, plants, expressions) has been checked on a
  laptop only; its cost on a budget phone GPU is not measured yet.
- Only 8 levels; a level editor and more levels would be good next steps.
- Accessibility: colour-blind palettes and remappable controls.

## 8. Conclusion

Alba is a real, tested, multi-platform C++ program that is small enough to
read in full, which makes it a good place to learn C++. It plays smoothly on desktop and is ready for
testing on Android. It also shows that a game about a heavy shadow can be
warm: kindness, rest and friends are what make the darkness smaller.

## Inspiration and originality

The idea of a companion shadow standing for a heavy feeling was inspired by
*Duru* by Twisted Ramble Games. Alba is an independent project, not
affiliated with Duru or its makers, and it is not a recreation of it:
Alba's characters, names, story, levels, art, sound and code are its own.

## Declaration of AI assistance

Alba was built with an AI coding assistant (Claude, by Anthropic) as a mentor
and pair programmer. It helped with design, code, tests and documentation.
[LEARNING_GUIDE.md](LEARNING_GUIDE.md) walks through every part of the code so
you can study and extend it yourself.
