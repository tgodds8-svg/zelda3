/* Keeper NPC memory — the interaction thread.
 *
 * See npc_memory.h for the design. This file is new Keeper code; it
 * includes only the C standard library and its own header, so it
 * compiles standalone and does not touch any engine file.
 *
 * Trust deltas (design numbers — tune by playtesting, not by guessing):
 *  - Helped without being asked: +12. This is the core loop. Gerald
 *    helps people without being asked, and the building notices.
 *  - Genuine respect: +8. Costs nothing, earns the most per unit of
 *    effort over a whole playthrough.
 *  - Bribed: +4, and costs Money. Works, but it is a transaction —
 *    it never reaches LOYAL on its own.
 *  - Threatened: -10, and spends Respect. Works once; the NPC
 *    remembers being threatened and may warn Willie.
 *  - Fought: -15. Combat is the least efficient path, and the building
 *    keeps score.
 *  - Ran when he should have stayed: -8.
 *  - Ignored someone who needed him: -4.
 *  - Disrespected the wrong person: -12.
 *
 * Disposition bands: <25 hostile, 25-49 wary, 50-79 friendly,
 * 80+ loyal. Loyalty cannot be bought: bribes cap at 79 unless the
 * NPC has also been helped at least once.
 */

#include "npc_memory.h"
#include <string.h>

static KeeperNpcMemory g_keeper_npc[KEEPER_NPC_COUNT];
static bool g_keeper_npc_ready = false;

static int Keeper_ClampTrust(int v) {
  if (v < KEEPER_TRUST_MIN) return KEEPER_TRUST_MIN;
  if (v > KEEPER_TRUST_MAX) return KEEPER_TRUST_MAX;
  return v;
}

void Keeper_NpcInit(void) {
  memset(g_keeper_npc, 0, sizeof(g_keeper_npc));
  for (int i = 0; i < KEEPER_NPC_COUNT; i++) {
    g_keeper_npc[i].trust = KEEPER_TRUST_NEUTRAL;
  }
  /* The Pastor launders Willie's money. He starts hostile and stays
   * that way — influence, not violence, is his weapon. */
  g_keeper_npc[KEEPER_NPC_PASTOR].trust = 10;
  /* Willie starts hostile too: he has never been truly tested, and
   * bluster is all he has until Gerald takes it apart. */
  g_keeper_npc[KEEPER_NPC_WILLIE_GREEN].trust = 10;
  /* The Candyman is not a person and cannot be won over — trust 0.
   * The only thing it answers to is the answer to its question. */
  g_keeper_npc[KEEPER_NPC_CANDYMAN].trust = 0;
  /* The kids on bikes are won over with almost nothing. */
  g_keeper_npc[KEEPER_NPC_KIDS_ON_BIKES].trust = 60;
  g_keeper_npc_ready = true;
}

static KeeperDisposition Keeper_DispositionFromTrust(uint8_t trust) {
  if (trust < 25) return KEEPER_DISP_HOSTILE;
  if (trust < KEEPER_TRUST_NEUTRAL) return KEEPER_DISP_WARY;
  if (trust < 80) return KEEPER_DISP_FRIENDLY;
  return KEEPER_DISP_LOYAL;
}

KeeperDisposition Keeper_NpcRecord(KeeperNpcId npc, KeeperInteraction act) {
  KeeperNpcMemory *m;
  int delta = 0;

  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return KEEPER_DISP_WARY;
  m = &g_keeper_npc[npc];

  switch (act) {
    case KEEPER_ACT_HELPED:
      delta = 12;
      m->helped_count++;
      break;
    case KEEPER_ACT_RESPECTED:
      delta = 8;
      break;
    case KEEPER_ACT_BRIBED:
      delta = 4;
      break;
    case KEEPER_ACT_THREATENED:
      delta = -10;
      m->betrayed_count++;
      m->flags |= KEEPER_FLAG_WARNED_WILLIE;
      break;
    case KEEPER_ACT_FOUGHT:
      delta = -15;
      m->betrayed_count++;
      m->flags |= KEEPER_FLAG_WARNED_WILLIE;
      break;
    case KEEPER_ACT_RAN:
      delta = -8;
      break;
    case KEEPER_ACT_IGNORED:
      delta = -4;
      break;
    case KEEPER_ACT_DISRESPECTED:
      delta = -12;
      m->betrayed_count++;
      break;
    default:
      break;
  }

  /* Loyalty cannot be bought: bribes alone cap trust at 79 unless
   * Gerald has also helped this NPC at least once. */
  m->trust = (uint8_t)Keeper_ClampTrust((int)m->trust + delta);
  if (act == KEEPER_ACT_BRIBED && m->helped_count == 0 && m->trust > 79)
    m->trust = 79;

  /* Helping someone who owes Gerald clears the debt — they pay it
   * forward instead of paying him back. */
  if (act == KEEPER_ACT_HELPED && (m->flags & KEEPER_FLAG_OWES_GERALD))
    m->flags &= (uint8_t)~KEEPER_FLAG_OWES_GERALD;

  return Keeper_DispositionFromTrust(m->trust);
}

uint8_t Keeper_NpcTrust(KeeperNpcId npc) {
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return KEEPER_TRUST_NEUTRAL;
  return g_keeper_npc[npc].trust;
}

KeeperDisposition Keeper_NpcDisposition(KeeperNpcId npc) {
  return Keeper_DispositionFromTrust(Keeper_NpcTrust(npc));
}

bool Keeper_NpcHasFlag(KeeperNpcId npc, uint8_t flag) {
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return false;
  return (g_keeper_npc[npc].flags & flag) != 0;
}

