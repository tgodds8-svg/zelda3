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
- [x] Goal for the slice: get the Bike, earn Respect to 50, get the
      Maintenance Key hint from the Super's floor. (Matches the web
      prototype's Zone 1 win state — same design, native engine.)
      (PROVEN IN-GAME 2026-12-06, step 5: live-memory supervisor
      drove Link on foot with the engine's built-in walk-through-
      walls cheat (Ctrl+e) for the Haunted Grove crossing only —
      dialogue, Respect and the Super hint were all triggered live.
      Chain: Kids +15 (step 4), Miss Johnson +15 (msg 398, save
      round-trip), Numbers Runner +10 (msg 404), Corner Store Owner
      +10 (msg 402) = Respect 50; Super at 50 showed msg 406
      ("The Maintenance Key is on floor six, behind the paint
      cans... Zone 1 cleared. The lobby is yours. Now go up.")
      and flags went 0x01 -> 0x09 (ZONE1_CLEARED), persisted to
      SRAM (verified on disk: respect 50, flags 0x09, blob kids 80,
      Johnson/Store/Runner/Super 58, all GREETED). Screenshots in
      keeper-build-evidence/step5/ (s5d-dlg-super.png,
      s5d-dlg-runner.png). The vanilla grove route itself was NOT
      walked without the cheat — a human player walks the castle
      road north of the house; the cheat only skipped wayfinding.
      Driver fixes that made it work: RAM-based dialogue detection
      (main_module_index==14, not pixels — the old pixel scan false-
      positives on river water), and a fight cap (6 swings then walk
      — a soldier pack otherwise pins Link in place forever).
      The step-4 "UNPROVEN" note above is closed by this.)

## 5. Dialogue, items, and zones 2–6 + the Below — DONE 2026-12-06 (dialogue + items + Numbers game + zone labels; bosses label-only, 3 mini-games pending)

- [x] Author all Keeper dialogue text; assign message ids; fill in
      `Keeper_Npc*Msg` functions.
      (Done 2026-12-06: 62 messages authored, ids 409–470
      (`assets/dialogue.txt`, now 475 lines / ids 0–474). Miss
      Johnson 409–411, Kids 412–414, Store Owner 415–417, Runner
      418–420, Super 421–422, Working Girls 423–427, Bookie 428–432,
      Silk 433–437, Big Termite 438–442, Willie 443–447 (444 is the
      doc line verbatim), Pastor 448–450, Candyman 451–455 (452 ends
      `[Choose]`, 453 holds the options), Pawn Shop Owner 456–459,
      Burner Phone tip-offs 460–463, zone signs 464–469, stash tip
      470. `Keeper_Npc*Msg` filled for all 13 NPCs (Willie Green
      and Candyman added to the enum; COUNT 11→13, save blob
      44→52 bytes, still fits the save block). Verified with the
      repo's own `text_compression.compress_strings` over all 475
      messages — all compress; no `:` in any Keeper line (not in
      the US alphabet). KNOWN ISSUE: the Candyman `[Choose]`
      options must be INLINE in msg 452 like vanilla msg 392 —
      as authored, 453 is a separate message, so the choice UI
      will not show "Yes, I am." / "No, I am not." as options.
      Restructure 452/453 when the Candyman handler is built
      (handler still pending). Also: 7 Keeper lines run 29–30
      visual chars (ids 397, 399, 401, 404, 406, 408) — over the
      28-char guideline but proven to render cleanly in-game
      (msgs 404/406 screenshotted live).)
- [x] Items one at a time through `Link_ReceiveItem` / `LinkItem_*`
      in `src/player.c`: Burner Phone (tip-offs via `RenderText`),
      Maintenance Key, Fake ID, Camera, Lock Picks, Elevator Code,
      Good Suit (tunic tiers), Bluetooth Speaker.
      (Done 2026-12-06: `Keeper_GiveItem` in
      `src/keeper/keeper_stats.c` implements all nine (0x80–0x88),
      routed from the top of `Link_ReceiveItem` — the Bike path is
      proven in-game (step 4) and the same call serves the rest.
      Bike = Pegasus Boots + dash bit. Burner Phone = flag; the
      tip-off is delivered by the Numbers Runner (see Numbers
      below). Maintenance Key = Big Key bit for the current dungeon,
      re-applied on every dungeon entry (`Keeper_ApplyMaintenanceKey`
      from `Module_PreDungeon`). Fake ID / Elevator Code = flag
      only, no gate exists yet to check them (hook points in
      `keeper_zones.h`). Camera = dungeon-map bit for the current
      dungeon. Lock Picks = +1 small key in the current dungeon.
      Good Suit = Blue Mail (`link_armor` = 1, real damage
      reduction, never downgrades Red Mail). Bluetooth Speaker =
      flag + Respect +10. New second flags byte `keeper_flags2`
      at 0xF440 (NOT 0xF438 — the 13-NPC blob now occupies
      0xF40C–0xF43F; 0xF438 would have collided with Willie's
      trust byte). Honest limit: only the Bike and the
      Burner-Phone/Numbers path are proven in-game; the other
      seven items' effects are code-reviewed and compile under
      `-Werror`, but no in-game grant source (chest/NPC) exists
      for them yet, so their end-to-end grant is still pending.)
- [x] Zones 2–6 as dungeons (`src/dungeon.c`, `src/overworld.c`),
      lieutenants as bosses (`src/sprite_main.c`), Willie as Agahnim,
      the Below as Dark World, Candyman as Ganon.
      (Done 2026-12-06, LABEL-ONLY for zones/bosses — see
      `src/keeper/keeper_zones.h` for the full table. Dungeon YAML
      `name:` renames: Zone 2 Working Floors (Eastern Palace),
      Zone 3 Commerce Zone (Desert Palace), Zone 4 Life Floors
      (Tower of Hera), Zone 5 The Muscle (Palace of Darkness),
      Zone 6 Willie's World (Agahnim's Tower), the Below (Ganon's
      Tower + Pyramid Sanctum); boss-room files carry `# Keeper`
      comments. Boss mapping is a table only: Super → Armos
      Knights, Bookie → Lanmolas, Silk → Moldorm (boss room
      unverified), Big Termite → Helmasaur King, Willie →
      Agahnim, Candyman → Ganon. Boss AI is NOT rewritten and no
      boss-intro messages are wired. Real gameplay in this step:
      the item effects above + the Numbers game below. The
      `name:` field is editor metadata — `compile_resources.py`
      never reads it — so the renames do not change what the game
      plays like.)
