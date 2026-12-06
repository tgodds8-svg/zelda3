/* The Keeper: Money / Power / Respect stats and save wiring.
 *
 * See keeper_stats.h for the design and the save layout.
 * This file is new Keeper code (Luke's project).
 */

#include "keeper_stats.h"
#include "npc_memory.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../load_gfx.h"

static int Keeper_ClampStat(int v) {
  if (v < KEEPER_STAT_MIN) return KEEPER_STAT_MIN;
  if (v > KEEPER_STAT_MAX) return KEEPER_STAT_MAX;
  return v;
}

void Keeper_StatsEnsureInitialized(void) {
  if (keeper_save_magic == KEEPER_SAVE_MAGIC)
    return;
  /* Fresh file (zeroed SRAM) or pre-Keeper save: Gerald starts with
   * none — no Money beyond the rupee count, no Power, no Respect —
   * and NPC trust starts at the module defaults (neutral, Pastor
   * hostile, kids friendly). */
  Keeper_NpcInit();
  keeper_respect = 0;
  keeper_power = 0;
  keeper_flags = 0;
  keeper_flags2 = 0;
  keeper_save_magic = KEEPER_SAVE_MAGIC;
}

void Keeper_StatsOnLoad(void) {
  if (keeper_save_magic == KEEPER_SAVE_MAGIC) {
    Keeper_NpcLoad(keeper_npc_blob, Keeper_NpcSaveSize());
    /* Clamp the persisted stats: a hand-edited or pre-Keeper save
     * could hold out-of-range bytes. */
    keeper_respect = (uint8)Keeper_ClampStat(keeper_respect);
    keeper_power = (uint8)Keeper_ClampStat(keeper_power);
  } else {
    Keeper_StatsEnsureInitialized();
  }
}

void Keeper_StatsOnSave(void) {
  Keeper_StatsEnsureInitialized();
  Keeper_NpcSave(keeper_npc_blob);
  keeper_save_magic = KEEPER_SAVE_MAGIC;
}

void Keeper_RespectAdd(int delta) {
  Keeper_StatsEnsureInitialized();
  keeper_respect = (uint8)Keeper_ClampStat((int)keeper_respect + delta);
}

void Keeper_PowerAdd(int delta) {
  Keeper_StatsEnsureInitialized();
  keeper_power = (uint8)Keeper_ClampStat((int)keeper_power + delta);
}

void Keeper_PowerDrainOnDamage(uint8_t dmg_eighths) {
  /* Damage is in 1/8-heart units. Drain is damage/4, at least 1 per
   * hit that lands, so getting beaten down is felt in Power even
   * when the hit itself is small. */
  int drain = dmg_eighths / 4;
  if (drain < 1)
    drain = 1;
  Keeper_PowerAdd(-drain);
}

bool Keeper_Zone1Complete(void) {
  if (keeper_save_magic != KEEPER_SAVE_MAGIC)
    return false;
  return Keeper_HasItemFlag(KEEPER_FLAG_HAS_BIKE) &&
         keeper_respect >= 50 &&
         Keeper_HasItemFlag(KEEPER_FLAG_ZONE1_CLEARED);
}

void Keeper_ApplyMaintenanceKey(void) {
  /* The Big Key bit for the current dungeon: link_bigkey is a
   * per-dungeon bitfield (0xF366), bit 0x8000 >> (palace >> 1) —
   * the exact bit src/dungeon.c checks for big-key doors
   * (Dungeon_ProcessTorchesAndDoors) and big-key chests
   * (OpenChestForItem), via kUpperBitmasks[cur_palace_index_x2
   * >> 1]. cur_palace_index_x2 is 0xff outside a dungeon, where
   * there is no door to open. */
  if (keeper_save_magic != KEEPER_SAVE_MAGIC)
    return;
  if (!(keeper_flags & KEEPER_FLAG_HAS_MAINTENANCE_KEY))
    return;
  if (BYTE(cur_palace_index_x2) == 0xff)
    return;
  link_bigkey |= kUpperBitmasks[BYTE(cur_palace_index_x2) >> 1];
}

