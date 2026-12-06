/* The Keeper: Money / Power / Respect stats and save wiring.
 *
 * Design (from the Keeper design document):
 *  - Money, Power, Respect replace hearts and magic as the game's
 *    primary resource system. Money is the engine rupee count.
 *    Respect and Power are new 0-100 stats; Gerald starts with none
 *    of the three.
 *  - Getting beaten drains Power. Health itself stays internal —
 *    hearts are not the HUD any more.
 *  - NPC trust (src/keeper/npc_memory.c) must survive a reload, or
 *    the whole memory system is a lie.
 *
 * Save layout (see src/variables.h): Respect, Power, a flags byte and
 * the NPC trust blob live in the unused tail of the engine's 0x500
 * byte save block (highest vanilla use is death_var2 at 0xF405, the
 * checksum sits at 0xF4FE). SaveGameFile / CopySaveToWRAM copy the
 * whole block, so Respect and Power persist with no format change.
 * The NPC blob is packed/unpacked by Keeper_StatsOnSave/OnLoad
 * because npc_memory keeps its own RAM array.
 *
 * A magic byte guards first use: a fresh file is zeroed SRAM, and a
 * pre-Keeper save has garbage/zero in the Keeper bytes, so both look
 * "uninitialised" until Keeper_StatsEnsureInitialized() runs.
 * Link_Initialize() calls it, but it is a no-op once the magic byte
 * is set — Link_Initialize also runs on file load and WallMaster
 * death, where trust must survive.
 *
 * This file is new Keeper code (Luke's project).
 */

#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 'K' — marks a save block that already holds Keeper data. */
#define KEEPER_SAVE_MAGIC 0x4B

#define KEEPER_STAT_MIN 0
#define KEEPER_STAT_MAX 100

/* Keeper key items, routed through Link_ReceiveItem. Engine item ids
 * run 0..75 (kReceiveItemGfx has 76 entries), so 0x80+ can never
 * collide with an engine item or index the item tables. */
#define KEEPER_ITEM_BIKE 0x80
#define KEEPER_ITEM_BURNER_PHONE 0x81
#define KEEPER_ITEM_MAINTENANCE_KEY 0x82
#define KEEPER_ITEM_FAKE_ID 0x83
#define KEEPER_ITEM_CAMERA 0x84
#define KEEPER_ITEM_LOCK_PICKS 0x85
#define KEEPER_ITEM_ELEVATOR_CODE 0x86
#define KEEPER_ITEM_GOOD_SUIT 0x87
#define KEEPER_ITEM_BLUETOOTH_SPEAKER 0x88

/* Bits of keeper_flags (src/variables.h) — possession, persisted. */
#define KEEPER_FLAG_HAS_BIKE 0x01
#define KEEPER_FLAG_HAS_BURNER_PHONE 0x02
#define KEEPER_FLAG_HAS_MAINTENANCE_KEY 0x04
/* The Super gave the Maintenance Key hint: Zone 1 (Lobby World) is
 * cleared. Set by the Super interaction in keeper_npc_sprite.c. */
#define KEEPER_FLAG_ZONE1_CLEARED 0x08
/* keeper_flags is full (0x01-0x08 used). The step-5C items live in
 * keeper_flags2 (src/variables.h, 0xF440) — six bits, two spare. */
#define KEEPER_FLAG2_HAS_FAKE_ID 0x01
#define KEEPER_FLAG2_HAS_CAMERA 0x02
#define KEEPER_FLAG2_HAS_LOCK_PICKS 0x04
#define KEEPER_FLAG2_HAS_ELEVATOR_CODE 0x08
#define KEEPER_FLAG2_HAS_GOOD_SUIT 0x10
#define KEEPER_FLAG2_HAS_BLUETOOTH_SPEAKER 0x20

/* Zone 1 win state: Bike in hand, Respect at 50, and the Super's
 * Maintenance Key hint received. */
bool Keeper_Zone1Complete(void);

/* Initialise Keeper defaults (Respect 0, Power 0, no items, neutral
 * NPC trust) if the save magic byte is not set. No-op otherwise, so
 * it is safe to call from Link_Initialize() on every load/death. */
void Keeper_StatsEnsureInitialized(void);

