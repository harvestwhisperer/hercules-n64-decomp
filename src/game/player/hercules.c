#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/actors/braxis.h"
#include "src/game/gfx/camera.h"
#include "src/game/core/cont.h"
#include "src/game/actors/cyclops.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/actors/harpy.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/ui/pause.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/core/rsc.h"
#include "src/game/core/rumble.h"
#include "src/game/core/string.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/actors/quadruped.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/player/hercules.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "src/game/actors/witch.h"
#include "types/actor.h"
#include "types/geometry.h"
#include "types/math.h"

/* Hercules (model slots 1-2): the player character of player types 1-2 (object type 0xD, a
 * melee fighter) and his idle form when another character is played (object type 0x27). */

/* Resource IDs: the PAL archive numbers them differently. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#else
#define RES(us, pal) (us)
#endif

/* Owned by other objects */
extern s32 gSectorWeather;
extern s32 gDemoEnded;
extern s32 D_80146068;              /* climbing animation speed */
extern s32 gStickAngle;              /* stick angle */
extern s32 gStickWorldAngle;              /* stick angle in the world */
extern s32 D_801460D8;
extern s32 gJumpRequest;              /* jump requested */
extern s32 gZPressed;              /* Z pressed this frame */
extern s32 gBHeldFrames;              /* frames B has been held */
extern s32 D_801460F8;
extern s32 D_801460FC;
extern s32 D_80146104;
extern s32 D_800BC9E4;              /* frames the stick has been idle (-1: off) */
extern u16 gZPressFrame;
extern Object *gSkyObject;          /* sky object (SkyVars): lightMode set by the spells */
extern char gDialogNameBuf[];           /* dialog name buffer */
extern s32 gSpellTargetCount;
extern Object *D_800BDA10;          /* wall object touched in Obj_CollideWalls (rumble) */
extern u16 gZPrevPressFrame;
extern Object *gLastFloorObject;          /* floor object found by Obj_MoveAndLand */
extern s32 gZLatch;
extern Object *D_801460CC;          /* readable object in front of the player */
extern s32 gZHeldFrames;              /* frames Z has been held */
extern s32 D_801460D4;              /* spell cast: 1 C-right, 2 C-left, 4 C-down, 8 C-up */

/* This object's .data and .bss */
extern char *gHerculesDialogs[];          /* dialog of the idle form's trigger, per area */
extern s32 sMagicWindup;              /* spell: wind-up frames left */
extern s32 sMagicStarted;              /* spell: started */
extern s32 sMagicDamage;              /* spell: damage */
extern s32 sMagicDuration;              /* spell: duration (spellFrames) */
extern s32 sMagicRange;              /* spell: range around the player */
extern s32 D_800B6AE8;              /* spell: hits every enemy in range each frame (else those in view, once) */
extern s32 D_800B6AEC;              /* spell: Actor_SpellHit state instead of a hit */
extern s32 D_800B6AF0;              /* spell: value stored in the enemy's flashStep (ActorVars; PropVars for type 0x40) */
extern s32 D_800B6AF8;              /* footsteps: first step played */
extern s32 D_800B6AFC;              /* footsteps: second step played */
extern WalkPath gHerculesPaths[8];  /* scripted walk paths */

/* Loads the model of player type `type` (1: slot 1, else slot 2) and the idle animation. */
void Hercules_LoadModel(s32 type) {
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    if (type == 1) {
        Resource_LoadModel(1, RES(0x49A, 0x47C));
    } else {
        Resource_LoadModel(2, RES(0x49B, 0x47D));
    }
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(0x156, RES(0x4D8, 0x4BA), 0);
}

/* Loads the player form's animations, effects and HUD images, then the model (as
 * Hercules_LoadModel). */
void Hercules_LoadPlayer(s32 type) {
    SetAllocTag(5);
    Resource_LoadSka(0x13B, RES(0x487, 0x469), 0);
    Resource_LoadSka(0x14A, RES(0x4AA, 0x48C), 0);
    Resource_LoadSka(0x14B, RES(0x4AB, 0x48D), 0);
    Resource_LoadSka(0x13C, RES(0x4BE, 0x4A0), 0);
    Resource_LoadSka(0x13D, RES(0x4A6, 0x488), 0);
    Resource_LoadSka(0x13E, RES(0x4A8, 0x48A), 0);
    Resource_LoadSka(0x13F, RES(0x4A7, 0x489), 0);
    Resource_LoadSka(0x140, RES(0x4AD, 0x48F), 0);
    Resource_LoadSka(0x141, RES(0x4AC, 0x48E), 0);
    Resource_LoadSka(0x142, RES(0x4C4, 0x4A6), 0);
    Resource_LoadSka(0x150, RES(0x4D9, 0x4BB), 0);
    Resource_LoadSka(0x146, RES(0x4C3, 0x4A5), 0);
    Resource_LoadSka(0x147, RES(0x4C2, 0x4A4), 0);
    Resource_LoadSka(0x148, RES(0x4C0, 0x4A2), 0);
    Resource_LoadSka(0x149, RES(0x4C1, 0x4A3), 0);
    Resource_LoadSka(0x157, RES(0x4E4, 0x4C6), 0);
    Resource_LoadSka(0x176, RES(0x4E5, 0x4C7), 0);
    Resource_LoadSka(0x158, RES(0x4BD, 0x49F), 0);
    Resource_LoadSka(0x159, RES(0x4D1, 0x4B3), 0);
    Resource_LoadSka(0x151, RES(0x4D4, 0x4B6), 0);
    Resource_LoadSka(0x14C, RES(0x47D, 0x45F), 0);
    Resource_LoadSka(0x14D, RES(0x47E, 0x460), 0);
    Resource_LoadSka(0x14E, RES(0x47F, 0x461), 0);
    Resource_LoadSka(0x14F, RES(0x480, 0x462), 0);
    Resource_LoadSka(0x153, RES(0x4CE, 0x4B0), 0);
    Resource_LoadSka(0x154, RES(0x4CF, 0x4B1), 0);
    Resource_LoadSka(0x155, RES(0x4D0, 0x4B2), 0);
    Resource_LoadSka(0x16C, RES(0x4C9, 0x4AB), 0);
    Resource_LoadSka(0x16D, RES(0x4CB, 0x4AD), 0);
    Resource_LoadSka(0x16E, RES(0x4CA, 0x4AC), 0);
    Resource_LoadSka(0x16F, RES(0x4CC, 0x4AE), 0);
    Resource_LoadSka(0x170, RES(0x471, 0x453), 0);
    Resource_LoadSka(0x171, RES(0x465, 0x447), 0);
    Resource_LoadSka(0x172, RES(0x4DA, 0x4BC), 0);
    Resource_LoadSka(0x173, RES(0x4E2, 0x4C4), 0);
    Resource_LoadSka(0x174, RES(0x4BF, 0x4A1), 0);
    Resource_LoadSka(0x175, RES(0x4B2, 0x494), 0);
    Resource_LoadSka(0x177, RES(0x472, 0x454), 0);
    Resource_LoadSka(0x17B, RES(0x474, 0x456), 0);
    Resource_LoadSka(0x178, RES(0x473, 0x455), 0);
    Resource_LoadSka(0x179, RES(0x475, 0x457), 0);
    Resource_LoadSka(0x17A, RES(0x476, 0x458), 0);
    Resource_LoadSka(0x15A, RES(0x4DC, 0x4BE), 0);
    Resource_LoadSka(0x15B, RES(0x4AE, 0x490), 0);
    Resource_LoadSka(0x15C, RES(0x4AF, 0x491), 0);
    Resource_LoadSka(0x15D, RES(0x4C5, 0x4A7), 0);
    Resource_LoadSka(0x15E, RES(0x477, 0x459), 0);
    Resource_LoadSka(0x15F, RES(0x478, 0x45A), 0);
    Resource_LoadSka(0x160, RES(0x4DD, 0x4BF), 0);
    Resource_LoadSka(0x161, RES(0x4B3, 0x495), 0);
    Resource_LoadSka(0x162, RES(0x4B0, 0x492), 0);
    Resource_LoadSka(0x163, RES(0x4C6, 0x4A8), 0);
    Resource_LoadSka(0x164, RES(0x47B, 0x45D), 0);
    Resource_LoadSka(0x165, RES(0x479, 0x45B), 0);
    Resource_LoadSka(0x166, RES(0x4DE, 0x4C0), 0);
    Resource_LoadSka(0x167, RES(0x4B4, 0x496), 0);
    Resource_LoadSka(0x168, RES(0x4B1, 0x493), 0);
    Resource_LoadSka(0x169, RES(0x4C7, 0x4A9), 0);
    Resource_LoadSka(0x16A, RES(0x47C, 0x45E), 0);
    Resource_LoadSka(0x16B, RES(0x47A, 0x45C), 0);
    Resource_LoadModelMode0(0x59, RES(0x690, 0x671), 0, 0);
    Resource_LoadModelMode0(0x5A, RES(0x691, 0x672), 0, 0);
    Resource_LoadModelMode0(0x5B, RES(0x692, 0x673), 0, 0);
    Resource_LoadModelMode0(0x5C, RES(0x68F, 0x670), 0, 0);
    gIconTable[3] = Resource_Load(RES(0x1E3, 0x1E5));
    gIconTable[4] = Resource_Load(RES(0x1E2, 0x1E4));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[4]), 0x6C);
    gIconTable[5] = Resource_Load(RES(0x38A, 0x36C));
    gIconTable[6] = Resource_Load(RES(0x389, 0x36B));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[6]), 0);
    gIconTable[7] = Resource_Load(RES(0x5D8, 0x5B9));
    gIconTable[8] = Resource_Load(RES(0x5D7, 0x5B8));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[8]), 0);
    gIconTable[9] = Resource_Load(RES(0x4EC, 0x4CE));
    gIconTable[10] = Resource_Load(RES(0x4EB, 0x4CD));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[10]), 0);
    gIconTable[11] = Resource_Load(RES(0x31B, 0x2FB));
    gIconTable[12] = Resource_Load(RES(0x31A, 0x2FA));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[12]), 0);
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    if (type == 1) {
        Resource_LoadModel(1, RES(0x49A, 0x47C));
    } else {
        Resource_LoadModel(2, RES(0x49B, 0x47D));
    }
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(0x156, RES(0x4D8, 0x4BA), 0);
}

INCLUDE_RODATA("src/game/player/hercules", D_800056E0);

INCLUDE_RODATA("src/game/player/hercules", D_80005760);

/* Creates the idle form in model slot `slot` at (x, y, z), with the area's dialog trigger. */
#ifdef NON_MATCHING
/* NON_MATCHING: the int-to-float conversion of y and the register of 16.0f are scheduled
 * differently (as in the other actor creators). */
Object *Hercules_CreateNpc(s32 slot, s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(slot, x, y, z);

    D_800BCA38[slot] = obj;
    gDialogCamTargets[0] = obj;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->anim = -1;
    obj->update = Hercules_NpcUpdate;
    obj->type = 0x27;
    obj->alpha = 0xFF;
    obj->floorY = y;
    obj->vars.herculesNpc.spellFrames = 0;
    obj->vars.herculesNpc.heldActor = NULL;
    obj->vars.herculesNpc.magicMode = 0;
    obj->vars.herculesNpc.hold.carried = NULL;
    obj->vars.herculesNpc.comboBlocked = 0;
    obj->vars.herculesNpc.guarding = 0;
    obj->priority = 1;
    obj->maxHealth = 2000;
    obj->health = 2000;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.herculesNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gHerculesDialogs[gCurrentArea], NULL);
    obj->vars.herculesNpc.range = 300;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_CreateNpc);
#endif

/* Turns `obj` (created elsewhere in model slot obj->vid) into the idle form at (x, y, z). */
Object *Hercules_InitNpc(Object *obj, s32 x, s32 y, s32 z) {
    D_800BCA38[obj->vid] = obj;
    gDialogCamTargets[0] = obj;
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->update = Hercules_NpcUpdate;
    obj->type = 0x27;
    obj->alpha = 0xFF;
    obj->floorY = y;
    obj->vars.herculesNpc.spellFrames = 0;
    obj->vars.herculesNpc.heldActor = NULL;
    obj->vars.herculesNpc.magicMode = 0;
    obj->vars.herculesNpc.hold.carried = NULL;
    obj->vars.herculesNpc.comboBlocked = 0;
    obj->vars.herculesNpc.guarding = 0;
    obj->priority = 1;
    obj->maxHealth = 2000;
    obj->health = 2000;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.herculesNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gHerculesDialogs[gCurrentArea], NULL);
    obj->vars.herculesNpc.range = 300;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    return obj;
}

/* Idle form, per frame, unless culled by distance (Actor_OutOfRange, range 3000): lands once on the
 * floor, faces the player and plays animation 0x156 unless a dialog animates it. */
void Hercules_NpcUpdate(Object *obj) {
    f32 vy;

    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 3000) == 0) {
        Obj_SavePos(obj);
        if (obj->vars.herculesNpc.landed == 0) {
            vy = obj->vel[1] - gDeltaTime * 11500.0f;
            gFloorY = obj->floorY;
            obj->vel[1] = vy;
            obj->worldPos[1] += vy * gDeltaTime;
            Obj_MoveAndLand(obj, 1);
            obj->vars.herculesNpc.landed = 1;
            obj->floorY = gFloorY;
            obj->worldPos[1] = gFloorY;
        }
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, 0x156, 0x100);
        }
    }
}

/* Creates the player form in model slot `slot` (object type 0xD, update Hercules_Update). */
#ifdef NON_MATCHING
/* NON_MATCHING: the -1 constant and the slot stores are scheduled differently (as in
 * Serena_Create). */
