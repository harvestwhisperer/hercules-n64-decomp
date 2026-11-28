#ifndef TYPES_VARS_ENEMY_H
#define TYPES_VARS_ENEMY_H

/* ObjectVars views (types/object.h): the words at Object 0x2C..0x9F as the enemies and bosses.
 * Offsets in the comments and pad names are Object offsets. Pointers to other types are written
 * `struct X *`. Words that generic actor code uses repeat ActorVars' names (types/vars_actor.h). */

#include "ultra64.h"
#include "macros.h"
#include "types/vars_actor.h"

struct Object;

/* Armed humanoid enemy (type 0x18, Warrior_Create): soldiers, town people and Ares (vid 0x16). */
typedef struct WarriorVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 200 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame; -1 = spell-stunned: steady tint, no struggle */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted in gSpawnGroupKills on death; Ares: < 0 regenerates */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damageTaken at which a hit knocks it down */
    /* 0x03C */ s32 homeZ; /* home z of the wander area */
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 speed; /* MOJO p6: move and animation speed, 130 = normal */
    /* 0x048 */ s32 variant; /* MOJO p7: town person id (dialog trigger name D_800C7FA8[variant]) */
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* knock-back slide heading; also the generic throw heading */
    /* 0x054 */ s32 range; /* MOJO p10: town person's dialog trigger range */
    /* 0x058 */ s32 damageTaken; /* damage taken recently (decays 2 per frame), or knock-down phase -1..-5 */
    /* 0x05C */ struct Object *weapon; /* weapon object (Weapon_Create) drawn in its hand */
    /* 0x060 */ s32 attackCooldown; /* frames before it may attack again */
    /* 0x064 */ s32 fadeDist; /* detection range (Actor_OutOfRange); model.c starts the distance fade here */
    /* 0x068 */ s32 downTimer; /* knock-down slide frames, then 70 dazed frames */
    /* 0x06C */ s32 homeX; /* home x of the wander area */
    /* 0x070 */ union {
        s32 skipDaze; /* hostile: gets up without the daze (knock-down blow or spell) */
        s32 playerNear; /* waiting town person: the player came within 400 */
    } flag;
    /* 0x074 */ s32 state; /* state timer << 16 | state (2 turning to the player, 3 engaged, 4 wandering) */
    /* 0x078 */ union {
        struct {
            s32 timers; /* walk timer << 16 | turn timer (WanderVars.timers) */
            s32 heading; /* low half: wander heading / turn target (WanderVars.heading) */
        } wander;
        struct {
            s32 spellStun; /* spell-stunned (Warrior_SpellHit): non-zero until the spell ends */
            s32 damage; /* damage taken when it ends (ActorVars.pendingDamage) */
        } stun;
    } mode;
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none: wander bound */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ s32 animBase; /* animation id base: 0, or 0x28 for models 0x17-0x1C */
    /* 0x08C */ s32 dialogTrigger; /* town person's dialog trigger (Trigger_Add), -1 none (not ActorVars.floorKind) */
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ union {
        s32 move; /* fight timer << 16 | fight move (Warrior_Fight) */
        s32 split; /* Ares_Split: frames left of the split walk */
    } fight;
    /* 0x09C */ union {
        s32 engaged; /* non-Ares: war cry played */
        s32 ares; /* Ares: 0 normal, 1 summoning waves, 2 split, 3 last stand; copies -1 / -2 */
    } phase;
} WarriorVars;
SIZE_ASSERT(WarriorVars, 0x74);

/* Weapon of an armed enemy (Weapon_Create static model, type 0x42): drawn in the warrior's hand
 * (Warrior_Draw). */
typedef struct WeaponVars {
    /* 0x02C */ u8 pad_2C[0x18];
    /* 0x044 */ s32 unk_44; /* 1 from Weapon_Create, never read */
    /* 0x048 */ u8 pad_48[0x8];
    /* 0x050 */ struct Object *trail; /* its trail effect (TrailEffect_Create), drawn with it */
    /* 0x054 */ u8 pad_54[0x4C];
} WeaponVars;
SIZE_ASSERT(WeaponVars, 0x74);

