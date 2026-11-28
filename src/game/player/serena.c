#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/actors/braxis.h"
#include "src/game/gfx/camera.h"
#include "src/game/core/cont.h"
#include "src/game/actors/cyclops.h"
#include "src/game/ui/dialog.h"
#include "src/game/actors/harpy.h"
#include "src/game/world/level.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/math/mtxf.h"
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
#include "src/game/gfx/draw2d.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/quadruped.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/player/serena.h"
#include "src/game/math/vecmath.h"
#include "src/game/actors/witch.h"
#include "types/actor.h"
#include "types/geometry.h"
#include "types/math.h"
#include "types/ska.h"

/* Serena, the Golden Hind (model slot 5): the player character of player type 5 (object type
 * 0xD, a bow fighter) and her idle form when another character is played (object type 0x31). */

/* Resource IDs: the PAL archive numbers them differently. */
#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#else
#define RES(us, pal) (us)
#endif

/* gIconTable slot of a us slot from 78 on: PAL inserts two slots at 78. */
#if defined(VERSION_PAL)
#define ICON(us) ((us) + 2)
#else
#define ICON(us) (us)
#endif

/* Owned by other objects */
extern s32 gSectorWeather;
extern s32 gDemoEnded;
extern s32 D_800BDA04;              /* pitch to the locked target, -1 for none */
extern u16 gZPressFrame;
extern u16 gZPrevPressFrame;
extern s32 D_800BC9E4;
extern Object *D_800BCC7C;
extern Object *D_800BDA10;
extern Object *gLastFloorObject;
extern s32 D_800C8170;
extern char gDialogNameBuf[];           /* dialog name buffer */
extern s32 gZLatch;
extern s32 D_80146068;
extern s32 gStickAngle;              /* stick angle */
extern s32 gStickWorldAngle;              /* stick angle in the world */
extern Object *D_801460CC;          /* readable object in front of the player */
extern s32 gZHeldFrames;              /* frames Z has been held */
extern s32 D_801460D8;
extern s32 gJumpRequest;              /* jump requested (p2000: 2 = high jump) */
extern s32 gZPressed;              /* Z pressed this frame */
extern s32 gBHeldFrames;              /* frames B has been held */
extern s32 D_80146100;              /* frame of the last shot */
extern s32 D_80146104;

/* This object's .data and .bss */
extern s32 D_800B6B00;              /* stick locked to vertical until moved sideways */
extern char *gSerenaDialogs[];          /* dialog of the idle form's trigger, per area */
extern f32 gAimBoxes[][2][8][3];   /* aim boxes (head, body) of object types 0xF.., 8 corners */
extern s32 D_800B7808;              /* footsteps: first step played */
extern s32 D_800B780C;              /* footsteps: second step played */
extern WalkPath gSerenaPath[1];  /* scripted walk path; area 0x3D's 11 points run past its end */

/* Loads the model and the two animations shared by both forms. */
void Serena_LoadModel(void) {
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(5, RES(0x4B7, 0x499));
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(0x5F, RES(0x490, 0x472), 0);
    Resource_LoadSka(0x62, RES(0x483, 0x465), 0);
}

/* Loads the player form's animations and HUD images, then the model. */
void Serena_LoadPlayer(void) {
    SetAllocTag(9);
    Resource_LoadSka(0x60, RES(0x493, 0x475), 0);
    Resource_LoadSka(0x61, RES(0x488, 0x46A), 0);
    Resource_LoadSka(0x63, RES(0x495, 0x477), 0);
    Resource_LoadSka(0x64, RES(0x494, 0x476), 0);
    Resource_LoadSka(0x65, RES(0x48E, 0x470), 0);
    Resource_LoadSka(0x66, RES(0x48F, 0x471), 0);
    Resource_LoadSka(0x67, RES(0x481, 0x463), 0);
    Resource_LoadSka(0x68, RES(0x48C, 0x46E), 0);
    Resource_LoadSka(0x69, RES(0x48D, 0x46F), 0);
    Resource_LoadSka(0x6A, RES(0x482, 0x464), 0);
    Resource_LoadSka(0x6B, RES(0x484, 0x466), 0);
    Resource_LoadSka(0x6C, RES(0x48A, 0x46C), 0);
    Resource_LoadSka(0x6D, RES(0x48B, 0x46D), 0);
    Resource_LoadSka(0x6E, RES(0x485, 0x467), 0);
    Resource_LoadSka(0x6F, RES(0x486, 0x468), 0);
    Resource_LoadSka(0x70, RES(0x491, 0x473), 0);
    Resource_LoadSka(0x71, RES(0x492, 0x474), 0);
    Resource_LoadSka(0x72, RES(0x489, 0x46B), 0);
    gIconTable[ICON(0xE5)] = Resource_Load(RES(0x219, 0x21A));
    gIconTable[ICON(0xE6)] = Resource_Load(RES(0x21B, 0x21C));
    gIconTable[ICON(0xE4)] = Resource_Load(RES(0x1CE, 0x1D0));
    gIconTable[ICON(0xE3)] = Resource_Load(RES(0x1CD, 0x1CF));
    gIconTable[ICON(0xE7)] = Resource_Load(RES(0x218, 0x219));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON(0xE7)]), 0);
    gIconTable[ICON(0xE8)] = Resource_Load(RES(0x21A, 0x21B));
    Tlut_ClearAlphaAt(rsc_get_data(gIconTable[ICON(0xE8)]), 0);
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    Resource_LoadModel(5, RES(0x4B7, 0x499));
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(0x5F, RES(0x490, 0x472), 0);
    Resource_LoadSka(0x62, RES(0x483, 0x465), 0);
}

INCLUDE_RODATA("src/game/player/serena", D_800063C0);

INCLUDE_RODATA("src/game/player/serena", D_80006400);

/* Creates the idle form at (x, y, z), with the area's dialog trigger. */
#ifdef NON_MATCHING
/* NON_MATCHING: the int-to-float conversions of x, y, z and the register of 16.0f are
 * scheduled differently (as in the other actor creators). */
Object *Serena_CreateNpc(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(5, 0, 1551, 0);

    D_800BCA38[5] = obj;
    gDialogCamTargets[11] = obj;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->anim = -1;
    obj->update = Serena_NpcUpdate;
    obj->type = 0x31;
    obj->alpha = 0xFF;
    obj->floorY = y;
    obj->vars.serenaNpc.busy = 0;
    obj->priority = 1;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serenaNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gSerenaDialogs[gCurrentArea], NULL);
    D_800C8170 = -0x2000;
    D_800BDA34 = 0.0f;
    obj->vars.serenaNpc.range = 300;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_CreateNpc);
#endif

/* Turns `obj` (created elsewhere in model slot obj->vid) into the idle form at (x, y, z). */
#ifdef NON_MATCHING
/* NON_MATCHING: the int-to-float conversions of x, y, z are scheduled differently (as in the
 * other actor creators). */
Object *Serena_InitNpc(Object *obj, s32 x, s32 y, s32 z) {
    D_800BCA38[obj->vid] = obj;
    gDialogCamTargets[11] = obj;
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->update = Serena_NpcUpdate;
    obj->type = 0x31;
    obj->alpha = 0xFF;
    obj->floorY = y;
    obj->vars.serenaNpc.busy = 0;
    obj->priority = 1;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serenaNpc.trigger = Trigger_Add(obj, 6, 1, 400, 0, gSerenaDialogs[gCurrentArea], NULL);
    D_800C8170 = -0x2000;
    D_800BDA34 = 0.0f;
    obj->vars.serenaNpc.range = 300;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_InitNpc);
