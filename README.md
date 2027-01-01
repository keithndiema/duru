# Lumbra

**A puzzle-platformer about painting your way through heavy days.**

| | |
|---|---|
| ![Title](docs/screenshots/screen_title.jpg) | ![A picture from the story](docs/screenshots/story.jpg) |
| ![Level 4](docs/screenshots/level_4.jpg) | ![Level 9](docs/screenshots/level_9.jpg) |

You play **Kato**, a young pangolin who gathers food for a hillside village
and loves to paint. Whatever Kato paints becomes real. Then **Umbra** appears:
a drifting cloak of smoke with two ember eyes, which only Kato can see. It
follows every trip and eats the paint.

Scolding makes Umbra bigger. So does "just cheer up". Someone who listens
makes it smaller. It is never beaten, but Kato learns its habits, finds ways
through with them, and in the end tells someone.

Lumbra is written in **C++17** with **raylib 5.5**, and runs on Android,
Linux, Windows and the web from one code base. It was made as a holiday
project for learning C++.

**Play in the browser:** <https://keithndiema.github.io/lumbra/>

## What's in it

- Ten levels in five acts, with a story told only in pictures.
- Umbra's five-state mind: follow, hunt, eat, drag and sleep.
- Three sizes of Umbra, which change what it eats, how fast it is and how much it weighs.
- Painted blocks with a limited ink budget, switches, gates, moving platforms, and barriers only Umbra can eat.
- Art, music and sounds made entirely in code.
- Automated tests that play every level from start to exit.

Level 8 is a simple placeholder: it is an exercise, left for the learner to design.

## Controls

| Action | Phone | Keyboard / mouse |
|---|---|---|
| Move | ◀ ▶ | ← → or A D |
| Jump (hold to go higher) | JUMP | Space or W |
| Paint | PAINT, then drag | Q, then drag; or right mouse |
| Feed Umbra a jackfruit | FEED | E |
| Gather food | walk into it | same |
| Pause | ⏸ or Back | P or Esc |
| Picture hint / restart | ⓘ | H / R |

Gather enough food, then reach the friend at the exit.

## Build and run (Fedora)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j
./build/lumbra                    # play
./build/lumbra --mobile-preview   # play with the phone's touch buttons
./build/lumbra_tests              # run the tests
```

The first build downloads about 42 MB (raylib's source).
Windows, Android, web and release signing: **[docs/BUILDING.md](docs/BUILDING.md)**.

## On an Android phone

Download **[lumbra.apk](https://github.com/keithndiema/lumbra/releases/latest/download/lumbra.apk)**
on the phone and open it. (GitHub also builds the newest version on every push:
**Actions → android → latest green run → lumbra-apk**.)
Then work through **[docs/A05_CHECKLIST.md](docs/A05_CHECKLIST.md)**. The game
has not been confirmed on a real phone yet.

## How the code is laid out

| Folder | What it does |
|---|---|
| `src/core` | maths, timers, the sound synthesiser |
| `src/game` | the rules: levels, physics, paint, Umbra, story order, saving (no graphics, fully tested) |
| `src/platform` | drawing, input, audio, files, vibration |
| `src/app` | the main loop and the screens |
| `tests` | unit tests and level playthroughs |

## Learn C++ by reading it

The code is written to teach. Open **[src/app/main.cpp](src/app/main.cpp)** and
follow the trail of 15 files. Each one explains the C++ it uses where the game
first needs it, suggests a small change to `TRY`, and names the next file. You
can start without knowing any C++.

More, when you want it:

- **[exercises/](exercises/README.md)**: ten tiny programs to practise on, which check themselves.
- **[docs/LEARNING_GUIDE.md](docs/LEARNING_GUIDE.md)**: a tour of the code, with exercises.
- **[docs/REPORT.md](docs/REPORT.md)**: the design, the algorithms, the tests and the limits.
- **[docs/DEMO_NOTES.md](docs/DEMO_NOTES.md)**: a five-minute demonstration.

## Credits

The story arc is inspired by *Duru* by Twisted Ramble Games. Lumbra is an
independent project, not affiliated with Duru or its makers, and uses none of
its names, character designs, art, scenes or levels.

Third-party software and the font are listed in [CREDITS.md](CREDITS.md). The
code is MIT-licensed ([LICENSE](LICENSE)).
