/* The Keeper: Lobby World NPC sprites (TODO step 4, Numbers game
 * step 5C).
 * See keeper_npc_sprite.h for the design.
 */

#include "keeper_npc_sprite.h"
#include "keeper_stats.h"
#include "keeper_zones.h"
#include "npc_memory.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../sprite.h"
#include "../sprite_main.h"
#include "../player.h"
#include "../misc.h"

/* Which Keeper NPC a sprite is, from (sprite type, overworld area).
 * Areas: 40/41 = Kakariko = the Lobby World town; 43/44 = the
 * screens around Link's house = the front of the building. */
static KeeperNpcId Keeper_NpcForSprite(int k) {
  uint8_t type = sprite_type[k];
  uint16_t area = overworld_screen_index;
  if (type == 0x2F)
    return KEEPER_NPC_MISS_JOHNSON;
  if (type == 0x30)
    return area == 41 ? KEEPER_NPC_SUPER : KEEPER_NPC_CORNER_STORE_OWNER;
  if (type == 0x74)
    return (area == 43 || area == 44) ? KEEPER_NPC_KIDS_ON_BIKES
                                      : KEEPER_NPC_NUMBERS_RUNNER;
  return KEEPER_NPC_COUNT;
}

static void Keeper_NpcSprite_Fallback(int k) {
  switch (sprite_type[k]) {
    case 0x2F: Sprite_MazeGameLady(k); break;
    case 0x30: Sprite_MazeGameGuy(k); break;
    case 0x74: Sprite_RunningMan(k); break;
    default: break;
  }
}

