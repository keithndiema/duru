# Alba — Phase 0 Plan

> **Alba** (Latin/Spanish for *dawn*) is a puzzle-platformer about keeping your
> *omwoyo* (heart, spirit) up while a heavy shadow, **Kizikiza**, follows you.
> Every level ends in a hug, and the burrow gets a little lighter as you go.

## Decisions taken from the brief

| Topic | Decision | Why |
|---|---|---|
| Name | Game, binary, repo and app are **Alba** (`./build/alba`, `keithndiema/alba`, package `ug.ac.must.alba`). "Omwoyo" stays as the theme word. | The second version of the brief renamed the game. |
| 2D vs 3D | **2D gameplay with a 2.5D presentation**: parallax depth layers, light maps and soft shadows. | 2D physics is easier to test and to reason about. It also holds 60 FPS on a budget phone (Samsung A05, PowerVR GPU). Real 3D would add cost without improving the puzzles. |
| Platforms | Linux (local), **Windows (built in CI)**, Android (built in CI), Web (built in CI). | None of them cost you mobile data. |
| Art | 100% procedural: shapes drawn in code, plus textures generated at start-up. | No copyright risk and no art files to download. |
| Font | Comfortaa Bold (SIL OFL 1.1), copied from Fedora's own font package. | It is round and friendly, and the licence allows bundling. |
| Audio | Synthesised in code: Karplus–Strong plucked strings for an adungu-like harp, plus noise and sine envelopes for sound effects. | No audio files to download. |

## Folder structure

```
alba/
├── CMakeLists.txt            # one build for desktop, Android (NDK) and web (Emscripten)
├── Makefile                  # convenience: make, make test, make shots
├── assets/
│   ├── fonts/                # Comfortaa-Bold.otf + OFL.txt
│   └── levels/               # 01_*.txt … 08_*.txt (plain-text levels)
├── src/
│   ├── core/                 # Vec2, Rect, math, easing, RNG, timers, letterbox maths (no raylib)
│   ├── game/                 # level parser, physics, Nakato, Kizikiza AI, paint, world, save data (no raylib)
│   ├── platform/             # raylib: RAII handles, input/touch, renderer/art, audio synth, haptics, paths
│   └── app/                  # main(), App loop (fixed timestep), screen stack, screens
├── tests/                    # doctest unit tests + scripted playthroughs for every level
├── android/                  # Gradle project (NativeActivity, CMake via NDK)
├── web/                      # Emscripten HTML shell
├── tools/                    # icon generator, screenshot capture, diagram rendering
├── docs/
│   ├── screenshots/, diagrams/
│   ├── BUILDING.md, DESIGN.md
│   └── LEARNING_GUIDE.md
└── .github/workflows/        # desktop.yml, android.yml, windows.yml, web.yml
```

## Dependencies and download sizes

| Item | Where | Size on *your* data | Status |
|---|---|---|---|
| g++ 16, CMake 4.3, Ninja, git, gh, pandoc, xelatex, Python + PIL + matplotlib, Chrome | laptop | 0 | already installed |
| raylib 5.5 source (FetchContent) | laptop | ~30 MB, once | needed |
| doctest 2.4.12 (FetchContent, single header) | laptop | 0.3 MB | needed |
| clang-format (pip wheel, user-local, no sudo) | laptop | 1.7 MB | needed (instead of `dnf install clang-tools-extra`, which is about 100 MB) |
| mermaid.min.js (renders diagrams in your own Chrome) | laptop | 2.6 MB | needed (instead of mermaid-cli + Puppeteer Chromium, about 150 MB) |
| Android SDK + NDK + Gradle | **GitHub runner** | 0 | the cloud does it |
| Windows MSVC toolchain | **GitHub runner** | 0 | the cloud does it |
| Emscripten | **GitHub runner** | 0 | the cloud does it |
| Final APK | your phone | about 3–6 MB | download once |
| *Not used:* Android Studio (~1.2 GB), emulator images (~1.5 GB), local NDK (~1 GB) | – | – | avoided |

The only system package that might be missing is `xvfb-run` (for screenshots
without a display). Your laptop has a display, so it is **not needed**. If you
want it later: `sudo dnf install xorg-x11-server-Xvfb` (~5 MB).

## Timeline (worked in one continuous session)

| Phase | Content |
|---|---|
| 1 | CMake + raylib, window, letterboxed 1280×720 target, fixed 60 Hz timestep, screen stack, RAII |
| 2 | core + game layers, level parser, physics, Nakato game feel, unit tests |
| 3 | Paint + ink, Kizikiza AI, fruit and sleep, levels 1–4, playthrough tests |
| 4 | Touch + multi-touch, `--mobile-preview`, all menus, save and settings |
| 5 | Art: parallax, particles, squash/stretch, camera, transitions, synth audio + music |
| 6 | Levels 5–8: moving platforms, pressure plate (Kizikiza helps), shrinking friends, dark burrow |
| 7 | Android Gradle project, JNI haptics, back button, CI (APK + Windows), GitHub repo |
| 8 | Web build + GitHub Pages |
| 9 | README, design overview, learning guide |
| 10 | Clean-clone audit + Definition of Done |
