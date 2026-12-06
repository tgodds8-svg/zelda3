/* Keeper NPC memory — the interaction thread.
 *
 * The building watches. How Gerald treats someone on floor 17 affects
 * what the kids in the lobby tell him tomorrow. This module is the
 * memory: every named NPC keeps a trust score and a short history of
 * how Gerald treated them, and dialogue picks its lines from that
 * history instead of from a fixed script.
 *
 * Design (from the Keeper design document):
 *  - Trust is earned, never bought outright. Respect opens doors money
 *    cannot; disrespect closes them.
 *  - Nobody is purely an enemy. Almost everyone can become an ally, an
 *    informant, or a neutral party depending on Gerald's Money, Power,
 *    and Respect.
 *  - The Candyman's whole formula is broken loyalty. Gerald's genuine,
 *    freely given loyalty is the one thing it has no answer for — so
 *    loyalty has to be a real, tracked quantity, not flavour text.
 *
 * Engine hook-up (save/load wired in TODO step 3; dialogue/sprite
 * hooks still pending):
 *  - Dialogue lines live in the engine messaging system
 *    (src/messaging.c: RenderText / Text_GenerateMessagePointers).
 *    This module returns a *message id*; the engine renders it.
 *  - NPCs themselves are engine sprites (src/sprite.c,
 *    src/sprite_main.c). The sprite's interact handler calls
 *    Keeper_NpcInteract() and branches on the returned disposition.
 *  - Persistence is wired: Keeper_StatsOnSave/OnLoad
 *    (src/keeper/keeper_stats.c) pack/unpack trust into the save
 *    block from SaveGameFile / CopySaveToWRAM, so trust survives
 *    reload, death, and WallMaster grabs.
 *
 * This file is new Keeper code (Luke's project). It does not modify any
 * engine file and does not depend on ROM data.
 */

#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* NPCs who remember Gerald. Keep this list in sync with
 * docs/keeper-mapping.md section 2. */
typedef enum KeeperNpcId {
  KEEPER_NPC_KIDS_ON_BIKES = 0,   /* lobby world's nervous system */
  KEEPER_NPC_MISS_JOHNSON,        /* 4th floor, remembers the old name */
  KEEPER_NPC_WORKING_GIRLS,       /* best intelligence in the building */
  KEEPER_NPC_CORNER_STORE_OWNER,  /* seen everything, says almost nothing */
  KEEPER_NPC_NUMBERS_RUNNER,      /* fixed daily route, hard to catch */
  KEEPER_NPC_SUPER,               /* floors 6-10, holds the Maintenance Key */
  KEEPER_NPC_BOOKIE,              /* floors 11-15, commerce zone */
  KEEPER_NPC_SILK,                /* floors 16-20, life floors */
  KEEPER_NPC_BIG_TERMITE,         /* floors 21-25, Willie's muscle */
  KEEPER_NPC_PASTOR,              /* 3rd floor church, launders money */
  KEEPER_NPC_PAWN_SHOP_OWNER,    /* fence, loan shark, has memory */
  KEEPER_NPC_WILLIE_GREEN,        /* floors 26-30, Agahnim: bluster, not legend */
  KEEPER_NPC_CANDYMAN,           /* the Below, Ganon: sixty years of grief */
  KEEPER_NPC_COUNT
} KeeperNpcId;

/* How Gerald just treated someone. One interaction, one record. */
typedef enum KeeperInteraction {
  KEEPER_ACT_HELPED = 0,      /* helped without being asked */
  KEEPER_ACT_RESPECTED,       /* treated with genuine respect */
  KEEPER_ACT_BRIBED,          /* paid for help — works, costs Money, earns less */
  KEEPER_ACT_THREATENED,      /* intimidation — works once, costs Respect */
  KEEPER_ACT_FOUGHT,          /* combat — the least efficient path */
  KEEPER_ACT_RAN,             /* ran when he should have stayed */
  KEEPER_ACT_IGNORED,         /* walked past someone who needed him */
  KEEPER_ACT_DISRESPECTED     /* disrespected the wrong person */
} KeeperInteraction;

/* What an NPC is willing to do for Gerald right now. Dialogue and
 * shop/door logic branch on this, not on a single flag. */
typedef enum KeeperDisposition {
  KEEPER_DISP_HOSTILE = 0,    /* will work against Gerald (Pastor default) */
  KEEPER_DISP_WARY,           /* neutral, watching — default for strangers */
  KEEPER_DISP_FRIENDLY,       /* will help, share information */
  KEEPER_DISP_LOYAL           /* will stick their neck out — rare, earned */
} KeeperDisposition;