#endif

/* Idle form, per frame, unless culled by distance (Actor_OutOfRange, range 3000): lands once on the
 * floor, faces the player and plays animation 0x62 unless a dialog animates it. */
void Serena_NpcUpdate(Object *obj) {
    f32 vy;

    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 3000) == 0) {
        Obj_SavePos(obj);
        if (obj->vars.serenaNpc.landed == 0) {
            vy = obj->vel[1] - gDeltaTime * 11500.0f;
            gFloorY = obj->floorY;
            obj->vel[1] = vy;
            obj->worldPos[1] += vy * gDeltaTime;
            Obj_MoveAndLand(obj, 1);
            obj->vars.serenaNpc.landed = 1;
            obj->floorY = gFloorY;
            obj->worldPos[1] = gFloorY;
        }
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, 0x62, 0x100);
        }
    }
}

/* Creates the player form (object type 0xD, update Serena_Update). */
#ifdef NON_MATCHING
/* NON_MATCHING: the -1 constant and the slot stores are scheduled differently. */
Object *Serena_Create(void) {
    Object *obj = ModelActor_Create(5, 0, 1551, 0);

    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_800BCA38[5] = obj;
    gDialogCamTargets[11] = obj;
    obj->update = Serena_Update;
    obj->type = 0xD;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->priority = 1;
    obj->anim = -1;
    obj->vars.serena.magicMode = 0;
    obj->vars.serena.groundState = 0;
    obj->vars.serena.busy = 0;
    obj->vars.serena.lockTarget = NULL;
    obj->vars.serena.unk_58 = -1;
    obj->vars.serena.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.serena.sector = -1;
    obj->vars.serena.knockedDown = 0;
    obj->vars.serena.attackerSlots = 1;
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    gZPressed = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    Serena_InitPath(obj);
    D_800BDA34 = 0.0f;
    D_800C8170 = -0x2000;
    return obj;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_Create);
#endif

/* Turns `obj` (created elsewhere in model slot obj->vid) into the player form. */
Object *Serena_Init(Object *obj) {
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    D_80146068 = 0x131;
    D_801460D8 = -1;
    D_80146104 = 0;
    gZPressed = 0;
    D_800BCA38[obj->vid] = obj;
    gDialogCamTargets[11] = obj;
    obj->update = Serena_Update;
    obj->type = 0xD;
    obj->alpha = 0xFF;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.serena.magicMode = 0;
    obj->vars.serena.groundState = 0;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->vars.serena.busy = 0;
    obj->vars.serena.lockTarget = NULL;
    obj->vars.serena.unk_58 = -1;
    obj->vars.serena.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.serena.sector = -1;
    obj->vars.serena.knockedDown = 0;
    obj->vars.serena.attackerSlots = 1;
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    Serena_InitPath(obj);
    D_800BDA34 = 0.0f;
    D_800C8170 = -0x2000;
    return obj;
}

/* Player death (update after health reaches 0): falls to the floor, then fades out sound,
 * music and the model; at the end frees the character's resources and calls GameOver_Update. */
void Serena_Die(Object *obj) {
    f32 vy;
    f32 y;
    f32 floor;

    ModelActor_AnimOnce(obj);
    ModelActor_SetAnim(obj, 0x6A, 0x80);
    obj->vars.serena.actionState = 7;
    Camera_SetMode(gCamera, 0xC, 0);
    vy = obj->vel[1] - gDeltaTime * 5750.0f;
    y = obj->worldPos[1] + vy * gDeltaTime;
    floor = obj->floorY;
    obj->vel[1] = vy;
    obj->worldPos[1] = y;
    if (y < floor) {
        obj->worldPos[1] = floor;
        obj->vel[1] = 0.0f;
    }
    if (obj->animTime > 25.0f) {
        Audio_SetSfxFade(-(gSfxVolumeMax / 23));
        Audio_SetMusicFade(-(gMusicVolumeMax / 23));
        obj->priority = 8;
        obj->alpha -= 6;
    }
    Obj_SavePos(obj);
    if (obj->alpha < 2) {
        obj->alpha = 0;
        Resource_FreeTag(9);
        DelayLoop();
        obj->draw = Obj_NoOp;
        GameOver_Update(obj);
    }
}

/* Pitch angle (+0x2000) from the eye of `obj` to the head of `target`. */
#ifdef NON_MATCHING
/* NON_MATCHING: `head` is kept in $v1 instead of $v0 (8 instructions). */
s32 Serena_AimPitch(Object *obj, Object *target) {
    f32 d[3];
    s32 eye = 200;
    s32 head;

    if (obj->vid == 5) {
        eye = 275;
    }
    switch (target->vid) {
        case 1:
        case 2:
        case 3:
        case 4:
            head = 225;
            break;
        case 5:
            head = 165;
            break;
        default:
            if (target->type < 0x1E) {
                head = 0;
                if (target->type >= 0x1C) {
                    break;
                }
            }
            head = 230;
            break;
    }
    d[0] = target->worldPos[0] - obj->worldPos[0];
    d[1] = (target->worldPos[1] + head) - (obj->worldPos[1] + eye);
    d[2] = target->worldPos[2] - obj->worldPos[2];
    return WrapAngleS16(atan2s(d[1], sqrtf(d[0] * d[0] + d[2] * d[2]))) + 0x2000;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_AimPitch);
#endif

/* Jump: R (outside areas 0x18-0x2B and 0x37-0x3B) starts a jump from the ground (groundState 0 or
 * -3) with animation 0x72; then applies gravity, weaker while the jump (groundState 1) lasts. */
void Serena_Jump(Object *obj) {
    gJumpRequest = 0;
    if (!IN_RANGE(gCurrentArea, 0x18, 0x2C) && !IN_RANGE(gCurrentArea, 0x37, 0x3C) &&
        (gContPressed[0] & 0x10)) {
        gJumpRequest = 1;
    }
#if defined(VERSION_P2000)
    /* L: high jump */
    if (gContPressed[0] & 0x20) {
        gContPressed[0] &= ~0x20;
        gJumpRequest = 2;
    }
#endif
    if (obj->vars.serena.actionState != 0) {
        gJumpRequest = 0;
    }
    if (gJumpRequest != 0 && (obj->vars.serena.groundState == 0 || obj->vars.serena.groundState == -3)) {
#if defined(VERSION_P2000)
        if (gJumpRequest == 2) {
            gJumpRequest = 1;
            obj->vel[1] = 7600.0f;
        } else {
            obj->vel[1] = 2700.0f;
        }
        obj->vars.serena.groundState = 1;
        obj->worldPos[1] += 1.0f;
#else
        obj->vars.serena.groundState = 1;
        obj->vel[1] = 2700.0f;
        obj->worldPos[1] += 1.0f;
#endif
        ModelActor_StartAnim(obj, 0x72, 0x100);
        obj->vars.serena.actionState = 0;
    }
    if (obj->vars.serena.groundState == 1) {
        obj->vel[1] = obj->vel[1] + gDeltaTime * 475.0f - gDeltaTime * 11500.0f;
    } else {
        obj->vel[1] -= gDeltaTime * 5750.0f;
    }
}

