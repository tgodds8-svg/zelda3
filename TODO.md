# TODO — exact next steps, in order

Engine anchor: snesrev/zelda3, master `45a149d`, inspected read-only.
All paths below are relative to the fork root. Do not start a step
until the one before it is done — each one unblocks the next.

## 0. Approval gate (CLEARED 2026-12-06 — Luke said "Run it")

- [x] Luke gives explicit go-ahead to fork snesrev/zelda3 and to run /
      build its code. (Cleared 2026-12-06, his words: "Run it".)
- [x] Create the fork: `POST /repos/snesrev/zelda3/forks` as
      tgodds8-svg (public fork — public repos cannot be forked
      private). Confirm at https://github.com/tgodds8-svg/zelda3
      (done 2026-12-06; fork id 1485367463, master at upstream
      `45a149d`).
- [x] Push this foundation on top of the fork (README.md,
      docs/keeper-mapping.md, src/keeper/npc_memory.{h,c}, TODO.md)
      via the Git Data API (blobs → tree → commit → ref), per
      custom.github CONNECTOR.md. Do NOT add the GDD PDF to the fork.
- [x] Luke supplies his own U.S. ALTTP ROM as `zelda3.sfc` in the repo
      root (SHA256 `66871d66be19ad2c34c927d6b14cd8eb6fc3181965b6e517cb361f7316009cfb`).
      No ROM is fetched, linked, or supplied by anyone here.
      (Done 2026-12-06: Luke uploaded his own ROM; SHA256 matched
      exactly. ROM and `zelda3_assets.dat` are gitignored, never
      committed.)

## 1. Prove the engine builds (PC, no Keeper changes yet)

- [x] `python3 -m pip install -r requirements.txt`; install SDL2
      (`sudo apt install libsdl2-dev` on Ubuntu/Debian). (Done
      2026-12-06 on this VM: Pillow/PyYAML already satisfied;
      libsdl2-dev 2.30.0 installed.)
- [x] Binary target builds without a ROM: proven 2026-12-06 —
      `make -j$(nproc) zelda3` exit 0, produced 1,729,216-byte ELF
      `zelda3`. (Compiled with `-Werror`, linked `-lSDL2 -lm`.)
- [x] Place `zelda3.sfc` in the repo root; run `make -j$(nproc)`.
      Expect: `zelda3` binary + `zelda3_assets.dat` (built by
      `assets/restool.py --extract-from-rom`).
      (Done 2026-12-06: `make -j$(nproc)` exit 0; binary 1,729,216
      bytes + `zelda3_assets.dat` 668 KB.)
- [x] Run `./zelda3`, confirm the vanilla game reaches the title
      screen and plays. This is the baseline — if vanilla doesn't run,
      nothing Keeper-side matters yet.
      (Done 2026-12-06: ran under Xvfb with `SDL_AUDIODRIVER=dummy`
      — alive at 3s/10s/15s, title screen captured on screenshot.
      Headless note: without the dummy audio driver the game exits
      early — "Failed to open audio device: ALSA" — because this VM
      has no audio device. Not a game bug.)