/* Thief (type 0x19, Thief_Create): steals the player's dinars. */
typedef struct ThiefVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 200 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted when killed or when it runs off with the dinars */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damageTaken at which a hit knocks it down */
    /* 0x03C */ s32 homeZ; /* home z of the wander area */
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 wanderTimers; /* walk timer << 16 | turn timer; MOJO p6 lands here (ActorVars.speed) */
    /* 0x048 */ s32 wanderHeading; /* low half: wander heading / direction from the player */
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* knock-back slide heading; also the generic throw heading */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 damageTaken; /* damage taken recently (decays 2 per frame), or knock-down phase -1..-5 */
    /* 0x05C */ u8 pad_5C[0x4];
    /* 0x060 */ union {
        s32 attack; /* frames before the next attack */
        s32 fade; /* after a steal (anim 0x113): fade-out countdown copied to alpha */
    } cooldown;
    /* 0x064 */ s32 fadeDist; /* detection range (2000); model.c starts the distance fade here */
    /* 0x068 */ s32 downTimer; /* knock-down slide frames, then 70 dazed frames */
    /* 0x06C */ s32 homeX; /* home x of the wander area */
    /* 0x070 */ s32 skipDaze; /* gets up without the daze */
    /* 0x074 */ s32 state; /* state timer << 16 | state (2 turning, 3 engaged, 4 wandering) */
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHit) */
    /* 0x07C */ s32 toPlayer; /* low half: direction to the player while turning */
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none: wander bound */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ s32 engaged; /* shout played */
} ThiefVars;
SIZE_ASSERT(ThiefVars, 0x74);

/* Satyr archer (type 0x1B, Satyr_Create). */
typedef struct SatyrVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 200 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted in gSpawnGroupKills on death */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damageTaken at which a hit knocks it down */
    /* 0x03C */ s32 aiState; /* AI state 0-11: each state function returns the next */
    /* 0x040 */ s32 wanderRadius; /* MOJO p5; never read (the 500 written at creation is overwritten) */
    /* 0x044 */ u8 pad_44[0x8];
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* knock-back slide heading; also the generic throw heading */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 damageTaken; /* damage taken recently, or knock-down phase -1..-5 */
    /* 0x05C */ u8 pad_5C[0xC];
    /* 0x068 */ s32 downTimer; /* knock-down slide frames, then 70 dazed frames */
    /* 0x06C */ s32 turnTarget; /* heading to turn to in state 8 */
    /* 0x070 */ s32 skipDaze; /* knocked down by a knock-down blow: gets up without the daze */
    /* 0x074 */ u8 pad_74[0x4];
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHit) */
    /* 0x07C */ s32 stateAfterTurn; /* AI state once the turn (state 8) is done */
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none: movement bound */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} SatyrVars;
SIZE_ASSERT(SatyrVars, 0x74);

/* Arrow (type 0x4A, Arrow_Create / Arrow_CreatePlayer): the satyr's and the player's. */
typedef struct ArrowVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ s32 unk_54; /* written 0 by both creators, never read */
    /* 0x058 */ s32 aimHeight; /* height above the target's origin aimed at and stuck at */
    /* 0x05C */ s32 stuck; /* 1 once it hit the ground, a wall or the target */
    /* 0x060 */ s32 fireFrame; /* gFrameCount when fired; 0 after a hit */
    /* 0x064 */ struct Object *target; /* target (NULL: homes on Obj_FindNearest) */
    /* 0x068 */ s32 hitRadius; /* hit radius around the aim point */
    /* 0x06C */ s32 targetRotY; /* the target's rotY when it stuck */
    /* 0x070 */ s32 rotYAtHit; /* its own rotY when it stuck */
    /* 0x074 */ struct Object *shooter; /* shooting object (written only) */
    /* 0x078 */ struct Object *trail; /* trail particle generator (player arrows), else NULL */
    /* 0x07C */ u8 pad_7C[0x10];
    /* 0x08C */ s32 floorY; /* floor y between frames (Obj_MoveAndLand), as an integer */
    /* 0x090 */ u8 pad_90[0x10];
} ArrowVars;
SIZE_ASSERT(ArrowVars, 0x74);

/* Cyclops (type 0x16, Cyclops_Create): sleeps until woken, talks, then fights. */
typedef struct CyclopsVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 8000 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame; -1 = stunned (does not block) */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2 (0 at creation) */
    /* 0x038 */ s32 knockdownDamage; /* MOJO p3: damageTaken at which a hit knocks it back */
    /* 0x03C */ u8 pad_3C[0x4];
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 wanderTimers; /* walk timer << 16 | turn timer; MOJO p6 lands here (ActorVars.speed) */
    /* 0x048 */ s32 wanderHeading; /* low half: wander heading / direction from the player */
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* knock-back slide heading */
    /* 0x054 */ s32 range; /* MOJO p10: range in which A wakes it or talks to it */
    /* 0x058 */ s32 damageTaken; /* damage taken recently, or knock-back phase -1 slide, -3 fall, -4 get up */
    /* 0x05C */ s32 wakeState; /* 0 asleep, 1 waking, 2 about to talk, 3 awake */
    /* 0x060 */ s32 homeX; /* home x of the wander area */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 downTimer; /* knock-back slide frames */
    /* 0x06C */ s32 dialogTrigger; /* its DLCYKE_AWAKEN trigger (Trigger_Add) */
    /* 0x070 */ s32 homeZ; /* home z of the wander area */
    /* 0x074 */ s32 state; /* state timer << 16 | state */
    /* 0x078 */ s32 attackDelay; /* frames before the next attack; ActorVars.spellStun while stunned */
    /* 0x07C */ u8 pad_7C[0x4];
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ s32 battleSong; /* battle song started (area song restored on defeat) */
    /* 0x08C */ u8 pad_8C[0x4];
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} CyclopsVars;
SIZE_ASSERT(CyclopsVars, 0x74);

