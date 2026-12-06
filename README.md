# The Keeper

A top-down action-adventure built on the bones of classic SNES-era Zelda —
real-time exploration, item-gated progression, dungeon-style zones — set
entirely inside Lakeview Keep, a 30-story inner-city housing project.
Gerald ("Little Mac"), an unassuming young man, wanders into the most
dangerous building in the city and slowly, accidentally, becomes its legend.

> **Status (2026-12-06): fork live at https://github.com/tgodds8-svg/zelda3
> — Luke gave the go-ahead ("Run it") and this foundation is pushed.
> Vanilla engine binary PROVEN to build on Linux (2026-12-06:
> `make -j$(nproc) zelda3`, exit 0, produced a 1,729,216-byte `zelda3`
> ELF). **Luke supplied his own U.S. ALTTP ROM (2026-12-06); its
> SHA256 matched the expected hash exactly, `make -j$(nproc)` built
> `zelda3_assets.dat` (668 KB), and the vanilla game was PROVEN to run
> to the title screen under Xvfb (screenshot evidence on file). The
> ROM and the assets file are NOT in this repo — both are gitignored.
> TODO step 4 PART DONE 2026-12-06, commit `cb1e1371c289ef894f57bed92e3db7e311458bba`:
> Lobby World slice — lobby reskin (bed → waiting-area table/chairs),
> Keeper NPC sprites (Miss Johnson / Store Owner / Super / Runner /
> Kids by type+area), dialogue msg 397–408, Bike grants the dash.
> Kids path verified end-to-end in-game: greeting (Respect +15),
> Bike grant, "Nice wheels", dash works, SRAM round-trip (Respect 15,
> HAS_BIKE, Kids trust 80). NOT yet walked: the Kakariko NPCs
> (Miss Johnson / Store Owner / Runner) and the Respect-50 Super
> hint — same handler code path, but the overworld trek wasn't
> completed in this session (7 deaths, blind keys, 3-heart file).
> Gerald art is still the vanilla placeholder; outdoor terrain is
> still Hyrule field.
> Next: TODO step 5 — finish the Respect-50 walk to the Super, then
> dialogue, items, and zones 2–6 + the Below. Follow-up attempt
> 2026-12-06 (after the push): a live-memory supervisor drove Link
> on foot to area 43 and north to area 27, but the westward route
> to Kakariko through the Haunted Grove maze + soldier patrols was
> not completed, and a test placement of the Kakariko NPCs in area
> 44 got them spawning but dialogue could not be triggered reliably
> (river/door navigation, proximity gate). All test changes were
> reverted and verified byte-identical to commit cb1e137; the
> Respect-50 Super hint remains unproven in-game.

## The game in one paragraph

Gerald arrives at The Keeper for small reasons — a friend who lives there,
a debt to collect — and gets pulled floor by floor into Willie Green's
operation. Money, Power, and Respect replace Zelda's hearts and magic as
the resource system. Each floor zone is a dungeon with a gatekeeper, a key
item or relationship, and a lieutenant at its peak. Willie Green is the
Agahnim: the obvious villain, the face the building fears. Beat him, and
the basement door opens — the Candyman, the building's accumulated grief
made real, is the Ganon underneath everything. The question on the sign
over the door — *Am I my brother's keeper?* — is the final test.

## Engine base