/* Trust is 0-100 per NPC. 50 is neutral ground. */
#define KEEPER_TRUST_NEUTRAL 50
#define KEEPER_TRUST_MIN 0
#define KEEPER_TRUST_MAX 100

/* One NPC's memory. Deliberately small: this has to fit in the engine
 * save block later (see Keeper_NpcSaveSize). */
typedef struct KeeperNpcMemory {
  uint8_t trust;          /* 0-100 */
  uint8_t helped_count;   /* times Gerald helped them */
  uint8_t betrayed_count; /* times Gerald threatened / fought / disrespected them */
  uint8_t flags;          /* bit 0: owes Gerald; bit 1: warned Willie about him;
                             bit 2: gave their key item / information already */
} KeeperNpcMemory;

#define KEEPER_FLAG_OWES_GERALD   0x01
#define KEEPER_FLAG_WARNED_WILLIE 0x02
#define KEEPER_FLAG_GAVE_KEY_ITEM 0x04

void Keeper_NpcInit(void);

/* Record one interaction. Applies the trust delta, updates counters,
 * and returns the NPC's new disposition. Deltas are the design's
 * numbers, not the engine's: helping is worth more than bribing,
 * threatening spends Respect the player can feel. */
KeeperDisposition Keeper_NpcRecord(KeeperNpcId npc, KeeperInteraction act);

uint8_t Keeper_NpcTrust(KeeperNpcId npc);
KeeperDisposition Keeper_NpcDisposition(KeeperNpcId npc);

/* Per-NPC memory flags beyond trust. KEEPER_FLAG_GREETED (0x08) means
 * Gerald has already had the first talk with this NPC and taken the
 * Respect it earns — talking again must not pay Respect twice.
 * KEEPER_FLAG_GAVE_KEY_ITEM (0x04, see below) means the NPC already
 * gave their key item / information. Both persist in the save blob.
 * KEEPER_FLAG_TIPOFF_SHARED (0x10, step 5C) means the Numbers Runner
 * has already delivered the Burner Phone tip-off (message 460) —
 * it is a once-per-save tip, not a repeatable line. Bits 0x20/0x40/
 * 0x80 of the flags byte are still spare. */
#define KEEPER_FLAG_GREETED 0x08
#define KEEPER_FLAG_TIPOFF_SHARED 0x10
bool Keeper_NpcHasFlag(KeeperNpcId npc, uint8_t flag);
void Keeper_NpcSetFlag(KeeperNpcId npc, uint8_t flag);

/* Message-id selection: given the NPC and what Gerald wants, pick the
 * dialogue variant. The engine renders the returned id via RenderText.
 * Keeper dialogue text lives in assets/dialogue.txt (lines 398-475,
 * message ids 397-474), compiled into zelda3_assets.dat.
 */
#define KEEPER_MSG_NONE 0
uint16_t Keeper_NpcGreetingMsg(KeeperNpcId npc);
uint16_t Keeper_NpcHintMsg(KeeperNpcId npc);
uint16_t Keeper_NpcRefusalMsg(KeeperNpcId npc);

/* Gating helpers — the rules the design document states as facts. */
bool Keeper_NpcWillShareIntel(KeeperNpcId npc);   /* Friendly+; working girls share at lower trust */
bool Keeper_NpcWillHoldItem(KeeperNpcId npc);     /* pawn shop owner holds items for Gerald */
bool Keeper_NpcWillFlip(KeeperNpcId npc);         /* Super / Big Termite can be flipped at high trust */
bool Keeper_NpcHasWarnedWillie(KeeperNpcId npc);  /* betrayed NPCs feed Willie; drives Act Two */

/* Save/load: trust must survive a reload or the whole system is a lie.
 * Size is KEEPER_NPC_COUNT * sizeof(KeeperNpcMemory). The caller owns
 * the buffer; these only pack/unpack it. Wiring into SaveGameFile /
 * CopySaveToWRAM is done by Keeper_StatsOnSave/OnLoad
 * (src/keeper/keeper_stats.c, TODO step 3). */
uint32_t Keeper_NpcSaveSize(void);
void Keeper_NpcSave(uint8_t *out);
void Keeper_NpcLoad(const uint8_t *in, uint32_t len);

#ifdef __cplusplus
}
#endif
