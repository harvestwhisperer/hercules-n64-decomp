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
    /* 0x03C */ s32 magicMode; /* Hercules: C buttons cast spells (HerculesVars.magicMode); 0 for the others */
    /* 0x040 */ s32 actionState; /* 0 free, 1-6 combo steps, ... */
    /* 0x044 */ s32 stickSpeed; /* smoothed stick magnitude 0..82 */
    /* 0x048 */ s32 groundState; /* 0 ground, 1 jumping/falling, -1 climbing, -2 water, -3 coloured ground */
    /* 0x04C */ ObjectHold hold; /* hold.carried: object carried overhead */
    /* 0x050 */ s32 busy; /* per character: Hercules carry state, Iolaus guard (Player_ChooseAttack) */
    /* 0x054 */ struct Object *lockTarget; /* locked-on target (Z) */
    /* 0x058 */ u8 pad_58[0xC];
    /* 0x064 */ s32 unk_64; /* worldPos[1] when a save is loaded (main.c), never read */
    /* 0x068 */ s32 knockdownDamage; /* damage accumulated toward a knock-down */
    /* 0x06C */ u8 pad_6C[0x14];
    /* 0x080 */ s32 sector; /* ActorVars.sector */
    /* 0x084 */ u8 pad_84[0xC];
    /* 0x090 */ s32 attackerSlots; /* free attacker slots (enemies take one) */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ s32 fell; /* fell from a height: the next landing is a hard one */
} PlayerVars;
SIZE_ASSERT(PlayerVars, 0x74);

/* Hercules (Hercules_Create; vid 1-2): the player form. */
typedef struct HerculesVars {
    /* 0x02C */ s32 attackChoice; /* PlayerVars.attackChoice */
    /* 0x030 */ s32 flashStep; /* cleared with the hit flash while guarding */
    /* 0x034 */ s32 interactIcon; /* HUD interaction icon (gIconTable index; -1 none) */
    /* 0x038 */ struct Object *heldActor; /* enemy grabbed and held in hand (Actor_Grabbed) */
    /* 0x03C */ s32 magicMode; /* C buttons cast spells (C-up toggles; Hercules_Spells) */
    /* 0x040 */ s32 actionState; /* PlayerVars.actionState; 11 lifting */
    /* 0x044 */ s32 stickSpeed; /* smoothed stick magnitude 0..82 */
    /* 0x048 */ s32 groundState; /* PlayerVars.groundState; -4 wading in coloured liquid */
    /* 0x04C */ ObjectHold hold; /* hold.carried: object grabbed or carried overhead */
    /* 0x050 */ s32 carryState; /* PlayerVars.busy: 10 when a lift ends, down to 1 = throw ready; 0 none */
    /* 0x054 */ struct Object *lockTarget; /* locked-on target (Z) */
    /* 0x058 */ s32 unk_58; /* -1 at creation, not read here */
    /* 0x05C */ union {
        struct {
            s32 height; /* height climbed */
            s32 top; /* height where the climb ends (climbable's height - 150) */
        } climb; /* groundState -1 */
        struct {
            s32 point; /* point index in sHerculesPaths[path] */
            s32 path; /* index in sHerculesPaths (walk-path sector id - 1) */
        } walk; /* scripted walk (Hercules_WalkPath) */
    } move; /* climbing or the scripted walk, never both at once */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 knockdownDamage; /* damage accumulated toward a knock-down (200), -2 per frame */
    /* 0x06C */ u8 pad_6C[0x4];
    /* 0x070 */ s32 comboBlocked; /* next punch accepted only while 0 */
    /* 0x074 */ u8 pad_74[0x8];
    /* 0x07C */ s32 guarding; /* C-down guard / dodge */
    /* 0x080 */ s32 sector; /* ActorVars.sector */
    /* 0x084 */ s32 knockedDown; /* knocked down until the get-up animation ends */
    /* 0x088 */ s32 stickMag; /* raw stick magnitude 0..82 (throw strength in actor.c) */
    /* 0x08C */ s32 spellFrames; /* frames left of the running spell */
    /* 0x090 */ s32 attackerSlots; /* free attacker slots (enemies take one) */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ union {
        s32 fell; /* fell from a height: the next landing is a hard one */
        s32 climbSurface; /* while climbing: the climbable's surface word (footstep sound) */
    } landing;
} HerculesVars;
SIZE_ASSERT(HerculesVars, 0x74);