/* Minotaur (type 0x15, Minotaur_Create): axe fighter that blocks and rushes. */
typedef struct MinotaurVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 2000 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2 (0 at creation) */
    /* 0x038 */ u8 pad_38[0x8];
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 wanderTimers; /* walk timer << 16 | turn timer; MOJO p6 lands here (ActorVars.speed) */
    /* 0x048 */ s32 wanderHeading; /* low half: wander heading / direction from the player */
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* generic throw heading */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 damageTaken; /* damage taken recently (decays 2 per frame) */
    /* 0x05C */ u8 pad_5C[0xC];
    /* 0x068 */ s32 downTimer; /* knocked-down frames (regains health meanwhile) */
    /* 0x06C */ s32 homeX; /* home x of the wander area */
    /* 0x070 */ s32 homeZ; /* home z of the wander area */
    /* 0x074 */ s32 state; /* state timer << 16 | state */
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHit) */
    /* 0x07C */ struct Object *trail; /* axe trail effect (TrailEffect_Create) */
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 actionTimer; /* frames of the block or the rush; ActorVars.attackSlots to generic code */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ s32 battleSong; /* battle song started (area song restored on defeat) */
} MinotaurVars;
SIZE_ASSERT(MinotaurVars, 0x74);

/* Four-legged leaping enemy (type 0xF, Quadruped_Create). */
typedef struct QuadrupedVars {
    /* 0x02C */ s32 weight; /* MOJO p0; 200 at creation */
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted in gSpawnGroupKills on death */
    /* 0x038 */ u8 pad_38[0x8];
    /* 0x040 */ s32 wanderRadius; /* MOJO p5: wander radius around home */
    /* 0x044 */ s32 wanderTimers; /* walk timer << 16 | turn timer; MOJO p6 lands here (ActorVars.speed) */
    /* 0x048 */ s32 wanderHeading; /* low half: wander heading / direction to the player */
    /* 0x04C */ ObjectHold hold; /* carry / throw state (generic) */
    /* 0x050 */ s32 throwHeading; /* generic throw heading */
    /* 0x054 */ u8 pad_54[0x4];
    /* 0x058 */ s32 extraKnockbacks; /* extra repeats of the hurt / death knock-back animation */
    /* 0x05C */ u8 pad_5C[0x10];
    /* 0x06C */ s32 homeX; /* home x of the wander area */
    /* 0x070 */ s32 homeZ; /* home z of the wander area */
    /* 0x074 */ s32 state; /* state timer << 16 | state */
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHit) */
    /* 0x07C */ u8 pad_7C[0x4];
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} QuadrupedVars;
SIZE_ASSERT(QuadrupedVars, 0x74);

/* Witch (type 0x10, Witch_Create): rises from and sinks into the water. */
typedef struct WitchVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted in gSpawnGroupKills on death */
    /* 0x038 */ u8 pad_38[0x20];
    /* 0x058 */ s32 damageTaken; /* damage taken recently (decays 2 per frame); >= 60 makes it retreat */
    /* 0x05C */ u8 pad_5C[0x4];
    /* 0x060 */ s32 attackDelay; /* frames to the next attack while close */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 restY; /* fully risen y; sinks down to restY - height */
    /* 0x06C */ s32 homeX; /* spawn x (written only) */
    /* 0x070 */ s32 homeZ; /* spawn z (written only) */
    /* 0x074 */ s32 retreatFrames; /* frames left to retreat after a hit (cannot be hit meanwhile) */
    /* 0x078 */ s32 spellStun; /* 1 while frozen by a spell (Actor_SpellHit) */
    /* 0x07C */ s32 hurtState; /* Witch_Hurt: 0 hurt animation, 1 retreating */
    /* 0x080 */ s32 sector; /* containing sector (Obj_UpdateSector), -1 none */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ u8 pad_88[0x8];
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} WitchVars;
SIZE_ASSERT(WitchVars, 0x74);

