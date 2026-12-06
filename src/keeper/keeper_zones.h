/* The Keeper: floor zones as dungeons + lieutenant/boss mapping
 * (TODO step 5C).
 *
 * Source: the design document (Floor Zones as Dungeons, Bestiary)
 * via docs/keeper-mapping.md section 1. Read this file before
 * re-mapping a zone: it records the one judgement call the mapping
 * doc leaves open, and which parts are real renames vs. labels.
 *
 * THE JUDGEMENT CALL — "dungeon N" means the Nth dungeon in play
 * order, not the engine palace index. The mapping doc says Zone 1
 * is the "first dungeon" (Hyrule Castle, palace 0) and Zone 2 is
 * "dungeon 2" — so Zone 2 is the second dungeon Gerald enters
 * (Eastern Palace, palace 1), Zone 3 the third (Desert, palace 2),
 * Zone 4 the fourth (Tower of Hera, palace 3), Zone 5 the fifth
 * (Palace of Darkness, palace 4). If the parent meant palace
 * indices instead, every row below shifts by one palace and the
 * yaml names move with it — the table is the single place to flip.
 *
 * ZONE TABLE (zone -> engine dungeon -> yaml entrance files)
 *   Zone 1  Lobby World       Hyrule Castle (palace 0) + room 260
 *           (renamed step 4; this file does not touch it)
 *   Zone 2  Working Floors    Eastern Palace (palace 1)
 *           entrance: assets/dungeon/dungeon-201.yaml
 *           boss room: assets/dungeon/dungeon-200.yaml
 *   Zone 3  Commerce Zone     Desert Palace (palace 2)
 *           entrances: dungeon-131/132/133.yaml (W/C/E),
 *           boss lair: dungeon-99.yaml
 *           boss room: assets/dungeon/dungeon-51.yaml
 *           (dungeon-108.yaml is the Lanmolas REMATCH room —
 *           tag1 "Kill boss again" — not the boss room)
 *   Zone 4  Life Floors       Tower of Hera (palace 3)
 *           entrance: assets/dungeon/dungeon-119.yaml
 *           boss room: NOT positively identified — several rooms
 *           hold a single Moldorm (119, 124, 253, 57) and the
 *           room->palace table lives in the compiled asset blob,
 *           so no Moldorm file is renamed. Do not guess.
 *   Zone 5  The Muscle        Palace of Darkness (palace 4)
 *           entrance: assets/dungeon/dungeon-74.yaml
 *           boss room: assets/dungeon/dungeon-90.yaml
 *   Zone 6  Willie's World    Agahnim's Tower (palace 12)
 *           entrances: dungeon-224.yaml (Hyrule Castle Tower),
 *           dungeon-48.yaml (Agahnim's Sanctum)
 *           boss room: assets/dungeon/dungeon-13.yaml
 *   Below   The Below         Ganon's Tower (palace 11) +
 *           Pyramid Sanctum (Dark World)
 *           entrances: dungeon-12.yaml, dungeon-0.yaml (upper),
 *           dungeon-16.yaml (lower)
 *           boss room: assets/dungeon/dungeon-0.yaml
 *   UNMAPPED (vanilla dungeons with no Keeper zone; untouched):
 *           Swamp Palace (40), Skull Woods (86/87/88/89/103/104),
 *           Thieves' Town (219), Ice Palace (14), Misery Mire
 *           (152), Turtle Rock (35/36/213/214).
 *
 * BOSS TABLE (lieutenant -> existing boss sprite; AI untouched)
 *   The Super     -> Armos Knights, sprite 0x53/0x119, dungeon-200
 *   The Bookie    -> Lanmolas, sprite 0x54, dungeon-51
 *   Silk          -> Moldorm, sprite 0x18 (boss room unverified)
 *   Big Termite   -> Helmasaur King, sprite 0x92, dungeon-90
 *   Willie Green  -> Agahnim, sprite 0x7A, dungeon-13
 *                    (cutscene twin in dungeon-32)
 *   The Candyman  -> Ganon, sprite 0xD6, dungeon-0
 *   (reference only — the other vanilla bosses keep their rooms:
 *   Arrghus 0x8C in dungeon-6, Mothula 0x88 in dungeon-41,
 *   Blind 0xCE in dungeon-172, Kholdstare 0xA2 in dungeon-222,
 *   Vitreous 0xBD in dungeon-144.)
 * Boss mapping is label-level in this step: yaml entrance names
 * (below) + this table. Boss AI is NOT rewritten. A boss-intro
 * message hook is pending: the boss prep functions in
 * src/sprite_main.c (SpritePrep_Agahnim, SpritePrep_HelmasaurKing,
 * SpritePrep_Mothula, SpritePrep_Arrghus, SpritePrep_Trinexx)
 * run once when the boss room loads, which is where a
 * Sprite_ShowMessageUnconditional() intro would go — but that
 * call has not been tested mid-room-load, so it is NOT wired
 * here. It needs its message text first (part B) and a build test.
 *
 * REAL RENAME vs LABEL-ONLY — read this before claiming more:
 *   - The yaml `name:` renames are LABEL-ONLY. Verified by
 *     reading assets/compile_resources.py: the compiler reads
 *     Header/Sprites/Chests/Entrances numeric fields and the
 *     `palace:` theme field, but never the `name:` value — it is
 *     editor metadata (same class as step 4's overworld renames).
 *     The `palace:` field is COMPILED and is NOT touched.
 *   - The boss-room files with no `name:` slot (200, 51, 90, 13,
 *     0) carry a `# Keeper ...` comment at the top instead —
 *     also label-only, and safe: yaml.safe_load ignores comments.
 *   - What IS real gameplay in this step: the item effects in
 *     Keeper_GiveItem and the Numbers game in Keeper_NpcSprite.
 *
 * ITEM HOOK POINTS (for the flag-only items — where the check goes
 * when the gate exists):
 *   - Fake ID: a gatekeeper sprite at the Commerce Zone entrance
 *     must read Keeper_HasItemFlag2(KEEPER_FLAG2_HAS_FAKE_ID).
 *     No such sprite handler exists yet (the Desert Palace
 *     entrance has no Keeper NPC on it).
 *   - Elevator Code: Dungeon_LoadEntrance() in src/dungeon.c must
 *     refuse/redirect the Muscle-zone entrance
 *     (dungeon-74.yaml, entrance for palace 4) without
 *     Keeper_HasItemFlag2(KEEPER_FLAG2_HAS_ELEVATOR_CODE).
 *     No entrance gate exists in the engine to hook yet.
 *   - Camera / Working Girls intel: Keeper_NpcWillShareIntel()
 *     in src/keeper/npc_memory.c already gives the Working Girls
 *     a lower trust threshold (40); the Camera bonus wires in
 *     there once a Working Girls sprite handler exists (none does
 *     — Keeper_NpcSprite only owns Miss Johnson, Kids, Corner
 *     Store Owner, Numbers Runner, Super).
 *   - Bluetooth Speaker calm/hype: Keeper_NpcSprite() is the
 *     hook; no per-NPC behaviour branch exists yet.
 *
 * NEW MESSAGE IDS (merged step 5: part B's dialogue.txt owns
 * ids 397-470; the Numbers game ids below are 471-474, appended
 * at the merge because part B had already used 461-464 for
 * Burner Phone tip-offs (461-463) and the Zone 2 sign (464).
 * Message id = dialogue.txt line number - 1 (the file's first
 * line is id 0; Keeper text occupies ids 397-474).
 *   The [Choose] tag is load-bearing in 471: the engine's
 *   2-choice box (msg 392, the digging game) returns the pick in
 *   choice_in_multiselect_box, 0 = FIRST option. The "bet" option
 *   is FIRST in 471 or the Numbers choice inverts. Options must
 *   be INLINE in the same message, like vanilla msg 392 — a
 *   separate options message does not work (see the Candyman
 *   452/453 note in npc_memory.c: that split needs restructuring
 *   when the Candyman handler is built).
 *   460  Burner Phone tip-off, via the Numbers Runner:
 *        the runner's tip-off line, shown once when Gerald first
 *        talks to him while holding the phone. (Part B's 461-463
 *        are further tip-off lines; the Runner shows 460 only.)
 *   471  Numbers offer (MUST end with a 2-option [Choose]):
 *        stake 10 rupees, first option = place the bet.
 *   472  Numbers win (straight bet hit, 10 -> 100 rupees).
 *   473  Numbers lose (straight bet missed).
 *   474  Numbers broke (fewer than 10 rupees to stake).
 *   475-483  RESERVED for the three pending mini-games, in
 *        dialogue-choice form like the Numbers game:
 *        475-477 cee-lo (offer/win/lose), 478-480 barbershop
 *        cards (offer/win/lose), 481-483 pool (offer/win/lose).
 *        No code uses these yet.
 *   (The old 465-470 "item receipt" reservation is void: part B
 *   used 465-469 for zone signs and 470 for the stash tip.)
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Numbers game stakes (keeper_npc_sprite.c). Straight bet only:
 * one number in ten, 10 rupees down, 100 back on a hit. */
#define KEEPER_NUMBERS_STAKE 10
#define KEEPER_NUMBERS_PAYOUT 100

/* New dialogue ids used by the Numbers game (text: dialogue.txt). */
#define KEEPER_MSG_PHONE_TIPOFF 460
#define KEEPER_MSG_NUMBERS_OFFER 471
#define KEEPER_MSG_NUMBERS_WIN 472
#define KEEPER_MSG_NUMBERS_LOSE 473
#define KEEPER_MSG_NUMBERS_BROKE 474

#ifdef __cplusplus
}
#endif