/* Hercules' NPC form (Hercules_CreateNpc / Hercules_InitNpc; type 0x27). */
typedef struct HerculesNpcVars {
    /* 0x02C */ u8 pad_2C[0xC];
    /* 0x038 */ struct Object *heldActor; /* HerculesVars.heldActor, cleared */
    /* 0x03C */ s32 magicMode; /* HerculesVars.magicMode, cleared */
    /* 0x040 */ u8 pad_40[0xC];
    /* 0x04C */ ObjectHold hold; /* HerculesVars.hold, cleared */
    /* 0x050 */ u8 pad_50[0x4];
    /* 0x054 */ s32 range; /* talk range (ActorVars.range) */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 trigger; /* dialog trigger index (Trigger_Add) */
    /* 0x070 */ s32 comboBlocked; /* HerculesVars.comboBlocked, cleared */
    /* 0x074 */ u8 pad_74[0x8];
    /* 0x07C */ s32 guarding; /* HerculesVars.guarding, cleared */
    /* 0x080 */ s32 landed; /* set once dropped to the floor (the player form's sector word) */
    /* 0x084 */ u8 pad_84[0x8];
    /* 0x08C */ s32 spellFrames; /* HerculesVars.spellFrames, cleared */
    /* 0x090 */ u8 pad_90[0x10];
} HerculesNpcVars;
SIZE_ASSERT(HerculesNpcVars, 0x74);

/* Rock piece of the falling-rocks spell (EarthSpell_Create; type 0x45, update RockPiece_Update). */
typedef struct RockPieceVars {
    /* 0x02C */ u8 pad_2C[0x4];
    /* 0x030 */ s32 kind; /* 0 small (model 0x63), 1 large (0x64): shatter model kind*2 + 0x41 */
    /* 0x034 */ u8 pad_34[0x6C];
} RockPieceVars;
SIZE_ASSERT(RockPieceVars, 0x74);

/* Iolaus (Iolaus_Create; vid 3-4): the player form. */
typedef struct IolausVars {
    /* 0x02C */ s32 attackChoice; /* PlayerVars.attackChoice */
    /* 0x030 */ s32 flashStep; /* cleared with the hit flash while guarding */
    /* 0x034 */ s32 interactIcon; /* HUD interaction icon (gIconTable index; -1 none) */
    /* 0x038 */ u8 pad_38[0x4];
    /* 0x03C */ s32 magicMode; /* HerculesVars.magicMode; only cleared here */
    /* 0x040 */ s32 actionState; /* PlayerVars.actionState */
    /* 0x044 */ s32 stickSpeed; /* smoothed stick magnitude 0..82 */
    /* 0x048 */ s32 groundState; /* PlayerVars.groundState */
    /* 0x04C */ ObjectHold hold; /* PlayerVars.hold */
    /* 0x050 */ s32 guarding; /* PlayerVars.busy: C-down guard / dodge */
    /* 0x054 */ struct Object *lockTarget; /* locked-on target (Z) */
    /* 0x058 */ s32 comboBlocked; /* next staff hit accepted only while 0 */
    /* 0x05C */ union {
        struct {
            s32 height; /* height climbed */
            s32 top; /* height where the climb ends (vine's height - 150) */
        } climb; /* groundState -1 */
        s32 path; /* scripted walk: index in sIolausPaths (walk-path sector id - 1) */
    } move; /* climbing or the scripted walk, never both at once */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 knockdownDamage; /* damage accumulated toward a knock-down (175), -2 per frame */
    /* 0x06C */ u8 pad_6C[0x4];
    /* 0x070 */ s32 knockedDown; /* knocked down until the get-up animation ends */
    /* 0x074 */ u8 pad_74[0x4];
    /* 0x078 */ struct Object *trailBase; /* staff trail effect, node points 1..2500 */
    /* 0x07C */ struct Object *trailTip; /* staff trail effect, 2500..5000 */
    /* 0x080 */ s32 sector; /* ActorVars.sector */
    /* 0x084 */ struct Object *trailFull; /* staff trail effect, 1..5000 */
    /* 0x088 */ s32 stickMag; /* raw stick magnitude 0..82 */
    /* 0x08C */ s32 pathPoint; /* scripted walk: point index in sIolausPaths[move.path] */
    /* 0x090 */ s32 attackerSlots; /* free attacker slots (enemies take one) */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ union {
        s32 fell; /* fell from a height: the next landing is a hard one */
        s32 climbSurface; /* while climbing: the vine's surface word (footstep sound) */
    } landing;
} IolausVars;
SIZE_ASSERT(IolausVars, 0x74);

