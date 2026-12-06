# Keeper → Zelda3 mapping

Source of truth for the design: Luke's game design document
(`The_Keeper___Game_Design_Document-1_2_4bmf.pdf`, Dec 4, 2026 — kept
OUT of this repo; this file summarises it, it does not reproduce it).
Engine anchor points are the file paths found by read-only inspection
of snesrev/zelda3 at master commit `45a149d`.

## 1. The world

Lakeview Keep Community Homes — 30 stories, ~10,000 residents, built
late 1960s, funding cut, the lake paved into a parking lot. The lit
letters left on the sign read THE KEEPER. The building is the whole
world; the city outside forgot it.

| Keeper zone | Floors | Engine home |
|---|---|---|
| The Lobby World — public face, market, hustle, controlled chaos | 1–5 | Light World overworld, first dungeon (`src/overworld.c`, `src/dungeon.c`) |
| The Working Floors — families, the building's heart; run by the Super | 6–10 | Overworld village + dungeon 2 |
| The Commerce Zone — numbers, pawn floor, barbershop; run by the Bookie | 11–15 | Dungeon 3 (shops = engine shop sprites, `src/sprite_main.c`) |
| The Life Floors — parties, music, danger with a smile; run by Silk | 16–20 | Dungeon 4 |
| The Muscle — Willie's enforcers, armed, territorial; run by Big Termite | 21–25 | Dungeon 5 |
| Willie's World — penthouse operation, mythic, untouchable | 26–30 | Final dungeon; Agahnim's Tower equivalent |
| The Below — basement, nobody talks about it, final dungeon under the final dungeon | below 1 | Dark World (`src/overworld.c` world toggle) — the Candyman's realm |

Each zone is a Zelda dungeon: a gatekeeper, a ruling logic, a key item
or relationship that unlocks the next level, a lieutenant encounter at
its peak. Gerald cannot brute-force any zone — he has to understand it
first. Day/night cycle changes who is out and what is dangerous
(engine: overlord / overworld time handling in `src/overlord.c`).

## 2. People

| Keeper | Engine role | Notes |
|---|---|---|
| Gerald ("Little Mac") | Link (`src/player.c`: `Link_Main`, `Link_ReceiveItem`) | Humble, loyal, oblivious. Heroism is accidental. The Deebo layer: not soft — goes there when he has to, quietly, then back to Gerald. |
| Willie Green | Agahnim | Dolemite + Chauncey + Mitch Green + Deebo + Ganon DNA. A buster in a bluster — never truly tested, terrified of being found out. Beaten by becoming irrelevant, not by a legendary boss fight. |
| The Candyman | Ganon | Not a person: sixty years of grief, broken promises, abandoned hope given form. Willie *serves* it. The final test cannot be fought, bribed, or run from — Gerald answers *Am I my brother's keeper?* |
| The Super (floors 6–10) | Village elder / informant NPC | Knows everything, tells Willie most of it. Not evil, tired and compromised. Can be flipped. Holds the Maintenance Key. |
| The Bookie (11–15) | Shopkeeper / dungeon boss | Meticulous, hates disorder, respects Gerald before he can explain why. |
| Silk (16–20) | Dungeon boss | Smooth, dangerous, charming. Most competent in Willie's operation; most likely to survive. Most alternative resolutions — almost nothing here has to end in a fight. |
| Big Termite (21–25) | Dungeon boss | Willie's muscle. Big, loyal, not cruel by nature. Following orders he doesn't fully believe in. Can be defeated, flipped, or walked past on enough Power. |
| Miss Johnson (4th floor) | Key NPC / guide | Remembers what the building was called. Gerald's most important ally; doesn't realise it. |
| The Working Girls | Intelligence network NPCs | Best intelligence in the building. Gerald's respect for them becomes a core advantage. |
| Corner Store Owner | Shopkeeper NPC | Has seen everything, says almost nothing, neutral forever. |
| Kids on Bikes | Guide / messenger NPCs | The lobby world's nervous system. Won over with almost nothing. |
| Numbers Runner | Moving NPC / mini-game gateway | Fixed daily route; intercept to bet or to learn where he's been. |
| The Pastor (3rd floor church) | Antagonist NPC | Launders Willie's money through the church. Not violent; influence is the weapon. |
| Corner Boys | Soldier/guard sprites (`src/sprite.c`, `src/sprite_main.c`) | Willie's lowest rung. More bark than bite — intimidate, bribe, or befriend. |
| Crackheads | Erratic enemy sprites | Unpredictable, can swarm. The one Gerald helped yesterday knows where Willie keeps his stash. |
| Stray Dogs | Animal sprites | Territorial near the loading dock. |
| Dealers / Enforcers / Dirty Cops | Mini-boss sprites | Territorial, armed, on Willie's payroll. The ones Gerald actually has to fight. |