void Keeper_NpcSetFlag(KeeperNpcId npc, uint8_t flag) {
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return;
  g_keeper_npc[npc].flags |= flag;
}

/* Keeper dialogue text: assets/dialogue.txt lines 398-471, i.e.
 * message ids 397-470 (message id = line number - 1). */
uint16_t Keeper_NpcGreetingMsg(KeeperNpcId npc) {
  switch (npc) {
    case KEEPER_NPC_MISS_JOHNSON: return 397;
    case KEEPER_NPC_KIDS_ON_BIKES: return 399;
    case KEEPER_NPC_CORNER_STORE_OWNER: return 402;
    case KEEPER_NPC_NUMBERS_RUNNER: return 404;
    case KEEPER_NPC_SUPER: return 405; /* refusal until Respect 50 */
    case KEEPER_NPC_WORKING_GIRLS: return 423;
    case KEEPER_NPC_BOOKIE: return 428;
    case KEEPER_NPC_SILK: return 433;
    case KEEPER_NPC_BIG_TERMITE: return 438;
    case KEEPER_NPC_WILLIE_GREEN: return 443;
    case KEEPER_NPC_PASTOR: return 448;
    case KEEPER_NPC_CANDYMAN: return 451;
    case KEEPER_NPC_PAWN_SHOP_OWNER: return 456;
    default: return KEEPER_MSG_NONE;
  }
}

uint16_t Keeper_NpcHintMsg(KeeperNpcId npc) {
  switch (npc) {
    case KEEPER_NPC_MISS_JOHNSON: return 398;
    case KEEPER_NPC_KIDS_ON_BIKES: return 401;
    case KEEPER_NPC_CORNER_STORE_OWNER: return 403;
    case KEEPER_NPC_NUMBERS_RUNNER: return 404;
    case KEEPER_NPC_SUPER: return 406; /* Maintenance Key hint */
    case KEEPER_NPC_WORKING_GIRLS: return 424;
    case KEEPER_NPC_BOOKIE: return 429;
    case KEEPER_NPC_SILK: return 435;
    case KEEPER_NPC_BIG_TERMITE: return 439;
    case KEEPER_NPC_WILLIE_GREEN: return 445; /* "That boy ain't lucky" */
    case KEEPER_NPC_PASTOR: return 449;
    /* The Candyman's hint IS the final question (msg 452, ends in
     * [Choose]; msg 453 holds the two options). The sprite handler
     * (part C) must read choice_in_multiselect_box after it and show
     * msg 454 for "Yes" or msg 455 for "No" — 455 doubles as the
     * refusal below. */
    case KEEPER_NPC_CANDYMAN: return 452;
    case KEEPER_NPC_PAWN_SHOP_OWNER: return 457;
    default: return KEEPER_MSG_NONE;
  }
}

uint16_t Keeper_NpcRefusalMsg(KeeperNpcId npc) {
  switch (npc) {
    case KEEPER_NPC_SUPER: return 405;
    case KEEPER_NPC_WORKING_GIRLS: return 427;
    case KEEPER_NPC_BOOKIE: return 431;
    case KEEPER_NPC_SILK: return 437;
    case KEEPER_NPC_BIG_TERMITE: return 442;
    case KEEPER_NPC_WILLIE_GREEN: return 447;
    case KEEPER_NPC_PASTOR: return 450;
    case KEEPER_NPC_CANDYMAN: return 455; /* the "No" answer */
    case KEEPER_NPC_PAWN_SHOP_OWNER: return 459;
    default: return KEEPER_MSG_NONE;
  }
}

bool Keeper_NpcWillShareIntel(KeeperNpcId npc) {
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return false;
  /* The working girls are the best intelligence network in the
   * building — they share earlier than anyone else. */
  if (npc == KEEPER_NPC_WORKING_GIRLS)
    return g_keeper_npc[npc].trust >= 40;
  return Keeper_NpcDisposition(npc) >= KEEPER_DISP_FRIENDLY;
}

bool Keeper_NpcWillHoldItem(KeeperNpcId npc) {
  if (npc != KEEPER_NPC_PAWN_SHOP_OWNER) return false;
  return Keeper_NpcDisposition(npc) >= KEEPER_DISP_FRIENDLY;
}

bool Keeper_NpcWillFlip(KeeperNpcId npc) {
  /* Only the Super and Big Termite can be flipped — and only at high
   * trust. The Bookie respects Gerald; he does not switch sides. */
  if (npc != KEEPER_NPC_SUPER && npc != KEEPER_NPC_BIG_TERMITE)
    return false;
  return Keeper_NpcDisposition(npc) >= KEEPER_DISP_LOYAL;
}

bool Keeper_NpcHasWarnedWillie(KeeperNpcId npc) {
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  if (npc < 0 || npc >= KEEPER_NPC_COUNT) return false;
  return (g_keeper_npc[npc].flags & KEEPER_FLAG_WARNED_WILLIE) != 0;
}

uint32_t Keeper_NpcSaveSize(void) {
  return (uint32_t)(KEEPER_NPC_COUNT * sizeof(KeeperNpcMemory));
}

void Keeper_NpcSave(uint8_t *out) {
  if (!out) return;
  if (!g_keeper_npc_ready) Keeper_NpcInit();
  memcpy(out, g_keeper_npc, Keeper_NpcSaveSize());
}

void Keeper_NpcLoad(const uint8_t *in, uint32_t len) {
  if (!in || len < Keeper_NpcSaveSize()) return;
  memcpy(g_keeper_npc, in, Keeper_NpcSaveSize());
  g_keeper_npc_ready = true;
}