- **Engine:** [snesrev/zelda3](https://github.com/snesrev/zelda3) — a
  reverse-engineered C reimplementation of *The Legend of Zelda: A Link to
  the Past*, ~70–80k lines of C, playable start to end. MIT licensed.
- **Copyright / attribution:** snesrev/zelda3 is Copyright (c) 2022
  snesrev and Copyright (c) 2021 elzo_d, MIT License — see `LICENSE.txt`
  in the engine repo. That license file and copyright notice must stay
  in every copy. The Keeper's own writing, design, dialogue, and new
  code are Luke's original work; the engine is not his and is not
  claimed as his.
- **What the engine does NOT ship:** any Nintendo assets. Levels, images,
  music, and text all come from the player's own ROM at build time.

## Project shape (decision)

**Fork** `snesrev/zelda3` into Luke's GitHub account (`tgodds8-svg`) and
build The Keeper on top of that fork. A fork is the right shape because:

- it keeps the full engine history, the MIT license, and attribution
  intact and visible;
- the engine's existing GitHub Actions workflow (`.github/workflows/
  build.yaml`, Linux + Mac, `make zelda3`) keeps working unchanged;
- Keeper work lands as commits on top, clearly separate from upstream.

A fork of a public repo is **public**. The Keeper design document
(`The_Keeper___Game_Design_Document-1_2_4bmf.pdf`) is **NOT** in this
repo and must not be added to a public fork — the mapping doc below
summarises the design in Keeper's own words instead. If Luke ever wants
the full GDD in the repo, that is his call to make explicitly.

Keeper's own files live in `docs/` and `src/keeper/` (see below). Everything
else is upstream engine code, untouched until a Keeper change needs it.

## ROM requirement — read this first

You **cannot** build a playable Keeper without your own legally dumped
U.S. copy of *A Link to the Past*. The repo ships no ROM and no assets,
and nobody here will fetch, link, or supply one.

1. Place your ROM in the repo root, named exactly `zelda3.sfc`.
   It must be the U.S. version, SHA256
   `66871d66be19ad2c34c927d6b14cd8eb6fc3181965b6e517cb361f7316009cfb`
   (per the engine's `BUILDING.md`).
2. Extract the assets — Windows: double-click `extract_assets.bat`;
   Linux/Mac: the `zelda3_assets.dat` target in the `Makefile` runs
   `assets/restool.py --extract-from-rom`. This creates
   `zelda3_assets.dat`.
3. After extraction the ROM is no longer needed. Keep
   `zelda3_assets.dat` next to the executable if you move it.

**Where the build stops without a ROM:** `make` builds the `zelda3`
binary target without a ROM (that is what the engine's CI does:
`make -j$(nproc) zelda3`). Proven on this VM 2026-12-06: exit 0,
1,729,216-byte ELF. But the default `make all` target also
builds `zelda3_assets.dat`, and that step fails without `zelda3.sfc`
in the repo root — verified 2026-12-06: `assets/util.py` raises
`Could not find any ROMs (zelda3.sfc, zelda3.smc)`, `make: ***
[Makefile:30: zelda3_assets.dat] Error 1`. No assets, no playable
game. The binary alone cannot run Keeper.

**Verified with Luke's own ROM (2026-12-06):** he supplied his own
U.S. ROM; SHA256 matched the expected hash exactly
(`66871d66be19ad2c34c927d6b14cd8eb6fc3181965b6e517cb361f7316009cfb`).
`make -j$(nproc)` then exited 0 and built `zelda3_assets.dat`
(668 KB) alongside the binary, and `./zelda3` was proven to run to
the title screen under Xvfb (headless note: this VM has no audio
device, so the run used `SDL_AUDIODRIVER=dummy`). The ROM
(`zelda3.sfc`) and `zelda3_assets.dat` are both gitignored and are
NOT in this repo — they live only in the local build checkout.

## Building (once the fork exists)

Linux / macOS (from the engine's `BUILDING.md`):

```sh
git clone https://github.com/tgodds8-svg/zelda3.git   # the Keeper fork
cd zelda3
python3 -m pip install -r requirements.txt
# Ubuntu/Debian: sudo apt install libsdl2-dev
# macOS: brew install sdl2
# place your zelda3.sfc in this folder, then:
make -j$(nproc)
./zelda3
```

Windows: Python 3.11 + TCC + SDL2 into `third_party/`, then
`get_python_libs.bat`, `extract_assets.bat`, `run_with_tcc.bat`
(full steps in the engine README). Controls are in `zelda3.ini`.

Android: the upstream engine has no Android target in this repo. The
community Android ports of zelda3 (e.g. `zelda3-android`, Moon Pearl)
are the reference for a later Android step — PC first, Android second.

## The mapping (short version)

Full mapping: `docs/keeper-mapping.md`.

| Keeper | Zelda3 engine role |
|---|---|
| Gerald ("Little Mac") | Link (`src/player.c`, `Link_Main`) |
| Willie Green | Agahnim — the face villain, beaten before the basement |
| The Candyman (basement) | Ganon — the real power underneath |
| Money / Power / Respect | Rupees / sword & heart progression / new Respect variable — replaces hearts + magic as the HUD (`src/hud.c`) |
| Lakeview Keep, 30 floors | Light World overworld + dungeons (`src/overworld.c`, `src/dungeon.c`) |
| The Below (basement) | Dark World — the world underneath |
| Bike | Pegasus Boots (speed) |
| Good Suit | Tunic upgrade (how every NPC reads Gerald) |
| Bluetooth Speaker | Flute/Ocarina (music shifts NPC behaviour) |
| Maintenance Key | Dungeon Big Key / key item |
| NPC memory | New module: `src/keeper/npc_memory.c` — NPCs remember how Gerald treated them |

## Keeper's own files (this foundation)

- `docs/keeper-mapping.md` — zone-by-zone, item-by-item, NPC-by-NPC
  mapping from the design document onto engine systems.
- `src/keeper/npc_memory.h`, `src/keeper/npc_memory.c` — the
  interaction thread: NPC memory. NPCs remember help, respect, bribes,
  threats, and fights, and their dialogue changes accordingly. Wired
  into the build and the save system (TODO steps 2–3): trust is packed
  into the save block and survives reload.
- `src/keeper/keeper_stats.h`, `src/keeper/keeper_stats.c` — Respect
  and Power stats, Keeper item flags (Bike, Burner Phone, Maintenance
  Key), and the save-block layout (magic `0x4B`, Respect/Power,
  NPC blob). Added in TODO step 3.
- `TODO.md` — the exact engine files to modify next, in order.

## What is NOT in this build

- No ROM, no extracted assets, no `zelda3_assets.dat`.
- No reskinned sprites, maps, or dialogue yet — those come after the
  fork, once the engine builds cleanly from a ROM.
- Zones 2–6 and the Below are mapped, not built.
- The web prototype (artifact slug `the-keeper`) is a separate track
  and is untouched by this repo.