/* Harpy (type 0x11, Harpy_Create): hovers, wanders around its spawn point and swoops. */
typedef struct HarpyVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ s32 spawnGroup; /* MOJO p2: counted in gSpawnGroupKills on death */
    /* 0x038 */ u8 pad_38[0x30];
    /* 0x068 */ s32 homeX; /* spawn point */
    /* 0x06C */ s32 homeY;
    /* 0x070 */ s32 homeZ;
    /* 0x074 */ s32 state; /* 0 hover, 1 fly to the wander point, 2 swoop, 3 attack, 4 fly back */
    /* 0x078 */ s32 wanderX; /* wander point (spawn +-1000); ActorVars.spellStun while stunned */
    /* 0x07C */ s32 wanderY;
    /* 0x080 */ s32 wanderZ; /* over ActorVars.sector (set at spawn, not used for it) */
    /* 0x084 */ s32 dropItem; /* item dropped on death (Obj_DropItem), -1 none */
    /* 0x088 */ s32 swoopFrames; /* frames spent in the swoop (gives up at 29) */
    /* 0x08C */ s32 deathState; /* Harpy_Defeated: 0 death animation, 1 falling, 2 landed / fading */
    /* 0x090 */ s32 attackSlots; /* holds one of the player's attacker slots */
    /* 0x094 */ s32 dropAmount; /* amount of the dropped item */
    /* 0x098 */ s32 pendingDamage; /* damage applied when a spell stun ends */
    /* 0x09C */ u8 pad_9C[0x4];
} HarpyVars;
SIZE_ASSERT(HarpyVars, 0x74);

/* Braxis boss (type 0x13, Braxis_Create): breathes its attack from the jaw. */
typedef struct BraxisVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ u8 pad_34[0x34];
    /* 0x068 */ struct Object *attack; /* current attack particle generator, NULL none */
    /* 0x06C */ s32 homeX; /* spawn x (written only) */
    /* 0x070 */ s32 homeZ; /* spawn z (written only) */
    /* 0x074 */ s32 state; /* 1 face the player and attack, 2 close by, 3/4 turn left/right */
    /* 0x078 */ s32 turnTarget; /* heading to turn to in states 3/4 (written only) */
    /* 0x07C */ s32 turnFrames; /* frames left to turn in states 3/4 */
    /* 0x080 */ u8 pad_80[0x10];
    /* 0x090 */ struct Object *jawGlow; /* glow disc (GlowDisc_Create) on the jaw (not ActorVars.attackSlots) */
    /* 0x094 */ u8 pad_94[0xC];
} BraxisVars;
SIZE_ASSERT(BraxisVars, 0x74);

/* Mnem boss (type 0x12, Mnem_Create): rises from the water, throws rocks and casts projectiles. */
typedef struct MnemVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 flashStep; /* hit flash fade per frame */
    /* 0x034 */ u8 pad_34[0x18];
    /* 0x04C */ ObjectHold hold; /* hold.carried: the rock it holds, or the attack particle generator (type 0x56) */
    /* 0x050 */ s32 unk_50; /* written 0 when it picks up a rock, never read */
    /* 0x054 */ u8 pad_54[0x14];
    /* 0x068 */ s32 state; /* 0 waiting, 1 rising, 2 choose an attack, 3 throw a rock, 4/5 projectile attacks */
    /* 0x06C */ s32 restY; /* y it rises to */
    /* 0x070 */ u8 pad_70[0x8];
    /* 0x078 */ struct Object *palmGlow; /* glow disc (GlowDisc_Create) on the palm, shown during attack 4 */
    /* 0x07C */ u8 pad_7C[0x24];
} MnemVars;
SIZE_ASSERT(MnemVars, 0x74);

/* The Mnem boss's rock (type 0x20 throwable; update Mnem_RockUpdate once thrown). */
typedef struct MnemRockVars {
    /* 0x02C */ s32 weight; /* throwable weight */
    /* 0x030 */ s32 kind; /* throwable kind: breaks into gBreakableActors[8 + kind] when it lands */
    /* 0x034 */ u8 pad_34[0x18];
    /* 0x04C */ ObjectHold hold; /* 1 held (Obj_PickUp), 2 thrown */
    /* 0x050 */ s32 speed; /* flight speed along rotY / rotX (not ActorVars.throwHeading) */
    /* 0x054 */ s32 alpha; /* PropVars.alpha (Obj_DrawModelProp) */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 unk_6C; /* written 0 on impact, never read */
    /* 0x070 */ u8 pad_70[0x10];
    /* 0x080 */ s32 spin; /* rotZ added per frame */
    /* 0x084 */ u8 pad_84[0x4];
    /* 0x088 */ struct Object *ownerModel; /* model drawn while carried (type 0x45); PropVars.flashStep to Obj_DrawModelProp */
    /* 0x08C */ u8 pad_8C[0x14];
} MnemRockVars;
SIZE_ASSERT(MnemRockVars, 0x74);

#endif
