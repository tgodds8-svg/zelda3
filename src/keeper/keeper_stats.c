/* The Keeper: Money / Power / Respect stats and save wiring.
 *
 * See keeper_stats.h for the design and the save layout.
 * This file is new Keeper code (Luke's project).
 */

#include "keeper_stats.h"
#include "npc_memory.h"
#include "../zelda_rtl.h"
#include "../variables.h"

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

bool Keeper_GiveItem(uint8_t item) {
  uint8 flag = 0;
  switch (item) {
    case KEEPER_ITEM_BIKE: flag = KEEPER_FLAG_HAS_BIKE; break;
    case KEEPER_ITEM_BURNER_PHONE: flag = KEEPER_FLAG_HAS_BURNER_PHONE; break;
    case KEEPER_ITEM_MAINTENANCE_KEY: flag = KEEPER_FLAG_HAS_MAINTENANCE_KEY; break;
    default:
      return false;
  }
  Keeper_StatsEnsureInitialized();
  keeper_flags |= flag;
  if (item == KEEPER_ITEM_BIKE) {
    /* The Bike IS the Pegasus Boots: it sets link_item_boots (the
     * engine's boots flag, 0xF355) and the dash ability bit
     * (link_ability_flags bit 2, 0xF379) — the same two things the
     * engine sets when Sahasrahla grants the boots (item 0x4b,
     * src/misc.c AncillaAdd_ItemReceipt). Hold [A] to ride fast. */
    link_item_boots = 1;
    link_ability_flags |= 4;
  }
  return true;
}

bool Keeper_HasItemFlag(uint8_t flag) {
  if (keeper_save_magic != KEEPER_SAVE_MAGIC)
    return false;
  return (keeper_flags & flag) != 0;
}
