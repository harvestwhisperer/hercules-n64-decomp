#ifndef TYPES_VARS_PLAYER_H
#define TYPES_VARS_PLAYER_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as the player characters and
 * their NPC forms. Offsets in the comments and pad names are Object offsets. Pointers to other
 * types are written `struct X *`. */

#include "ultra64.h"
#include "macros.h"
#include "types/vars_actor.h"

struct Object;

/* The player object (gPlayer), all three characters: words that code outside the character TUs reads. */
typedef struct PlayerVars {
    /* 0x02C */ s32 attackChoice; /* attack picked by Player_ChooseAttack */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame (ActorVars.flashStep) */
    /* 0x034 */ s32 interactIcon; /* HUD interaction icon (gIconTable index; -1 none) */
    /* 0x038 */ struct Object *heldActor; /* enemy held in the grab-and-hit hold (Hercules) */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 actionState; /* 0 free, 1-6 combo steps, ... */
    /* 0x044 */ s32 stickSpeed; /* smoothed stick magnitude 0..82 */
    /* 0x048 */ s32 groundState; /* 0 on the ground, 1 jumping or falling */
    /* 0x04C */ ObjectHold hold; /* hold.carried: object carried overhead */
    /* 0x050 */ s32 busy; /* per character: Hercules carry state, Iolaus guard (Player_ChooseAttack) */
    /* 0x054 */ struct Object *lockTarget; /* locked-on target (Z) */
    /* 0x058 */ u8 pad_58[0x10];
    /* 0x068 */ s32 knockdownDamage; /* damage accumulated toward a knock-down */
    /* 0x06C */ u8 pad_6C[0x14];
    /* 0x080 */ s32 sector; /* ActorVars.sector */
    /* 0x084 */ u8 pad_84[0xC];
    /* 0x090 */ s32 attackerSlots; /* free attacker slots (enemies take one) */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ s32 fell; /* fell from a height: the next landing is a hard one */
} PlayerVars;
SIZE_ASSERT(PlayerVars, 0x74);

#endif
