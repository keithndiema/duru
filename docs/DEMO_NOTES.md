# Five-minute demo

Have two windows ready: the game, and the code in an editor.

| Time | Show | Say |
|---|---|---|
| 0:00 | Title screen | "This is Lumbra, a puzzle-platformer in C++17 with raylib. I made it to learn C++." |
| 0:30 | Level 2: paint a step and climb | "I drag to paint. The cost is the block's area, and the ink is limited." |
| 1:00 | Level 3: cross the bridge | "Umbra follows and eats paint. It is a state machine: follow, hunt, eat, drag, sleep." |
| 1:45 | Level 5: visit Mukisa, avoid Apio | "Listening shrinks it, pressure grows it. Its size changes the rules, not only the picture." |
| 2:30 | `./build/lumbra --level 10 --autoplay` | "A scripted robot player proves each level can be finished." |
| 3:15 | `src/game/Umbra.cpp` | "One function per state. No drawing code here, so it can be tested without a window." |
| 4:00 | `./build/lumbra_tests` | "These run on Linux and Windows on every push." |
| 4:30 | The part you wrote yourself | Explain your own Startle behaviour or level 8. |

## Questions to expect

- **Why a fixed timestep?** So physics is the same on every device, and a test run always gives the same result.
- **Why no raw owning pointers?** `std::unique_ptr` and RAII handles free things by themselves, even on an early return.
- **Why keep raylib out of `src/game`?** So the rules can be tested alone, and the graphics library could be replaced.
- **What did AI do?** Most of the code, from my brief. Point to section 8 of the report, then to what you wrote.

## If something goes wrong

- No sound or no display: run the tests instead. They need neither.
- Short of time: skip level 5 and go straight to the robot player.
