# Lumbra: Project Report

## 1. Summary

Lumbra is a 2D puzzle-platformer in C++17 with the raylib library. It runs on
Linux, Windows, Android and in a web browser from one code base. The player is
Kato, a young pangolin who gathers food and paints solid blocks. Umbra, a cloak
of smoke only Kato can see, follows and eats the paint.

The project has one main aim: to learn C++ by building something complete. It
was refactored from an earlier game of mine called Alba. The engine, the level
loader, the save system and the test approach were kept. The characters, story,
art, levels and many of the rules are new.

## 2. Design

### The idea behind the rules

Umbra stands for low mood. The rules say what the story says:

| In the story | In the rules |
|---|---|
| Scolding and "just cheer up" make it worse | Visiting someone who presses makes Umbra one size bigger |
| Company that listens helps | Visiting someone who listens makes it one size smaller |
| It spoils simple tasks | It eats painted blocks, and goes first for blocks left on switches |
| Its habits can be learned | Its appetite clears barriers, and its sleeping weight holds plates down |
| It is never "cured" | It cannot be destroyed, and it is still there in the last picture |

### Umbra's sizes

| | Small | Medium | Large |
|---|---|---|---|
| Hunts paint | no | yes | sooner and faster |
| Time to eat a block | – | 1.6 s | 0.8 s |
| Smells a barrier from | – | 3 tiles | 5 tiles |
| Asleep, holds down | nothing | a plate | a plate or a heavy plate |
| Asleep, step height | 28 px | 40 px | 64 px |

### The levels

| Act | Level | Idea |
|---|---|---|
| 1 Ordinary Days | 1 First Harvest | move, jump, gather food, reach the exit |
| | 2 First Colours | paint a step |
| 2 Falling Behind | 3 The Smoke | Umbra eats paint, so do not dawdle |
| | 4 Falling Behind | being scolded makes it large and much faster |
| 3 Twisted Thoughts | 5 Kind Words | listening protects the paint; "cheer up" undoes that |
| | 6 Heavy Heart | its sleeping weight holds a gate open |
| 4 Learning Its Habits | 7 Its Appetite | it is full after eating; hungry again, it clears a barrier |
| | 8 Yours to Build | a placeholder, left as an exercise |
| 5 Telling Someone | 9 Its Full Weight | make it large on purpose, in the dark |
| | 10 Together | every idea in one level |

## 3. Architecture

Each layer only uses the ones below it.

![Architecture](diagrams/architecture.png)

`src/game` contains no raylib at all, so the rules can be tested without
opening a window. It reports what happened as small events; the platform layer
turns those into sounds, particles and vibration.

## 4. Algorithms

- **Fixed timestep.** The world always advances by 1/60 s. Drawing interpolates between the last two steps, so motion is smooth at any frame rate and the same input always gives the same result.
- **Collision.** Move along X and push out of anything hit, then the same along Y (axis-separated AABB).
- **Jump feel.** The jump is chosen by height, then turned into a launch speed with `v = sqrt(2gh)`. Coyote time is 0.10 s and the jump buffer 0.12 s.
- **Umbra** is a finite state machine with five states.

  ![Umbra's states](diagrams/umbra.png)

- **Choosing a target.** Umbra takes the nearest block that is old enough. A block on a switch counts as much nearer, and a barrier only counts within its reach.
- **Sound.** The harp is a Karplus–Strong string: a short burst of noise in a delay line, averaged each time round.

## 5. C++ used

| Idea | Where to see it |
|---|---|
| Classes, `const` and encapsulation | `src/game/Umbra.hpp` |
| `enum class` and `switch` state machines | `src/game/Umbra.cpp` |
| RAII and move semantics | `src/platform/RaylibHandles.hpp` |
| `std::unique_ptr` and virtual functions | `src/app/Screen.hpp` |
| `std::variant` and `std::visit` | `src/game/Autopilot.cpp` |
| `std::optional` | `src/game/Level.hpp` |
| Lambdas and `std::function` | `World::updateUmbra` in `src/game/World.cpp` |
| `constexpr` tables | `src/game/Tuning.hpp` |
| Standard algorithms | `World::step`, `World::tryPaint` |

Our code builds with `-Wall -Wextra -Wpedantic -Wshadow`. GitHub fails the
Linux build if it produces a warning.

## 6. Testing

- **Unit tests** cover physics, paint, every Umbra state, its sizes, barriers, level loading and its error messages, the story order, and saving.
- **Playthroughs.** A scripted robot player finishes every level and gathers all its food, using only the controls a person has.
- **Negative tests** check that most levels' main idea is needed. For example, level 4 is run with and without Mzee Okello: the same pause that a medium Umbra forgives fails against a large one.
- **Pictures.** On every push, GitHub draws every menu, level and story page without a screen. A crash fails the build.

## 7. Limitations

- **Not yet tried on a real phone.** The Android app builds, but touch feel, speed and vibration on the Samsung A05 are unknown until [the checklist](A05_CHECKLIST.md) is done.
- The levels have been finished by a robot player, not yet play-tested by other people. Whether they are fun, and hard enough, is still to be found out.
- Colour drain is a grey veil over the picture, not true desaturation. That was chosen to stay cheap on a budget phone.
- Menus and settings still use English words; only the story and the hints are wordless.
- Level 8 and the "Startle" behaviour are left for the learner.

## 8. How AI tools were used

An AI coding assistant was used heavily in this project. It wrote most of the
code, tests, levels, art code and documentation, working from my brief, and I
directed what was built. Two parts are deliberately left for me to write
myself: the Startle behaviour and level 8. The learning guide exists so that I
can study and explain every part of the code.

## 9. Inspiration

The story arc is inspired by *Duru* by Twisted Ramble Games. Lumbra uses none
of Duru's names, character designs, art, scenes or levels, and is not
affiliated with its makers.