/* Iolaus' NPC form (Iolaus_CreateNpc / Iolaus_InitNpc; type 0x2A). */
typedef struct IolausNpcVars {
    /* 0x02C */ u8 pad_2C[0x28];
    /* 0x054 */ s32 range; /* talk range (ActorVars.range) */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 trigger; /* dialog trigger index (Trigger_Add) */
    /* 0x070 */ u8 pad_70[0x10];
    /* 0x080 */ s32 landed; /* set once dropped to the floor (the player form's sector word) */
    /* 0x084 */ u8 pad_84[0x1C];
} IolausNpcVars;
SIZE_ASSERT(IolausNpcVars, 0x74);

/* Serena (Serena_Create; vid 5): the player form. */
typedef struct SerenaVars {
    /* 0x02C */ s32 attackChoice; /* PlayerVars.attackChoice */
    /* 0x030 */ s32 flashStep; /* PlayerVars.flashStep */
    /* 0x034 */ s32 interactIcon; /* HUD interaction icon (gIconTable index; -1 none) */
    /* 0x038 */ u8 pad_38[0x4];
    /* 0x03C */ s32 magicMode; /* HerculesVars.magicMode; only cleared here */
    /* 0x040 */ s32 actionState; /* PlayerVars.actionState */
    /* 0x044 */ s32 stickSpeed; /* smoothed stick magnitude 0..82 */
    /* 0x048 */ s32 groundState; /* PlayerVars.groundState (no climbing) */
    /* 0x04C */ ObjectHold hold; /* PlayerVars.hold */
    /* 0x050 */ s32 busy; /* PlayerVars.busy; never set for Serena */
    /* 0x054 */ struct Object *lockTarget; /* locked-on or aimed-at target */
    /* 0x058 */ s32 unk_58; /* -1 at creation, not read here */
    /* 0x05C */ s32 path; /* scripted walk: index in sSerenaPath (walk-path sector id - 1) */
    /* 0x060 */ u8 pad_60[0x8];
    /* 0x068 */ s32 knockdownDamage; /* damage accumulated toward a knock-down (300), -2 per frame */
    /* 0x06C */ u8 pad_6C[0x4];
    /* 0x070 */ s32 knockedDown; /* knocked down until the get-up animation ends */
    /* 0x074 */ u8 pad_74[0xC];
    /* 0x080 */ s32 sector; /* ActorVars.sector */
    /* 0x084 */ u8 pad_84[0x8];
    /* 0x08C */ s32 pathPoint; /* scripted walk: point index in sSerenaPath[path] */
    /* 0x090 */ s32 attackerSlots; /* free attacker slots (enemies take one) */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ s32 fell; /* fell from a height: the next landing is a hard one */
} SerenaVars;
SIZE_ASSERT(SerenaVars, 0x74);

/* Serena's NPC form (Serena_CreateNpc / Serena_InitNpc; type 0x31). */
typedef struct SerenaNpcVars {
    /* 0x02C */ u8 pad_2C[0x24];
    /* 0x050 */ s32 busy; /* SerenaVars.busy, cleared */
    /* 0x054 */ s32 range; /* talk range (ActorVars.range) */
    /* 0x058 */ u8 pad_58[0x14];
    /* 0x06C */ s32 trigger; /* dialog trigger index (Trigger_Add) */
    /* 0x070 */ u8 pad_70[0x10];
    /* 0x080 */ s32 landed; /* set once dropped to the floor (the player form's sector word) */
    /* 0x084 */ u8 pad_84[0x1C];
} SerenaNpcVars;
SIZE_ASSERT(SerenaNpcVars, 0x74);

#endif
