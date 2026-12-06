# Zelda3

A reimplementation of Zelda 3.

Our discord server is: https://discord.gg/AJJbJAzNNJ

## About

This is a reverse engineered clone of Zelda 3 - A Link to the Past.

It's around 70-80kLOC of C code, and reimplements all parts of the original game. The game is playable from start to end.

You need a copy of the ROM to extract game resources (levels, images). Then once that's done, the ROM is no longer needed.

It uses the PPU and DSP implementation from [LakeSnes](https://github.com/elzo-d/LakeSnes), but with lots of speed optimizations.
Additionally, it can be configured to also run the original machine code side by side. Then the RAM state is compared after each frame, to verify that the C implementation is correct.

I got much assistance from spannerism's Zelda 3 JP disassembly and the other ones that documented loads of function names and variables.

## The Keeper (this fork)

This fork turns Zelda 3 into **The Keeper** — a top-down action-adventure set in Lakeview Keep, a 30-story housing project. Gerald ("Little Mac") replaces Link; Money / Power / Respect replace hearts/magic. See `docs/keeper-mapping.md` for the full design mapping and `TODO.md` for the step-by-step build plan.

Status (2026-12-06, step 5 done): Lobby World (Zone 1) plays end-to-end — Kids → Bike, Respect 50, Super's hint (msg 406) and the Zone 1 cleared flag are all proven in-game; all 13 Keeper NPCs have dialogue (msgs 409–470); all nine Keeper items (Bike through Bluetooth Speaker) are implemented through `Link_ReceiveItem`; the Numbers game is playable and proven in-game (win/lose/broke all verified); zones 2–6 and the Below are labelled in the dungeon data, bosses mapped but AI untouched. Cee-lo, barbershop cards and pool are still pending. You need your own U.S. A Link to the Past ROM (`zelda3.sfc`, never committed) to build the assets.

Build (Linux): `make -j$(nproc) zelda3 SDLFLAGS="-lSDL2 -lm"` (the `SDLFLAGS` override is needed if `libsdl2-dev` is not installed). Rebuild assets after data edits with `make zelda3_assets.dat` — **never run `restool.py --extract-from-rom` after Keeper edits exist**; it overwrites `assets/dialogue.txt` and all overworld/dungeon YAMLs from the ROM.

## Android

The Keeper also builds as an Android app (`com.thekeeper.game`, arm64-v8a) — see `android/README.md`. CI (`.github/workflows/android.yml`) builds a debug APK on every push to `master` touching `android/**`; the `the-keeper-debug` artifact is the installable APK. First run on the phone: install the APK, pick your own US A Link to the Past ROM when asked (verified by CRC32 `777AAC2F`), play. The ROM is never shipped or committed — the APK carries only `zelda3_assets.bps`, which the engine applies to your ROM in memory at startup.

## Additional features

A bunch of features have been added that are not supported by the original game. Some of them are: basic widescreen, shaders, 240 vertical res, hi-res mode7 map, MSU-1 audio, item switching, and over 30 bugfixes.

## Building

You must self-build for now. Steps for 64-bit Windows:<br>
(0) Download [Python](https://www.python.org/ftp/python/3.11.4/python-3.11.4-amd64.exe) and install with "Add to PATH" checked<br>
(1) Click the green button "Code > Download ZIP" on the github page and extract the ZIP<br>
(2) Place your USA rom named zelda3.sfc in that folder<br>
(3) Download [TCC](https://github.com/FitzRoyX/tinycc/releases/download/tcc_20230519/tcc_20230519.zip) and [SDL2](https://github.com/libsdl-org/SDL/releases/download/release-2.28.2/SDL2-devel-2.28.2-VC.zip) and extract each ZIP into the "third-party" subfolder<br>
(4) Double-click "get_python_libs.bat" in the main dir.<br>
(5) Double-click "extract_assets.bat" in the main dir. This will create zelda3_assets.dat.<br>
(6) Double-click "run_with_tcc.bat" in the main dir. This will create zelda3.exe and run it.<br>
(7) Configure with zelda3.ini in a text editor like notepad++<br>

For other platforms and compilers, see: https://github.com/snesrev/zelda3/blob/main/BUILDING.md

## Usage and controls

The game supports snapshots. The joypad input history is also saved in the snapshot. It's thus possible to replay a playthrough in turbo mode to verify that the game behaves correctly.

The game is run with `./zelda3` and takes an optional path to the ROM-file, which will verify for each frame that the C code matches the original behavior.

| Button | Key         |
| ------ | ----------- |
| Up     | Up arrow    |
| Down   | Down arrow  |
| Left   | Left arrow  |
| Right  | Right arrow |
| Start  | Enter       |
| Select | Right shift |
| A      | X           |
| B      | Z           |
| X      | S           |
| Y      | A           |
| L      | C           |
| R      | V           |

The keys can be reconfigured in zelda3.ini

Additionally, the following commands are available:

| Key | Action                |
| --- | --------------------- |
| Tab | Turbo mode |
| W   | Fill health/magic     |
| Shift+W   | Fill rupees/bombs/arrows     |
| Ctrl+E | Reset            |
| P   | Pause (with dim)                |
| Shift+P   | Pause (without dim)                |
| Ctrl+Up   | Increase window size                |
| Ctrl+Down   | Decrease window size                |
| T   | Toggle replay turbo mode  |
| O   | Set dungeon key to 1  |
| K   | Clear all input history from the joypad log  |
| L   | Stop replaying a shapshot  |
| R   | Toggle between fast and slow renderer |
| F   | Display renderer performance |
| F1-F10 | Load snapshot      |
| Alt+Enter | Toggle Fullscreen     |
| Shift+F1-F10 | Save snapshot |
| Ctrl+F1-F10 | Replay the snapshot |
| 1-9 | Load a dungeons playthrough snapshot |
| Ctrl+1-9 | Run a dungeons playthrough in turbo mode |


## License

This project is licensed under the MIT license. See 'LICENSE.txt' for details.
