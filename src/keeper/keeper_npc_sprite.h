/* The Keeper: Lobby World NPC sprites (TODO step 4).
 *
 * The engine's overworld NPCs are sprites whose behaviour is a
 * function in the dispatch table kSpriteActiveRoutines
 * (src/sprite_main.c). The Keeper reuses three vanilla talker types
 * as its Lobby World cast and points their dispatch entries at
 * Keeper_NpcSprite():
 *
 *   sprite type 0x2F (MazeGameLady, female)  -> Miss Johnson
 *   sprite type 0x30 (MazeGameGuy, male)     -> Corner Store Owner
 *                                              (area 40) / the Super
 *                                              (area 41)
 *   sprite type 0x74 (RunningMan)           -> Kids on Bikes
 *                                              (areas 43/44, outside
 *                                              the house) / Numbers
 *                                              Runner (areas 40/41)
 *
 * Identity comes from (sprite type, overworld area), because the
 * overworld YAML sprite entries carry no per-NPC id. The vanilla
 * handlers are kept as fallback: indoors, or for a sprite type this
 * file does not recognise, the original handler runs unchanged, so
 * the maze game still works anywhere it appears outside the Lobby
 * World areas.
 *
 * The handler is a small state machine on sprite_ai_state[k]:
 * first talk earns Respect (once — gated by KEEPER_FLAG_GREETED, so
 * leaving and coming back does not pay twice), the kids' second
 * talk grants the Bike, and the Super's talk is gated on Respect
 * 50: below it he refuses, at it he gives the Maintenance Key hint
 * and sets KEEPER_FLAG_ZONE1_CLEARED — the Zone 1 win state
 * (Bike + Respect 50 + hint; see Keeper_Zone1Complete()).
 *
 * Respect on offer in this slice: Miss Johnson +15, Kids +15,
 * Corner Store Owner +10, Numbers Runner +10 = 50 exactly.
 * Dialogue text: assets/dialogue.txt lines 398-409 (msg 397-408).
 *
 * This file is new Keeper code (Luke's project). The only engine
 * change is three entries in kSpriteActiveRoutines.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Sprite handler for the Keeper Lobby World NPCs. Signature matches
 * HandlerFuncK (src/zelda_rtl.h). */
void Keeper_NpcSprite(int k);

#ifdef __cplusplus
}
#endif