bool Keeper_GiveItem(uint8_t item) {
  uint8 flag = 0;
  uint8 flag2 = 0;
  switch (item) {
    case KEEPER_ITEM_BIKE: flag = KEEPER_FLAG_HAS_BIKE; break;
    case KEEPER_ITEM_BURNER_PHONE: flag = KEEPER_FLAG_HAS_BURNER_PHONE; break;
    case KEEPER_ITEM_MAINTENANCE_KEY: flag = KEEPER_FLAG_HAS_MAINTENANCE_KEY; break;
    case KEEPER_ITEM_FAKE_ID: flag2 = KEEPER_FLAG2_HAS_FAKE_ID; break;
    case KEEPER_ITEM_CAMERA: flag2 = KEEPER_FLAG2_HAS_CAMERA; break;
    case KEEPER_ITEM_LOCK_PICKS: flag2 = KEEPER_FLAG2_HAS_LOCK_PICKS; break;
    case KEEPER_ITEM_ELEVATOR_CODE: flag2 = KEEPER_FLAG2_HAS_ELEVATOR_CODE; break;
    case KEEPER_ITEM_GOOD_SUIT: flag2 = KEEPER_FLAG2_HAS_GOOD_SUIT; break;
    case KEEPER_ITEM_BLUETOOTH_SPEAKER: flag2 = KEEPER_FLAG2_HAS_BLUETOOTH_SPEAKER; break;
    default:
      return false;
  }
  Keeper_StatsEnsureInitialized();
  keeper_flags |= flag;
  keeper_flags2 |= flag2;
  switch (item) {
    case KEEPER_ITEM_BIKE:
      /* The Bike IS the Pegasus Boots: it sets link_item_boots (the
       * engine's boots flag, 0xF355) and the dash ability bit
       * (link_ability_flags bit 2, 0xF379) — the same two things the
       * engine sets when Sahasrahla grants the boots (item 0x4b,
       * src/misc.c AncillaAdd_ItemReceipt). Hold [A] to ride fast. */
      link_item_boots = 1;
      link_ability_flags |= 4;
      break;
    case KEEPER_ITEM_BURNER_PHONE:
      /* Flag only here. The tip-off is delivered by the Numbers
       * Runner on the next talk (keeper_npc_sprite.c) — see
       * keeper_stats.h. Showing a message from Link_ReceiveItem
       * would need a sprite context it does not have. */
      break;
    case KEEPER_ITEM_MAINTENANCE_KEY:
      /* Big Key for the current dungeon, if Gerald is in one.
       * Module_PreDungeon applies it again on every dungeon entry,
       * so a key granted outside a dungeon still opens big-key
       * doors and chests once Gerald goes in. DESIGN NOTE: this
       * makes the Maintenance Key a universal big key — every
       * dungeon's big-key doors open while Gerald holds it. If
       * that is too strong, drop the Module_PreDungeon call and
       * grant 0x82 inside each dungeon instead. */
      Keeper_ApplyMaintenanceKey();
      break;
    case KEEPER_ITEM_FAKE_ID:
      /* Flag only: no gatekeeper NPC exists yet to check it. The
       * hook is a gatekeeper sprite at the Commerce Zone entrance
       * (keeper_zones.h); it reads
       * Keeper_HasItemFlag2(KEEPER_FLAG2_HAS_FAKE_ID). */
      break;
    case KEEPER_ITEM_CAMERA:
      /* The dungeon-map equivalent: set the Map bit for the current
       * dungeon (link_dungeon_map, 0xF368 — the engine Map item,
       * 0x33, sets this same bit per dungeon in
       * AncillaAdd_ItemReceipt). Outside a dungeon there is no map
       * to reveal; the flag still records possession. */
      if (BYTE(cur_palace_index_x2) != 0xff)
        link_dungeon_map |= kUpperBitmasks[BYTE(cur_palace_index_x2) >> 1];
      break;
    case KEEPER_ITEM_LOCK_PICKS:
      /* The honest engine equivalent of opening a locked door: one
       * more small key for the current dungeon. The count is saved
       * per dungeon by SaveDungeonKeys on exit, so it persists.
       * Only inside a dungeon: Module_PreDungeon overwrites
       * link_num_keys from link_keys_earned_per_dungeon on entry,
       * so an overworld grant would be lost. */
      if (BYTE(cur_palace_index_x2) != 0xff)
        link_num_keys += 1;
      break;
    case KEEPER_ITEM_ELEVATOR_CODE:
      /* Flag only: no dungeon-entrance gate exists yet to check it.
       * The hook is Dungeon_LoadEntrance() in src/dungeon.c for the
       * Muscle-zone entrance (dungeon-74.yaml, keeper_zones.h). */
      break;
    case KEEPER_ITEM_GOOD_SUIT:
      /* The tunic upgrade: Blue Mail (link_armor = 1, 0xF35B).
       * link_armor indexes kPlayerDamages, so this is real damage
       * reduction, and hud.c already draws the armour icon when
       * link_armor != 0. Never downgrades Red Mail (2). The
       * palette reload only writes RAM palette buffers and flags
       * the NMI copy (LoadGearPalettes, src/load_gfx.c) — the same
       * class of call vanilla makes during item receipt
       * (Palette_Load_Shield in AncillaAdd_ItemReceipt). */
      if (link_armor < 1) {
        link_armor = 1;
        LoadGearPalettes(link_sword_type, link_shield_type, link_armor);
      }
      break;
    case KEEPER_ITEM_BLUETOOTH_SPEAKER:
      /* Flag + Respect: music shifts how every NPC in the building
       * reads Gerald the moment he has it — first impressions, the
       * Good Suit's social half, via the stat the whole game runs
       * on. A per-NPC calm/hype behaviour hook is still pending in
       * Keeper_NpcSprite() (keeper_zones.h). */
      Keeper_RespectAdd(10);
      break;
    default:
      break;
  }
  return true;
}

bool Keeper_HasItemFlag(uint8_t flag) {
  if (keeper_save_magic != KEEPER_SAVE_MAGIC)
    return false;
  return (keeper_flags & flag) != 0;
}

bool Keeper_HasItemFlag2(uint8_t flag) {
  if (keeper_save_magic != KEEPER_SAVE_MAGIC)
    return false;
  return (keeper_flags2 & flag) != 0;
}