/* Called from CopySaveToWRAM after the save block is copied in:
 * unpack NPC trust if this file has Keeper data, otherwise
 * initialise defaults (fresh file, or a pre-Keeper save). */
void Keeper_StatsOnLoad(void);

/* Called from SaveGameFile before the save block is copied out:
 * pack NPC trust into the block and stamp the magic byte. */
void Keeper_StatsOnSave(void);

/* Clamped 0-100 adjustments. Respect is earned/spent by dialogue and
 * NPC interaction (steps 4-5); Power is drained by taking damage. */
void Keeper_RespectAdd(int delta);
void Keeper_PowerAdd(int delta);

/* Drain Power when Gerald is actually hurt. Damage is in 1/8-heart
 * units (a 1-heart hit is 8): drain is damage/4, at least 1, so a
 * 1-heart hit costs 2 Power and a 4-heart hit costs 8. Clamped at 0. */
void Keeper_PowerDrainOnDamage(uint8_t dmg_eighths);

/* Record a Keeper key item as received. Returns true if `item` is a
 * Keeper item — the caller must then skip the engine's item tables
 * entirely. Returns false for every engine item.
 *
 * Effects (step 5C — every item now does something real in-engine,
 * or is honestly flag-only where no real effect exists; see the
 * per-item notes in Keeper_GiveItem, src/keeper/keeper_stats.c):
 *  - Bike: Pegasus Boots (link_item_boots + dash ability bit).
 *  - Burner Phone: flag only here; the tip-off itself is delivered
 *    by the Numbers Runner (keeper_npc_sprite.c), which is the only
 *    safe place to show a message — Link_ReceiveItem has no sprite
 *    context to talk through.
 *  - Maintenance Key: Big Key bit for the current dungeon
 *    (link_bigkey, same bit dungeon.c checks for big-key doors),
 *    applied on receipt and again on every dungeon entry
 *    (Keeper_ApplyMaintenanceKey, called from Module_PreDungeon),
 *    so a key granted outside a dungeon still works inside one.
 *  - Fake ID: flag only — no gatekeeper NPC exists yet to check it.
 *    Hook point: a gatekeeper sprite at the Commerce Zone entrance
 *    (see keeper_zones.h).
 *  - Camera: dungeon-map bit for the current dungeon
 *    (link_dungeon_map — the engine Map item, 0x33, for this
 *    dungeon). The Working Girls intel bonus is pending: no Working
 *    Girls sprite handler exists yet; the hook is
 *    Keeper_NpcWillShareIntel() in npc_memory.c.
 *  - Lock Picks: +1 small key for the current dungeon
 *    (link_num_keys — the engine small-key count, saved per dungeon
 *    by SaveDungeonKeys). Only inside a dungeon: entering one
 *    overwrites the count from link_keys_earned_per_dungeon.
 *  - Elevator Code: flag only — no dungeon-entrance gate exists yet
 *    to check it. Hook point: Dungeon_LoadEntrance() in
 *    src/dungeon.c for the Muscle-zone entrance (dungeon-74.yaml).
 *  - Good Suit: Blue Mail (link_armor = 1, the engine tunic tier —
 *    real damage reduction via kPlayerDamages[link_armor]) with an
 *    immediate palette reload. Never downgrades Red Mail.
 *  - Bluetooth Speaker: flag + Respect +10 (music shifts how every
 *    NPC reads Gerald — first impressions). A per-NPC calm/hype
 *    behaviour hook is pending in Keeper_NpcSprite(). */
bool Keeper_GiveItem(uint8_t item);

/* Set the current dungeon's Big Key bit if Gerald holds the
 * Maintenance Key. No-op outside a dungeon (cur_palace_index_x2 ==
 * 0xff) or without the flag. Called from Keeper_GiveItem and from
 * Module_PreDungeon on dungeon entry. */
void Keeper_ApplyMaintenanceKey(void);

bool Keeper_HasItemFlag(uint8_t flag);

/* keeper_flags2 (0xF440) possession test — same shape as
 * Keeper_HasItemFlag, for the step-5C items. */
bool Keeper_HasItemFlag2(uint8_t flag);

#ifdef __cplusplus
}
#endif