void Keeper_NpcSprite(int k) {
  KeeperNpcId npc = Keeper_NpcForSprite(k);

  /* Indoors, or a sprite type we do not own: vanilla behaviour. */
  if (player_is_indoors || npc == KEEPER_NPC_COUNT) {
    Keeper_NpcSprite_Fallback(k);
    return;
  }

  /* Draw with the vanilla art for this sprite type (placeholder
   * Keeper art is pending — real Gerald/NPC sprite sheets land in
   * step 5; see docs/keeper-mapping.md). */
  switch (sprite_type[k]) {
    case 0x2F: Lady_Draw(k); break;
    case 0x30: MazeGameGuy_Draw(k); break;
    case 0x74: RunningMan_Draw(k); break;
    default: break;
  }
  if (Sprite_ReturnIfInactive(k))
    return;
  Sprite_TrackBodyToHead(k);
  sprite_head_dir[k] = Sprite_DirectionToFaceLink(k, NULL) ^ 3;
  Sprite_BehaveAsBarrier(k);

  /* sprite_ai_state resets when the sprite respawns, so resume from
   * the persisted flags instead of paying Respect twice. */
  if (sprite_ai_state[k] == 0) {
    if (Keeper_NpcHasFlag(npc, KEEPER_FLAG_GAVE_KEY_ITEM))
      sprite_ai_state[k] = (npc == KEEPER_NPC_KIDS_ON_BIKES) ? 2 : 1;
    else if (Keeper_NpcHasFlag(npc, KEEPER_FLAG_GREETED))
      sprite_ai_state[k] = 1;
  }

  switch (npc) {
    case KEEPER_NPC_MISS_JOHNSON:
      if (sprite_ai_state[k] == 0) {
        if (Sprite_ShowSolicitedMessage(k, Keeper_NpcGreetingMsg(npc)) & 0x100) {
          Keeper_NpcRecord(npc, KEEPER_ACT_RESPECTED);
          Keeper_RespectAdd(15);
          Keeper_NpcSetFlag(npc, KEEPER_FLAG_GREETED);
          sprite_ai_state[k] = 1;
        }
      } else {
        Sprite_ShowSolicitedMessage(k, Keeper_NpcHintMsg(npc));
      }
      break;

    case KEEPER_NPC_KIDS_ON_BIKES:
      if (sprite_ai_state[k] == 0) {
        if (Sprite_ShowSolicitedMessage(k, Keeper_NpcGreetingMsg(npc)) & 0x100) {
          Keeper_NpcRecord(npc, KEEPER_ACT_RESPECTED);
          Keeper_RespectAdd(15);
          Keeper_NpcSetFlag(npc, KEEPER_FLAG_GREETED);
          sprite_ai_state[k] = 1;
        }
      } else if (sprite_ai_state[k] == 1) {
        if (Sprite_ShowSolicitedMessage(k, 400) & 0x100) {
          /* The kids give Gerald the Bike. Link_ReceiveItem routes
           * it through Keeper_GiveItem, which sets link_item_boots
           * + the dash ability bit: hold [A] to ride fast. */
          Link_ReceiveItem(KEEPER_ITEM_BIKE, 0);
          Keeper_NpcRecord(npc, KEEPER_ACT_HELPED);
          Keeper_NpcSetFlag(npc, KEEPER_FLAG_GAVE_KEY_ITEM);
          sprite_ai_state[k] = 2;
        }
      } else {
        Sprite_ShowSolicitedMessage(k, Keeper_NpcHintMsg(npc));
      }
      break;

    case KEEPER_NPC_CORNER_STORE_OWNER:
      if (sprite_ai_state[k] == 0) {
        if (Sprite_ShowSolicitedMessage(k, Keeper_NpcGreetingMsg(npc)) & 0x100) {
          Keeper_NpcRecord(npc, KEEPER_ACT_RESPECTED);
          Keeper_RespectAdd(10);
          Keeper_NpcSetFlag(npc, KEEPER_FLAG_GREETED);
          sprite_ai_state[k] = 1;
        }
      } else {
        Sprite_ShowSolicitedMessage(k, Keeper_NpcHintMsg(npc));
      }
      break;

    case KEEPER_NPC_NUMBERS_RUNNER:
      /* The Numbers (step 5C). Same control flow as the vanilla
       * digging game (Sprite_D5_DigGameGuy, src/sprite_main.c):
       * one state shows a message, the next state runs after it
       * closes and reads choice_in_multiselect_box. Sprite AI does
       * not re-run while a message is open, so a state advance on
       * ShowSolicitedMessage is the only transition that can fire.
       *   state 0: greeting (msg 404) — Respect +10, once.
       *   state 1: Burner Phone tip-off (msg 460, once per save)
       *     if Gerald holds the phone, else the bet offer
       *     (msg 471, [Choose] — bet option MUST be first).
       *   state 2: resolve the choice — 0 bets, 1 walks away.
       *     Straight bet only: 10 rupees, one number in ten
       *     (GetRandomNumber, src/misc.c), 100 back on a hit.
       *     Money moves through link_rupees_goal, exactly like
       *     the digging game's 80-rupee stake — the HUD animates
       *     link_rupees_actual toward it, capped at MaxRupees.
       *     No Respect change: winning/losing the Numbers is
       *     Money only (Respect rides on cee-lo, which is pending).
       *   state 3: transient — after the tip-off closes, fall
       *     back to state 1 so the next talk offers the bet.
       * choice_in_multiselect_box is defaulted to 1 (decline)
       * before the offer is shown: if part B's text ever loses
       * its [Choose] tag, a stale pick can never place a bet
       * Gerald did not make. */
      if (sprite_ai_state[k] == 0) {
        if (Sprite_ShowSolicitedMessage(k, Keeper_NpcGreetingMsg(npc)) & 0x100) {
          Keeper_NpcRecord(npc, KEEPER_ACT_RESPECTED);
          Keeper_RespectAdd(10);
          Keeper_NpcSetFlag(npc, KEEPER_FLAG_GREETED);
          sprite_ai_state[k] = 1;
        }
      } else if (sprite_ai_state[k] == 1) {
        if (Keeper_HasItemFlag(KEEPER_FLAG_HAS_BURNER_PHONE) &&
            !Keeper_NpcHasFlag(npc, KEEPER_FLAG_TIPOFF_SHARED)) {
          if (Sprite_ShowSolicitedMessage(k, KEEPER_MSG_PHONE_TIPOFF) & 0x100) {
            Keeper_NpcSetFlag(npc, KEEPER_FLAG_TIPOFF_SHARED);
            sprite_ai_state[k] = 3;
          }
        } else {
          choice_in_multiselect_box = 1;
          if (Sprite_ShowSolicitedMessage(k, KEEPER_MSG_NUMBERS_OFFER) & 0x100)
            sprite_ai_state[k] = 2;
        }
      } else if (sprite_ai_state[k] == 2) {
        if (choice_in_multiselect_box == 0) {
          if (link_rupees_goal < KEEPER_NUMBERS_STAKE) {
            Sprite_ShowMessageUnconditional(KEEPER_MSG_NUMBERS_BROKE);
          } else {
            link_rupees_goal -= KEEPER_NUMBERS_STAKE;
            if ((GetRandomNumber() % 10) == 0) {
              link_rupees_goal += KEEPER_NUMBERS_PAYOUT;
              Sprite_ShowMessageUnconditional(KEEPER_MSG_NUMBERS_WIN);
            } else {
              Sprite_ShowMessageUnconditional(KEEPER_MSG_NUMBERS_LOSE);
            }
          }
        }
        sprite_ai_state[k] = 1;
      } else {
        sprite_ai_state[k] = 1;
      }
      break;

    case KEEPER_NPC_SUPER:
      if (sprite_ai_state[k] == 0) {
        if (keeper_respect >= 50) {
          if (Sprite_ShowSolicitedMessage(k, Keeper_NpcHintMsg(npc)) & 0x100) {
            Keeper_NpcRecord(npc, KEEPER_ACT_RESPECTED);
            Keeper_StatsEnsureInitialized();
            keeper_flags |= KEEPER_FLAG_ZONE1_CLEARED;
            Keeper_NpcSetFlag(npc, KEEPER_FLAG_GAVE_KEY_ITEM);
            sprite_ai_state[k] = 1;
          }
        } else {
          Sprite_ShowSolicitedMessage(k, Keeper_NpcRefusalMsg(npc));
        }
      } else {
        Sprite_ShowSolicitedMessage(k, 407);
      }
      break;

    default:
      break;
  }
}