Object *Hercules_Create(s32 slot) {
    s32 unused[2];
    Object *obj = ModelActor_Create(slot, 0, 1551, 0);

    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_800BCA38[slot] = obj;
    gDialogCamTargets[0] = obj;
    obj->update = Hercules_Update;
    obj->type = 0xD;
    obj->alpha = 0xFF;
    obj->maxHealth = 2000;
    obj->health = 2000;
    obj->vars.hercules.attackerSlots = 2;
    obj->priority = 1;
    obj->anim = -1;
    obj->vars.hercules.groundState = 0;
    obj->vars.hercules.hold.carried = NULL;
    obj->vars.hercules.magicMode = 0;
    obj->vars.hercules.actionState = 0;
    obj->vars.hercules.attackChoice = 0;
    obj->vars.hercules.unk_58 = -1;
    obj->vars.hercules.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.hercules.guarding = 0;
    obj->vars.hercules.sector = -1;
    obj->vars.hercules.knockedDown = 0;
    obj->vars.hercules.comboBlocked = 0;
    obj->vars.hercules.heldActor = NULL;
    obj->vars.hercules.lockTarget = NULL;
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    gZPressed = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    Hercules_InitPaths(obj);
    return obj;
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_Create);
#endif

/* Turns `obj` (created elsewhere in model slot obj->vid) into the player form. */
Object *Hercules_Init(Object *obj) {
    s32 unused[2];

    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    gZPressed = 0;
    D_800BCA38[obj->vid] = obj;
    gDialogCamTargets[0] = obj;
    obj->update = Hercules_Update;
    obj->type = 0xD;
    obj->alpha = 0xFF;
    obj->maxHealth = 2000;
    obj->health = 2000;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.hercules.groundState = 0;
    obj->vars.hercules.hold.carried = NULL;
    obj->vars.hercules.magicMode = 0;
    obj->vars.hercules.actionState = 0;
    obj->vars.hercules.attackChoice = 0;
    obj->vars.hercules.unk_58 = -1;
    obj->vars.hercules.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.hercules.guarding = 0;
    obj->vars.hercules.sector = -1;
    obj->vars.hercules.knockedDown = 0;
    obj->vars.hercules.comboBlocked = 0;
    obj->vars.hercules.heldActor = NULL;
    obj->vars.hercules.lockTarget = NULL;
    obj->vars.hercules.attackerSlots = 2;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    Hercules_InitPaths(obj);
    return obj;
}

/* Player death (update after health reaches 0): on the first call drops a held object, screams,
 * plays the death animation (0x13B on its back, else 0x13F) and fades the music; then falls to
 * the floor and fades sound and the model; at the end frees the character's resources and calls
 * GameOver_Update. */
void Hercules_Die(Object *obj) {
    s32 animDone;
    f32 vy;
    f32 y;
    f32 floor;

    if (obj->update != Hercules_Die) {
        if (obj->vars.hercules.heldActor != NULL) {
            Actor_Release(obj);
        }
        if (gCamera->unk_28 != 0xC) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x26, 1, 4000.0f, obj->worldPos, 0);
        }
        Camera_SetMode(gCamera, 0xC, 0);
        if (Obj_CanMoveForward(obj)) {
            ModelActor_RestartAnim(obj, 0x13B, 0x80);
        } else {
            ModelActor_SetAnim(obj, 0x13F, 0x100);
        }
        obj->vars.hercules.actionState = 7;
        obj->update = Hercules_Die;
        obj->alpha = 0xFF;
        obj->vars.hercules.spellFrames = 0;
        sMagicWindup = 0;
        sMagicStarted = 1;
        Audio_SetMusicFade(-(gMusicVolume / 23));
    }
    if (obj->alpha == 0) {
        obj->priority = 8;
        Resource_FreeTag(5);
        DelayLoop();
        obj->draw = Obj_NoOp;
        GameOver_Update(obj);
        return;
    }
    animDone = ModelActor_AnimOnce(obj);
    vy = obj->vel[1] - gDeltaTime * 11500.0f;
    y = obj->worldPos[1] + vy * gDeltaTime;
    floor = obj->floorY;
    obj->vel[1] = vy;
    obj->worldPos[1] = y;
    if (y < floor) {
        obj->worldPos[1] = floor;
        obj->vel[1] = 0.0f;
    }
    if (animDone || obj->animTime > 80.0f) {
        Audio_SetSfxFade(-(gSfxVolumeMax / 23));
        obj->alpha -= 12;
        if (obj->alpha < 0) {
            obj->alpha = 0;
        }
        obj->priority = 8;
    }
    Obj_SavePos(obj);
}

/* Movement driven by the current animation: turning during the attacks 0x153-0x155, their lunges
 * (forward speed by frame, a hop in 0x155 outside areas 0x18-0x2B/0x37-0x3B) and swing sounds,
 * the climbing animations 0x146-0x149 (up/down along move.climb.height, climbing over the top), 0x14D/0x14E
 * (moved by the stick), the 0x14F/0x150 lunges (none while D_800BCC74 is set) and the dodges
 * 0x178-0x17A; any other animation stops horizontal movement. */