NPCs have memory — the building watches. How Gerald treats the working
girls on floor 17 affects what the kids in the lobby tell him tomorrow.
Implemented in `src/keeper/npc_memory.c` (new module, this foundation).

## 3. Stats — Money / Power / Respect

These three replace Zelda's hearts and magic meter as the primary
resource system. Displayed simply: three bars the player can feel, no
complex numbers, no levelling trees.

| Stat | Opens | Lost by | Engine anchor |
|---|---|---|---|
| Money | Pawn shop, information, entry fees, bribes | Gambling, getting robbed, bad deals | Rupees — engine rupee variable (`src/variables.h`, HUD in `src/hud.c`) |
| Power | Restricted floors, NPC cooperation, confrontations | Losing fights, public embarrassment, Willie's moves | Sword level / attack progression + heart containers (`src/player.c`, `src/hud.c`) |
| Respect | Best intelligence, ally loyalty, doors money can't open | Disrespecting the wrong people, being seen as soft, running when he should have stayed | **NEW variable** — add to `src/variables.h`, draw in `src/hud.c`, persist in save (`src/messaging.c`: `SaveGameFile`) |

The three are in constant tension: Money sometimes costs Respect,
Power sometimes costs Money. Willie holds all three in perfect corrupt
balance — that is why he is untouchable. Gerald starts with none.

Health still exists underneath (Gerald can be hurt and beaten — getting
beaten down drains Power), but hearts are not the HUD. The HUD work is:
`src/hud.c` — `Hud_UpdateHud`, `Hud_RefillHealth`, `Hud_RefillMagicPower`
(magic goes away; its refill path becomes Respect), `Hud_DrawProgressIcons`.

## 4. Items — Zelda logic, pawn-shop skin

Find or earn an item, the world opens up. No stat sheets, no upgrade
trees. Just a thing in Gerald's hand and new possibilities. The pawn
shop is the armory; the owner has memory (see `npc_memory.c`).

| Keeper item | Where | Opens | Engine item |
|---|---|---|---|
| Bike | Found / earned early | Faster movement, escape routes, new exterior areas | Pegasus Boots (`Link_PerformDash`, `src/player.c`) |
| Burner Phone | Pawn shop | NPCs contact Gerald; new quest lines; real-time tip-offs | New item — tip-offs delivered through the messaging system (`src/messaging.c`: `RenderText`) |
| Maintenance Key | The Super, earned trust | Utility corridors, back staircases, bypass floors | Dungeon Big Key / key item (`Link_ReceiveItem`) |
| Fake ID | Bookie's floor, costs Money | Spots that carded before | New key item — door check in `src/dungeon.c` |
| Camera | Pawn shop | Evidence — the dungeon-map equivalent | Map item (`src/messaging.c`: dungeon map) |
| Lock Picks | Pawn shop, limited supply | Locked doors; skeleton-key logic | Small Keys |
| A Phone Number | Earned through relationships | Call it: a door opens, an ally appears, information arrives | Flute-style call (`src/player.c`: `LinkItem_ShovelAndFlute`) |
| A Name to Drop | Story progression | Verbal key — say the right name, floors open | Dialogue-gated door (messaging system) |
| Elevator Code | Stolen or traded | Floors otherwise unreachable | Warp / dungeon entrance (`src/overworld.c`) |
| A Good Suit | Pawn shop, expensive | The tunic upgrade — every NPC reads Gerald differently | Tunic upgrade (Green → Blue → Red mail, `src/player.c` / `src/load_gfx.c`) |
| Bluetooth Speaker | Found | Music shifts NPC behaviour — calms or hypes | Flute / Ocarina (`LinkItem_ShovelAndFlute`) |

Loadout (bought at the pawn shop with Money): better shoes (speed/
stealth), decent jacket (defence + first impressions), chain (early
weapon), brass knuckles (combat upgrade), knife (mid-game), heavier
options late (story-gated). Engine: sword tiers and item slots in
`src/player.c` (`LinkItem_*`), inventory boxes in `src/hud.c`.