- [x] Mini-games (Numbers, cee-lo, barbershop cards, pool) as new
      states in `src/overlord.c` / `src/messaging.c` — no engine
      system to reuse; these are new code.
      (NUMBERS DONE 2026-12-06, proven in-game: the Runner runs a
      state machine in `src/keeper/keeper_npc_sprite.c` (states
      0 greeting → 1 tip-off/offer → 2 resolve → 3 transient),
      modelled on the vanilla digging game. Offer msg 471 (ends
      `[Choose]`, bet option FIRST), win 472, lose 473, broke 474.
      Verified live: offer renders; Burner Phone tip-off msg 460
      renders once per save (flag-granted by test harness);
      bet WIN msg 472 with rupees 61 → 151 (61 − 10 + 100, exact);
      bet LOSE msg 473 with rupees 61 → 51; BROKE msg 474 with
      rupees 0 → 0 (no stake taken). Cee-lo, barbershop cards and
      pool are NOT built — ids 475–483 are reserved for them in
      `keeper_zones.h`, no code uses them yet.)
- [ ] Step-5 follow-ups still open: enable Actions on the fork
      (GitHub disables it on forks by default); update
      `zelda3.vcxproj` for Windows; re-check msg 400 page-2 ghosted
      text; Power gain source (Power still only drains); Candyman
      choice handler (needs the 452/453 restructure above); sprite
      wiring for the new NPCs (Working Girls, Bookie, Silk, Big
      Termite, Willie, Pastor, Candyman, Pawn Shop Owner — dialogue
      exists, no handlers); in-game grant sources for items
      0x81–0x88; old-save migration wart — a pre-step-5 save loads
      Willie at trust 0 instead of his default 10 (his blob bytes
      were zeros); both are hostile, so it is cosmetic, but a save
      version bump would fix it properly. BUILD NOTE (this VM):
      `libsdl2-dev` is NOT installed (only the runtime lib); plain
      `make` fails at link time (`sdl2-config` missing) — build
      with `make -j$(nproc) zelda3 SDLFLAGS="-lSDL2 -lm"`.
      DAT NOTE: never run `restool.py --extract-from-rom` after
      Keeper edits exist — it overwrites dialogue.txt and all
      overworld/dungeon YAMLs from the ROM (it wiped step-4's NPC
      placements, the lobby reskin and the step-5 renames once
      during this step; all were restored from backups and the
      .dat rebuilt with `make zelda3_assets.dat`). The Makefile
      already warns about this; the lesson is to use the `make`
      target, never the raw restool extraction.

## 6. Android (after PC plays)

- [x] Port using the community Android zelda3 ports as reference (Moon
      Pearl — widescreen, controller support, NDK/Gradle — design only;
      all code here is original, no Moon Pearl files copied). Done
      2026-12-06: `android/` in the fork — CMake builds the engine +
      Keeper code as `libmain.so` (SDL 2.32.10 built shared from the
      release tarball in CI), `GameActivity : SDLActivity` + `LauncherActivity`
      (ROM picker with US CRC32 `777AAC2F` check, copies the shipped
      `zelda3_assets.bps` + Android `zelda3.ini` to filesDir) +
      `TouchControlsView` overlay (8-way D-pad, A/B/X/Y, L/R, Start,
      Select, Menu — keys injected via `SDLActivity.onNativeKeyDown/Up`,
      matching the forced `[KeyMap] Controls`). Gamepad via SDL's own
      controller path. Save-on-pause injects Shift+F1 (slot 0);
      `Autosave=1` reloads it on next launch. CI workflow
      `.github/workflows/android.yml` (push to master on `android/**` +
      workflow_dispatch) builds the debug APK and uploads it as
      `the-keeper-debug`. See `android/README.md` for the full story.
      BUILD GREEN 2026-12-06: workflow run 47668962445, commit
      `a3d3c729` — all steps success, `the-keeper-debug` artifact
      (APK 6,779,986 bytes, SHA256 `3911633f…`; verified locally:
      package `com.thekeeper.game`, minSdk 26 / targetSdk 34,
      launchable `LauncherActivity`, arm64-v8a only,
      `libSDL2.so` + `libmain.so` (exports `SDL_main` and `main`),
      assets `zelda3_assets.bps` SHA256 `cb97db56…` + `zelda3.ini`).
      The pre-existing `build.yaml` run on the same push also went
      green (run 47668962500).