- [ ] Confirm the fork's Actions workflow (`.github/workflows/
      build.yaml`, `make -j$(nproc) zelda3`) goes green. Note: CI
      builds the binary target only — it never has a ROM, so it never
      produces a playable game. That is expected, not a failure.

## 2. Wire the Keeper module into the build

- [x] Add `src/keeper/npc_memory.c` to the build: `Makefile` `SRCS`
      line (`$(wildcard src/*.c snes/*.c)` does NOT pick up
      subdirectories — add `src/keeper/*.c` explicitly) and the
      Visual Studio project (`zelda3.vcxproj` / `.filters`).
      (Done 2026-12-06: Makefile wired with `src/keeper/*.c`;
      `npc_memory.c` compiles clean under `-Werror` and links.
      Visual Studio project NOT updated yet — PC/Linux Makefile
      only, Windows build file still pending.)
- [x] Call `Keeper_NpcInit()` from game start (near `Link_Initialize()`
      in `src/player.c`).
      (Done 2026-12-06: called at the top of `Link_Initialize()`,
      rebuilt exit 0, re-ran to the title screen under Xvfb.
      Known caveat, by design for now: `Link_Initialize()` also
      runs on file load and WallMaster death, so trust resets until
      the save wiring lands in step 3.)
- [ ] Replace the placeholder `KEEPER_MSG_NONE` returns in
      `Keeper_NpcGreetingMsg/HintMsg/RefusalMsg` with real message ids
      once Keeper dialogue text exists (step 5).

## 3. Money / Power / Respect HUD and stats (DONE 2026-12-06)

- [x] Add a Respect variable to `src/variables.h`; persist it in the
      save block (`src/messaging.c`: `SaveGameFile` / `CopySaveToWRAM`).
      (Done 2026-12-06: new `src/keeper/keeper_stats.{h,c}` —
      Respect/Power live in the save block at 0xF409/0xF40A, magic
      `0x4B` at 0xF408, flags at 0xF40B, NPC blob at 0xF40C (11 NPCs
      x 4 bytes). Fresh/pre-Keeper files initialise to Respect 0,
      Power 0. `make -j$(nproc)` exit 0 under `-Werror`.)
- [x] `src/hud.c`: draw three bars (Money / Power / Respect) in
      `Hud_UpdateHud`; remove the magic meter
      (`Hud_RefillMagicPower` path becomes Respect); hearts stop being
      the HUD — health stays internal, beating Gerald down drains
      Power instead.
      (Done 2026-12-06: Money = rupee count; Respect = vertical bar
      in the old magic-meter slot, 17 levels; Power = 10-segment
      horizontal bar in the old hearts box under the LIFE label;
      hearts no longer drawn. Green potion / boss victory now refill
      Respect. Verified visually: with Respect 60 / Power 70 the
      bars draw green, ~60% and 7/10 full — screenshot evidence in
      `keeper-build-evidence/step3/hud-bars/hb-19-gameplay.png`.
      Known placeholder: magic-jar pickups still feed the Respect
      refill for now; drops get reworked in steps 4–5. Power has no
      gain source yet in step 3 — starts at 0 and only drains.)
- [x] `src/player.c`: getting beaten (`Link_HandleRecoilAndTimer`,
      `DungeonPitDoDamage`) drains Power; `Link_ReceiveItem` gains
      route through Keeper items (Bike, Burner Phone, Maintenance Key).
      (Done 2026-12-06: damage actually lands in
      `Link_ControlHandler` (plus `DungeonPitDoDamage` /
      `TakeDamageFromPit` in `overworld.c`) — Power drain is
      damage/4, min 1. Keeper items 0x80/0x81/0x82 are intercepted
      at the top of `Link_ReceiveItem` and recorded in save flags
      only — routed-but-pending, effects land in steps 4–5.)
- [x] Wire `Keeper_NpcSave` / `Keeper_NpcLoad` into the save system
      (step 2's save-block change) so NPC trust survives reload.
      (Done 2026-12-06 — save round-trip VERIFIED live: Save and
      Quit from a Chapter 1 state wrote `saves/sram.dat` slot 1
      (primary + backup) with magic `0x4B` and NPC blob
      `[60, 50, 50, 50, 50, 50, 50, 50, 50, 10, 50]` (kids 60,
      Pastor 10, rest neutral 50). Step 2's caveat is fixed:
      `Link_Initialize()` no longer resets trust. Note: the pause
      menu's Select → save option only appears once
      `sram_progress_indicator` is set (uncle gives sword/shield) —
      vanilla behaviour, not a Keeper bug.)

## 4. First playable Keeper slice: Lobby World (floors 1–5)

- [ ] Maps: Lakeview Keep lobby replaces the first overworld/dungeon.
      Map data comes from the ROM's extracted data — new maps are data
      work via `assets/` tooling (`assets/tables.py`,
      `assets/extract_resources.py`), not just C. Start with the lobby,
      corner store, mailboxes, laundry room, loading dock.
- [ ] Sprites: Gerald (replaces Link — `src/player_oam.c`,
      `src/load_gfx.c`, sprite sheets in `assets/sprites/` via
      `assets/sprite_sheets.py`), kids on bikes, corner boys.
- [ ] Dialogue: Miss Johnson's intro, kids → Bike, corner store owner.
      Text via `assets/text_compression.py`; rendering is
      `src/messaging.c`: `RenderText`.
- [ ] Goal for the slice: get the Bike, earn Respect to 50, get the
      Maintenance Key hint from the Super's floor. (Matches the web
      prototype's Zone 1 win state — same design, native engine.)

## 5. Dialogue, items, and zones 2–6 + the Below

- [ ] Author all Keeper dialogue text; assign message ids; fill in
      `Keeper_Npc*Msg` functions.
- [ ] Items one at a time through `Link_ReceiveItem` / `LinkItem_*`
      in `src/player.c`: Burner Phone (tip-offs via `RenderText`),
      Maintenance Key, Fake ID, Camera, Lock Picks, Elevator Code,
      Good Suit (tunic tiers), Bluetooth Speaker.
- [ ] Zones 2–6 as dungeons (`src/dungeon.c`, `src/overworld.c`),
      lieutenants as bosses (`src/sprite_main.c`), Willie as Agahnim,
      the Below as Dark World, Candyman as Ganon.
- [ ] Mini-games (Numbers, cee-lo, barbershop cards, pool) as new
      states in `src/overlord.c` / `src/messaging.c` — no engine
      system to reuse; these are new code.

## 6. Android (after PC plays)

- [ ] PC build plays start-to-end first. Then port using the community
      Android zelda3 ports as reference (e.g. `zelda3-android`, Moon
      Pearl — widescreen, controller support, NDK/Gradle). Upstream
      has no Android target; this is a separate porting step, not a
      flag flip.
- [ ] Touch controls, APK packaging, and the ROM/assets story on
      Android (assets.dat must ship with the app; the ROM itself must
      never ship).