Pawn-shop economy: sell, hock and buy back (buyback price is never the
sale price), unique time-limited items disappear to other buyers, the
owner holds items for Gerald if the relationship is good.

## 5. Combat and encounters

Simple, grounded, readable. No combos, no floating damage numbers, no
skill trees. Punch / dodge is the core loop; timing matters; enemy
patterns are readable. Environmental: trash cans, doors, stairwells,
furniture (`src/player.c`: lift/carry/throw — `Link_APress_LiftCarryThrow`).
Talk your way out — always legitimate, sometimes the only smart one.
Run — always available, never shameful. The Deebo moment: when Gerald
actually goes there, it is quiet, efficient, over fast, and the city
remembers (Respect shift via `npc_memory.c`).

**Key design principle:** every encounter has an alternative resolution.
Combat is always the least efficient path — until it isn't.

## 6. Mini-games — native, not bolted on

Every one generates information and story; Gerald is never just
gambling, he is inside the building's nervous system.

- **The Numbers** — the runner's fixed daily route; bet straight or
  box it; early game pure luck, mid-game patterns emerge, late game
  Gerald can rig it once his Power on the Commerce Zone is high enough.
  Primary income when broke.
- **Cee-lo (dice on the corner)** — fast, social; winning too much off
  the wrong person is dangerous; earns/loses Respect by how Gerald
  handles winning and losing.
- **Cards in the barbershop** — neutral ground, nobody gets jumped
  there; information flows that Gerald cannot get anywhere else.
- **Pool at the rec center** — hustling earns Respect, not just Money;
  one of the few spaces Willie doesn't fully control.
- Engine home for all of these: new mini-game states driven through
  `src/overlord.c` / `src/messaging.c` dialogue choices; no engine
  mini-game system exists to reuse — they are new code, not reskins.

## 7. Story arc (structure only)

- **Act One (floors 1–10):** Gerald arrives for small reasons, helps
  people without being asked, first item, first zone opened. The Puddle
  Board Moment: he steps on a board perfectly without looking; a dozen
  people file it away; he keeps walking.
- **Act Two (11–20):** Inside Willie's operation. Alliances form.
  Willie notices: *"That boy ain't lucky. Lucky runs out."* He works
  against Gerald through the building's systems — grievance,
  manipulation, turning allies sideways. Gerald loses Money, Respect,
  Power.
- **Act Three — The Mud (midpoint):** Willie dismantles Gerald
  methodically and publicly. Zero — broke, disrespected, alone, beaten.
  He earns it all back from nothing, starting at Floor 1. The kids on
  bikes come back first, then Miss Johnson, then the working girls.
- **Act Four — The Reckoning (21–30):** Big Termite is not what anyone
  expected. Silk makes a choice. The Super finally picks a side.
  Floor 26: Willie, stripped of bluster, is simply small. Gerald
  doesn't destroy him — he finishes what he came to do. Then the
  floor starts to hum.
- **The Basement — The Candyman:** Willie is Agahnim; the Candyman is
  Ganon. Willie was never running anything — he was the face the
  darkness wore because it was convenient. The final test: answer *Am
  I my brother's keeper?* with everything Gerald has become. Gerald
  walks back up alone and tells no one what was down there.

## 8. What the engine gives us for free vs. what is new

Free from zelda3: top-down movement and collision (`src/player.c`,
`src/tile_detect.c`), overworld/dungeon loading (`src/overworld.c`,
`src/dungeon.c`), sprite system (`src/sprite.c`), dialogue rendering
(`src/messaging.c`), save system (`SaveGameFile`), HUD framework
(`src/hud.c`), item receive flow (`Link_ReceiveItem`), widescreen /
shaders / MSU-1 audio, snapshot/replay verification.

New for Keeper: Money/Power/Respect stats and HUD, NPC memory
(`src/keeper/npc_memory.c`), all maps (Lakeview Keep replaces Hyrule —
maps come from the ROM's extracted data, so new maps mean new map data
via `assets/` tooling, not just new code), all sprites (Gerald,
Willie, Candyman, residents — new sprite sheets via
`assets/sprite_sheets.py`), all dialogue text (extracted text data via
`assets/text_compression.py`), the mini-games, the day/night cycle
tuning, and the basement as a Dark World reskin.

The honest scale: reskinning the engine is the easy part; Lakeview
Keep's maps, sprites, and dialogue are the bulk of the work, and they
are data work driven by the `assets/` Python tooling, not C.
