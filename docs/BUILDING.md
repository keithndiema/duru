# Building Lumbra

Full build, install and release instructions. For a quick start see the [README](../README.md).


## Linux (Fedora)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j && ./build/lumbra
```

Level files in `assets/` are copied next to the game on every build, so an
edited level shows up after `cmake --build build` even if no C++ changed.

The first configure downloads the raylib 5.5 source (~42 MB) and doctest
(0.3 MB). To reuse an already-extracted raylib and save data, add
`-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/path/to/raylib-5.5`.

Useful flags:

```bash
./build/lumbra --mobile-preview            # always show the touch buttons (mouse = finger)
./build/lumbra --level 5 --autoplay        # watch the verified solution
./build/lumbra --size 1600x720             # a 20:9 phone-shaped window
./build/lumbra --fps                       # FPS counter (prints an average on exit)
./build/lumbra --level 3 --frames 120 --screenshot out.png   # headless screenshot
./build/lumbra_tests                       # all unit + playthrough tests
LUMBRA_TRACE=1 ./build/lumbra_tests -tc="Every shipped*" -sc="03*"   # watch the robot play level 3
```

## Windows

Install Visual Studio 2022 (with "Desktop development with C++") and CMake, then:

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\lumbra.exe
```

CI also builds a ready-to-run `lumbra-windows` zip on every push.

## Android (APK built in the cloud)

You do **not** need Android Studio or the ~1 GB SDK/NDK. GitHub Actions
(`.github/workflows/android.yml`) builds the APK on every push.

## Web

`.github/workflows/web.yml` builds with Emscripten and publishes to GitHub
Pages: `https://keithndiema.github.io/lumbra/` (once Pages is enabled; see
below).

## Install on your phone

1. On GitHub, open **Actions → android → the latest green run**, and
   download the **lumbra-debug-apk** artifact (a zip of a few MB). Unzip it
   to get `lumbra-debug.apk`.
2. **Option A: with a USB cable (adb).** One-time setup on the phone:
   *Settings → About phone → Software information*, tap **Build number** 7
   times; then *Settings → Developer options →* **USB debugging** on. Then:
   ```bash
   sudo dnf install android-tools        # provides adb (~5 MB)
   adb devices                           # accept the prompt on the phone
   adb install -r lumbra-debug.apk
   ```
3. **Option B: no cable.** Download the APK on the phone (from the GitHub
   Release, or send it to yourself), open it, and allow **Install unknown
   apps** for your browser or file manager when asked
   (*Settings → Apps → Special access → Install unknown apps*).
4. Open **Lumbra**. If anything misbehaves, `adb logcat -s raylib Lumbra` shows
   the game's log.

## Release signing (for `v*` tags)

1. Create a keystore once and **keep it safe**: you need the same one for
   every future update.
   ```bash
   keytool -genkeypair -v -keystore lumbra-release.jks -alias lumbra \
           -keyalg RSA -keysize 4096 -validity 10000
   base64 -w0 lumbra-release.jks > lumbra-release.jks.b64
   ```
2. On GitHub: **Settings → Secrets and variables → Actions → New repository
   secret**, and add:
   `LUMBRA_KEYSTORE_BASE64` (the contents of the `.b64` file),
   `LUMBRA_KEYSTORE_PASSWORD`, `LUMBRA_KEY_ALIAS` (`lumbra`) and `LUMBRA_KEY_PASSWORD`.
3. Tag and push: `git tag v1.0.0 && git push origin v1.0.0`. The workflow
   builds a signed `lumbra-v1.0.0.apk` and attaches it to a GitHub Release.
   Never commit the `.jks` file (it is in `.gitignore`).

## Enable the web version

**Settings → Pages → Build and deployment → Source: GitHub Actions.**

