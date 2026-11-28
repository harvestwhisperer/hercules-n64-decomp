#ifndef TYPES_VARS_ACTOR_H
#define TYPES_VARS_ACTOR_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as shared actor, MOJO and prop
 * views and the toolkit's object types. Offsets in the comments and pad names are Object
 * offsets. Pointers to other types are written `struct X *`. */

#include "ultra64.h"
#include "macros.h"

struct Object;

/* Word 0x4C of a carried, grabbed or thrown object, or of its carrier. */
typedef union ObjectHold {
    s32 w;                  /* hold / throw state (Throwable_Fly): 0 free, 1 held, 2 launched, 3 airborne, 4-5 sliding */
    u16 h[2];               /* h[1]: the state as the hold and spell code test it */
    struct Object *carried; /* carrier: the object it carries (Obj_PickUp) */
} ObjectHold;

/* MOJO parameters p0..p10 as Mojo_LoadLevel and Obj_CopyProps store them (properties 11..21). */
typedef struct MojoVars {
    /* 0x02C */ s32 p[11];
    /* 0x058 */ u8 pad_58[0x48];
} MojoVars;
SIZE_ASSERT(MojoVars, 0x74);

/* Words generic actor code uses on any actor (actor.c, mojo.c Actor_SetParams, model.c). */
typedef struct ActorVars {
    /* 0x02C */ s32 weight; /* MOJO p0: throw speed, put-down distance, thrown damage, dust size */
    /* 0x030 */ s32 flashStep; /* hit flash (unk_28) fade per frame in ModelActor_Draw; -1 = steady cyan */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: gSpawnGroupKills[spawnGroup - 1]; 0 = none */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damage that knocks the actor down */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 speed; /* MOJO p6: movement speed */
    /* 0x048 */ s32 variant; /* MOJO p7: soldier variant (some actor types only) */
    /* 0x04C */ ObjectHold hold; /* MOJO p8 slot */
    /* 0x050 */ s32 throwHeading; /* travel heading when thrown or knocked back; -999999 = none */
    /* 0x054 */ s32 range; /* MOJO p10: alert / attack range; NPC talk range */
    /* 0x058 */ u8 pad_58[0xC];
    /* 0x064 */ s32 fadeDist; /* model slots 14..19: distance where the distance fade starts */
    /* 0x068 */ s32 downTimer; /* knock-down / daze countdown */
    /* 0x06C */ u8 pad_6C[0xC];
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHitUpdate) */
    /* 0x07C */ u8 pad_7C[0x4];
    /* 0x080 */ s32 sector; /* index of the containing sector (Obj_UpdateSector); -1 none */
    /* 0x084 */ s32 dropItem; /* model slot of the item dropped on death (MOJO property 6); -1 none */
    /* 0x088 */ s32 animBase; /* animation base: anim == animBase + 0xC0 plays at double speed (ModelActor_SetAnim) */
    /* 0x08C */ s32 floorKind; /* objects stood on (gFloorObject): -999 deadly, -998 water */
    /* 0x090 */ s32 attackSlots; /* 1 while it holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends (Actor_SpellHit) */
    /* 0x09C */ u8 pad_9C[0x4];
} ActorVars;
SIZE_ASSERT(ActorVars, 0x74);

/* Actor_Wander's words (enemies that wander around home with it). */
typedef struct WanderVars {
    /* 0x02C */ u8 pad_2C[0x14];
    /* 0x040 */ s32 radius; /* wander radius (ActorVars.wanderRadius) */
    /* 0x044 */ s32 speed;
    /* 0x048 */ u8 pad_48[0x30];
    /* 0x078 */ s32 timers; /* walk/stand timer << 16 | turn countdown */
    /* 0x07C */ s32 heading; /* wander heading (16-bit angle) */
    /* 0x080 */ u8 pad_80[0x20];
} WanderVars;
SIZE_ASSERT(WanderVars, 0x74);

/* MOJO display-list objects drawn by func_80014044, Obj_DrawModelScroll or func_80015450. */
typedef struct PropVars {
    /* 0x02C */ s32 weight; /* MOJO p0 */
    /* 0x030 */ u8 pad_30[0x4];
    /* 0x034 */ s32 scrollS; /* MOJO p2: s scroll, n > 0 adds n per frame, n < 0 one every -n frames */
    /* 0x038 */ s32 scrollT; /* MOJO p3: t scroll, as scrollS */
    /* 0x03C */ s32 texS; /* current s offset */
    /* 0x040 */ s32 texT; /* current t offset */
    /* 0x044 */ u8 pad_44[0x4];
    /* 0x048 */ s32 headingDeg; /* MOJO p7: heading in degrees */
    /* 0x04C */ u8 pad_4C[0x8];
    /* 0x054 */ s32 alpha; /* MOJO p10: alpha of the translucent draw class, clamped 0..255 */
    /* 0x058 */ s32 cullRange; /* view-axis cull range (<= 0 or > 32000: 32000) */
    /* 0x05C */ u8 pad_5C[0x2C];
    /* 0x088 */ s32 flashStep; /* hit shade (unk_28) fade per frame; -1 = fixed cyan */
    /* 0x08C */ s32 floorKind; /* stood on: -999 deadly, -998 water */
    /* 0x090 */ u8 pad_90[0x10];
} PropVars;
SIZE_ASSERT(PropVars, 0x74);

#endif
