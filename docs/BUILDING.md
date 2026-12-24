# Building Alba

Full build, install and release instructions. For a quick start see the [README](../README.md).


## Linux (Fedora)

```bash
sudo dnf install gcc-c++ cmake ninja-build git libX11-devel libXrandr-devel \
    libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel \
    alsa-lib-devel wayland-devel libxkbcommon-devel
cmake -S . -B build && cmake --build build -j && ./build/alba
```

Level files in `assets/` are copied next to the game on every build, so an
edited level shows up after `cmake --build build` even if no C++ changed.

The first configure downloads the raylib 5.5 source (~42 MB) and doctest
(0.3 MB). To reuse an already-extracted raylib and save data, add
`-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/path/to/raylib-5.5`.

Useful flags:

```bash
./build/alba --mobile-preview            # always show the touch buttons (mouse = finger)
./build/alba --level 5 --autoplay        # watch the verified solution
./build/alba --size 1600x720             # a 20:9 phone-shaped window
./build/alba --fps                       # FPS counter (prints an average on exit)
./build/alba --level 3 --frames 120 --screenshot out.png   # headless screenshot
./build/alba_tests                       # all unit + playthrough tests
ALBA_TRACE=1 ./build/alba_tests -tc="Every shipped*" -sc="03*"   # watch the robot play level 3
make report                              # PDF + DOCX report (needs: sudo dnf install pandoc texlive-xetex)
```

## Windows

Install Visual Studio 2022 (with "Desktop development with C++") and CMake, then:

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\alba.exe
```

CI also builds a ready-to-run `alba-windows` zip on every push.

## Android (APK built in the cloud)

You do **not** need Android Studio or the ~1 GB SDK/NDK. GitHub Actions
(`.github/workflows/android.yml`) builds the APK on every push.

## Web

`.github/workflows/web.yml` builds with Emscripten and publishes to GitHub
Pages: `https://keithndiema.github.io/alba/` (once Pages is enabled; see
below).

## Install on your phone

1. On GitHub, open **Actions → android → the latest green run**, and
   download the **alba-debug-apk** artifact (a zip of a few MB). Unzip it
   to get `alba-debug.apk`.
2. **Option A: with a USB cable (adb).** One-time setup on the phone:
   *Settings → About phone → Software information*, tap **Build number** 7
   times; then *Settings → Developer options →* **USB debugging** on. Then:
   ```bash
   sudo dnf install android-tools        # provides adb (~5 MB)
   adb devices                           # accept the prompt on the phone
   adb install -r alba-debug.apk
   ```
3. **Option B: no cable.** Download the APK on the phone (from the GitHub
   Release, or send it to yourself), open it, and allow **Install unknown
   apps** for your browser or file manager when asked
   (*Settings → Apps → Special access → Install unknown apps*).
4. Open **Alba**. If anything misbehaves, `adb logcat -s raylib Alba` shows
   the game's log.

## Release signing (for `v*` tags)

1. Create a keystore once and **keep it safe**: you need the same one for
   every future update.
   ```bash
   keytool -genkeypair -v -keystore alba-release.jks -alias alba \
           -keyalg RSA -keysize 4096 -validity 10000
   base64 -w0 alba-release.jks > alba-release.jks.b64
   ```
2. On GitHub: **Settings → Secrets and variables → Actions → New repository
   secret**, and add:
   `ALBA_KEYSTORE_BASE64` (the contents of the `.b64` file),
   `ALBA_KEYSTORE_PASSWORD`, `ALBA_KEY_ALIAS` (`alba`) and `ALBA_KEY_PASSWORD`.
3. Tag and push: `git tag v1.0.0 && git push origin v1.0.0`. The workflow
   builds a signed `alba-v1.0.0.apk` and attaches it to a GitHub Release.
   Never commit the `.jks` file (it is in `.gitignore`).

## Enable the web version

**Settings → Pages → Build and deployment → Source: GitHub Actions.**