/* Player update (update) while in control: target pitch (D_800BDA04/D_800BCCA8), buttons (A:
 * D_8014606C, B and Z held counters), stickSpeed (0-82) and angle, the jump, movement
 * (strafing around the locked target, else turning towards the stick), the boss-arena limit,
 * the animation step and the actions (Serena_Actions), then floor handling: deadly floors,
 * water (groundState -2), coloured ground (-3, D_800BDCE0) with footprints and dust, steep slopes,
 * landing and falls (scream from 4000), the collision scan, death, triggers, sectors and the
 * A-button dialog of a readable object ("DLOBJ_<area>_<n>"). */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation and block layout. */
void Serena_Update(Object *obj) {
    Object *target;
    s32 busy;
    s32 animDone;
    s32 landed;
    s32 angle;
    s32 rate;
    s32 speed;
    s32 every;
    f32 mag;
    f32 dx;
    f32 dz;
    f32 height;
    u8 color[3];

    if (gPauseScreen != 0) {
        return;
    }
    Obj_SavePos(obj);
    if (obj->vars.serena.attackerSlots == 1) {
        D_801460E8++;
    } else {
        if (D_801460E8 > 300) {
            Audio_PlaySfxAt(0x90, 0, 0.0f, NULL, 0);
        }
        D_801460E8 = 0;
    }
    if (gCamera->unk_28 == 0x13) {
        if (gMnemAimTarget != 0 && Obj_InView(gCamera, gMnemAimTarget, 0x800, 0)) {
            obj->vars.serena.lockTarget = gMnemAimTarget;
        } else {
            obj->vars.serena.lockTarget = NULL;
        }
    }
    if (gCamera->unk_28 == 3 || gCamera->unk_28 == 4) {
        if (obj->vars.serena.lockTarget != NULL) {
            Player_DropLockOn(obj);
        }
        obj->alpha = 0;
    } else {
        obj->alpha = 0xFF;
    }
    if (obj->vars.serena.lockTarget != NULL) {
        angle = Serena_AimPitch(obj, obj->vars.serena.lockTarget);
        D_800BDA04 = angle;
        D_800BCCA8 = ABS(angle) / 16384.0f;
        if (D_800BCCA8 > 1.0f) {
            D_800BCCA8 = 1.0f;
        } else if (D_800BCCA8 < 0.0f) {
            D_800BCCA8 = 0.0f;
        }
    } else {
        D_800BDA04 = -1;
        D_800BCCA8 = 0.0f;
    }
    if (gContPressed[0] & 0x8000) {
        gAPressed = 1;
        D_8014606C = 1;
    } else {
        gAPressed = 0;
        D_8014606C = 0;
    }
    if (gContHeld[0] & 0x4000) {
        gBHeldFrames++;
    } else {
        gBHeldFrames = 0;
    }
    if (gCamera->unk_28 != 0x13) {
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
    } else {
        gZPressed = 0;
        gZHeldFrames = 0;
    }

    mag = sqrtf(gContStickX[0] * gContStickX[0] + gContStickY[0] * gContStickY[0]) * 0.925f;
    if (mag > 82.0f) {
        mag = 82.0f;
    }
    if (mag < 5.0f) {
        obj->vars.serena.stickSpeed = 0;
    } else {
        if (mag > 5.0f && obj->vars.serena.stickSpeed < 6) {
            obj->vars.serena.stickSpeed = 5;
        }
        obj->vars.serena.stickSpeed = obj->vars.serena.stickSpeed + (mag - obj->vars.serena.stickSpeed) * gDeltaTime / 0.34f;
        if (obj->vars.serena.stickSpeed > 82) {
            obj->vars.serena.stickSpeed = 82;
        }
        if (obj->vars.serena.stickSpeed < 0) {
            obj->vars.serena.stickSpeed = 0;
        }
    }
    if (D_800B6B00 != 0) {
        if (ABS(gContStickX[0]) < ABS(gContStickY[0])) {
            obj->vars.serena.stickSpeed = 0;
        } else {
            D_800B6B00 = 0;
        }
    }
    if (obj->vars.serena.stickSpeed >= 6) {
        D_800BC9E4 = 0;
    } else {
        if (D_800BC9E4 >= 0) {
            D_800BC9E4++;
        }
        obj->vars.serena.stickSpeed = 0;
    }
    if (obj->vars.serena.groundState == -2) {
        if (obj->vars.serena.stickSpeed > 30) {
            obj->vars.serena.stickSpeed = 30;
        }
    } else if (obj->vars.serena.groundState == -3 && obj->vars.serena.stickSpeed > 30) {
        obj->vars.serena.stickSpeed = 45;
    }
    gStickAngle = iatan2(gContStickX[0], gContStickY[0]);
    gStickWorldAngle = gCamera->rotY + gStickAngle;
    if (obj->vars.serena.knockdownDamage > 0) {
        obj->vars.serena.knockdownDamage -= 2;
        if (obj->vars.serena.knockdownDamage < 0) {
            obj->vars.serena.knockdownDamage = 0;
        }
    }
    if (obj->vars.serena.actionState == 7) {
        busy = TRUE;
        obj->vel[0] = 0.0f;
        obj->vel[2] = 0.0f;
        D_8014606C = 0;
    } else if (IN_RANGE(obj->anim, 0x67, 0x69)) {
        D_8014606C = 0;
        busy = TRUE;
    } else {
        busy = FALSE;
    }
    Serena_Jump(obj);
    target = obj->vars.serena.lockTarget;
    if (target != NULL && target->health <= 0) {
        Player_DropLockOn(obj);
    }

    target = obj->vars.serena.lockTarget;
    if (target != NULL && !busy && gCamera->unk_28 != 0x13) {
        if (target->dist < 5000) {
            if (obj->vars.serena.stickSpeed >= 6) {
                obj->worldPos[0] += MulSin(obj->vars.serena.stickSpeed >> 1, gStickWorldAngle);
                obj->worldPos[2] += MulCos(obj->vars.serena.stickSpeed >> 1, gStickWorldAngle);
            }
            target = obj->vars.serena.lockTarget;
            obj->rotY = AngleApproach(
                atan2s(target->worldPos[0] - obj->worldPos[0], target->worldPos[2] - obj->worldPos[2]), obj->rotY, 2);
            obj->vel[0] = MulSin(obj->vars.serena.stickSpeed, gStickAngle);
            obj->vel[2] = MulCos(obj->vars.serena.stickSpeed, gStickAngle);
        } else {
            obj->vars.serena.lockTarget = NULL;
            gTargetMarker->vars.targetMarker.target = 0;
        }
    } else if (!busy) {
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            if (obj->vars.serena.stickSpeed >= 6) {
                if (obj->vars.serena.groundState == 0 || obj->vars.serena.groundState == -2 || obj->vars.serena.groundState == -3) {
                    if (obj->vars.serena.stickSpeed >= 21) {
                        rate = 3;
                    } else if (obj->vars.serena.stickSpeed >= 16) {
                        rate = 6;
                    } else {
                        rate = 2;
                    }
                    obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, rate);
                } else if (ABS(WrapAngleS16(gStickWorldAngle - obj->rotY)) < 0x4000) {
                    obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 12);
                } else {
                    obj->vars.serena.stickSpeed = 0;
                }
            }
        } else {
            obj->vars.serena.stickSpeed = 0;
        }
        Obj_SetForwardSpeed(obj, obj->vars.serena.stickSpeed * 19);
    }
    Obj_ApplyVelocityDt(obj);
    if (gCamera->unk_28 == 0x13) {
        dx = obj->worldPos[0] - gBoss->worldPos[0];
        dz = obj->worldPos[2] - gBoss->worldPos[2];
        if (sqrtf(dx * dx + dz * dz) > 4000.0f) {
            Obj_RestorePosKeepRot(obj);
            speed = MulSin(obj->vars.serena.stickSpeed * 19, gStickAngle);
            speed = ABS(speed);
            angle = gCamera->rotY + sign(gContStickX[0]) * 0x3E00;
            obj->vel[0] = MulSin(speed, angle);
            obj->vel[2] = MulCos(speed, angle);
            Obj_ApplyVelocityDt(obj);
        }
        if (obj->vars.serena.stickSpeed < 6) {
            obj->rotY = gCamera->rotY;
        }
    }

    if (obj->vars.serena.actionState == 7 || obj->vars.serena.actionState == 10) {
        animDone = ModelActor_AnimOnce(obj);
    } else if (obj->anim == 0x68) {
        animDone = ModelActor_AnimSetRange(obj, -gContStickY[0], -50, 50);
    } else if (obj->anim == 0x72) {
        animDone = ModelActor_AnimOnce(obj);
    } else {
        animDone = ModelActor_AnimLoop(obj);
    }
    if (!animDone) {
        if (obj->vars.serena.actionState == 10 && obj->vars.serena.groundState == 0) {
            if (obj->vars.serena.stickSpeed >= 6) {
                Serena_Actions(obj, animDone);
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
        } else if (obj->vars.serena.actionState != 7 && obj->vars.serena.actionState != 10) {
            Serena_Actions(obj, animDone);
        }
    } else {
        switch (obj->anim) {
            case 0x6C:
                ModelActor_SetAnim(obj, 0x6E, 0x100);
                return;
            case 0x6D:
                ModelActor_SetAnim(obj, 0x6F, 0x100);
                return;
            case 0x67:
                if (gBHeldFrames != 0) {
                    /* B still held: aim */
                    ModelActor_StartAnim(obj, 0x68, 0x80);
                    obj->vars.serena.actionState = 0;
                    gFloorY = obj->floorY;
                    Obj_MoveAndLand(obj, 0);
                    obj->floorY = gFloorY;
                    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
                        Obj_TakeDamage(NULL, obj, 99999);
                    }
                    if (gFloorObject != NULL && gFloorObject->vars.actor.floorKind == -999) {
                        Obj_TakeDamage(NULL, obj, 99999);
                    }
                    D_800B6B00 = 1;
                    return;
                }
                Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, -2);
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 5);
                Rumble_SendCmd(4, 0);
                ModelActor_SetAnim(obj, 0x62, 0x100);
                obj->vars.serena.actionState = 0;
                break;
            case 0x68:
                Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, 0);
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 5);
                Rumble_SendCmd(4, 0);
                ModelActor_SetAnim(obj, 0x62, 0x100);
                D_800C8170 = -0x2000;
                obj->vars.serena.actionState = 0;
                D_800BDA34 = 0.0f;
                D_800B6B00 = 1;
                break;
            case 0x6E:
            case 0x6F:
                gPlayerInvulnTimer = 30;
                gPlayerInvulnBlink = 1;
                obj->vars.serena.knockedDown = 0;
                Serena_Actions(obj, animDone);
                break;
            default:
                Serena_Actions(obj, animDone);
                break;
        }
    }

    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    D_800BCC7C = gWallObject;
    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
        Obj_TakeDamage(NULL, obj, 99999);
    }
    if (D_800BDA10 != NULL) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 3);
        Rumble_SendCmd(4, 0);
    }
    if (landed && obj->vars.serena.groundState == 1) {
        if (gFallTimer != -50) {
            if (D_800BDCE0 != NULL) {
                Actor_PlayFootstep(obj, 0x4D);
            } else if (gFloorObject != NULL) {
                Actor_PlayFootstep(obj, gFloorObject->unk_D8);
            } else {
                Actor_PlayFootstep(obj, gFootstepSfx);
            }
        }
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 4);
        Rumble_SendCmd(4, 0);
    }
    obj->shadowSize = 200.0f;
    color[2] = 0;
    color[1] = 0;
    color[0] = 0;
    if (D_800BDCE0 != NULL) {
        color[0] = D_800BDCE0->vars.surface.color[0];
        color[1] = D_800BDCE0->vars.surface.color[1];
        color[2] = D_800BDCE0->vars.surface.color[2];
    }
    if (color[0] != 0 || color[1] != 0 || color[2] != 0) {
        obj->shadowSize = 0.0f;
    } else {
        color[0] = 0xFF;
        color[1] = 0xFF;
        color[2] = 0xFF;
    }
    if (gFloorObject != NULL) {
        if (gFloorObject->vars.actor.floorKind == -999) {
            obj->vars.serena.groundState = 0;
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->vars.actor.floorKind == -998) {
            if (obj->vars.serena.groundState != -2 && obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Audio_PlaySfxAt(0x80, 0, 6000.0f, obj->worldPos, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.serena.actionState = 0;
            obj->vars.serena.groundState = -2;
        } else if (D_800BDCE0 != NULL) {
            if (obj->vars.serena.groundState != -4 && obj->vars.serena.groundState != -3 && obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.serena.groundState = -3;
        } else if (obj->vars.serena.groundState == -3 || obj->vars.serena.groundState == -2) {
            obj->vars.serena.groundState = 0;
        }
        if (obj->floorNormal[1] < 0.8) {
            /* too steep: slide */
            obj->vars.serena.groundState = 1;
            Player_Slide(obj);
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL) {
            obj->vars.serena.fell = 0;
            if (obj->health > 0) {
                gFallTimer = 0;
            }
        }
    }
    if (obj->vars.serena.groundState == -2) {
        obj->shadowSize = 0.0f;
        if (obj->vars.serena.stickSpeed >= 6) {
            ModelActor_SwitchAnim(obj, 0x70, obj->vars.serena.stickSpeed * 14);
        } else {
            ModelActor_SwitchAnim(obj, 0x71, 0x100);
        }
    }
    if (obj->vars.serena.groundState == -3 || obj->vars.serena.groundState == -2) {
        if (obj->vars.serena.stickSpeed >= 6) {
            WadeRipple_Hide();
            if (obj->vars.serena.stickSpeed >= 26) {
                if (!(gFrameCount & 1)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 3;
            } else if (obj->vars.serena.stickSpeed >= 11) {
                if (!(gFrameCount & 3)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 7;
            } else {
                if (!(gFrameCount & 7)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 0xF;
            }
            if (every == 0) {
                Splash_Create(obj, color, 0);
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
        Serena_Footsteps(obj, 0x4D, 0);
    } else {
        WadeRipple_Hide();
        if (gFloorObject != NULL) {
            Serena_Footsteps(obj, gFloorObject->unk_D8, 0);
        }
    }
    if (obj->vars.serena.groundState >= 0 || obj->vars.serena.groundState == -3) {
        if (landed) {
            if (obj->vars.serena.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                ModelActor_StartAnim(obj, 0x62, 0x100);
            }
            Player_Land(obj, obj->floorY);
        } else if (obj->vars.serena.actionState == 0 && obj->worldPos[1] - obj->floorY > 500.0f) {
            if (obj->vars.serena.groundState == 0) {
                obj->vars.serena.groundState = 1;
                ModelActor_StartAnim(obj, 0x62, 0x100);
            }
            height = obj->worldPos[1] - obj->floorY;
            if (height > 4000.0f) {
                obj->vars.serena.fell = 1;
                if (gFallTimer > 50) {
                    if (gLastFloorObject != NULL && gLastFloorObject->vars.actor.floorKind == -999) {
                        Camera_SetMode(gCamera, 0xC, 0);
                    }
                    Audio_PlaySfxAt(0x3B, 1, 7000.0f, obj->worldPos, 0);
                    gFallTimer = -50;
                }
                if (gFallTimer != -50) {
                    gFallTimer += gDeltaTicks;
                }
            } else if (height > 700.0f) {
                obj->vars.serena.fell = 1;
            }
        }
        Serena_ScanContacts(obj);
    }
    if (obj->health <= 0) {
        obj->health = 0;
        Obj_SavePos(obj);
        obj->priority = 8;
        if (gCamera->unk_28 != 0xC) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x39, 1, 4000.0f, obj->worldPos, 0);
        }
        gLiftGauge = 0;
        obj->update = Serena_Die;
        Audio_SetMusicFade(-(gMusicVolume / 23));
        if (gCurrentArea == 0x14) {
            Audio_PlaySfxAt(0x1A, 1, 0.0f, NULL, 0);
        }
    } else {
        Trigger_Update(0);
        Serena_UpdateSector(obj);
        if (D_8014606C != 0 && D_801460CC != NULL && obj->health != 0) {
            obj->vel[2] = obj->vel[0] = 0.0f;
            sprintf(gDialogNameBuf, "DLOBJ_%s_%d", strupr(gLevelTable[gCurrentArea].name), D_801460CC->vars.readable.dialog);
            Dialog_LoadByName(gDialogNameBuf);
            D_801460CC = NULL;
        }
    }
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_Update);
#endif

/* Sector change: finds the sector the character stands in (sector); entering a camera sector
 * (kind 1) starts its camera path (kind 0: walk the path `path` under Serena_WalkPath) or fixed
 * camera (kind 1); kind 3 sets gSectorWeather; leaving all sectors restores the follow camera. */
void Serena_UpdateSector(Object *obj) {
    s32 prev = obj->vars.serena.sector;
    s32 i;
    Object *cam;

    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
    if (prev == obj->vars.serena.sector) {
        return;
    }
    if (obj->vars.serena.sector >= 0) {
        if (gSectors[obj->vars.serena.sector].kind == 1) {
            for (i = 0; i < gGenObjCameraCount; i++) {
                cam = gGenObjCameras[i];
                if (cam->vars.genObjCamera.id == gSectors[obj->vars.serena.sector].id) {
                    switch (cam->vars.genObjCamera.kind) {
                        case 0:
                            Camera_SetMode(gCamera, 0xC, 0);
                            obj->vars.serena.pathPoint = 0;
                            obj->vars.serena.path = gSectors[obj->vars.serena.sector].id - 1;
                            if (obj->vars.serena.path < 0) {
                                fatal_error("Camera index: %d referes to invalid path.\n",
                                            gSectors[obj->vars.serena.sector].id);
                            }
                            obj->update = Serena_WalkPath;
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
        if (gSectors[obj->vars.serena.sector].kind == 3) {
            gSectorWeather = gSectors[obj->vars.serena.sector].weather;
        }
        Camera_SetSectorPreset(gSectors[obj->vars.serena.sector].id);
    } else {
        gSectorCamera = NULL;
        if (gCamera->unk_28 != 9) {
            gCamera->unk_28 = -1;
            ModifyCamera(5);
            Camera_SetMode(gCamera, 2, 0);
        }
    }
}

/* Actions, after the animation step (`animDone`: it ended). While aiming (animation 0x68),
 * releasing B shoots an arrow (Arrow_CreatePlayer) at the locked target; B draws the bow (0x67), or in
 * the first-person view (camera mode 4) shoots the aim target directly: head 99999 or body 50
 * damage (Braxis 100/5) with a hit effect. Z locks on to the nearest enemy, again cycles the
 * target, held for a second releases it. Then picks the movement animation: walk 0x60, run
 * 0x61, idle 0x62, or 0x63-0x66 by direction while locked on. */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation and block layout. */
void Serena_Actions(Object *obj, s32 animDone) {
    AimTarget *aim = &gAimTarget;
    SkaAnim *anim = obj->skaAnim;
    s32 damage = 0;
    s32 force = 0;
    Object *target;
    Object *found;
    s32 i;
    s32 quadrant;
    s32 turn;

    Player_ChooseAttack(obj, obj->vars.serena.lockTarget);
    if (obj->vars.serena.groundState == 1) {
        if (animDone) {
            ModelActor_StartAnim(obj, 0x62, 0x100);
        }
        return;
    }
    if (obj->vars.serena.groundState == -2) {
        return;
    }
    if (obj->anim == 0x68) {
        if (gBHeldFrames == 0) {
            if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
                D_800BDA34 = (anim->time + 1.0f) / anim->data->keyCount;
                D_800C8170 = (s32)(D_800BDA34 * 16384.0f) - 0x2000;
            }
            Arrow_CreatePlayer(obj, obj->vars.serena.lockTarget, 0);
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 5);
            Rumble_SendCmd(4, 0);
            ModelActor_SetAnim(obj, 0x62, 0x100);
            D_800C8170 = -0x2000;
            obj->vars.serena.actionState = 0;
            D_800BDA34 = 0.0f;
            D_800B6B00 = 1;
            return;
        }
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            D_800BDA34 = (anim->time + 1.0f) / anim->data->keyCount;
            D_800C8170 = (s32)(D_800BDA34 * 16384.0f) - 0x2000;
        }
        return;
    }
    if ((gContPressed[0] & 0x4000) && gFrameCount - D_80146100 >= 13) {
        D_80146100 = gFrameCount;
        if (gCamera->unk_28 == 4) {
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 5);
            Rumble_SendCmd(4, 0);
            target = aim->obj;
            if (target == NULL) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->worldPos, 0);
                return;
            }
            Audio_PlaySfxAt(0x2B, 0, 5000.0f, obj->worldPos, 0);
            target->alerted = 1;
            if (aim->box == 0) {
                damage = 99999;
                if (target->type == 0x11) {
                    force = 40;
                } else if (target->type == 0x13) {
                    damage = 100;
                } else {
                    force = target->height - 40.0f;
                    force = force < 0 ? 0 : force;
                }
            } else if (aim->box == 1) {
                damage = 50;
                if (target->type == 0x11) {
                    force = 0;
                } else if (target->type == 0x13) {
                    damage = 5;
                } else {
                    force = target->height - 100.0f;
                    force = force < 0 ? 0 : force;
                }
            }
            if (damage == 0) {
                return;
            }
            if (target->type < 0x1E ? target->type >= 0x1C : FALSE) {
                ParticleGen_Create(5, target->worldPos, 0, 30, 30, 0, (Object *)0x23, (Object *)force,
                              700, 300, -1300, (void *)0xC, 2);
            } else {
                ParticleGen_Create(6, target->worldPos, 0, 30, 30, 0, (Object *)0xC, (Object *)force,
                              700, 300, -1300, (void *)0xF, 2);
            }
            switch (target->type) {
                case 0x15:
                    Minotaur_Collide(target, NULL, NULL, 0, damage, 20, 0, 1);
                    break;
                case 0x16:
                    Cyclops_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                    break;
                case 0x18:
                    Warrior_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1, 1);
                    break;
                case 0x19:
                    Thief_Contact(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                    break;
                case 0xF:
                    Quadruped_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                    break;
                case 0x1E:
                    Dummy_Hit(target, NULL, NULL, 0, damage, 20, 0, 1);
                    break;
                case 0x1B:
                    Satyr_Collide(target, NULL, NULL, 0, damage, 20, 0, 0, 1);
                    break;
                case 0x10:
                    Witch_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                    break;
                case 0x11:
                    Harpy_Contact(target, NULL, NULL, 0, damage, 20, 0, 1);
                    break;
                case 0x1C:
                case 0x1D:
                    Obj_SubtractHealth(target, 50);
                    gEnemyHealthBar->vars.enemyHealthBar.target = target;
                    gEnemyHealthBar->vars.enemyHealthBar.health = target->health;
                    gEnemyHealthBar->vars.enemyHealthBar.timer = 160;
                    gEnemyHealthBar->vars.enemyHealthBar.maxHealth = target->maxHealth;
                    break;
                case 0x13:
                    Obj_TakeDamage(NULL, target, damage);
                    Braxis_Hurt(target);
                    target->unk_28 = 0xAA;
                    target->vars.actor.flashStep = 40;
                    break;
            }
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->worldPos, 0);
            ModelActor_StartAnim(obj, 0x67, 0x200);
            obj->vars.serena.actionState = 7;
        }
        return;
    }

    found = NULL;
    if (obj->vars.serena.lockTarget == NULL && !(gFrameCount & 7)) {
        found = Obj_FindNearest(obj, 0xE, 0x1F, 5000, 1, 0);
        if (found != NULL) {
            gCandidateMarker->vars.targetMarker.target = found;
        }
    }
    if (60 / gDeltaFrames < gZHeldFrames) {
        obj->vars.serena.lockTarget = NULL;
        gTargetMarker->vars.targetMarker.target = 0;
        obj->vars.serena.actionState = 0;
        if (Camera_CanLockOn(gCamera->unk_28)) {
            Camera_SetMode(gCamera, 2, 0);
        }
    } else if (gZPressed != 0) {
        if (Camera_CanLockOn(gCamera->unk_28)) {
            if (obj->vars.serena.lockTarget == NULL) {
                if (found == NULL) {
                    found = Obj_FindNearest(obj, 0xE, 0x1F, 5000, 1, 0);
                }
                if (found != NULL) {
                    Camera_SetMode(gCamera, 1, 0);
                    gLockOnList[0].obj = found;
                    gLockOnList[0].dist = Obj_Distance(found, obj, 0, 0);
                    for (i = 1; i < 10; i++) {
                        gLockOnList[i].obj = NULL;
                        gLockOnList[i].dist = 5001;
                    }
                    obj->vars.serena.lockTarget = found;
                    gTargetMarker->vars.targetMarker.target = found;
                    gCandidateMarker->vars.targetMarker.target = 0;
                    ModelActor_SetAnim(obj, 0x62, 0x100);
                    obj->vars.serena.actionState = 0;
                    return;
                }
                obj->vars.serena.lockTarget = NULL;
                gTargetMarker->vars.targetMarker.target = 0;
                gCandidateMarker->vars.targetMarker.target = 0;
                obj->vars.serena.actionState = 0;
            } else {
                found = LockOn_Next(obj, obj->vars.serena.lockTarget, 0xE, 0x38, 5000, 1);
                if (found != NULL) {
                    obj->vars.serena.lockTarget = found;
                    gTargetMarker->vars.targetMarker.target = found;
                    gCandidateMarker->vars.targetMarker.target = 0;
                } else {
                    obj->vars.serena.lockTarget = NULL;
                    gTargetMarker->vars.targetMarker.target = 0;
                    obj->vars.serena.actionState = 0;
                    Camera_SetMode(gCamera, 2, 0);
                }
            }
        }
    } else if (obj->vars.serena.lockTarget == NULL && (gCamera->unk_28 == 1 || gCamera->unk_28 == 6)) {
        Camera_SetMode(gCamera, 2, 0);
    }

    if (obj->vars.serena.stickSpeed >= 6) {
        if (obj->vars.serena.lockTarget != NULL) {
            quadrant = (gStickAngle >> 14) & 3;
            turn = WrapAngleS16(gCamera->rotY + gStickAngle - obj->rotY);
            if (turn >= -0x2000 && turn < 0x2000) {
                ModelActor_SwitchAnim(obj, 0x63, obj->vars.serena.stickSpeed * 8);
            } else if (turn < -0x6000 || turn >= 0x6000) {
                ModelActor_SwitchAnim(obj, 0x64, obj->vars.serena.stickSpeed * 8);
            } else {
                if (quadrant & 2) {
                    ModelActor_SetAnim(obj, 0x65, obj->vars.serena.stickSpeed * 8);
                } else {
                    ModelActor_SetAnim(obj, 0x66, obj->vars.serena.stickSpeed * 8);
                }
                obj->vars.serena.actionState = 0;
                return;
            }
        } else if (obj->vars.serena.stickSpeed >= 51) {
            ModelActor_SwitchAnim(obj, 0x61, obj->vars.serena.stickSpeed * 8);
        } else if (obj->vars.serena.stickSpeed >= 21) {
            if (obj->lastAnim == 0x60) {
                ModelActor_SwitchAnimBlend(obj, 0x61, obj->vars.serena.stickSpeed * 12, 2, 1.0f);
                obj->vars.serena.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, 0x61, obj->vars.serena.stickSpeed * 12);
        } else {
            if (obj->lastAnim == 0x62) {
                ModelActor_RestartAnim(obj, 0x60, obj->vars.serena.stickSpeed * 26);
                obj->vars.serena.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, 0x60, obj->vars.serena.stickSpeed * 26);
        }
    } else {
        ModelActor_SwitchAnim(obj, 0x62, 0x100);
    }
    obj->vars.serena.actionState = 0;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_Actions);
#endif

/* Collision scan of the player against every object: contact handlers of the enemies and
 * townspeople (hit taken: hurt sound, Serena_TakeHit), then the nearest object to interact with
 * in front: townspeople (icon 0x10), 0x39 (0x12, with a larger range for every object after it)
 * or a readable object of type 3/0x48 (0x15, D_801460CC). Sets the icon in interactIcon. */
#ifdef NON_MATCHING
/* NON_MATCHING: register allocation. */
s32 Serena_ScanContacts(Object *obj) {
    s32 best = 9999;
    s32 bonus = 0;
    s32 range[3];
    Object *o;
    Object *end;
    Object *sel;
    s32 reach;
    s32 damage;
    s32 arg5;
    s32 flag;
    s32 hit;
    s32 health;
    s32 dist;

    D_801460CC = NULL;
    o = Obj_First(0);
    end = Obj_End(0);
    flag = 0;
    damage = 0;
    range[0] = 0;
    range[1] = 0;
    range[2] = 0;
    arg5 = 0;
    reach = 50;
    if (obj->anim >= 0x70 || obj->anim < 0x6C) {
        obj->scanReach = reach;
        sel = NULL;
        for (; o <= end; o++) {
            hit = 0;
            health = obj->health;
            switch (o->type) {
                case 0x15:
                    hit = Minotaur_Collide(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case 0x16:
                    hit = Cyclops_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case 0x18:
                    hit = Warrior_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag, 1);
                    break;
                case 0x19:
                    hit = Thief_Contact(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case 0xF:
                    hit = Quadruped_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case 0x1E:
                    hit = Dummy_Hit(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case 0x1B:
                    hit = Satyr_Collide(o, obj, range, reach, damage, arg5, 0, 0, flag);
                    break;
                case 0x40:
                    hit = Spawner_Contact(o, obj, damage, arg5, flag);
                    break;
                case 0x41:
                    hit = ScriptObj_Contact(o, obj, damage, arg5, flag);
                    break;
                case 0x46:
                    hit = Pickup_Contact(o, obj);
                    break;
                case 0x39:
                    hit = Chest_Contact(o, obj);
                    break;
                case 0x3E:
                    hit = Fire_Contact(o, obj);
                    break;
                case 0x10:
                    hit = Witch_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case 0x11:
                    hit = Harpy_Contact(o, obj, range, reach, damage, arg5, 0, flag);
                    break;
                case 0x20:
                    hit = Solid_Contact(o, obj, range, reach, 0);
                    break;
                default:
                    if (o->type >= 0x26 && o->type < 0x3D) {
                        Npc_PushOut(o, obj);
                    }
                    break;
            }
            if ((hit & 1) && obj->vars.serena.actionState == 9) {
                obj->vars.serena.actionState = 7;
            }
            if (hit & 2) {
                if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(guRandom() % 4 + 0x3C, 1, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 6;
                }
                Serena_TakeHit(o, obj, health);
            }
            if (obj->vars.serena.busy != 0) {
                continue;
            }
            if (o->type >= 0x14 && o->type < 0x3A) {
                if (o->type == 0x39) {
                    dist = Obj_Distance(obj, o, 1, 0);
                    bonus = 100;
                    if ((dist < o->vars.actor.range + 100) & (dist < best)) {
                        if (Obj_FacingEachOther(obj, o, 0x5000)) {
                            best = dist;
                            sel = o;
                        }
                    }
                } else if (o->type != 0x22) {
                    dist = Obj_Distance(obj, o, 1, 0);
                    if ((dist < o->vars.actor.range + bonus) & (dist < best)) {
                        if (Obj_InView(obj, o, 0x5000, 0)) {
                            best = dist;
                            sel = o;
                        }
                    }
                }
            } else if ((o->type == 0x48 || o->type == 3) && o->vars.readable.dialog > 0 && o->vars.readable.range > 0) {
                dist = Vec3_Distance(obj->worldPos, o->worldPos);
                if ((dist <= o->vars.readable.range) & (dist <= best)) {
                    if (o->vars.readable.anyAngle != 0 || Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        }
        obj->vars.serena.interactIcon = -1;
        if (sel != NULL) {
            switch (sel->type) {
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
                    obj->vars.serena.interactIcon = 0x10;
                    break;
                case 0x39:
                    obj->vars.serena.interactIcon = 0x12;
                    break;
                case 0x3:
                case 0x48:
                    obj->vars.serena.interactIcon = 0x15;
                    D_801460CC = sel;
                    break;
            }
        }
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_ScanContacts);
#endif

/* Hit taken from `attacker` (health before the hit `health`): stagger (animation 0x6B), adding
 * the damage to knockdownDamage; from 300 accumulated, knocked down (0x6C from the front, else 0x6D).
 * Returns 1 when knocked down or already down. */
#ifdef NON_MATCHING
/* NON_MATCHING: the return value is built in $v1 with a separate constant 1. */
s32 Serena_TakeHit(Object *attacker, Object *obj, s32 health) {
    s32 ret;

    if (obj->health > 0) {
        ret = 1;
        if (obj->vars.serena.knockedDown == 0) {
            if (obj->vars.serena.knockdownDamage >= 300) {
                D_800BDA34 = 0.0f;
                D_800C8170 = -0x2000;
                if (Obj_SideOf(obj, attacker)) {
                    ModelActor_SetAnim(obj, 0x6C, 0x100);
                } else {
                    ModelActor_SetAnim(obj, 0x6D, 0x100);
                }
                ret = 1;
                gPlayerInvulnTimer = 60;
                gPlayerInvulnBlink = 1;
                obj->vars.serena.knockdownDamage = 0;
                obj->vars.serena.knockedDown = 1;
            } else {
                D_800BDA34 = 0.0f;
                D_800C8170 = -0x2000;
                obj->vars.serena.knockdownDamage += health - obj->health;
                ModelActor_SetAnim(obj, 0x6B, 0x100);
                ret = 0;
            }
            obj->vars.serena.actionState = 7;
        }
    }
    return ret;
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_TakeHit);
#endif

/* Update while the controls are locked: plays animation 0x62 and stays on the floor. */
void Serena_LockedUpdate(Object *obj) {
    ModelActor_AnimLoop(obj);
    ModelActor_SetAnim(obj, 0x62, 0x100);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
}

/* Walks the scripted path `path` (gSerenaPath), point pathPoint, with the controls locked; after its
 * last point (one earlier during a demo, which then sets gDemoEnded) gives control back. */
#ifdef NON_MATCHING
/* NON_MATCHING: float registers of dx/dz and the order of the camera call arguments. */
void Serena_WalkPath(Object *obj) {
    f32 dx;
    f32 dz;
    s32 demo;
    s32 skip;

    Obj_SavePos(obj);
    dx = obj->worldPos[0] - gSerenaPath[obj->vars.serena.path].pts[obj->vars.serena.pathPoint].x;
    dz = obj->worldPos[2] - gSerenaPath[obj->vars.serena.path].pts[obj->vars.serena.pathPoint].z;
    if (sqrtf(dx * dx + dz * dz) < 100.0f) {
        obj->vars.serena.pathPoint++;
        demo = gDemoPlaying;
        skip = demo != 0;
        if (obj->vars.serena.pathPoint >= gSerenaPath[obj->vars.serena.path].count - skip) {
            if (demo != 0) {
                gDemoEnded = 1;
            } else {
                obj->update = Serena_Update;
                gSectorCamera = NULL;
                obj->vars.serena.pathPoint = 0;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 0);
            }
            return;
        }
    }
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
    ModelActor_SwitchAnim(obj, 0x61, 0x290);
    ModelActor_AnimLoop(obj);
    Obj_SetForwardSpeed(obj, 0x616);
    Obj_ApplyVelocityDt(obj);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
    if (gFloorObject != NULL) {
        Serena_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Serena_Footsteps(obj, gFootstepSfx, 0);
    }
}
#else
INCLUDE_ASM("src/game/player/serena", Serena_WalkPath);
#endif

/* Scripted walk paths of areas 0x14 and 0x3D. */
static const Vec3f D_80006764[1] = {
    { 2841.0f, 0.0f, 34.0f },
};
static const Vec3f D_80006770[11] = {
    { -11895.0f, 0.0f, 41431.0f },
    { -9945.0f, 0.0f, 42026.0f },
    { -7665.0f, 0.0f, 43946.0f },
    { -6590.0f, 0.0f, 46236.0f },
    { -5550.0f, 0.0f, 50116.0f },
    { -3250.0f, 0.0f, 54101.0f },
    { -200.0f, 0.0f, 57096.0f },
    { 2515.0f, 0.0f, 58976.0f },
    { 2775.0f, 0.0f, 60891.0f },
    { 2790.0f, 0.0f, 63236.0f },
    { 1975.0f, 0.0f, 67196.0f },
};

/* Sets up the area's scripted walk path; in area 0x3D the character starts walking it. */
void Serena_InitPath(Object *obj) {
    switch (gCurrentArea) {
        case 0x14:
            gSerenaPath[0].count = 1;
            gSerenaPath[0].pts[0] = D_80006764[0];
            break;
        case 0x3D:
            gSerenaPath[0].count = 11;
            gSerenaPath[0].pts[0] = D_80006770[0];
            gSerenaPath[0].pts[1] = D_80006770[1];
            gSerenaPath[0].pts[2] = D_80006770[2];
            gSerenaPath[0].pts[3] = D_80006770[3];
            gSerenaPath[0].pts[4] = D_80006770[4];
            gSerenaPath[0].pts[5] = D_80006770[5];
            gSerenaPath[0].pts[6] = D_80006770[6];
            gSerenaPath[0].pts[7] = D_80006770[7];
            gSerenaPath[0].pts[8] = D_80006770[8];
            gSerenaPath[0].pts[9] = D_80006770[9];
            gSerenaPath[0].pts[10] = D_80006770[10];
            obj->vars.serena.path = 0;
            obj->vars.serena.pathPoint = 0;
            obj->update = Serena_WalkPath;
            break;
    }
}

/* First-person aim: among objects of types lo..hi-1 in view of `viewer`, projects the corners
 * of each one's two aim boxes (gAimBoxes: head, body) to the screen and picks the nearest box
 * that covers the screen centre into gAimTarget; returns its object or NULL. The depth sum is
 * not reset per box. */
#ifdef NON_MATCHING
/* NON_MATCHING: the aim pointer is built in $v0 and copied to $s7; record store scheduling. */
Object *Player_FindAimTarget(Object *viewer, s32 lo, s32 hi) {
    AimTarget *aim = &gAimTarget;
    Object *obj = NULL;
    f32 bestDepth = 32000.0f;
    s32 bestDist = 0xFFFF;
    f32 unused[6];
    f32 v[3];
    f32 p[3];
    f32 m[4][4];
    f32 depth;
    f32 scale;
    s32 box;
    s32 corner;
    s32 x;
    s32 y;
    s32 minX;
    s32 minY;
    s32 maxX;
    s32 maxY;
    s32 dist;

    aim->obj = NULL;
    while ((obj = Obj_FindTypeRange(lo, hi, obj, 0)) != NULL) {
        if (!Obj_InView(viewer, obj, 0x100, 1)) {
            continue;
        }
        mtxf_rotate_y(m, (obj->rotY & 0xFFFF) * 3.1415927f / 32768.0f);
        for (box = 0; box < 2; box++) {
            minX = minY = 10000;
            maxX = maxY = -10000;
            for (corner = 0; corner < 8; corner++) {
                v[0] = gAimBoxes[obj->type - 0xF][box][corner][0] * m[0][0] +
                       gAimBoxes[obj->type - 0xF][box][corner][1] * m[1][0] +
                       gAimBoxes[obj->type - 0xF][box][corner][2] * m[2][0];
                v[1] = gAimBoxes[obj->type - 0xF][box][corner][0] * m[0][1] +
                       gAimBoxes[obj->type - 0xF][box][corner][1] * m[1][1] +
                       gAimBoxes[obj->type - 0xF][box][corner][2] * m[2][1];
                v[2] = gAimBoxes[obj->type - 0xF][box][corner][0] * m[0][2] +
                       gAimBoxes[obj->type - 0xF][box][corner][1] * m[1][2] +
                       gAimBoxes[obj->type - 0xF][box][corner][2] * m[2][2];
                v[0] += obj->worldPos[0] - gCamera->worldPos[0];
                v[1] += obj->worldPos[1] - gCamera->worldPos[1];
                v[2] += obj->worldPos[2] - gCamera->worldPos[2];
                Mtx3_MulVec(p, gViewRot, v);
                scale = D_800BCCF0 / p[2];
                x = p[0] * scale + 160.0f;
                y = 120.0f - p[1] * scale;
                if (x < minX) {
                    minX = x;
                }
                if (maxX < x) {
                    maxX = x;
                }
                if (y < minY) {
                    minY = y;
                }
                if (maxY < y) {
                    maxY = y;
                }
                depth += p[2];
            }
            depth = fabsf(depth / 8.0f);
            if (minX < 160 && maxX > 160 && minY < 120 && maxY > 120) {
                dist = Obj_Distance(obj, viewer, 0, 1);
                if (dist < bestDist && depth <= bestDepth) {
                    bestDist = dist;
                    aim->obj = obj;
                    bestDepth = depth;
                    aim->box = box;
                    aim->unk_0C = 0;
                    aim->x0 = minX;
                    aim->y0 = minY;
                    aim->x1 = maxX;
                    aim->y1 = maxY;
                    aim->dist = bestDist;
                }
            }
        }
    }
    return aim->obj;
}
#else
INCLUDE_ASM("src/game/player/serena", Player_FindAimTarget);
#endif

/* Footsteps: `surface` is the floor's sound (-1: gFootstepSfx); five surfaces have their own
 * step sounds (others for the run, animation 0x61). Plays the step at the first step frame of
 * the walk/run animations and the next sound at the second; the swim animations 0x70/0x71 play
 * a random splash of bank 2. D_800B7808/D_800B780C: first/second step played. */
void Serena_Footsteps(Object *obj, s32 surface, s32 bank) {
    s32 sfx = surface;
    f32 step1;
    f32 step2;

    if (sfx == -1) {
        sfx = gFootstepSfx;
    }
    switch (sfx) {
        case 0x3D:
            if (obj->anim == 0x61) {
                sfx = 0x52;
            } else {
                sfx = 0x67;
            }
            break;
        case 0x41:
            if (obj->anim == 0x61) {
                sfx = 0x54;
            } else {
                sfx = 0x69;
            }
            break;
        case 0x47:
            if (obj->anim == 0x61) {
                sfx = 0x56;
            } else {
                sfx = 0x6B;
            }
            break;
        case 0x4B:
            if (obj->anim == 0x61) {
                sfx = 0x58;
            } else {
                sfx = 0x6D;
            }
            break;
        case 0x8B:
            if (obj->anim == 0x61) {
                sfx = 0x59;
            } else {
                sfx = 0x6F;
            }
            break;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case 0x60:
            step1 = 26.0f;
            step2 = 56.0f;
            break;
        case 0x61:
            step1 = 8.0f;
            step2 = 28.0f;
            break;
        case 0x63:
        case 0x64:
        case 0x65:
        case 0x66:
            step1 = 2.0f;
            step2 = 32.0f;
            break;
        case 0x71:
            bank = 2;
            sfx = guRandom() % 2 + 0x21;
            step2 = 21.0f;
            break;
        case 0x70:
            bank = 2;
            sfx = guRandom() % 2 + 0x1E;
            step1 = 3.0f;
            step2 = 24.0f;
            break;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && obj->animTime < step2 && D_800B7808 == 0) {
            D_800B7808 = 1;
            D_800B780C = 0;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && D_800B780C == 0) {
            D_800B780C = 1;
            D_800B7808 = 0;
            if (sfx == 0x58) {
                Audio_PlaySfxAt(0x58, bank, 5000.0f, obj->worldPos, 0);
            } else {
                Audio_PlaySfxAt(sfx + 1, bank, 5000.0f, obj->worldPos, 0);
            }
        }
    } else {
        if (obj->animTime >= step1 && obj->animTime < step2 && D_800B7808 == 0) {
            D_800B7808 = 1;
            D_800B780C = 0;
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && D_800B780C == 0) {
            D_800B7808 = 0;
            D_800B780C = 1;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
    }
}
