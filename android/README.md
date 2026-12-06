# The Keeper — Android port

The Keeper (a total conversion of the zelda3 reimplementation) as an Android
app: `com.thekeeper.game`, arm64-v8a, debug APK built by GitHub Actions
(see `.github/workflows/android.yml`).

## How it works

- **Native:** `app/src/main/cpp/CMakeLists.txt` builds the fork's engine
  (`src/*.c`, `snes/*.c`, `src/keeper/*.c`, gl_core, the Opus amalgam) as
  `libmain.so`, plus `android_main.c`, which defines `SDL_main`, chdirs to
  the app's internal files dir, and calls upstream `main()`. SDL 2.32.10 is
  built shared from source (release tarball, downloaded in CI, never
  committed) and its Android Java sources are compiled straight from the
  SDL tree.
- **Kotlin (original code, plain Views, no Compose):**
  - `LauncherActivity` — first run: pick your own US A Link to the Past ROM
    with the system file picker (`.sfc`/`.smc`/`.zip`), verify it by CRC32,
    copy it to internal storage, copy the shipped `zelda3_assets.bps` and
    `zelda3.ini` from APK assets, then start the game. Later launches go
    straight to the game.
  - `GameActivity : SDLActivity` — the game screen. Back opens a pause menu
    (Resume / Save now / Quit to menu). On pause it injects the engine's
    Shift+F1 save-state shortcut (slot 0); `Autosave=1` in the Android
    `zelda3.ini` reloads slot 0 on next launch, because on Android the
    process is usually killed without a clean exit.
  - `TouchControlsView` — on-screen controls drawn over the SDL surface:
    8-way multi-touch D-pad, A/B/X/Y diamond, L/R, Start, Select, Menu.
    Each button injects a key event into SDL; the keys match the
    `[KeyMap] Controls` line in the Android `zelda3.ini`
    (`Up, Down, Left, Right, q, Return, x, z, s, a, c, v`).
    Physical gamepads are left to SDL's own controller path.
- **ROM / assets story:** the ROM is never shipped, never committed, never
  fetched by anyone here. The app ships only `zelda3_assets.bps` (the patch
  from Luke's own US ROM to the Keeper assets file) in APK assets; the engine
  applies it to the ROM in memory at startup (`LoadAssets()` in
  `src/main.c`, `ApplyBps()` in `src/util.c`). The ROM the player picks must
  be the US version — CRC32 `777AAC2F`, 1,048,576 bytes, headerless
  (a 512-byte SMC copier header is stripped automatically).

## Building

CI is the supported build (see the workflow): push to `master` touching
`android/**` and the `the-keeper-debug` artifact appears on the run.

Local build, if you have the Android SDK + JDK 17:

```sh
# From the repo root:
curl -L -o /tmp/SDL2.tar.gz \
  https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.tar.gz
tar -xzf /tmp/SDL2.tar.gz -C .
cd android
gradle :app:assembleDebug
# APK: app/build/outputs/apk/debug/app-debug.apk
```

Gradle downloads the pinned NDK (27.2.12479018) and CMake (3.22.1)
automatically. No gradle wrapper is checked in. If SDL lives somewhere
else, pass `-PsdlDir=<path to SDL2-2.32.10>`.

## First run (on the phone)

1. Install the debug APK (`the-keeper-debug` artifact, `app-debug.apk`).
2. Open **The Keeper**. Tap **Choose ROM file** and pick your US
   A Link to the Past ROM (`zelda3.sfc`, or a `.zip` containing it).
   Any file name works — the app checks the contents (CRC32), not the
   name — and a headered (`.smc`, 512-byte header) copy is accepted
   too. A wrong-region ROM is rejected with its CRC32 shown.
3. The game starts. Touch controls are on screen; a Bluetooth/USB
   gamepad also works through SDL. Back (or the on-screen Menu button)
   pauses — **Save now** writes save-state slot 0, which reloads
   automatically next launch.

## If the screen stays black

The launcher never fails silent. It shows the build number (version,
commit, build date), the installed ROM (path, size, CRC32 vs the
expected US ROM `777AAC2F`), the assets-patch status, and the tail of
`keeper_boot.log` — the engine's startup diary, one line per milestone
(config, assets, SDL init, window, renderer driver + size, audio,
ROM size/CRC32/load result, first frame presented). If the engine died
at startup, the launcher shows the exact error from `keeper_error.txt`
instead of auto-starting into another black screen. The two files live
in the app's internal files dir; both are overwritten on every launch.

The most likely cause of a black-but-alive screen is the EGL surface
being lost when the activity rotates at launch: both activities are
locked to `sensorLandscape` so no rotation happens while SDL starts,
and the engine rebinds its renderer on size change, foreground return,
and device/target reset (see `RebindRenderer()` in `src/main.c`).

## Design credit

The shape of this port (SDL2 built shared from source, SDL Java compiled
from the SDL tree, `libmain.so` + `SDL_main` chdir to internal storage,
touch keys injected via `SDLActivity.onNativeKeyDown/Up`, Shift+F1
save-on-pause) follows the design of
[Moon Pearl](https://github.com/DoutorRaposo/moonpearl) by DoutorRaposo.
All code here is original, written for this fork — no Moon Pearl code or
files were copied.

## Third-party notices

- **zelda3** (this fork's engine, upstream snesrev/zelda3) — MIT.
  See `LICENSE.txt` at the repo root.
- **SDL 2.32.10** (libsdl-org/SDL) — zlib license. Fetched in CI from the
  upstream release; not vendored in this repo.
- **Opus 1.3.1** (stripped amalgam in `third_party/opus-1.3.1-stripped/`)
  — BSD-style license, see `third_party/opus-1.3.1-stripped/COPYING`.
- **The Legend of Zelda: A Link to the Past** — © Nintendo. Not included;
  players supply their own legally obtained US ROM.