- [ ] Touch controls, APK packaging, and the ROM/assets story on
      Android (assets.dat must ship with the app; the ROM itself must
      never ship). — Done in the port above (APK ships the `.bps` patch
      only; the ROM is picked on first run and never leaves the device).
      Remaining: install the CI APK on a real phone and verify it plays
      — only Luke can do that.
      BLACK SCREEN on first phone test (2026-12-06): Luke installed the
      APK, picked his US ROM, hit Play — touch controls showed, the game
      itself was a black screen, no crash, no freeze, and Menu took him
      back to the ROM screen. Root cause: the ROM was never loaded.
      SDL on Android calls SDL_main with no arguments (argc=1,
      argv={"app_process"}), and upstream main() only loads the ROM from
      its command line (src/main.c LoadRom(argv[0])) — so on Android
      LoadRom never ran and the engine looped with no ROM, drawing
      black/garbled frames. Reproduced on Linux: ./zelda3 with no ROM
      argument renders the Triforce/title from assets, then a garbled
      file-select; ./zelda3 zelda3.sfc is clean. (The step-2 "./zelda3
      reaches the title screen" check could not tell the two apart.)
      Fix (this step): src/main.c falls back to LoadRom("zelda3.sfc")
      from the working directory when no ROM is passed, and
      android_main.c passes "zelda3.sfc" explicitly; Die() on Android
      now writes keeper_error.txt for the launcher to show on screen
      instead of failing silent, and the startup failure paths that
      used to `return 1` from main() now Die() through that channel.
      The launcher shows the last startup error and does not auto-start
      into another black screen, and prepareAssets() checks the shipped
      .bps is present and non-empty. CI android.yml now also triggers
      on src/**, snes/** and third_party/**, so engine fixes rebuild
      the APK. Verification: Linux rebuild with the fix, run with no
      arguments and BPS-only assets (no .dat) reaches the file-select
      screen; run with no ROM at all exits with a clear error instead
      of running garbled. Phone play-through still only Luke's to
      verify.
      BLACK SCREEN SURVIVES fix 2 (2026-12-06): Luke installed 0.1.1
      (commit 9ef1703), re-picked the ROM, still black with the
      controls showing; Menu returns to the launcher. The 11:40 APK
      was verified byte-identical to the CI artifact with the fix in
      it, and the ROM loads (launcher: "ROM found. Ready to play.").
      New evidence from his 38-second screen recording: the launcher
      renders SIDEWAYS — a portrait layout rotated 90° inside the
      landscape game band — while the touch controls and pause menu
      render correctly in landscape. So the launcher and the game are
      in different orientations on his phone, even though fix 2 set
      both activities to sensorLandscape in the manifest.
      Root causes (verified in the SDL 2.32.10 source that ships in
      the APK): (1) SDL's Android driver calls setOrientation() when
      the window is created, and with a resizable window and no
      orientation hint it requests SCREEN_ORIENTATION_FULL_USER — the
      activity then follows the user's rotation lock instead of the
      manifest, so the runtime orientation never matched the manifest.
      (2) The fix-2 renderer rebind only fires on window events, so
      if a surface recreation is ever missed by the event path the
      renderer keeps presenting to a dead surface: black, no error.
      Fix 3 (0.1.2): main.c sets SDL_HINT_ORIENTATIONS to landscape-
      only before SDL_Init (SDL now requests SENSOR_LANDSCAPE, not
      FULL_USER); the event loop handles SDL_WINDOWEVENT_RESIZED as
      well as SIZE_CHANGED; and the main loop now compares the live
      window size against the size the renderer was created against
      every frame and rebinds whenever it moves, so no missed event
      can leave a stale renderer presenting to a dead surface.
      Both activities are now fixed `landscape` in the manifest AND
      pinned with setRequestedOrientation in onCreate (launcher also
      re-asserts in onResume); the launcher layout is a two-column
      landscape layout with larger text and the boot-log tail
      prominent, so it is legible in the same orientation as the game.
      The launcher also runs in its own process (:launcher), so Quit
      to menu's process kill can no longer take the launcher down
      with the game. Phone play-through still only Luke's to verify.
