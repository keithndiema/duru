# Lumbra

**A puzzle-platformer about keeping your *omwoyo* (heart, spirit) up.**

![Lumbra gameplay](docs/screenshots/lumbra.gif)

You play **Kato**, a young naked mole rat who can paint solid blocks.
**Umbra**, a smoky shadow, follows her and **eats whatever she paints**,
and when it is full, it **drags her work out of reach**. Feed it jackfruit
(*ffene*) and it falls asleep, and a sleeping shadow is something you can
stand on. On the way, Kato gathers tubers for the **mole-rat colony**
(Jjajja, Opio and Akello), who share their paint in return. Each level ends
with a hug from her twin brother Nakato or a friend. *Lumbra* means **dawn**.

**A complete, tested C++ game for anyone who wants to learn C++.** Read the
code, build it, break it, change it. Written in **C++17** with **raylib 5.5**,
it runs on **Android, Linux, Windows and the web** from one code base.

| | |
|---|---|
| ![Title](docs/screenshots/screen_title.jpg) | ![Level select](docs/screenshots/screen_levels.jpg) |
| ![Level 4](docs/screenshots/level_4.jpg) | ![Level 8](docs/screenshots/level_8.jpg) |

## What's in it

- 8 levels in four chapters, with picture-book story pages between them. Automated tests play through every level to prove it can be solved, that every tuber can be gathered, and that the level can't be solved without its key idea.
- A shadow with a mind of its own: a five-state machine (follow, hunt, eat, drag, sleep).
- A colony that talks in pictures: speech bubbles show what each mole rat wants.
- Art and sound are all made in code: kitenge patterns, murram soil, painted colony homes inspired by West African earth architecture, a harp loop inspired by the adungu, and balafon-style colony sounds.
- Touch controls (you can run and paint at the same time), vibration, saved progress and level select.

## Controls

| Action | Phone | Keyboard / mouse |
|---|---|---|
| Move | ◀ ▶ | ← → or A D |
| Jump (hold to go higher) | JUMP | Space or W |
| Paint mode | PAINT, then drag | Q, then drag; or right mouse |
| Feed Umbra | FEED | E |
| Gather food / share it | walk into a tuber, then into a colony member | same |
| Pause | ⏸ or Back | P or Esc |
| Hint / restart | ⓘ | H / R |

## Quick start (Linux)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j
./build/lumbra          # play
./build/lumbra_tests    # run the tests
```

## On your phone

GitHub builds the Android app on every push. Open **Actions → android →
latest green run**, download **lumbra-debug-apk**, unzip it, and install
`lumbra-debug.apk` on the phone (allow "Install unknown apps" when asked).

Windows, web, adb install and release signing are covered in
**[docs/BUILDING.md](docs/BUILDING.md)**.

## How the code is laid out

| Folder | What it does |
|---|---|
| `src/core` | small maths and timing helpers, sound synthesiser |
| `src/game` | the rules: levels, physics, Umbra, food and the colony, saving (no graphics, fully tested) |
| `src/platform` | drawing, input, audio, files, vibration |
| `src/app` | main loop and the screens |
| `tests` | unit tests and level playthroughs |

## Learning C++ with Lumbra

1. Build it and play a few levels.
2. Follow **[docs/LEARNING_GUIDE.md](docs/LEARNING_GUIDE.md)**, a guided tour of the code with exercises.
3. Read **[docs/DESIGN.md](docs/DESIGN.md)** for how the pieces fit together and why.
4. Start with `src/game`: it has no graphics, and the tests in `tests/` show
   exactly what each part is supposed to do. Change something, run
   `./build/lumbra_tests`, and see what breaks.

Things you'll see used for real: classes and RAII, `std::unique_ptr`,
templates, `std::variant` / `std::visit`, `std::optional`, the STL, a fixed
timestep game loop, state machines, and unit testing with doctest.

## Credits

See [CREDITS.md](CREDITS.md). The code is MIT-licensed ([LICENSE](LICENSE)).
The idea of a companion shadow was inspired by *Duru* (Twisted Ramble Games).
Lumbra is an independent project, not affiliated with Duru or its makers, and
not a recreation of it: every character, level, story beat, piece of art and
line of code here is original.
