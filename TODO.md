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
- [x] Replace the placeholder `KEEPER_MSG_NONE` returns in
      `Keeper_NpcGreetingMsg/HintMsg/RefusalMsg` with real message ids
      once Keeper dialogue text exists (step 5).
      (Done in step 4, 2026-12-06: greeting/hint/refusal ids filled
      — Miss Johnson 397, Kids 399, Store Owner 402, Runner 404,
      Super 405/406 — plus `Keeper_NpcHasFlag/SetFlag` helpers.)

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

## 4. First playable Keeper slice: Lobby World (floors 1–5) — PART DONE 2026-12-06, commit `cb1e1371c289ef894f57bed92e3db7e311458bba`

- [x] Maps: Lakeview Keep lobby replaces the first overworld/dungeon.
      Map data comes from the ROM's extracted data — new maps are data
      work via `assets/` tooling (`assets/tables.py`,
      `assets/extract_resources.py`), not just C. Start with the lobby,
      corner store, mailboxes, laundry room, loading dock.
      (Done 2026-12-06, honest slice: dungeon-260 "Link's House" is
      the Keep lobby — bed replaced by a waiting-area table + chairs
      (verified in-game, screenshots step4/77–97); overworld 40/41
      renamed Lobby World with sign_text 408 (lobby sign, msg 408),
      43/44 Front Steps; Super placed in area 41 FirstPart, Kids
      Runner in area 43 FirstPart at [10,30], Miss Johnson + Store
      Owner already in area 40 FirstPart. NOT a real Keeper map yet:
      outdoor terrain is still Hyrule field (river/woods read as the
      street/parking lot); corner store, mailboxes, laundry room,
      loading dock are not separate rooms — new terrain needs a hi/lo
      tile encoder, out of scope for this step. The YAML/dialogue
      data files are gitignored upstream but ARE in the fork tree
      (pushed via Git Data API) — a fresh clone + `make
      zelda3_assets.dat` compiles them. Makefile fixed so `make`
      no longer re-extracts from the ROM and wipes Keeper edits;
      new `extract-assets` target is one-time setup only.)
- [x] Sprites: Gerald (replaces Link — `src/player_oam.c`,
      `src/load_gfx.c`, sprite sheets in `assets/sprites/` via
      `assets/sprite_sheets.py`), kids on bikes, corner boys.
      (Partial, honest: NO new Gerald art — Link still looks like
      Link (vanilla placeholder; real sheet is a ZSPR, step 5).
      What IS done: new `src/keeper/keeper_npc_sprite.c` hooks the
      dispatch table for sprite types 0x2F/0x30/0x74 and turns them
      into Miss Johnson / Corner Store Owner / Super / Numbers
      Runner / Kids on Bikes by (type, area), drawing via the vanilla
      `Lady_Draw` / `MazeGameGuy_Draw` / `RunningMan_Draw`; vanilla
      handlers kept as fallback indoors/elsewhere. Kids Runner
      verified visible in-game, step4/130.)
- [x] Dialogue: Miss Johnson's intro, kids → Bike, corner store owner.
      Text via `assets/text_compression.py`; rendering is
      `src/messaging.c`: `RenderText`.
      (Done 2026-12-06: 12 lines appended to `assets/dialogue.txt`,
      msg 397–408 — Miss Johnson 397/398, Kids 399/400/401, Store
      Owner 402/403, Runner 404, Super 405/406/407, lobby sign 408.
      Kids greeting (399) and Bike grant (400) verified rendering
      in-game, step4/140/142. Note: msg 400 page 2 rendered with
      overlapping/ghosted text in one screenshot (step4/143) — looks
      like the [Scroll] transition caught mid-frame; re-check before
      shipping dialogue with [Waitkey][Scroll].)
- [ ] Goal for the slice: get the Bike, earn Respect to 50, get the
      Maintenance Key hint from the Super's floor. (Matches the web
      prototype's Zone 1 win state — same design, native engine.)
      (PARTLY VERIFIED 2026-12-06: the Kids path works end-to-end —
      greeting msg 399 → Respect +15, second talk msg 400 → Bike
      granted (link_item_boots + dash ability bit set), "Nice
      wheels" msg 401, dash confirmed in-game (step4/146), SRAM
      round-trip verified (magic 0x4b, Respect 15, HAS_BIKE flag
      0x01, Kids trust 80 = 60+8+12). NOT yet walked: Miss Johnson
      (+15), Store Owner (+10), Runner (+10) in Kakariko (areas
      40/41) and the Respect-50 Super hint (msg 406) + Zone 1
      cleared flag. Same handler code path as the Kids, but the
      overworld trek was not completed in this session — Link died
      7 times (drowning x3, soldiers x4) on a 3-heart ref-save
      file, blind scripted keys, no live position readout (gdb not
      installed, /proc/pid/mem blocked by ptrace_scope). A real
      playthrough (or Luke playing it) is the way to confirm the
      full Respect-50 win state. Test scaffold used and REVERTED:
      the Kids were temporarily moved to area 44 [14,18] to validate
      the interaction; shipped data has them at area 43 [10,30].
      FOLLOW-UP ATTEMPT 2026-12-06 (same day, after the push): a
      live-memory supervisor was built (/tmp/keeper-sup/sup.py —
      launches the game as its own child so /proc/pid/mem reads
      work; XTest input; live Respect/position/sprite reads) and
      Link was driven on foot to area 43 and north into area 27
      (Hyrule Castle NW) — but the westward route to Kakariko
      (areas 24/40) through the Haunted Grove forest maze and the
      soldier patrols could not be completed (Link stuck in a
      forest pocket at (1600,2816), then beaten to 1 heart in north
      area 43; 2 more deaths). A test placement of the Kakariko
      NPCs in area 44 (Miss Johnson / Store Owner / Runner, with a
      temporary handler tweak so 0x74 in area 44 reads as Runner)
      DID get all three sprites spawning in-game — but dialogue
      could not be triggered reliably: the NPCs sat beside the
      river/house door, blind navigation kept dropping Link into
      the river or back through the door, and a memory-write warp
      to place Link adjacent did not reliably trigger
      Sprite_ShowSolicitedMessage (proximity/facing gate; the warp
      also desyncs the area-load, which is event-driven, so it is
      not a trustworthy positioner). ALL test changes were reverted
      (overworld-44.yaml back to soldiers, handler dispatch back to
      (43||44) = Kids) and verified byte-identical to the pushed
      commit cb1e137 (blob SHAs a9533a6b / ba8ebf69 match the fork);
      the .dat + binary were rebuilt exit 0 after the revert.
      The Respect-50 Super hint therefore remains UNPROVEN in-game;
      the handler code and message ids are in place and the Kids
      path proves the mechanism.)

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