void Hercules_AnimMove(Object *obj) {
    s32 turn;

    if (D_801460C8 == 0 && (obj->anim < 0x156 ? obj->anim >= 0x153 : FALSE) && obj->vars.hercules.stickSpeed >= 6) {
        if (obj->vars.hercules.stickSpeed >= 31) {
            obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 3);
        } else {
            obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 5);
        }
    }
    switch (obj->anim) {
        case 0x150:
            if (D_800BCC74 != 0) {
                obj->vel[0] = obj->vel[2] = 0.0f;
                break;
            }
            if (!(obj->animTime < 8.0f) && obj->animTime < 27.0f) {
                Obj_SetForwardSpeed(obj, 0x8E8);
            }
            break;
        case 0x155:
            if (!(obj->animTime < 23.0f) && obj->animTime < 32.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
                if (obj->animTime < 29.0f && !IN_RANGE(gCurrentArea, 0x18, 0x2C) &&
                    !IN_RANGE(gCurrentArea, 0x37, 0x3C)) {
                    obj->vel[1] = 950.0f;
                }
            }
            if (!(obj->animTime < 21.0f) && obj->animTime < 22.0f) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            /* fallthrough */
        case 0x154:
            if (!(obj->animTime < 8.0f) && obj->animTime < 13.0f) {
                Obj_SetForwardSpeed(obj, 0x23A);
            }
            if (!(obj->animTime < 12.0f) && obj->animTime < 13.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            /* fallthrough */
        case 0x153:
            if (obj->animTime < 4.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
            }
            if (!(obj->animTime < 4.0f) && obj->animTime < 6.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case 0x171:
            if (!(obj->animTime < 17.0f) && obj->animTime < 21.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case 0x170:
            if (!(obj->animTime < 4.0f) && obj->animTime < 10.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case 0x149:
            if (!(obj->animTime < 26.0f) && obj->animTime < 45.0f) {
                obj->worldPos[1] += gDeltaTime * 405.0f;
            } else if (obj->animTime < 96.0f) {
                obj->worldPos[1] += gDeltaTime * 208.0f;
                Obj_SetForwardSpeed(obj, 0x1E);
            } else if (obj->animTime > 106.0f) {
                Obj_SetForwardSpeed(obj, 0x14A);
            }
            break;
        case 0x146:
        case 0x147:
        case 0x148:
            if (D_801460F8 == 0) {
                if (obj->anim == 0x147) {
                    D_80146068 = 0x131;
                    obj->vars.hercules.move.climb.height += gDeltaTime * 128.0f;
                    obj->worldPos[1] += gDeltaTime * 128.0f;
                    break;
                }
                if (obj->anim == 0x148) {
                    D_80146068 = 0x131;
                    obj->vars.hercules.move.climb.height -= gDeltaTime * 128.0f;
                    obj->worldPos[1] -= gDeltaTime * 128.0f;
                    break;
                }
            }
            if (obj->vars.hercules.stickSpeed >= 6) {
                if (D_801460F8 != 1) {
                    break;
                }
                turn = WrapAngleS16(gStickAngle + gCamera->rotY - gPlayer->rotY);
                turn = ABS(turn);
                if (turn < 0x2000) {
                    obj->vars.hercules.move.climb.height += gDeltaTime * 128.0f;
                    obj->worldPos[1] += gDeltaTime * 128.0f;
                    ModelActor_RestartAnim(obj, 0x147, D_80146068);
                } else if (turn > 0x6000) {
                    obj->vars.hercules.move.climb.height -= gDeltaTime * 128.0f;
                    obj->worldPos[1] -= gDeltaTime * 128.0f;
                    ModelActor_RestartAnim(obj, 0x148, D_80146068);
                }
                D_801460F8 = 0;
            } else {
                D_80146068 = 0x13A;
                ModelActor_SetAnim(obj, 0x146, 0x13A);
            }
            break;
        case 0x14D:
        case 0x14E:
            if (obj->vars.hercules.stickSpeed >= 6) {
                if (obj->vars.hercules.stickSpeed >= 31) {
                    obj->vars.hercules.stickSpeed = 15;
                }
                ModelActor_SetAnim(obj, 0x14E, obj->vars.hercules.stickSpeed * 15);
                obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 6);
                obj->worldPos[0] += MulSin(obj->vars.hercules.stickSpeed >> 1, obj->rotY);
                obj->worldPos[2] += MulCos(obj->vars.hercules.stickSpeed >> 1, obj->rotY);
                obj->vel[0] = MulSin(obj->vars.hercules.stickSpeed, obj->rotY);
                obj->vel[2] = MulCos(obj->vars.hercules.stickSpeed, obj->rotY);
            } else {
                obj->vars.hercules.stickSpeed = 0;
                obj->vel[0] = obj->vel[2] = 0.0f;
                ModelActor_SetAnim(obj, 0x14D, 0x100);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 2);
            Rumble_SendCmd(4, 0);
            break;
        case 0x14F:
            if (D_800BCC74 == 0) {
                if (obj->animTime < 4.0f) {
                    Obj_SetForwardSpeed(obj, 0x474);
                }
            } else {
                obj->vel[0] = obj->vel[2] = 0.0f;
            }
            if (!(obj->animTime < 4.0f) && obj->animTime < 7.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->worldPos, 0);
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 3);
            Rumble_SendCmd(4, 0);
            break;
        case 0x178:
            if (!(obj->animTime < 9.0f) && obj->animTime < 24.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(0x438, WrapAngleS16(obj->rotY + 0x8000));
                obj->vel[2] = MulCos(0x438, WrapAngleS16(obj->rotY + 0x8000));
            }
            break;
        case 0x179:
            if (obj->animTime < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(600, WrapAngleS16(obj->rotY - 0x4000));
                obj->vel[2] = MulCos(600, WrapAngleS16(obj->rotY - 0x4000));
            } else if (obj->animTime < 20.0f) {
                obj->vel[1] = 237.0f;
                obj->vel[0] = MulSin(600, WrapAngleS16(obj->rotY - 0x4000));
                obj->vel[2] = MulCos(600, WrapAngleS16(obj->rotY - 0x4000));
            }
            break;
        case 0x17A:
            if (obj->animTime < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(600, WrapAngleS16(obj->rotY + 0x4000));
                obj->vel[2] = MulCos(600, WrapAngleS16(obj->rotY + 0x4000));
            } else if (obj->animTime < 20.0f) {
                obj->vel[1] = 237.0f;
                obj->vel[0] = MulSin(600, WrapAngleS16(obj->rotY + 0x4000));
                obj->vel[2] = MulCos(600, WrapAngleS16(obj->rotY + 0x4000));
            }
            break;
        default:
            obj->vel[0] = obj->vel[2] = 0.0f;
            break;
    }
}

/* Ends a lift (actionState 2: animation 0x154, 4: 0x155) at the current frame; with D_801460C8 set,
 * turns to the nearest enemy in range. Returns 1 if a lift was ended. */
s32 Hercules_EndLift(Object *obj) {
    Object *target;

    if (obj->vars.hercules.actionState == 2) {
        ModelActor_SetAnimAt(obj, 0x154, 200, obj->animTime, 3.0f);
        obj->vars.hercules.actionState = 3;
        if (D_801460C8 != 0) {
            target = Obj_FindNearestInCone(obj, 0xE, 0x1F, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return 1;
    }
    if (obj->vars.hercules.actionState == 4) {
        ModelActor_SetAnimAt(obj, 0x155, 200, obj->animTime, 3.0f);
        obj->vars.hercules.actionState = 7;
        if (D_801460C8 != 0) {
            target = Obj_FindNearestInCone(obj, 0xE, 0x1F, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return 1;
    }
    return 0;
}

/* Attack input: with an object in hand (heldActor) a throw (0x174, Actor_HeldHit) when D_801460FC is
 * set; on the ground (groundState 0, -3, -4) C-left does 0x170, B held 5+ frames (attackChoice 0) starts
 * 0x14C then 0x14D, and with D_801460FC set B attacks: with R (gJumpRequest) by attackChoice (0: 0x171
 * costing 175 health; 1: 0x150 at the nearest enemy), else 0x153 (or 0x175 seizing a type
 * 0x17-0x19 enemy when attackChoice is 2). Returns 1 when an action started. */
s32 Hercules_Attack(Object *obj) {
    Object *target;

    if (obj->vars.hercules.carryState == 1 || obj->vars.hercules.hold.carried != NULL) {
        return 0;
    }
    if (obj->vars.hercules.heldActor != NULL) {
        if (D_801460FC == 0) {
            return 0;
        }
        Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->worldPos, 0);
        ModelActor_RestartAnim(obj, 0x174, 0x100);
        obj->vars.hercules.actionState = 7;
        Actor_HeldHit(obj);
        return 1;
    }
    if (obj->vars.hercules.groundState == 0 || obj->vars.hercules.groundState == -3 || obj->vars.hercules.groundState == -4) {
        if ((gContPressed[0] & 2) && obj->vars.hercules.magicMode == 0 && obj->anim != 0x170) {
            Audio_PlaySfxAt(0x2E, 1, 4000.0f, obj->worldPos, 0);
            ModelActor_StartAnim(obj, 0x170, 0x140);
            obj->vars.hercules.actionState = 7;
            return 1;
        }
        if (!(gContHeld[0] & 0x4000)) {
            return 0;
        }
        if (obj->vars.hercules.attackChoice == 0 && gBHeldFrames >= 5) {
            gBHeldFrames = 4;
            switch (obj->anim) {
                case 0x14D:
                case 0x14E:
                    return 1;
                case 0x14C:
                    ModelActor_SetAnim(obj, 0x14D, 0x100);
                    obj->vars.hercules.actionState = 9;
                    return 1;
                default:
                    ModelActor_SetAnim(obj, 0x14C, 0x100);
                    obj->vars.hercules.actionState = 7;
                    return 1;
            }
        }
        if (D_801460FC == 0) {
            return 0;
        }
        switch (obj->vars.hercules.attackChoice) {
            case 0:
                if (gJumpRequest != 0 && obj->health >= 0xB0) {
                    Obj_TakeDamage(NULL, obj, 0xAF);
                    ModelActor_StartAnim(obj, 0x171, 0x168);
                    obj->vars.hercules.actionState = 7;
                    gPlayerInvulnTimer = 15;
                    gPlayerInvulnBlink = 0;
                    return 1;
                }
                break;
            case 1:
                if (gJumpRequest != 0 && obj->vars.hercules.groundState != -4) {
                    Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->worldPos, 0);
                    ModelActor_StartAnim(obj, 0x150, 0x100);
                    obj->vars.hercules.actionState = 9;
                    target = Obj_FindNearestInCone(obj, 0xE, 0x25, 800, 0x6000, 0);
                    if (target != NULL) {
                        Obj_TurnToward(obj, target, 1);
                    }
                    return 1;
                }
                break;
        }
        if (obj->vars.hercules.actionState != 0) {
            return 0;
        }
        target = Obj_FindNearestInCone(obj, 0xE, 0x25, 800, 0x7000, 0);
        if (target != NULL) {
            if (obj->vars.hercules.stickSpeed >= 6 && IN_RANGE(target->type, 0x17, 0x1A)) {
                Player_ChooseAttack(obj, target);
                if (obj->vars.hercules.attackChoice == 2 && target->vars.actor.hold.h[1] == 0 && target->draw != Obj_NoOp &&
                    target->vars.actor.downTimer > 0 && Obj_FacingEachOther(obj, target, 0x5000)) {
                    ModelActor_SetAnim(obj, 0x175, 0x180);
                    obj->vars.hercules.actionState = 7;
                    Actor_Grabbed(target, obj);
                    return 1;
                }
            }
            if (D_801460C8 != 0) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        ModelActor_StartAnim(obj, 0x153, 0x100);
        obj->vars.hercules.actionState = 1;
        obj->vars.hercules.comboBlocked = 0;
        return 1;
    } else if (obj->vars.hercules.groundState == 1) {
        return 0;
    }
    /* other ground states return no value (as in the ROM) */
}

/* Actions after the animation step (`animDone`: it ended): C-down dodges (0x178-0x17B), the attack
 * input (Hercules_Attack), dropping a held object, A to grab an enemy, pick up a type 0x20 object,
 * climb a type 0x22 object or push a type 0x23 block, lift and throw what is held (0x15A-0x16B in
 * three sets by object size), the lock-on candidate and the movement animation (walk 0x157/0x176,
 * run 0x158, sprint 0x159, idle 0x156). */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation ($v1/$a0 swapped from the first switch on) and scheduling. */
void Hercules_Actions(Object *obj, s32 animDone) {
    s32 holding;
    s32 step;
    s32 carrying;
    s32 starting;
    s32 anim;
    s32 turn;
    s32 blocked;
    s32 sfx;
    Object *target;
    Object *found;

    holding = FALSE;
    if (obj->vars.hercules.spellFrames != 0) {
        return;
    }
    carrying = FALSE;
    step = 0;
    switch (obj->anim) {
        case 0x164:
        case 0x165:
            carrying = TRUE;
            step = 6;
            break;
        case 0x15E:
        case 0x15F:
        case 0x16A:
        case 0x16B:
            carrying = TRUE;
            step = 12;
            break;
    }
    if (obj->vars.hercules.hold.carried != NULL && carrying) {
        if (obj->vars.hercules.carryState >= 2) {
            obj->vars.hercules.carryState--;
        }
    } else {
        obj->vars.hercules.carryState = 0;
    }
    Player_ChooseAttack(obj, NULL);

    /* C-down: dodge (back flip, side rolls) */
    if ((gContHeld[0] & 4) && obj->vars.hercules.hold.carried == NULL && obj->vars.hercules.groundState != -2 && obj->vars.hercules.groundState != 1 && obj->vars.hercules.magicMode == 0 &&
        obj->vars.hercules.heldActor == NULL) {
        obj->vars.hercules.guarding = 1;
        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
        if (obj->vars.hercules.stickSpeed >= 31 && gCamera->unk_28 != 3) {
            turn = WrapAngleS16(gStickWorldAngle - gPlayer->rotY);
            obj->vars.hercules.actionState = 9;
            if (ABS(turn) > 0x6000) {
                ModelActor_RestartAnim(obj, 0x178, 0x180);
            } else if (turn < -0x2000) {
                ModelActor_RestartAnim(obj, 0x179, 0x180);
            } else if (turn > 0x2000) {
                ModelActor_RestartAnim(obj, 0x17A, 0x180);
            } else {
                ModelActor_SetAnim(obj, 0x17B, 0x180);
                obj->vars.hercules.actionState = 0;
            }
            if (!(guRandom() & 1) && obj->anim != 0x17B) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->worldPos, 0);
            }
            return;
        }
        if (IN_RANGE(obj->anim, 0x178, 0x17C)) {
            ModelActor_SetAnim(obj, 0x17B, 0x180);
            obj->vars.hercules.actionState = 0;
            return;
        }
        ModelActor_StartAnim(obj, 0x177, 0x180);
        obj->vars.hercules.actionState = 7;
        return;
    }
    obj->vars.hercules.guarding = 0;

    if (Hercules_Attack(obj)) {
        gHitEffect = NULL;
        return;
    }
    if (obj->vars.hercules.heldActor != NULL) {
        if (gAPressed != 0) {
            Actor_Release(obj);
        }
        return;
    }
    if (obj->vars.hercules.groundState == 1) {
        if (animDone) {
            ModelActor_StartAnim(obj, 0x13D, 0x100);
        }
        return;
    }
    if (obj->vars.hercules.groundState == -2) {
        return;
    }
    if (D_80146104 != 0) {
        D_80146104--;
    } else {
        D_801460D8 = -1;
    }
    if (obj->vars.hercules.hold.carried != NULL && obj->vars.hercules.hold.carried->vars.throwable.liftKind != -99) {
        holding = TRUE;
    }
    starting = FALSE;
    switch (D_801460D8) {
        case 0x15B:
            starting = TRUE;
            break;
        case 0x161:
            starting = TRUE;
        case 0x162:
        case 0x163:
            step = 6;
            break;
        case 0x167:
            starting = TRUE;
        case 0x168:
        case 0x169:
            step = 12;
            break;
    }

    /* A: grab, lift and throw */
    if ((gContHeld[0] & 0x8000) || starting || holding) {
        if (gAPressed != 0 && obj->vars.hercules.carryState == 1) {
            /* throw */
            ModelActor_SetAnim(obj, step + 0x15A, 0x200);
            target = obj->vars.hercules.hold.carried;
            obj->vars.hercules.actionState = 7;
            sfx = 0x37;
            if (target != NULL && target->vars.actor.weight > 1000) {
                sfx = 0x38;
            }
            Audio_PlaySfxAt(sfx, 1, 4000.0f, obj->worldPos, 0);
            return;
        }
        if (obj->vars.hercules.carryState == 0) {
            target = NULL;
            if (obj->vars.hercules.hold.carried != NULL) {
                target = obj->vars.hercules.hold.carried;
            }
            switch (D_801460D8) {
                case 0x15B:
                case 0x161:
                case 0x167:
                    if (target == NULL) {
                        break;
                    }
                    if (IN_RANGE(target->type, 0x14, 0x1F)) {
                        if (target->vars.actor.downTimer > 0) {
                            ModelActor_SetAnim(obj, 0x15C, 0x200);
                            obj->vars.hercules.actionState = 7;
                            Obj_PickUp(target, obj);
                            D_801460D8 = 0x15C;
                            D_80146104 = 4;
                            return;
                        }
                        if (target->type == 0x20) {
                            if (target->vars.throwable.kind == 2) {
                                Obj_PutDown(obj, 0);
                            } else {
                                Obj_PutDown(obj, 1);
                            }
                        } else {
                            Obj_PutDown(obj, 1);
                        }
                        D_80146104 = 0;
                        D_801460D8 = -1;
                        break;
                    }
                    anim = step + 0x15C;
                    ModelActor_SetAnim(obj, anim, 0x200);
                    obj->vars.hercules.actionState = 7;
                    Obj_PickUp(target, obj);
                    D_801460D8 = anim;
                    D_80146104 = 4;
                    return;
                case 0x15C:
                case 0x162:
                case 0x168:
                    if (target == NULL) {
                        break;
                    }
                    Obj_PickUp(target, obj);
                    anim = step + 0x15D;
                    ModelActor_StartAnim(obj, anim, 0x300);
                    obj->vars.hercules.actionState = 11;
                    gLiftGauge = 25000;
                    D_801460D8 = anim;
                    D_80146104 = 4;
                    if (target->vars.actor.weight > 1000) {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x31, 1, 4000.0f, obj->worldPos, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x2F, 1, 4000.0f, obj->worldPos, 0);
                    }
                    return;
                case 0x15D:
                case 0x163:
                case 0x169:
                    D_801460D8 = step + 0x15D;
                    D_80146104 = 2;
                    break;
                default:
                    if (obj->vars.hercules.hold.carried != NULL) {
                        Obj_PutDown(obj, 1);
                        D_80146104 = 0;
                        D_801460D8 = -1;
                    }
                    target = Obj_FindNearestInCone(obj, 0xE, 0x38, 1400, 0x5000, 1);
                    Player_ChooseAttack(obj, target);
                    if (target == NULL) {
                        break;
                    }
                    if (gAPressed != 0 && target->type == 0x22 && obj->vars.hercules.attackChoice == 2 && obj->vars.hercules.groundState != 1 &&
                        obj->vars.hercules.groundState != -1 && target->vars.climbable.surface == 0) {
                        /* grab a ledge and hang from it */
                        ModelActor_SetAnim(obj, 0x146, D_80146068);
                        obj->vars.hercules.actionState = 9;
                        obj->worldPos[0] = target->worldPos[0];
                        obj->worldPos[1] = target->worldPos[1];
                        obj->worldPos[2] = target->worldPos[2];
                        obj->rotY = target->rotY;
                        obj->worldPos[0] += MulSin(50, (obj->rotY + 0x8000) & 0xFFFF);
                        obj->worldPos[2] += MulCos(50, (obj->rotY + 0x8000) & 0xFFFF);
                        obj->vel[0] = 0.0f;
                        obj->vel[1] = 0.0f;
                        obj->vel[2] = 0.0f;
                        obj->vars.hercules.move.climb.height = gDeltaTime * 128.0f;
                        obj->worldPos[1] += gDeltaTime * 128.0f;
                        obj->vars.hercules.groundState = -1;
                        obj->vars.hercules.move.climb.top = target->vars.climbable.height - 150;
                        D_801460F8 = 0;
                        obj->vars.hercules.landing.climbSurface = target->vars.climbable.surface;
                        Obj_SavePos(obj);
                        Camera_ResetDefault();
                        return;
                    }
                    if (IN_RANGE(target->type, 0x14, 0x21) && obj->vars.hercules.attackChoice == 2) {
                        if (target->vars.actor.hold.h[1] != 0 || gAPressed == 0 || target->draw == Obj_NoOp) {
                            break;
                        }
                        if (target->type < 0x1F) {
                            /* grab an enemy */
                            if (target->vars.actor.downTimer <= 0) {
                                break;
                            }
                            ModelActor_SwitchAnim(obj, 0x15B, 300);
                            obj->vars.hercules.actionState = 7;
                            D_801460D8 = 0x15B;
                            obj->vars.hercules.hold.carried = target;
                            D_80146104 = 4;
                            return;
                        }
                        /* pick up a liftable object (type 0x20, size by kind) */
                        blocked = FALSE;
                        if (target->type == 0x20 && (target->vars.throwable.kind < 3 || target->vars.throwable.kind == 7) &&
                            gThrownObject != NULL && gThrownObject->type == target->type) {
                            if ((target->vars.throwable.kind < 3 && gThrownObject->vars.throwable.kind < 3) ||
                                (target->vars.throwable.kind == 7 && gThrownObject->vars.throwable.kind == target->vars.throwable.kind)) {
                                blocked = TRUE;
                            }
                        }
                        if (blocked) {
                            break;
                        }
                        step = 0;
                        if (target->type == 0x20 && target->vars.throwable.kind >= 0) {
                            if (target->vars.throwable.kind < 3) {
                                step = 6;
                            } else if (target->vars.throwable.kind < 6) {
                                step = 12;
                            }
                        }
                        anim = step + 0x15B;
                        ModelActor_SwitchAnim(obj, anim, 300);
                        obj->vars.hercules.actionState = 7;
                        obj->vars.hercules.hold.carried = target;
                        D_801460D8 = anim;
                        D_80146104 = 4;
                        return;
                    }
                    if (target->type == 0x23 && obj->vars.hercules.attackChoice == 2) {
                        /* push a block */
                        target->vars.pushBlock.pushRequested = 1;
                        target->vars.pushBlock.pushDelay = 5;
                        target->vars.pushBlock.pushHeading = obj->rotY;
                        ModelActor_StartAnim(obj, 0x151, 0x100);
                        obj->vars.hercules.actionState = 7;
                        return;
                    }
                    break;
            }
        }
    }

    if (obj->vars.hercules.hold.carried != NULL && obj->vars.hercules.carryState == 0 && D_80146104 <= 0) {
        if (D_801460D8 < 0) {
            Obj_PutDown(obj, 1);
        } else {
            Obj_PutDown(obj, 0);
        }
    }
    if (!(gFrameCount & 7)) {
        found = Obj_FindNearest(obj, 0xE, 0x38, 1400, 1, 0);
        if (found != NULL) {
            gCandidateMarker->vars.targetMarker.target = found;
        }
    }
    if (obj->vars.hercules.lockTarget == NULL && (gCamera->unk_28 == 1 || gCamera->unk_28 == 6)) {
        Camera_SetMode(gCamera, 2, 0);
    }

    /* movement animation */
    if (obj->vars.hercules.stickSpeed >= 6) {
        if (obj->vars.hercules.carryState != 0) {
            target = obj->vars.hercules.hold.carried;
            step = 0;
            if (target->type == 0x20 && target->vars.throwable.kind >= 0) {
                if (target->vars.throwable.kind < 3) {
                    step = 6;
                } else if (target->vars.throwable.kind < 6) {
                    step = 12;
                }
            }
            ModelActor_SetAnim(obj, step + 0x15E, obj->vars.hercules.stickSpeed * 13);
            obj->vars.hercules.actionState = 0;
            return;
        }
        if (step != 0 && obj->vars.hercules.hold.carried != NULL) {
            return;
        }
        if (obj->vars.hercules.stickSpeed >= 61) {
            ModelActor_SwitchAnim(obj, 0x159, obj->vars.hercules.stickSpeed * 4);
        } else if (obj->vars.hercules.stickSpeed >= 31) {
            if (obj->lastAnim == 0x157 || obj->lastAnim == 0x176) {
                ModelActor_SwitchAnimBlend(obj, 0x158, obj->vars.hercules.stickSpeed * 8, 2, 1.0f);
                obj->vars.hercules.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, 0x158, obj->vars.hercules.stickSpeed * 8);
        } else {
            s32 walk;

            if (obj->lastAnim == 0x156) {
                if (obj->vars.hercules.groundState == -4) {
                    ModelActor_RestartAnim(obj, 0x176, obj->vars.hercules.stickSpeed * 13);
                } else {
                    ModelActor_RestartAnim(obj, 0x157, obj->vars.hercules.stickSpeed * 13);
                }
                obj->vars.hercules.actionState = 0;
                return;
            }
            /* walk: 0x176 (bank-2 splash steps) while groundState is -4 */
            if (obj->vars.hercules.groundState == -4) {
                walk = 0x176;
            } else {
                walk = 0x157;
            }
            ModelActor_SwitchAnim(obj, walk, obj->vars.hercules.stickSpeed * 13);
        }
    } else {
        if (obj->vars.hercules.carryState != 0) {
            target = obj->vars.hercules.hold.carried;
            step = 0;
            if (target->type == 0x20 && target->vars.throwable.kind >= 0) {
                if (target->vars.throwable.kind < 3) {
                    step = 6;
                } else if (target->vars.throwable.kind < 6) {
                    step = 12;
                }
            }
            ModelActor_SetAnim(obj, step + 0x15F, 0x100);
            obj->vars.hercules.actionState = 0;
            return;
        }
        if (step != 0 && obj->vars.hercules.hold.carried != NULL) {
            return;
        }
        if (obj->vars.hercules.lockTarget == NULL) {
            ModelActor_SwitchAnim(obj, 0x156, 0x100);
        }
    }
    obj->vars.hercules.actionState = 0;
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_Actions);
#endif

/* Jump: R (outside areas 0x18-0x2B and 0x37-0x3B, holding nothing and not dodging) starts a jump
 * from the ground (groundState 0 or -3) with animation 0x13C and sound 0x2D, unless lifting or holding
 * a grabbed object; then applies gravity, weaker while the jump (groundState 1) lasts and none
 * while climbing (groundState -1). */
void Hercules_Jump(Object *obj) {
    gJumpRequest = 0;
    if (!IN_RANGE(gCurrentArea, 0x18, 0x2C) && !IN_RANGE(gCurrentArea, 0x37, 0x3C) && obj->vars.hercules.heldActor == NULL &&
        obj->vars.hercules.guarding == 0 && (gContPressed[0] & 0x10)) {
        gJumpRequest = 1;
    }
#if defined(VERSION_P2000)
    /* L: high jump */
    if (obj->vars.hercules.magicMode == 0 && (gContPressed[0] & 0x20)) {
        gContPressed[0] &= ~0x20;
        gJumpRequest = 2;
    }
#endif
    if (obj->vars.hercules.actionState != 0) {
        gJumpRequest = 0;
    }
    if (gJumpRequest != 0 && (obj->vars.hercules.groundState == 0 || obj->vars.hercules.groundState == -3) && D_801460FC == 0 && obj->vars.hercules.carryState == 0 &&
        obj->vars.hercules.hold.carried == NULL) {
#if defined(VERSION_P2000)
        if (gJumpRequest == 2) {
            gJumpRequest = 1;
            obj->vel[1] = 7600.0f;
        } else {
            obj->vel[1] = 3800.0f;
        }
        obj->vars.hercules.groundState = 1;
        obj->worldPos[1] += 1.0f;
#else
        obj->vars.hercules.groundState = 1;
        obj->vel[1] = 3800.0f;
        obj->worldPos[1] += 1.0f;
#endif
        ModelActor_StartAnim(obj, 0x13C, 0x100);
        obj->vars.hercules.actionState = 0;
        Audio_PlaySfxAt(0x2D, 1, 4000.0f, obj->worldPos, 0);
    }
    if (obj->vars.hercules.groundState == 1) {
        obj->vel[1] += gDeltaTime * 475.0f;
    }
    if (obj->vars.hercules.groundState != -1) {
        obj->vel[1] -= gDeltaTime * 11500.0f;
    }
}

/* Player update (update) while in control: buttons (C-up toggles magicMode, A: D_8014606C, B and Z
 * held counters; releasing a charged B swing plays 0x14F), stickSpeed (0-82, capped
 * while carrying, in water or on coloured ground; the stick shakes by ScreenShake_GetLast), the
 * per-state movement step (Hercules_AnimMove), the collision scan, the jump, turning towards the
 * stick, the animation step (climbing 0x146-0x149), then combo windows, lifting (A mashed,
 * gLiftGauge up to 100000), getting up and the actions (Hercules_Actions); floor handling: deadly
 * floors, water (groundState -2), coloured ground (-3/-4, D_800BDCE0) with footprints and dust,
 * steep slopes, landing (0x142) and falls (scream from 4000), death, triggers, sectors and the
 * A-button dialog of a readable object ("DLOBJ_<area>_<n>"). */
void Hercules_Update(Object *obj) {
    Object *target;
    Object *held;
    s32 busy;
    s32 animDone;
    s32 landed;
    s32 stickX;
    s32 stickY;
    s32 tmp;
    s32 turn;
    s32 offset;
    f32 mag;
    f32 height;
    s32 unused1[16];
    u8 color[3];
    s32 unused2[7];

    if (gPauseScreen != 0) {
        return;
    }
    Obj_SavePos(obj);
    if (obj->vars.hercules.attackerSlots == 2) {
        D_801460E8++;
    } else {
        if (D_801460E8 > 300) {
            Audio_PlaySfxAt(0x90, 0, 0.0f, NULL, 0);
        }
        D_801460E8 = 0;
    }
    if ((gContHeld[0] & 0xC000) && obj->vars.hercules.spellFrames == 0) {
        obj->vars.hercules.magicMode = 0;
    } else if (obj->vars.hercules.magicMode == 0 && (gContPressed[0] & 8)) {
        obj->vars.hercules.magicMode = 1;
        gContPressed[0] &= ~8;
    }
    if (gContPressed[0] & 0x8000) {
        gAPressed = 1;
        D_8014606C = 1;
    } else {
        gAPressed = 0;
        D_8014606C = 0;
    }
    if ((gContHeld[0] & 0x4000) && obj->vars.hercules.carryState == 0 && obj->vars.hercules.guarding == 0) {
        gBHeldFrames++;
    } else {
        gBHeldFrames = 0;
        if (obj->anim == 0x14D || obj->anim == 0x14E) {
            /* B released while charging: swing */
            Audio_PlaySfxAt(guRandom() % 4 + 0x33, 1, 4000.0f, obj->worldPos, 0);
            ModelActor_SetAnim(obj, 0x14F, 300);
            obj->vars.hercules.actionState = 9;
            target = Obj_FindNearestInCone(obj, 0xE, 0x25, 800, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
    }
    if (gZLatch != 0) {
        gZPressed = 1;
        gZLatch = 0;
        gZPrevPressFrame = gZPressFrame;
        gZPressFrame = gFrameCount;
    } else {
        gZPressed = 0;
    }
    if (gContHeld[0] & 0x2000) {
        gZHeldFrames++;
    } else {
        gZHeldFrames = 0;
    }

    stickX = gContStickX[0];
    stickY = gContStickY[0];
    /* stick shake (ScreenShake_GetLast) */
    tmp = ScreenShake_GetLast();
    if (tmp != 0 && obj->vars.hercules.spellFrames == 0) {
        stickX += RandRange(-tmp, tmp);
        stickY += RandRange(-tmp, tmp);
    }
    mag = sqrtf(stickX * stickX + stickY * stickY) * 0.925f;
    if (mag > 82.0f) {
        mag = 82.0f;
    }
    obj->vars.hercules.stickMag = mag;
    if (mag < 5.0f) {
        obj->vars.hercules.stickSpeed = 0;
    } else {
        if (mag > 5.0f && obj->vars.hercules.stickSpeed < 6) {
            obj->vars.hercules.stickSpeed = 5;
        }
        obj->vars.hercules.stickSpeed = obj->vars.hercules.stickSpeed + (mag - obj->vars.hercules.stickSpeed) * gDeltaTime / 0.34f;
        if (obj->vars.hercules.stickSpeed > 82) {
            obj->vars.hercules.stickSpeed = 82;
        }
        if (obj->vars.hercules.stickSpeed < 0) {
            obj->vars.hercules.stickSpeed = 0;
        }
    }
    if (obj->vars.hercules.hold.carried != NULL) {
        if (obj->vars.hercules.stickSpeed > 30) {
            obj->vars.hercules.stickSpeed = 30;
        }
    } else {
        if (obj->vars.hercules.groundState == -2) {
            if (obj->vars.hercules.stickSpeed > 30) {
                obj->vars.hercules.stickSpeed = 30;
            }
        } else if (obj->vars.hercules.groundState == -3) {
            if (obj->vars.hercules.stickSpeed > 30) {
                obj->vars.hercules.stickSpeed = 45;
            }
        } else if (obj->vars.hercules.groundState == -4) {
            if (obj->vars.hercules.stickSpeed > 22) {
                obj->vars.hercules.stickSpeed = 22;
            }
        }
    }
    if (obj->vars.hercules.stickSpeed >= 6) {
        D_800BC9E4 = 0;
    } else {
        if (D_800BC9E4 >= 0) {
            D_800BC9E4++;
        }
        obj->vars.hercules.stickSpeed = 0;
    }
    gStickAngle = iatan2(stickX, stickY);
    gStickWorldAngle = gCamera->rotY + gStickAngle;
    if (obj->vars.hercules.knockdownDamage > 0) {
        obj->vars.hercules.knockdownDamage -= 2;
        if (obj->vars.hercules.knockdownDamage < 0) {
            obj->vars.hercules.knockdownDamage = 0;
        }
    }
    switch (obj->vars.hercules.actionState) {
        case 7:
        case 11:
            obj->vel[0] = 0.0f;
            obj->vel[2] = 0.0f;
            Hercules_AnimMove(obj);
            busy = TRUE;
            D_8014606C = 0;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 9:
            Hercules_AnimMove(obj);
            busy = TRUE;
            D_8014606C = 0;
            break;
        case 0:
        default:
            busy = FALSE;
            break;
    }
    if (obj->vars.hercules.hold.carried != NULL && (D_801460D8 == 0x163 || D_801460D8 == 0x169)) {
        busy = TRUE;
    }
    if (obj->vars.hercules.guarding != 0 && (obj->anim == 0x177 || obj->anim == 0x17B)) {
        busy = TRUE;
    }
    Hercules_Spells(obj);
    if (obj->vars.hercules.spellFrames != 0) {
        busy = TRUE;
    }
    D_801460FC = 0;
    if (gContPressed[0] & 0x4000) {
        D_801460FC = 1;
    }
    Hercules_Jump(obj);
    if (!busy) {
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            if (obj->vars.hercules.stickSpeed >= 6) {
                if (obj->vars.hercules.groundState == 0 || obj->vars.hercules.groundState == -2 || obj->vars.hercules.groundState == -4 || obj->vars.hercules.groundState == -3) {
                    if (obj->vars.hercules.stickSpeed >= 31) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 3);
                    } else if (obj->vars.hercules.stickSpeed >= 24) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 6);
                    } else {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 2);
                    }
                } else {
                    turn = WrapAngleS16(gStickWorldAngle - obj->rotY);
                    if (turn < 0) {
                        turn = -turn;
                    }
                    if (turn < 0x4000) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 12);
                    } else {
                        obj->vars.hercules.stickSpeed = 0;
                    }
                }
            }
        } else {
            obj->vars.hercules.stickSpeed = 0;
        }
        Obj_SetForwardSpeed(obj, obj->vars.hercules.stickSpeed * 16 + obj->vars.hercules.stickSpeed * 3);
    }
    Obj_ApplyVelocityDt(obj);

    switch (obj->vars.hercules.actionState) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 7:
        case 8:
        case 9:
        case 10:
            if (obj->anim == 0x147) {
                /* climbing up */
                if (obj->vars.hercules.landing.climbSurface != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = guRandom() % 32 + 40;
                }
                D_801460F8 = ModelActor_AnimOnce(obj);
                animDone = FALSE;
                if (gAPressed == 0) {
                    if (obj->vars.hercules.move.climb.height >= obj->vars.hercules.move.climb.top) {
                        ModelActor_SetAnim(obj, 0x149, 0x200);
                    }
                } else {
                    animDone = TRUE;
                    gAPressed = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->vars.hercules.groundState = 0;
                }
            } else if (obj->anim == 0x148) {
                /* climbing down */
                if (obj->vars.hercules.landing.climbSurface != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = guRandom() % 32 + 40;
                }
                D_801460F8 = ModelActor_AnimOnce(obj);
                animDone = FALSE;
                if (gAPressed == 0) {
                    if (obj->vars.hercules.move.climb.height < 251) {
                        obj->vars.hercules.groundState = 0;
                        animDone = TRUE;
                    }
                } else {
                    animDone = TRUE;
                    gAPressed = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->vars.hercules.groundState = 0;
                }
            } else if (obj->anim == 0x146) {
                /* holding on */
                ModelActor_AnimLoop(obj);
                D_801460F8 = 1;
                animDone = FALSE;
                if (gAPressed != 0) {
                    animDone = TRUE;
                    gAPressed = 0;
                    gContPressed[0] ^= 0x8000;
                    obj->vars.hercules.groundState = 0;
                }
            } else if (obj->anim == 0x149) {
                /* climbing over the top */
                if (obj->vars.hercules.landing.climbSurface != 0) {
                    Hercules_Footsteps(obj, 0x31, 0);
                } else if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 1, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = guRandom() % 32 + 40;
                }
                animDone = ModelActor_AnimOnce(obj);
                if (animDone == 1) {
                    obj->vars.hercules.groundState = 0;
                }
            } else if (obj->anim == 0x14D || obj->anim == 0x14E) {
                animDone = ModelActor_AnimLoop(obj);
            } else {
                if ((obj->anim == 0x14A || obj->anim == 0x14B) && obj->vars.hercules.hold.carried != NULL) {
                    Obj_PutDown(obj, 1);
                    D_80146104 = 0;
                    D_801460D8 = -1;
                }
                animDone = ModelActor_AnimOnce(obj);
            }
            break;
        case 11:
            animDone = FALSE;
            break;
        case 0:
        default:
            if (obj->anim == 0x13C) {
                animDone = ModelActor_AnimOnce(obj);
            } else {
                animDone = ModelActor_AnimLoop(obj);
            }
            break;
    }

    if (!animDone) {
        if ((obj->anim == 0x15A || obj->anim == 0x160 || obj->anim == 0x166) && obj->animTime >= 27.0f &&
            obj->vars.hercules.carryState != 0) {
            /* throw what is carried */
            target = Obj_FindNearestInCone(obj, 0xE, 0x1F, 800, 0x5000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
            Obj_Throw(obj);
            gLiftGauge = 0;
            obj->vars.hercules.carryState = 0;
        }
        switch (obj->vars.hercules.actionState) {
            case 1:
                if ((gContPressed[0] & 0x4000) && obj->vars.hercules.comboBlocked == 0 && obj->animTime >= 6.0f) {
                    obj->vars.hercules.actionState = 2;
                }
                break;
            case 3:
                if ((gContPressed[0] & 0x4000) && obj->vars.hercules.comboBlocked == 0 && obj->animTime >= 14.0f) {
                    obj->vars.hercules.actionState = 4;
                }
                break;
            case 2:
            case 4:
                Hercules_EndLift(obj);
                break;
            case 11:
                /* lifting: A mashed fills gLiftGauge up to 100000 */
                held = obj->vars.hercules.hold.carried;
                if (held->vars.throwable.liftKind != -99 && ModelActor_AnimOnce(obj) == 1) {
                    gLiftGauge = 100000;
                }
                if (gLiftGauge >= 100000) {
                    obj->vars.hercules.carryState = 10;
                    obj->vars.hercules.lockTarget = NULL;
                    gTargetMarker->vars.targetMarker.target = 0;
                    offset = 0;
                    if (held->type == 0x20) {
                        if (held->vars.throwable.kind >= 0) {
                            if (held->vars.throwable.kind < 3) {
                                offset = 6;
                            } else if (held->vars.throwable.kind < 6) {
                                offset = 12;
                            }
                        }
                    }
                    ModelActor_SetAnim(obj, offset + 0x15F, 0x100);
                    obj->vars.hercules.actionState = 0;
                } else if (held->vars.throwable.liftKind == -99) {
                    gLiftGauge = LiftGauge_Step(0, 0x8000, gLiftGauge, held->vars.actor.weight);
                    ModelActor_AnimSetFraction(obj, gLiftGauge / 100000.0f);
                }
                if (gLiftGauge == 0) {
                    if (obj->vars.hercules.hold.carried != NULL) {
                        if (held->type == 0x20) {
                            if (held->vars.throwable.kind == 2) {
                                Obj_PutDown(obj, 0);
                            } else {
                                Obj_PutDown(obj, 1);
                            }
                        } else {
                            Obj_PutDown(obj, 1);
                        }
                    }
                    gLiftGauge = 0;
                    obj->vars.hercules.carryState = 0;
                    Hercules_Actions(obj, animDone);
                }
                break;
            case 10:
                if (obj->vars.hercules.groundState == 0) {
                    if (obj->vars.hercules.stickSpeed >= 6) {
                        Hercules_Actions(obj, animDone);
                    } else {
                        /* hold the pose at frame 32 */
                        if (obj->animTime < 32.0f) {
                            ModelActor_SetAnimAt(obj, obj->anim, 0x180, 32.0f, 1.0f);
                        }
                        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
                        obj->worldPos[0] = obj->prevPos[0];
                        obj->worldPos[1] = obj->prevPos[1];
                        obj->worldPos[2] = obj->prevPos[2];
                    }
                }
                break;
            case 7:
            case 9:
                break;
            case 0:
            default:
                Hercules_Actions(obj, animDone);
                break;
        }
    } else {
        if (obj->anim == 0x13F) {
            ModelActor_SetAnim(obj, 0x141, 0x100);
            return;
        }
        if (obj->anim == 0x13E) {
            ModelActor_SetAnim(obj, 0x140, 0x100);
            return;
        }
        if (obj->anim == 0x15B || obj->anim == 0x161 || obj->anim == 0x167) {
            /* lifted in area 0: fires the trigger gTrigChironMeter once gDialogVars.chironStep is 1 */
            if (gCurrentArea == 0 && obj->vars.hercules.hold.carried->vars.throwable.liftKind == -99 &&
                gTriggers[gTrigChironMeter].activated == 0 && gDialogVars.chironStep == 1) {
                gTriggers[gTrigChironMeter].activated = gDialogVars.chironStep;
            }
        } else if (obj->anim == 0x140 || obj->anim == 0x141) {
            /* got up */
            gPlayerInvulnTimer = 30;
            gPlayerInvulnBlink = 1;
            obj->vars.hercules.knockedDown = 0;
        }
        Hercules_Actions(obj, animDone);
    }

    if (obj->vars.hercules.carryState != 0) {
        held = obj->vars.hercules.hold.carried;
        if (held != NULL && held->type == 0x20 && held->vars.throwable.kind == 2) {
            obj->radius = 350.0f;
        } else {
            obj->radius = 200.0f;
        }
        obj->height = 400.0f;
    } else {
        obj->radius = 100.0f;
        obj->height = 300.0f;
    }
    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    obj->floorNormal[0] = gFloorNormal[0];
    obj->floorNormal[1] = gFloorNormal[1];
    obj->floorNormal[2] = gFloorNormal[2];
    if (D_800BDA10 != NULL) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 3);
        Rumble_SendCmd(4, 0);
    }
    D_800BCC74 = gWallObject;
    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
        Obj_TakeDamage(NULL, obj, 99999);
    }
    if (landed && obj->vars.hercules.groundState == 1) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 4);
        Rumble_SendCmd(4, 0);
        ModelActor_StartAnim(obj, 0x142, 0x100);
        obj->vars.hercules.actionState = 7;
        if (gFallTimer != -50) {
            if (obj->vars.hercules.landing.fell != 0) {
                obj->vars.hercules.landing.fell = 0;
                Audio_PlaySfxAt(0x29, 1, 4000.0f, obj->worldPos, 0);
            }
            if (D_800BDCE0 != NULL) {
                Actor_PlayFootstep(obj, 0x4D);
            } else if (gFloorObject != NULL) {
                Actor_PlayFootstep(obj, gFloorObject->unk_D8);
            } else {
                Actor_PlayFootstep(obj, gFootstepSfx);
            }
        }
    }
    obj->shadowSize = 125.0f;
    color[2] = 0;
    color[1] = 0;
    color[0] = 0;
    if (D_800BDCE0 != NULL) {
        color[0] = D_800BDCE0->vars.surface.color[0];
        color[1] = D_800BDCE0->vars.surface.color[1];
        color[2] = D_800BDCE0->vars.surface.color[2];
    }
    if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0xFF;
    } else {
        obj->shadowSize = 0.0f;
    }
    if (gFloorObject != NULL) {
        if (gFloorObject->vars.actor.floorKind == -999) {
            obj->vars.hercules.groundState = 0;
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->vars.actor.floorKind == -998) {
            if (obj->vars.hercules.groundState != -2 && obj->vars.hercules.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Audio_PlaySfxAt(0x80, 0, 6000.0f, obj->worldPos, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.hercules.actionState = 0;
            obj->vars.hercules.groundState = -2;
        } else if (D_800BDCE0 != NULL) {
            if (obj->vars.hercules.groundState != -4 && obj->vars.hercules.groundState != -3 && obj->vars.hercules.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.hercules.groundState = -3;
        } else if (obj->vars.hercules.groundState == -3 || obj->vars.hercules.groundState == -2 || obj->vars.hercules.groundState == -4) {
            obj->vars.hercules.groundState = 0;
        }
        if (obj->floorNormal[1] < 0.8) {
            /* too steep: slide */
            if (obj->vars.hercules.hold.carried != NULL) {
                tmp = obj->rotY;

                obj->rotY = (tmp + 0x8000) & 0xFFFF;
                Obj_PutDown(obj, 1);
                obj->rotY = tmp;
                D_80146104 = 0;
                D_801460D8 = -1;
            }
            obj->vars.hercules.groundState = 1;
            ModelActor_SetAnim(obj, 0x13D, 0x100);
            Player_Slide(obj);
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL && obj->health > 0) {
            gFallTimer = 0;
        }
    }
    if (obj->vars.hercules.groundState == -2) {
        obj->shadowSize = 0.0f;
        if (obj->vars.hercules.stickSpeed >= 6) {
            Obj_PutDown(obj, 1);
            ModelActor_SwitchAnim(obj, 0x172, obj->vars.hercules.stickSpeed * 9);
        } else {
            ModelActor_SwitchAnim(obj, 0x173, 0x100);
        }
    }
    if (D_800BDCE0 != NULL && (color[0] != 0xFF || color[1] != color[0] || color[2] != color[1]) &&
        gFloorObject != NULL) {
        obj->vars.hercules.groundState = -4;
    }
    if (obj->vars.hercules.groundState == -3 || obj->vars.hercules.groundState == -2 || obj->vars.hercules.groundState == -4) {
        if (obj->vars.hercules.stickSpeed >= 6 && (obj->vars.hercules.groundState != -4 || obj->vars.hercules.guarding == 0)) {
            WadeRipple_Hide();
            if (obj->vars.hercules.stickSpeed >= 36) {
                if (!(gFrameCount & 1)) {
                    Ripple_Create(obj, color);
                }
                if (obj->vars.hercules.groundState != -4 && !(gFrameCount & 3)) {
                    Splash_Create(obj, color, 0);
                }
            } else if (obj->vars.hercules.stickSpeed >= 11) {
                if (!(gFrameCount & 3)) {
                    Ripple_Create(obj, color);
                }
                if (obj->vars.hercules.groundState != -4 && !(gFrameCount & 7)) {
                    Splash_Create(obj, color, 0);
                }
            } else {
                if (!(gFrameCount & 7)) {
                    Ripple_Create(obj, color);
                }
                if (obj->vars.hercules.groundState != -4 && !(gFrameCount & 0xF)) {
                    Splash_Create(obj, color, 0);
                }
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 2);
            Rumble_SendCmd(4, 0);
        } else {
            WadeRipple_Show(obj, color);
            if (!(gFrameCount & 0x1F)) {
                Ripple_Create(obj, color);
            }
        }
        Hercules_Footsteps(obj, 0x4D, 0);
    } else {
        WadeRipple_Hide();
        if (gFloorObject != NULL) {
            Hercules_Footsteps(obj, gFloorObject->unk_D8, 0);
        }
    }
    if (obj->vars.hercules.groundState >= 0 || obj->vars.hercules.groundState == -3 || obj->vars.hercules.groundState == -4) {
        if (landed) {
            if (obj->vars.hercules.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                ModelActor_StartAnim(obj, 0x142, 0x100);
                obj->vars.hercules.actionState = 7;
            }
            Player_Land(obj, obj->floorY);
        } else if ((obj->vars.hercules.actionState == 0 || obj->vars.hercules.guarding != 0) && obj->worldPos[1] - obj->floorY > 500.0f) {
            if (obj->vars.hercules.groundState == 0) {
                obj->vars.hercules.groundState = 1;
                ModelActor_StartAnim(obj, 0x13D, 0x100);
                if (obj->vars.hercules.guarding != 0) {
                    obj->vars.hercules.actionState = 0;
                }
            }
            height = obj->worldPos[1] - obj->floorY;
            if (height > 4000.0f) {
                obj->vars.hercules.landing.fell = 1;
                if (gFallTimer > 50) {
                    if (gLastFloorObject != NULL && gLastFloorObject->vars.actor.floorKind == -999) {
                        Camera_SetMode(gCamera, 0xC, 0);
                    }
                    Audio_PlaySfxAt(0x28, 1, 7000.0f, obj->worldPos, 0);
                    gFallTimer = -50;
                }
                if (gFallTimer != -50) {
                    gFallTimer += gDeltaTicks;
                }
            } else if (height > 700.0f) {
                obj->vars.hercules.landing.fell = 1;
            }
        }
        Hercules_ScanContacts(obj);
    } else if (obj->vars.hercules.groundState == -2 && gCurrentArea == 0xC) {
        Hercules_ScanContacts(obj);
    }
    if (obj->health <= 0) {
        obj->health = 0;
        Obj_SavePos(obj);
        Hercules_Die(obj);
        if (gSkyObject != NULL) {
            gSkyObject->vars.sky.lightMode = 0;
        }
        obj->unk_28 = 0;
        if (obj->vars.hercules.hold.carried != NULL) {
            Obj_PutDown(obj, 1);
        } else {
            Obj_Release(obj);
        }
        gLiftGauge = 0;
        return;
    }
    if (obj->vars.hercules.hold.carried != NULL) {
        gAPressed = 0;
    }
    Trigger_Update(0);
    Hercules_UpdateSector(obj);
    if (D_8014606C != 0 && D_801460CC != NULL && obj->health != 0) {
        obj->vel[0] = obj->vel[2] = 0.0f;
        sprintf(gDialogNameBuf, "DLOBJ_%s_%d", strupr(gLevelTable[gCurrentArea].name), D_801460CC->vars.readable.dialog);
        Dialog_LoadByName(gDialogNameBuf);
        D_801460CC = NULL;
    }
}

/* Sector change: finds the sector the character stands in (sector); entering a camera sector
 * (kind 1) starts its camera path (kind 0: walk the path move.walk.path under Hercules_WalkPath) or fixed
 * camera (kind 1); kind 3 sets gSectorWeather; leaving all sectors restores the follow camera. */
void Hercules_UpdateSector(Object *obj) {
    s32 prev = obj->vars.hercules.sector;
    s32 i;
    Object *cam;

    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
    if (prev == obj->vars.hercules.sector) {
        return;
    }
    if (obj->vars.hercules.sector >= 0) {
        if (gSectors[obj->vars.hercules.sector].kind == 1) {
            for (i = 0; i < gGenObjCameraCount; i++) {
                cam = gGenObjCameras[i];
                if (cam->vars.genObjCamera.id == gSectors[obj->vars.hercules.sector].id) {
                    switch (cam->vars.genObjCamera.kind) {
                        case 0:
                            Camera_SetMode(gCamera, 0xC, 0);
                            obj->vars.hercules.move.walk.point = 0;
                            obj->vars.hercules.move.walk.path = gSectors[obj->vars.hercules.sector].id - 1;
                            if (obj->vars.hercules.move.walk.path < 0) {
                                fatal_error("Camera index: %d referes to invalid path.\n",
                                            gSectors[obj->vars.hercules.sector].id);
                            }
                            obj->update = Hercules_WalkPath;
                            break;
                        case 1:
                            gSectorCamera = cam;
                            gSectorCameraTarget = gPlayer;
                            gCamera->vars.camera.target = gPlayer;
                            gCamera->vars.camera.eye = cam;
                            gCamera->vars.camera.aimY = 0;
                            Camera_SetMode(gCamera, 0xA, 0);
                            break;
                    }
                    break;
                }
            }
        }
        if (gSectors[obj->vars.hercules.sector].kind == 3) {
            gSectorWeather = gSectors[obj->vars.hercules.sector].weather;
        }
        Camera_SetSectorPreset(gSectors[obj->vars.hercules.sector].id);
    } else {
        gSectorCamera = NULL;
        if (gCamera->unk_28 != 9) {
            gCamera->unk_28 = -1;
            ModifyCamera(0);
            Camera_SetMode(gCamera, 2, 0);
        }
    }
}

/* Collision scan of the player against every object, with the attack of the current animation
 * (frames of the punches 0x153-0x155, kicks 0x14F/0x150, 0x170/0x171, the swing of a held object
 * 0x174): enemy contact handlers (hit sound, hit taken: Hercules_TakeHit, or a guarded hit while
 * guarding), then the nearest object to interact with in front and its icon in interactIcon. */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation: `sel` is spilled to the stack instead of `reach` (code
 * otherwise the same). */
s32 Hercules_ScanContacts(Object *obj) {
    s32 range[3];
    Object *first;
    Object *end;
    s32 reach;
    s32 best;
    s32 health;
    s32 knockDown;
    s32 flag;
    s32 canBlock;
    Object *o;
    Object *sel;
    s32 damage;
    s32 force;
    s32 push;
    s32 hit;
    s32 sfx;
    s32 dist;

    best = 9999;
    knockDown = 0;
    flag = 0;
    D_801460CC = NULL;
    first = Obj_First(0);
    end = Obj_End(0);
    damage = 0;
    reach = 50;
    canBlock = 1;
    range[0] = 0;
    range[1] = 0;
    range[2] = 0;
    force = 0;
    push = 0;
    switch (obj->anim) {
        case 0x13E:
        case 0x13F:
        case 0x140:
        case 0x141:
            /* knocked down */
            return 0;
        case 0x155:
            if (!(obj->animTime < 23.0) && obj->animTime < 30.0) {
                damage = 21;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 525;
                range[2] = 300;
                HitEffect_Create(obj, D_800BCC74);
            }
            /* fallthrough */
        case 0x154:
            if (!(obj->animTime < 14.0) && obj->animTime < 18.0) {
                damage = 14;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 500;
                range[2] = 300;
                if (D_800BCC74 != NULL) {
                    if (gHitEffect != NULL && gHitEffect->vars.sprite.hitAnim != 0x154) {
                        gHitEffect = NULL;
                    }
                    HitEffect_Create(obj, D_800BCC74);
                }
            }
            /* fallthrough */
        case 0x153:
            if (!(obj->animTime < 6.0) && obj->animTime < 10.0) {
                damage = 14;
                force = 35;
                reach = 300;
                range[0] = 300;
                range[1] = 500;
                range[2] = 300;
                HitEffect_Create(obj, D_800BCC74);
            }
            push = 1;
            break;
        case 0x150:
            if (!(obj->animTime < 9.0) && obj->animTime < 25.0) {
                damage = 50;
                force = 25;
                reach = 325;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                HitEffect_Create(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            break;
        case 0x14F:
            if (!(obj->animTime < 4.0) && obj->animTime < 12.0) {
                damage = 100;
                force = 25;
                reach = 325;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                HitEffect_Create(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            break;
        case 0x171:
            if (!(obj->animTime < 20.0) && obj->animTime < 71.0) {
                damage = 75;
                force = 35;
                reach = 375;
                range[0] = 375;
                range[1] = 500;
                range[2] = 375;
                HitEffect_Create(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 1;
            flag = 1;
            canBlock = 0;
            break;
        case 0x170:
            if (!(obj->animTime < 4.0) && obj->animTime < 16.0) {
                damage = 18;
                force = 20;
                reach = 375;
                range[0] = 375;
                range[1] = 500;
                range[2] = 375;
                HitEffect_Create(obj, D_800BCC74);
            }
            push = 1;
            knockDown = 0;
            flag = -1;
            break;
        case 0x174:
            /* hitting with the held object breaks it */
            if (obj->vars.hercules.heldActor != NULL && !(obj->animTime < 1.0) && obj->animTime < 7.0 &&
                Obj_TakeDamage(obj, obj->vars.hercules.heldActor, 15)) {
                obj->vars.hercules.heldActor->vars.actor.hold.w = 5;
                Actor_Release(obj);
            }
            break;
    }

    sel = NULL;
    obj->scanReach = reach;
    if (obj->vars.hercules.guarding != 0) {
        push = 1;
    }
    for (o = first; o <= end; o++) {
        hit = 0;
        sfx = -1;
        health = obj->health;
        switch (o->type) {
            case 0x15:
                hit = Minotaur_Collide(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x16:
                hit = Cyclops_Collide(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0x18:
                hit = Warrior_Collide(o, obj, range, reach, damage, force, push, knockDown, flag, canBlock);
                break;
            case 0x19:
                hit = Thief_Contact(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0xF:
                hit = Quadruped_Contact(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x1E:
                hit = Dummy_Hit(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x1B:
                hit = Satyr_Collide(o, obj, range, reach, damage, force, push, knockDown, flag);
                break;
            case 0x40:
                if (obj->anim == 0x14F) {
                    /* a kick ends a breakable's spell stun */
                    if (gWallObject == o && o->collision != 0 && o->draw != Obj_NoOp) {
                        o->vars.breakable.spellStun = 0;
                        o->unk_28 = 0;
                        o->vars.breakable.actorHealth = 0;
                        if (o->vars.breakable.actorType != 0) {
                            o->update = Spawner_Update;
                        }
                    }
                    hit = Spawner_Contact(o, obj, damage, force, flag);
                    sfx = 0x75;
                }
                break;
            case 0x41:
                hit = ScriptObj_Contact(o, obj, damage, force, flag);
                break;
            case 0x46:
                hit = Pickup_Contact(o, obj);
                break;
            case 0x39:
                hit = Chest_Contact(o, obj);
                sfx = 0x78;
                break;
            case 0x3E:
                hit = Fire_Contact(o, obj);
                break;
            case 0x10:
                hit = Witch_Contact(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x11:
                hit = Harpy_Contact(o, obj, range, reach, damage, force, push, flag);
                break;
            case 0x20:
                hit = Solid_Contact(o, obj, range, reach, 0);
                sfx = 0x75;
                break;
            default:
                if (o->type >= 0x26 && o->type < 0x3D) {
                    Npc_PushOut(o, obj);
                }
                break;
        }
        if (hit & 1) {
            if ((obj->cooldown == 0) & (sfx != -1)) {
                Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 9;
            }
            if (obj->vars.hercules.actionState == 9) {
                obj->vars.hercules.actionState = 7;
            }
        }
        if (obj->vars.hercules.guarding != 0) {
            /* guarding: chip damage only */
            obj->unk_28 = 0;
            obj->vars.hercules.flashStep = 0;
            if ((hit & 2) && obj->cooldown == 0) {
                obj->vars.hercules.guarding = 0;
                Obj_TakeDamage(NULL, obj, 10);
                obj->vars.hercules.guarding = 1;
                Spark_Create(obj->worldPos[0], obj->worldPos[1] + obj->height - 50.0f, obj->worldPos[2]);
                Audio_PlaySfxAt(guRandom() % 2 + 0x86, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 6;
            }
        } else if ((hit & 2) && obj->vars.hercules.spellFrames == 0) {
            if (obj->cooldown == 0) {
                Audio_PlaySfxAt(guRandom() % 3 + 0x2A, 1, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 6;
            }
            Hercules_TakeHit(o, obj, health);
        }
        if (obj->vars.hercules.carryState != 0) {
            continue;
        }
        if (o->type >= 0x14 && o->type < 0x3A) {
            if (o->type == 0x39) {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->vars.actor.range + 100) & (dist < best)) {
                    if (Obj_FacingEachOther(obj, o, 0x5000)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else if (o->type == 0x22) {
                if (o->vars.climbable.surface == 0) {
                    dist = Obj_Distance(obj, o, 1, 1);
                    if ((dist <= o->vars.actor.range) & (dist < best)) {
                        if (Obj_InView(obj, o, 0x5000, 0)) {
                            best = dist;
                            sel = o;
                        }
                    }
                }
            } else {
                if (o->type == 0x18 && o->shadowSize == 0.0f) {
                    dist = Obj_Distance(obj, o, 0, 1);
                } else {
                    dist = Obj_Distance(obj, o, 1, 1);
                }
                if ((dist <= o->vars.actor.range) & (dist < best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        } else if (o->type == 0x48 || o->type == 3) {
            if (o->vars.readable.dialog > 0 && o->vars.readable.range > 0) {
                dist = Vec3_Distance(obj->worldPos, o->worldPos);
                if ((dist <= o->vars.readable.range) & (dist <= best)) {
                    if (o->vars.readable.anyAngle != 0 || Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else if (o == (Object *)gForestKeyhole || o == (Object *)gForestLever) {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->vars.actor.range) & (dist <= best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        }
    }

    if (obj->vars.hercules.carryState != 0) {
        sel = obj->vars.hercules.hold.carried;
    }
    obj->vars.hercules.interactIcon = -1;
    if (sel == NULL) {
        return 0;
    }
    switch (sel->type) {
        case 0x18:
            if (sel->update == Warrior_WaitDialog) {
                obj->vars.hercules.interactIcon = 0x10;
                break;
            }
            /* fallthrough */
        case 0x15:
        case 0x19:
        case 0x1B:
            if (sel->vars.actor.damageTaken == -5) {
                if (obj->vars.hercules.carryState != 0) {
                    obj->vars.hercules.interactIcon = 0x14;
                } else {
                    obj->vars.hercules.interactIcon = 0xF;
                }
            }
            break;
        case 0x1E:
            if (sel->vars.dummy.knockState == -5) {
                if (obj->vars.hercules.carryState != 0) {
                    obj->vars.hercules.interactIcon = 0x14;
                    break;
                }
                obj->vars.hercules.interactIcon = 0xF;
                if (gCurrentArea == 0 && gTriggers[gTrigChironDummyGrab].done == 0 && gTriggers[gTrigChironPoint8].done == 0) {
                    gTriggers[gTrigChironDummyGrab].activated = 1;
                }
            }
            break;
        case 0x16:
            if (sel->anim == 0xB1 || sel->anim == 0xA9) {
                obj->vars.hercules.interactIcon = 0x10;
            }
            break;
        case 0x27:
        case 0x28:
        case 0x29:
        case 0x2A:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x2F:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
            obj->vars.hercules.interactIcon = 0x10;
            break;
        case 0x20:
            if (obj->vars.hercules.carryState != 0) {
                obj->vars.hercules.interactIcon = 0x14;
                if (gCurrentArea == 0 && sel->vars.throwable.liftKind == -1 && gTriggers[gTrigChironLift].activated == 0 &&
                    gDialogVars.chironStep == 1) {
                    gTriggers[gTrigChironLift].activated = gDialogVars.chironStep;
                }
                break;
            }
            if (gCurrentArea == 0) {
                if (sel->vars.throwable.liftKind == -99) {
                    if (gTriggers[gTrigChironGrab].activated == 0) {
                        gTriggers[gTrigChironGrab].activated = 1;
                    }
                } else if (sel->vars.throwable.liftKind == -1) {
                    if (gTriggers[gTrigChironSmallRock].activated == 0) {
                        gTriggers[gTrigChironSmallRock].activated = 1;
                    }
                }
            }
#if defined(VERSION_PAL)
            if (sel->vars.throwable.kind < 3) {
                if (gThrownObject == NULL || gThrownObject->type != 0x20 || gThrownObject->vars.throwable.kind >= 3) {
                    obj->vars.hercules.interactIcon = 0xF;
                }
            } else if (sel->vars.throwable.kind != 7 || gThrownObject == NULL || gThrownObject->type != 0x20 ||
                       gThrownObject->vars.throwable.kind != sel->vars.throwable.kind) {
                obj->vars.hercules.interactIcon = 0xF;
            }
#else
            if (sel->vars.throwable.kind < 3) {
                if (gBreakableActors[8 + sel->vars.throwable.kind]->draw == Obj_NoOp) {
                    obj->vars.hercules.interactIcon = 0xF;
                }
            } else if (sel->vars.throwable.kind != 7 || gBreakableActors[7]->draw == Obj_NoOp) {
                obj->vars.hercules.interactIcon = 0xF;
            }
#endif
            break;
        case 0x22:
            obj->vars.hercules.interactIcon = 0x11;
            if (gCurrentArea == 0 && gTriggers[gTrigChironLadder].activated == 0) {
                gTriggers[gTrigChironLadder].activated = 1;
            }
            break;
        case 0x23:
            obj->vars.hercules.interactIcon = 0x12;
            if (gCurrentArea == 0 && gTriggers[gTrigChironKick].activated == 0) {
                gTriggers[gTrigChironKick].activated = 1;
            }
            break;
        case 0x39:
            obj->vars.hercules.interactIcon = 0x15;
            break;
        case 0x3:
        case 0x48:
            obj->vars.hercules.interactIcon = 0x15;
            D_801460CC = sel;
            break;
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_ScanContacts);
#endif

/* Update of a falling piece (EarthSpell_Create): falls; on landing either turns into a model actor
 * (slot kind * 2 + 0x41, animation kind + 3, update BreakAnim_Update) or rests (Obj_StartFadeOut). */
void RockPiece_Update(Object *obj) {
    Object *actor;
    s32 landed;

    Obj_SavePos(obj);
    obj->vel[1] -= gDeltaTime * 11500.0f;
    Obj_ApplyVelocityDt(obj);
    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    if (landed) {
        obj->worldPos[1] = gFloorY;
        if (guRandom() & 1) {
            obj->draw = Obj_NoOp;
            obj->update = Obj_NoOp;
            actor = ModelActor_Create(obj->vars.rockPiece.kind * 2 + 0x41, obj->worldPos[0], obj->worldPos[1], obj->worldPos[2]);
            actor->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
            actor->rotY = obj->rotY;
            actor->rotZ = obj->rotZ;
            actor->rotX = obj->rotX;
            ModelActor_RestartAnim(actor, obj->vars.rockPiece.kind + 3, 0x100);
            actor->draw = ModelActor_Draw;
            actor->alpha = 0xFF;
            actor->update = BreakAnim_Update;
            actor->vars.breakAnim.host = 0;
            obj->destroy(obj);
        } else {
            Obj_StartFadeOut(obj, 30, 10);
        }
    }
}

/* Drops 6 pieces of model slot 0x64 and 8 of slot 0x63 (object type 0x45, update
 * RockPiece_Update) from above the camera around `obj`, with Shockwave_Create's effect and sound 0x17. */
#ifdef NON_MATCHING
/* NON_MATCHING: store scheduling of the piece fields (13 instructions). */
void EarthSpell_Create(Object *obj) {
    Object *piece;
    s32 i;

    Shockwave_Create(obj);
    for (i = 0; i < 6; i++) {
        piece = Obj_CreateModel(0x64);
        piece->collision = 0;
        piece->rotY = RandRange(0, 0x8000);
        piece->worldPos[0] = obj->worldPos[0] + RandRange(-900, 900);
        piece->worldPos[1] = gCamera->worldPos[1] + RandRange(10, 2300);
        piece->worldPos[2] = obj->worldPos[2] + RandRange(-900, 900);
        piece->priority = 2;
        piece->vars.rockPiece.kind = 1;
        piece->alpha = 0xFF;
        piece->update = RockPiece_Update;
        piece->floorY = piece->worldPos[1];
        piece->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        piece->type = 0x45;
        piece->vel[0] = RandRange(0, 50);
        piece->vel[1] = 0.0f;
        piece->vel[2] = RandRange(0, 50);
    }
    for (i = 0; i < 8; i++) {
        piece = Obj_CreateModel(0x63);
        piece->collision = 0;
        piece->rotY = RandRange(0, 0x8000);
        piece->worldPos[0] = obj->worldPos[0] + RandRange(-900, 900);
        piece->worldPos[1] = gCamera->worldPos[1] + RandRange(10, 2300);
        piece->worldPos[2] = obj->worldPos[2] + RandRange(-900, 900);
        piece->priority = 2;
        piece->update = RockPiece_Update;
        piece->vars.rockPiece.kind = 0;
        piece->alpha = 0xFF;
        piece->floorY = piece->worldPos[1];
        piece->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
        piece->type = 0x45;
        piece->vel[0] = RandRange(0, 120);
        piece->vel[1] = 0.0f;
        piece->vel[2] = RandRange(0, 120);
    }
    Audio_PlaySfxAt(0x17, 2, 7000.0f, obj->worldPos, 0);
}
#else
INCLUDE_ASM("src/game/player/hercules", EarthSpell_Create);
#endif

/* Magic items on the C buttons (in magic mode magicMode, standing, not carrying): C-up item 60,
 * C-down 62, C-left 59, C-right 61 (counts in gItems) play the casting animation 0x16E/0x16F/
 * 0x16C/0x16D and arm a spell (sMagicWindup frames of wind-up, then sMagicEffect is called and the
 * spell lasts spellFrames = sMagicDuration frames): while it lasts, enemies within sMagicRange of the
 * player (D_800B6AE8 set) or the enemies in view gSpellTargets (once) take sMagicDamage damage, or
 * are put in the state of Actor_SpellHit (D_800B6AEC set). No charge left: sound 0x80. */
void Hercules_Spells(Object *obj) {
    Object *o;
    s32 i;

    if (obj->vars.hercules.spellFrames != 0) {
        obj->vars.hercules.spellFrames--;
        if (D_800B6AE8 == 0) {
            return;
        }
        for (o = gObjPoolStart; o < gObjPoolEnd; o++) {
            if (IN_RANGE(o->type, 0xE, 0x1F)) {
                if (o->health > 0 && (o->vars.actor.hold.w & 0xFFFF) < 2 && o->spellHit == 0 &&
                    Obj_Distance(o, obj, 0, 1) < sMagicRange) {
                    switch (o->type) {
                        case 0x15:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Minotaur_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0x16:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Cyclops_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0x18:
                            if (o->update != Warrior_WaitDialog) {
                                o->spellHit = 1;
                                Warrior_SpellHit(o, sMagicDamage, D_800B6AEC, D_800B6AF0);
                            }
                            break;
                        case 0x19:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Thief_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0xF:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                o->vars.quadruped.extraKnockbacks = sMagicDuration;
                                Quadruped_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0x1E:
                            o->spellHit = 1;
                            Dummy_Hit(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                            break;
                        case 0x1B:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Satyr_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0x10:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC == 0) {
                                Witch_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                            } else {
                                Actor_SpellHit(o, sMagicDamage);
                            }
                            break;
                        case 0x11:
                            o->spellHit = 1;
                            o->vars.actor.flashStep = D_800B6AF0;
                            if (D_800B6AEC != 0) {
                                Actor_SpellHit(o, sMagicDamage);
                            } else {
                                Harpy_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                            }
                            break;
                        case 0x40:
                            o->spellHit = 1;
                            o->vars.prop.flashStep = D_800B6AF0;
                            if (D_800B6AEC != 0) {
                                Breakable_SpellHit(o, sMagicDamage);
                            } else {
                                Spawner_Contact(o, NULL, sMagicDamage, 35, 1);
                            }
                            break;
                    }
                }
            } else if (o->type == 0x40 && o->health > 0 && o->spellHit == 0 &&
                       Obj_Distance(o, obj, 0, 1) < sMagicRange) {
                o->spellHit = 1;
                Spawner_Contact(o, NULL, sMagicDamage, 35, 1);
            }
        }
        return;
    }
    if (sMagicWindup != 0) {
        /* wind-up */
        sMagicWindup--;
        return;
    }
    if (sMagicStarted == 0) {
        /* cast */
        sMagicStarted = 1;
        if (sMagicEffect != NULL) {
            sMagicEffect(obj);
        }
        sMagicEffect = NULL;
        obj->vars.hercules.spellFrames = sMagicDuration;
        if (D_800B6AE8 != 0) {
            return;
        }
        for (i = 0; i < gSpellTargetCount; i++) {
            o = gSpellTargets[i];
            switch (o->type) {
                case 0x15:
                    o->spellHit = 1;
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Minotaur_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0x16:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Cyclops_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0x18:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (o->update != Warrior_WaitDialog) {
                        Warrior_SpellHit(o, sMagicDamage, D_800B6AEC, D_800B6AF0);
                    }
                    break;
                case 0x19:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Thief_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0xF:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        o->vars.quadruped.extraKnockbacks = sMagicDuration;
                        Quadruped_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0x1E:
                    Dummy_Hit(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                    break;
                case 0x1B:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Satyr_Collide(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0x10:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC == 0) {
                        Witch_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                    } else {
                        Actor_SpellHit(o, sMagicDamage);
                    }
                    break;
                case 0x11:
                    o->vars.actor.flashStep = D_800B6AF0;
                    if (D_800B6AEC != 0) {
                        Actor_SpellHit(o, sMagicDamage);
                    } else {
                        Harpy_Contact(o, NULL, NULL, 0, sMagicDamage, 35, 0, 1);
                    }
                    break;
                case 0x40:
                    o->vars.prop.flashStep = D_800B6AF0;
                    if (D_800B6AEC != 0) {
                        Breakable_SpellHit(o, sMagicDamage);
                    } else {
                        Spawner_Contact(o, NULL, sMagicDamage, 35, 1);
                    }
                    break;
            }
        }
        return;
    }
    if (Obj_TickTimer(obj) && obj->vars.hercules.heldActor == NULL && (obj->vars.hercules.groundState == 0 || obj->vars.hercules.groundState == -3 || obj->vars.hercules.groundState == -4) &&
        obj->vars.hercules.hold.carried == NULL && obj->vars.hercules.magicMode != 0 && obj->anim != 0x171) {
        if (gContPressed[0] & 8) {
            if (gItems[60].count > 0) {
                D_801460D4 = 8;
                gItems[60].count--;
                sMagicDuration = 100;
                sMagicDamage = 45;
                sMagicWindup = 15;
                sMagicRange = 1500;
                D_800B6AEC = 0;
                D_800B6AF0 = 0;
                D_800B6AE8 = 1;
                sMagicStarted = 0;
                sMagicEffect = (void (*)(Object *))FireSpell_Create;
                ModelActor_SetAnim(obj, 0x16E, 0xC4);
                obj->vars.hercules.actionState = 7;
                obj->timer = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->vars.sky.lightMode = 2;
                }
                Audio_PlaySfxAt(0x90, 1, 6000.0f, obj->worldPos, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)gPlayer->worldPos;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 4) {
            if (gItems[62].count > 0) {
                D_801460D4 = 4;
                gItems[62].count--;
                sMagicDuration = 25;
                sMagicDamage = 120;
                sMagicWindup = 6;
                sMagicRange = 1800;
                D_800B6AEC = 1;
                D_800B6AF0 = -1;
                D_800B6AE8 = 0;
                sMagicStarted = 0;
                sMagicEffect = (void (*)(Object *))IceSpell_Create;
                ModelActor_SetAnim(obj, 0x16F, 0xC4);
                obj->vars.hercules.actionState = 7;
                obj->timer = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->vars.sky.lightMode = 1;
                }
                Audio_PlaySfxAt(0x8F, 1, 6000.0f, obj->worldPos, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)gPlayer->worldPos;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 2) {
            if (gItems[59].count > 0) {
                D_801460D4 = 2;
                gItems[59].count--;
                sMagicDuration = 45;
                sMagicDamage = 90;
                sMagicWindup = 9;
                sMagicRange = 1500;
                D_800B6AEC = 0;
                D_800B6AF0 = 0;
                D_800B6AE8 = 1;
                sMagicStarted = 0;
                sMagicEffect = EarthSpell_Create;
                ModelActor_SetAnim(obj, 0x16C, 0xC4);
                obj->vars.hercules.actionState = 7;
                obj->timer = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->vars.sky.lightMode = 1;
                }
                Audio_PlaySfxAt(0x90, 1, 6000.0f, obj->worldPos, 0);
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)gPlayer->worldPos;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        } else if (gContPressed[0] & 1) {
            if (gItems[61].count > 0) {
                D_801460D4 = 1;
                gItems[61].count--;
                sMagicDuration = 32;
                sMagicDamage = 300;
                sMagicWindup = 4;
                sMagicRange = 1800;
                D_800B6AEC = 1;
                D_800B6AF0 = 0;
                D_800B6AE8 = 0;
                sMagicStarted = 0;
                sMagicEffect = (void (*)(Object *))LightningSpell_Create;
                ModelActor_SetAnim(obj, 0x16D, 0xC4);
                obj->vars.hercules.actionState = 7;
                obj->timer = 300;
                if (gSkyObject != NULL) {
                    gSkyObject->vars.sky.lightMode = 3;
                }
                D_800B53F8 = 1;
                D_800B5050 = *(Vec3f *)gPlayer->worldPos;
                D_800B5074 = 80;
                return;
            }
            Audio_PlaySfxAt(0x80, 1, 0.0f, NULL, 0);
        }
    }
    if (gSkyObject != NULL) {
        gSkyObject->vars.sky.lightMode = 0;
    }
}

/* Hit taken from `attacker` (health before the hit `health`): drops a held object and releases a
 * grabbed one; staggers (animation 0x14A or 0x14B) adding the damage to knockdownDamage; from 200
 * accumulated, knocked down (0x13E or 0x13F by the direction of the hit). Returns 1 when knocked
 * down or already down. */
#ifdef NON_MATCHING
/* NON_MATCHING: the ROM keeps a separate constant 1 for the knockedDown store (as in
 * Serena_TakeHit). */
s32 Hercules_TakeHit(Object *attacker, Object *obj, s32 health) {
    s32 ret;

    if (obj->vars.hercules.heldActor != NULL) {
        Actor_Release(obj);
    }
    ret = 1;
    if (obj->vars.hercules.knockedDown == 0) {
        if (obj->vars.hercules.hold.carried != NULL) {
            Obj_PutDown(obj, 1);
        }
        if (obj->vars.hercules.knockdownDamage >= 200) {
            if (Obj_InView(obj, attacker, 0x8000, 0) ? !Obj_CanMoveBack(obj) : Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, 0x13E, 0x100);
            } else {
                ModelActor_SetAnim(obj, 0x13F, 0x100);
            }
            ret = 1;
            obj->vars.hercules.knockdownDamage = 0;
            obj->vars.hercules.knockedDown = 1;
        } else {
            obj->vars.hercules.knockdownDamage += health - obj->health;
            if (guRandom() & 1) {
                ModelActor_SetAnim(obj, 0x14A, 0x100);
            } else {
                ModelActor_SetAnim(obj, 0x14B, 0x100);
            }
            ret = 0;
        }
        obj->vars.hercules.actionState = 7;
    }
    return ret;
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_TakeHit);
#endif

/* Update with the controls locked: unless lifting, holding a grabbed object or climbing, plays
 * animation 0x156 (not in water), stays on the floor and updates the triggers. */
void Hercules_LockedUpdate(Object *obj) {
    if (obj->vars.hercules.carryState == 0 && obj->vars.hercules.hold.carried == NULL && obj->vars.hercules.groundState != -1) {
        ModelActor_AnimLoop(obj);
        if (obj->vars.hercules.groundState != -2) {
            ModelActor_SetAnim(obj, 0x156, 0x100);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->floorY = gFloorY;
        obj->worldPos[1] = gFloorY;
        Trigger_Update(1);
    }
}

/* Walks the scripted path move.walk.path (gHerculesPaths), point move.walk.point, with the controls locked; after its
 * last point (one earlier during a demo, which then sets gDemoEnded) gives control back. */
#ifdef NON_MATCHING
/* NON_MATCHING: float registers of dx/dz and the order of the camera call arguments (as in
 * Serena_WalkPath). */
void Hercules_WalkPath(Object *obj) {
    f32 dx;
    f32 dz;
    s32 demo;
    s32 skip;

    Obj_SavePos(obj);
    if (obj->vars.hercules.hold.carried != NULL) {
        Obj_PutDown(obj, 1);
    }
    dx = obj->worldPos[0] - gHerculesPaths[obj->vars.hercules.move.walk.path].pts[obj->vars.hercules.move.walk.point].x;
    dz = obj->worldPos[2] - gHerculesPaths[obj->vars.hercules.move.walk.path].pts[obj->vars.hercules.move.walk.point].z;
    if (sqrtf(dx * dx + dz * dz) < 100.0f) {
        obj->vars.hercules.move.walk.point++;
        demo = gDemoPlaying;
        skip = demo != 0;
        if (obj->vars.hercules.move.walk.point >= gHerculesPaths[obj->vars.hercules.move.walk.path].count - skip) {
            if (demo != 0) {
                gDemoEnded = 1;
            } else {
                obj->update = Hercules_Update;
                gSectorCamera = NULL;
                obj->vars.hercules.move.walk.point = 0;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 0);
            }
            return;
        }
    }
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
    ModelActor_SwitchAnim(obj, 0x159, 0x148);
    ModelActor_AnimLoop(obj);
    Obj_SetForwardSpeed(obj, 0x616);
    Obj_ApplyVelocityDt(obj);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
    if (gFloorObject != NULL) {
        Hercules_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Hercules_Footsteps(obj, gFootstepSfx, 0);
    }
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_WalkPath);
#endif

/* Scripted walk paths. */
static const Vec3f D_8000602C = { 5205.0f, 0.0f, -4845.0f };
static const Vec3f D_80006038 = { 4485.0f, 0.0f, -4420.0f };
static const Vec3f D_80006044 = { 3340.0f, 0.0f, -3105.0f };
static const Vec3f D_80006050 = { 5955.0f, 0.0f, -4870.0f };
static const Vec3f D_8000605C = { 6635.0f, 0.0f, -4595.0f };
static const Vec3f D_80006068 = { -3445.0f, 0.0f, -1965.0f };
static const Vec3f D_80006074 = { 595.0f, 0.0f, 2790.0f };
static const Vec3f D_80006080 = { 685.0f, 0.0f, 915.0f };
static const Vec3f D_8000608C = { -745.0f, 0.0f, 3490.0f };
static const Vec3f D_80006098 = { -1895.0f, 0.0f, 3570.0f };
static const Vec3f D_800060A4 = { 6004.0f, 0.0f, 14636.0f };
static const Vec3f D_800060B0 = { 5794.0f, 0.0f, 15481.0f };
static const Vec3f D_800060BC = { 5234.0f, 0.0f, 16131.0f };
static const Vec3f D_800060C8 = { 4514.0f, 0.0f, 16536.0f };
static const Vec3f D_800060D4 = { -9280.0f, 0.0f, 14277.0f };
static const Vec3f D_800060E0 = { -9120.0f, 0.0f, 15287.0f };
static const Vec3f D_800060EC = { -8570.0f, 0.0f, 16192.0f };
static const Vec3f D_800060F8 = { -7690.0f, 0.0f, 16637.0f };
static const Vec3f D_80006104 = { -425.0f, 0.0f, -27360.0f };
static const Vec3f D_80006110 = { -1785.0f, 0.0f, -26110.0f };
static const Vec3f D_8000611C = { -1910.0f, 0.0f, -23620.0f };
static const Vec3f D_80006128 = { -16871.0f, 0.0f, 15343.0f };
static const Vec3f D_80006134 = { -8970.0f, 0.0f, 20187.0f };
static const Vec3f D_80006140 = { 1325.0f, 0.0f, -27940.0f };
static const Vec3f D_8000614C = { 2940.0f, 0.0f, -28025.0f };
static const Vec3f D_80006158 = { -20076.0f, 0.0f, 13058.0f };
static const Vec3f D_80006164 = { -10325.0f, 0.0f, 23272.0f };
static const Vec3f D_80006170 = { -2610.0f, 0.0f, -7915.0f };
static const Vec3f D_8000617C = { -2600.0f, 0.0f, -10965.0f };
static const Vec3f D_80006188 = { -1260.0f, 0.0f, -26770.0f };
static const Vec3f D_80006194 = { -1910.0f, 0.0f, -23660.0f };
static const Vec3f D_800061A0 = { -1240.0f, 0.0f, -19220.0f };
static const Vec3f D_800061AC = { -2180.0f, 0.0f, -17410.0f };
static const Vec3f D_800061B8 = { -8950.0f, 0.0f, -15480.0f };
static const Vec3f D_800061C4 = { -10770.0f, 0.0f, -14040.0f };
static const Vec3f D_800061D0 = { -10390.0f, 0.0f, -4290.0f };
static const Vec3f D_800061DC = { -4060.0f, 0.0f, -1190.0f };
static const Vec3f D_800061E8 = { 5250.0f, 0.0f, 5540.0f };

/* Sets up the area's scripted walk paths; in area 0x30 the character starts walking path 0. */
void Hercules_InitPaths(Object *obj) {
    switch (gCurrentArea) {
        case 0x0:
            gHerculesPaths[0].count = 3;
            gHerculesPaths[0].pts[0] = D_8000602C;
            gHerculesPaths[0].pts[1] = D_80006038;
            gHerculesPaths[0].pts[2] = D_80006044;
            gHerculesPaths[1].count = 4;
            gHerculesPaths[1].pts[0] = D_80006038;
            gHerculesPaths[1].pts[1] = D_8000602C;
            gHerculesPaths[1].pts[2] = D_80006050;
            gHerculesPaths[1].pts[3] = D_8000605C;
            break;
        case 0x2E:
            gHerculesPaths[0].count = 1;
            gHerculesPaths[0].pts[0] = D_80006068;
            gHerculesPaths[1].count = 2;
            gHerculesPaths[1].pts[0] = D_80006074;
            gHerculesPaths[1].pts[1] = D_80006080;
            gHerculesPaths[2].count = 3;
            gHerculesPaths[2].pts[0] = D_80006074;
            gHerculesPaths[2].pts[1] = D_8000608C;
            gHerculesPaths[2].pts[2] = D_80006098;
            break;
        case 0xC:
            gHerculesPaths[0].count = 4;
            gHerculesPaths[0].pts[0] = D_800060A4;
            gHerculesPaths[0].pts[1] = D_800060B0;
            gHerculesPaths[0].pts[2] = D_800060BC;
            gHerculesPaths[0].pts[3] = D_800060C8;
            gHerculesPaths[1].count = 4;
            gHerculesPaths[1].pts[0] = D_800060D4;
            gHerculesPaths[1].pts[1] = D_800060E0;
            gHerculesPaths[1].pts[2] = D_800060EC;
            gHerculesPaths[1].pts[3] = D_800060F8;
            break;
        case 0x1:
            gHerculesPaths[0].count = 3;
            gHerculesPaths[0].pts[0] = D_80006104;
            gHerculesPaths[0].pts[1] = D_80006110;
            gHerculesPaths[0].pts[2] = D_8000611C;
            gHerculesPaths[1].count = 1;
            gHerculesPaths[1].pts[0] = D_80006128;
            gHerculesPaths[2].count = 1;
            gHerculesPaths[2].pts[0] = D_80006134;
            gHerculesPaths[3].count = 4;
            gHerculesPaths[3].pts[0] = D_80006110;
            gHerculesPaths[3].pts[1] = D_80006104;
            gHerculesPaths[3].pts[2] = D_80006140;
            gHerculesPaths[3].pts[3] = D_8000614C;
            gHerculesPaths[4].count = 1;
            gHerculesPaths[4].pts[0] = D_80006158;
            gHerculesPaths[5].count = 1;
            gHerculesPaths[5].pts[0] = D_80006164;
            break;
        case 0x2:
            gHerculesPaths[0].count = 1;
            gHerculesPaths[0].pts[0] = D_80006170;
            gHerculesPaths[1].count = 1;
            gHerculesPaths[1].pts[0] = D_8000617C;
            break;
        case 0x30:
            gHerculesPaths[0].count = 9;
            gHerculesPaths[0].pts[0] = D_80006188;
            gHerculesPaths[0].pts[1] = D_80006194;
            gHerculesPaths[0].pts[2] = D_800061A0;
            gHerculesPaths[0].pts[3] = D_800061AC;
            gHerculesPaths[0].pts[4] = D_800061B8;
            gHerculesPaths[0].pts[5] = D_800061C4;
            gHerculesPaths[0].pts[6] = D_800061D0;
            gHerculesPaths[0].pts[7] = D_800061DC;
            gHerculesPaths[0].pts[8] = D_800061E8;
            obj->vars.hercules.move.walk.point = 0;
            obj->vars.hercules.move.walk.path = 0;
            obj->update = Hercules_WalkPath;
            break;
    }
}

/* Footsteps: `surface` is the floor's sound (-1: gFootstepSfx). Plays it at the first step frame of
 * the walk/run animations and the next sound at the second; the swim animations 0x172/0x173
 * play a random splash of bank 2, 0x176 sound 0x5D. Surface 0x8B uses bank 1.
 * D_800B6AF8/D_800B6AFC: first/second step played. */
#ifdef NON_MATCHING
/* NON_MATCHING: $s1/$s2 swapped between `obj` and `bank`. */
void Hercules_Footsteps(Object *obj, s32 surface, s32 bank) {
    s32 sfx = surface;
    f32 step1;
    f32 step2;

    if (sfx == -1) {
        sfx = gFootstepSfx;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case 0x157:
        case 0x164:
        case 0x16A:
            step1 = 9.0f;
            step2 = 25.0f;
            break;
        case 0x158:
            step1 = 12.0f;
            step2 = 28.0f;
            break;
        case 0x159:
            step1 = 15.0f;
            step2 = 31.0f;
            break;
        case 0x147:
            step1 = 1.0f;
            step2 = 17.0f;
            break;
        case 0x148:
            step1 = 5.0f;
            step2 = 21.0f;
            break;
        case 0x149:
            step1 = 1.0f;
            step2 = 20.0f;
            break;
        case 0x176:
            sfx = 0x5D;
            step2 = 30.0f;
            bank = 2;
            break;
        case 0x173:
            bank = 2;
            sfx = guRandom() % 2 + 0x21;
            step2 = 21.0f;
            break;
        case 0x172:
            bank = 2;
            sfx = guRandom() % 2 + 0x1E;
            step1 = 11.0f;
            step2 = 27.0f;
            break;
    }
    if (sfx == 0x8B) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && obj->animTime < step2 && D_800B6AF8 == 0) {
            D_800B6AF8 = 1;
            D_800B6AFC = 0;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && D_800B6AFC == 0) {
            D_800B6AF8 = 0;
            D_800B6AFC = 1;
            Audio_PlaySfxAt(sfx + 1, bank, 5000.0f, obj->worldPos, 0);
        }
    } else {
        if (obj->animTime >= step1 && obj->animTime < step2 && D_800B6AF8 == 0) {
            D_800B6AF8 = 1;
            D_800B6AFC = 0;
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && D_800B6AFC == 0) {
            D_800B6AF8 = 0;
            D_800B6AFC = 1;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
    }
}
#else
INCLUDE_ASM("src/game/player/hercules", Hercules_Footsteps);
#endif
