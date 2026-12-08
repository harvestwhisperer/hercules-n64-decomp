#include "common.h"
#include "ultra64.h"
#include "types/actor.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static WalkPath sIolausPaths[3]; /* scripted walk paths */
static s32 D_80152090[53];

#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/gfx/camera.h"
#include "src/game/world/collision.h"
#include "src/game/core/cont.h"
#include "src/game/actors/cyclops.h"
#include "src/game/ui/dialog.h"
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
#include "src/game/core/rumble.h"
#include "src/game/core/string.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/actors/wolf.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/actors/witch.h"
#include "src/game/player/iolaus.h"
#include "types/actor.h"
#include "types/geometry.h"
#include "types/math.h"

/* Iolaus (model slots 3 and 4): the player character of player types 3 and 4 and his idle form
 * when another character is played. */

/* Owned by other objects */
extern Object *gReadableObject;          /* readable object in front of the player */
extern Object *gIolausWallObject;          /* wall object touched this frame */
extern char gDialogNameBuf[];           /* dialog name buffer */
extern u16 gZPressFrame;
extern u16 gZPrevPressFrame;
extern s32 gStickIdleFrames;
extern Object *gScrollWallObject;
extern Object *gLastFloorObject;
extern s32 gZLatch;
extern s32 gZHeldFrames;              /* frames Z has been held */
extern s32 gZPressed;              /* Z pressed this frame */
extern s32 gBHeldFrames;              /* frames B has been held */
extern s32 gDemoEnded;
extern s32 gSectorWeather;
extern s32 gIolausStaffMtx;              /* matrix of exported model node 28: the trails' anchor */
extern s32 gClimbAnimSpeed;
extern s32 gLiftAnim;
extern s32 gLiftAnimTimer;
extern s32 gStickAngle;              /* stick angle */
extern s32 gStickWorldAngle;              /* stick angle in the world */
extern s32 gClimbStepDone;
extern s32 gJumpRequest;              /* jump requested */
extern s32 gBPressed;

/* dialog of the idle form's trigger, per area */
static char *gIolausDialogs[65] = {
    "DLIOLAS_NOVINES", "DLIOLAS_VINES", "DLIOLAS_NOVINES", "DLIOLAS_NOVINES", "DLIOLAS_NOVINES",
    "DLIOLAS_NOVINES", "DLIOLAS_NOVINES", "DLIOLAS_THRACE", NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL,
};
static s32 sIolausStepAPlayed = 0; /* footsteps: first step played */
static s32 sIolausStepBPlayed = 0; /* footsteps: second step played */

/* Destroys the three objects attached to `obj` (trailBase, trailTip, trailFull). */
void Iolaus_DestroyTrails(Object *obj) {
    Object *child;

    child = obj->vars.iolaus.trailBase;
    if (child != NULL) {
        child->destroy(child);
    }
    child = obj->vars.iolaus.trailTip;
    if (child != NULL) {
        child->destroy(child);
    }
    child = obj->vars.iolaus.trailFull;
    if (child != NULL) {
        child->destroy(child);
    }
}

/* Destroy handler: the attached objects, then the model actor. */
void Iolaus_Destroy(Object *obj) {
    Iolaus_DestroyTrails(obj);
    ModelActor_Destroy(obj);
}

/* Loads the player form's animations, then the model of `type` (3 or 4) and the animations
 * shared by both forms. */
void Iolaus_LoadPlayer(s32 type) {
    SetAllocTag(7);
    Resource_LoadSka(ANIM_IOLAUS_DEATH, SKA_UNK_1267, 0);
    Resource_LoadSka(ANIM_IOLAUS_FALL, SKA_UNK_1268, 0);
    Resource_LoadSka(ANIM_IOLAUS_KNOCKDOWN_1, SKA_UNK_1270, 0);
    Resource_LoadSka(ANIM_IOLAUS_KNOCKDOWN_2, SKA_UNK_1269, 0);
    Resource_LoadSka(ANIM_IOLAUS_STAGGER, SKA_UNK_1275, 0);
    Resource_LoadSka(ANIM_IOLAUS_JOG, SKA_UNK_1285, 0);
    Resource_LoadSka(ANIM_IOLAUS_JUMP, SKA_UNK_1286, 0);
    Resource_LoadSka(ANIM_IOLAUS_LAND, SKA_UNK_1288, 0);
    Resource_LoadSka(ANIM_IOLAUS_RUN, SKA_UNK_1454, 0);
    Resource_LoadSka(ANIM_IOLAUS_WALK, SKA_UNK_1459, 0);
    Resource_LoadSka(ANIM_IOLAUS_VINE_HOLD, SKA_UNK_1265, 0);
    Resource_LoadSka(ANIM_IOLAUS_VINE_UP, SKA_UNK_1266, 0);
    Resource_LoadSka(ANIM_IOLAUS_VINE_DOWN, SKA_UNK_1264, 0);
    Resource_LoadSka(ANIM_IOLAUS_VINE_OVER, SKA_UNK_1287, 0);
    Resource_LoadSka(ANIM_IOLAUS_GETUP_1, SKA_UNK_1276, 0);
    Resource_LoadSka(ANIM_IOLAUS_GETUP_2, SKA_UNK_1277, 0);
    Resource_LoadSka(ANIM_IOLAUS_COMBO_1, SKA_UNK_1278, 0);
    Resource_LoadSka(ANIM_IOLAUS_COMBO_2, SKA_UNK_1279, 0);
    Resource_LoadSka(ANIM_IOLAUS_COMBO_3, SKA_UNK_1280, 0);
    Resource_LoadSka(ANIM_IOLAUS_COMBO_4, SKA_UNK_1282, 0);
    Resource_LoadSka(ANIM_IOLAUS_SPIN_ATTACK, SKA_UNK_1283, 0);
    Resource_LoadSka(ANIM_IOLAUS_JUMP_ATTACK, SKA_UNK_1281, 0);
    Resource_LoadSka(ANIM_IOLAUS_GUARD_START, SKA_UNK_1254, 0);
    Resource_LoadSka(ANIM_IOLAUS_GUARD, SKA_UNK_1256, 0);
    Resource_LoadSka(ANIM_IOLAUS_DODGE_BACK, SKA_UNK_1255, 0);
    Resource_LoadSka(ANIM_IOLAUS_DODGE_SIDE_1, SKA_UNK_1257, 0);
    Resource_LoadSka(ANIM_IOLAUS_DODGE_SIDE_2, SKA_UNK_1258, 0);
    Resource_LoadSka(ANIM_IOLAUS_SWIM, SKA_UNK_1456, 0);
    Resource_LoadSka(ANIM_IOLAUS_SWIM_IDLE, SKA_UNK_1458, 0);
    Resource_LoadSka(ANIM_IOLAUS_DASH_ATTACK, SKA_UNK_1453, 0);
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    if (type == MSLOT_IOLAUS_1) {
        Resource_LoadModel(MSLOT_IOLAUS_1, MODEL_IOLAUS_1);
    } else {
        Resource_LoadModel(MSLOT_IOLAUS_2, MODEL_IOLAUS_2);
    }
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_IOLAUS_IDLE, SKA_UNK_1284, 0);
    Resource_LoadSka(ANIM_IOLAUS_NPC_IDLE, SKA_UNK_1455, 0);
    Resource_LoadSka(ANIM_UNK_126, SKA_UNK_1457, 0);
}

/* Loads the model of `type` (3 or 4) and the three animations shared by both forms. */
void Iolaus_LoadModel(s32 type) {
    SetAllocTag(1);
    Model_SetRgba16Repeat(0);
    if (type == MSLOT_IOLAUS_1) {
        Resource_LoadModel(MSLOT_IOLAUS_1, MODEL_IOLAUS_1);
    } else {
        Resource_LoadModel(MSLOT_IOLAUS_2, MODEL_IOLAUS_2);
    }
    Model_SetRgba16Repeat(1);
    Resource_LoadSka(ANIM_IOLAUS_IDLE, SKA_UNK_1284, 0);
    Resource_LoadSka(ANIM_IOLAUS_NPC_IDLE, SKA_UNK_1455, 0);
    Resource_LoadSka(ANIM_UNK_126, SKA_UNK_1457, 0);
}

/* Creates the idle form in model slot `slot` at (x, y, z), with the area's dialog trigger. */
Object *Iolaus_CreateNpc(s32 slot, s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(slot, x, y, z);

    gModelSlotObj[slot] = obj;
    gDialogCamTargets[1] = obj;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->anim = -1;
    obj->update = Iolaus_NpcUpdate;
    obj->type = OBJ_TYPE_IOLAUS_NPC;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    if (gCurrentArea == AREA_CAVE) {
        if (gDialogVars.cyclopsState == 3) {
            obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, "DLIOLAS_VINES", NULL);
        } else {
            obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, "DLIOLAS_NOVINES", NULL);
        }
    } else {
        obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, gIolausDialogs[gCurrentArea], NULL);
    }
    obj->vars.iolausNpc.range = 300;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
    return obj;
}

/* Turns `obj` (created elsewhere in model slot obj->vid) into the idle form at (x, y, z). */
Object *Iolaus_InitNpc(Object *obj, s32 x, s32 y, s32 z) {
    Iolaus_DestroyTrails(obj);
    obj->vars.iolaus.trailBase = NULL;
    obj->vars.iolaus.trailTip = NULL;
    obj->vars.iolaus.trailFull = NULL;
    obj->destroy = ModelActor_Destroy;
    gModelSlotObj[obj->vid] = obj;
    gDialogCamTargets[1] = obj;
    obj->draw = ModelActor_Draw;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->update = Iolaus_NpcUpdate;
    obj->type = OBJ_TYPE_IOLAUS_NPC;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    if (gCurrentArea == AREA_CAVE) {
        if (gDialogVars.cyclopsState == 3) {
            obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, "DLIOLAS_VINES", NULL);
        } else {
            obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, "DLIOLAS_NOVINES", NULL);
        }
    } else {
        obj->vars.iolausNpc.trigger = Trigger_Add(obj, 6, 1, 400, 1, gIolausDialogs[gCurrentArea], NULL);
    }
    obj->vars.iolausNpc.range = 300;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
    return obj;
}

/* Idle form, per frame, unless culled by distance (Actor_OutOfRange, range 3000): lands once on the
 * floor, faces the player and plays animation 0x92 unless a dialog animates it. */
void Iolaus_NpcUpdate(Object *obj) {
    f32 vy;

    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 3000) == 0) {
        Obj_SavePos(obj);
        if (obj->vars.iolausNpc.landed == 0) {
            vy = obj->vel[1] - gDeltaTime * 11500.0f;
            gFloorY = obj->floorY;
            obj->vel[1] = vy;
            obj->worldPos[1] += vy * gDeltaTime;
            Obj_MoveAndLand(obj, 1);
            obj->vars.iolausNpc.landed = 1;
            obj->floorY = gFloorY;
            obj->worldPos[1] = gFloorY;
        }
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, ANIM_IOLAUS_NPC_IDLE, 256);
        }
    }
}

/* Creates the player form in model slot `slot` (object type 0xD, update Iolaus_Update) with
 * three trail effects along the staff (model node gIolausStaffMtx). */
Object *Iolaus_Create(s32 slot) {
    f32 start[3];
    f32 end[3];
    u8 color[4];
    Object *obj = ModelActor_Create(slot, 0, 1551, 0);

    obj->destroy = Iolaus_Destroy;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    gModelSlotObj[slot] = obj;
    gDialogCamTargets[1] = obj;
    obj->priority = 1;
    obj->anim = -1;
    obj->update = Iolaus_Update;
    obj->type = OBJ_TYPE_PLAYER;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->vars.iolaus.attackerSlots = 2;
    gClimbAnimSpeed = 305;
    obj->vars.iolaus.magicMode = 0;
    obj->vars.iolaus.groundState = 0;
    obj->vars.iolaus.actionState = 0;
    obj->vars.iolaus.attackChoice = 0;
    obj->vars.iolaus.comboBlocked = 0;
    obj->vars.iolaus.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.iolaus.knockedDown = 0;
    obj->vars.iolaus.guarding = 0;
    obj->vars.iolaus.lockTarget = NULL;
    obj->vars.iolaus.sector = -1;
    gLiftAnim = -1;
    gLiftAnimTimer = 0;
    gZPressed = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
    color[0] = 200;
    color[1] = 200;
    color[2] = 200;
    color[3] = 96;
    start[0] = 0.0f;
    start[1] = 1.0f;
    start[2] = 0.0f;
    end[0] = 0.0f;
    end[1] = 2500.0f;
    end[2] = 0.0f;
    obj->vars.iolaus.trailBase = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailBase->priority = 8;
    end[0] = 0.0f;
    end[2] = 0.0f;
    end[1] = 5000.0f;
    obj->vars.iolaus.trailFull = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailFull->priority = 8;
    start[0] = 0.0f;
    start[1] = 2500.0f;
    start[2] = 0.0f;
    obj->vars.iolaus.trailTip = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailTip->priority = 8;
    Iolaus_InitPath(obj);
    return obj;
}

/* Turns `obj` (created elsewhere in model slot obj->vid) into the player form. */
Object *Iolaus_Init(Object *obj) {
    f32 start[3];
    f32 end[3];
    u8 color[4];

    obj->draw = ModelActor_Draw;
    obj->destroy = Iolaus_Destroy;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    gClimbAnimSpeed = 305;
    gLiftAnim = -1;
    gLiftAnimTimer = 0;
    gZPressed = 0;
    gModelSlotObj[obj->vid] = obj;
    gDialogCamTargets[1] = obj;
    obj->update = Iolaus_Update;
    obj->type = OBJ_TYPE_PLAYER;
    obj->alpha = 0xFF;
    obj->maxHealth = 1500;
    obj->health = 1500;
    obj->vars.iolaus.attackerSlots = 2;
    obj->priority = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->vars.iolaus.magicMode = 0;
    obj->vars.iolaus.groundState = 0;
    obj->vars.iolaus.actionState = 0;
    obj->vars.iolaus.attackChoice = 0;
    obj->vars.iolaus.comboBlocked = 0;
    obj->vars.iolaus.interactIcon = -1;
    obj->floorY = 0.0f;
    obj->vars.iolaus.knockedDown = 0;
    obj->vars.iolaus.guarding = 0;
    obj->vars.iolaus.lockTarget = NULL;
    obj->vars.iolaus.sector = -1;
    obj->radius = 100.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
    color[0] = 200;
    color[1] = 200;
    color[2] = 200;
    color[3] = 96;
    start[0] = 0.0f;
    start[1] = 1.0f;
    start[2] = 0.0f;
    end[0] = 0.0f;
    end[1] = 2500.0f;
    end[2] = 0.0f;
    obj->vars.iolaus.trailBase = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailBase->priority = 8;
    end[0] = 0.0f;
    end[2] = 0.0f;
    end[1] = 5000.0f;
    obj->vars.iolaus.trailFull = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailFull->priority = 8;
    start[0] = 0.0f;
    start[1] = 2500.0f;
    start[2] = 0.0f;
    obj->vars.iolaus.trailTip = TrailEffect_Create(&gIolausStaffMtx, start, end, color, 4);
    obj->vars.iolaus.trailTip->priority = 8;
    Iolaus_InitPath(obj);
    return obj;
}

/* Player death (update after health reaches 0): death animation (0x74 when Obj_CanMoveForward, else
 * 0x77), falls to the floor, then fades out sound, music and the model; at the end frees the
 * character's resources, the staff trails and calls GameOver_Update. */
void Iolaus_Die(Object *obj) {
    s32 done;
    f32 vy;
    f32 y;
    f32 floor;

    if (obj->update != Iolaus_Die) {
        Camera_SetMode(gCamera, 12, 0);
        obj->update = Iolaus_Die;
        if (Obj_CanMoveForward(obj)) {
            ModelActor_RestartAnim(obj, ANIM_IOLAUS_DEATH, 128);
        } else {
            ModelActor_SetAnim(obj, ANIM_IOLAUS_KNOCKDOWN_2, 256);
        }
        obj->vars.iolaus.actionState = 7;
    }
    done = ModelActor_AnimOnce(obj);
    vy = obj->vel[1] - gDeltaTime * 11500.0f;
    y = obj->worldPos[1] + vy * gDeltaTime;
    floor = obj->floorY;
    obj->vel[1] = vy;
    obj->worldPos[1] = y;
    if (y < floor) {
        obj->worldPos[1] = floor;
        obj->vel[1] = 0.0f;
    }
    if (done || obj->animTime > 80.0f) {
        Audio_SetSfxFade(-(gSfxVolumeMax / 23));
        Audio_SetMusicFade(-(gMusicVolumeMax / 23));
        obj->priority = 8;
        obj->alpha -= 6;
    }
    Obj_SavePos(obj);
    if (obj->alpha < 2) {
        obj->alpha = 0;
        Resource_FreeTag(7);
        DelayLoop();
        obj->draw = Obj_NoOp;
        obj->vars.iolaus.trailBase->destroy(obj->vars.iolaus.trailBase);
        obj->vars.iolaus.trailTip->destroy(obj->vars.iolaus.trailTip);
        obj->vars.iolaus.trailFull->destroy(obj->vars.iolaus.trailFull);
        GameOver_Update(obj);
    }
}

/* Movement driven by the current animation and its frame (animTime): the staff combo (0x85-0x88)
 * steps forward and turns toward the stick, 0x88 hops (outside areas 0x18-0x2B and 0x37-0x3B);
 * 0x82 climbs up a ledge; 0x7F-0x81 climb vines (move.climb.height) up or down with the stick;
 * 0x8E-0x90 dodge backward, left or right. Other animations stop the horizontal motion. */
void Iolaus_AnimMove(Object *obj) {
    s32 angle;

    if (D_801460C8 == 0 && (obj->anim < ANIM_IOLAUS_SPIN_ATTACK ? obj->anim >= ANIM_IOLAUS_COMBO_1 : FALSE) &&
        obj->vars.iolaus.stickSpeed >= 6) {
        if (obj->vars.iolaus.stickSpeed >= 31) {
            obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 3);
        } else {
            obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 5);
        }
    }
    switch (obj->anim) {
        case ANIM_IOLAUS_COMBO_4:
            if (!(obj->animTime < 144.0f) && obj->animTime < 186.0f) {
                Obj_SetForwardSpeed(obj, 525);
                if (!(obj->animTime < 160.0f) && obj->animTime < 174.0f &&
                    !IN_RANGE(gCurrentArea, AREA_ROOM1, AREA_ROOM20 + 1) && !IN_RANGE(gCurrentArea, AREA_ROOM21, AREA_ROOM25 + 1)) {
                    obj->vel[1] = 950.0f;
                }
            }
        case ANIM_IOLAUS_COMBO_3:
            if (!(obj->animTime < 76.0f) && obj->animTime < 96.0f) {
                Obj_SetForwardSpeed(obj, 275);
            }
        case ANIM_IOLAUS_COMBO_2:
            if (!(obj->animTime < 44.0f) && obj->animTime < 58.0f) {
                Obj_SetForwardSpeed(obj, 150);
            }
        case ANIM_IOLAUS_COMBO_1:
            if (!(obj->animTime < 0.0f) && obj->animTime < 10.0f) {
                Obj_SetForwardSpeed(obj, 175);
            }
            break;
        case ANIM_IOLAUS_VINE_OVER:
            if (!(obj->animTime < 26.0f) && obj->animTime < 45.0f) {
                obj->worldPos[1] += gDeltaTime * 405.0f;
            } else if (obj->animTime < 96.0f) {
                obj->worldPos[1] += gDeltaTime * 208.0f;
                Obj_SetForwardSpeed(obj, 25);
            } else if (obj->animTime > 106.0f) {
                Obj_SetForwardSpeed(obj, 275);
            }
            break;
        case ANIM_IOLAUS_VINE_HOLD:
        case ANIM_IOLAUS_VINE_UP:
        case ANIM_IOLAUS_VINE_DOWN:
            if (gClimbStepDone == 0) {
                if (obj->anim == ANIM_IOLAUS_VINE_UP) {
                    gClimbAnimSpeed = 305;
                    obj->vars.iolaus.move.climb.height += gDeltaTime * 128.0f;
                    obj->worldPos[1] += gDeltaTime * 128.0f;
                    break;
                }
                if (obj->anim == ANIM_IOLAUS_VINE_DOWN) {
                    gClimbAnimSpeed = 305;
                    obj->vars.iolaus.move.climb.height -= gDeltaTime * 128.0f;
                    obj->worldPos[1] -= gDeltaTime * 128.0f;
                    break;
                }
            }
            if (obj->vars.iolaus.stickSpeed >= 6) {
                if (gClimbStepDone == 1) {
                    angle = WrapAngleS16(gStickAngle + gCamera->rotY - gPlayer->rotY);
                    angle = ABS(angle);
                    if (angle < 0x2000) {
                        obj->vars.iolaus.move.climb.height += gDeltaTime * 128.0f;
                        obj->worldPos[1] += gDeltaTime * 128.0f;
                        ModelActor_RestartAnim(obj, ANIM_IOLAUS_VINE_UP, gClimbAnimSpeed);
                    } else if (angle > 0x6000) {
                        obj->vars.iolaus.move.climb.height -= gDeltaTime * 128.0f;
                        obj->worldPos[1] -= gDeltaTime * 128.0f;
                        ModelActor_RestartAnim(obj, ANIM_IOLAUS_VINE_DOWN, gClimbAnimSpeed);
                    }
                    gClimbStepDone = 0;
                }
            } else {
                gClimbAnimSpeed = 314;
                ModelActor_SetAnim(obj, ANIM_IOLAUS_VINE_HOLD, 314);
            }
            break;
        case ANIM_IOLAUS_DODGE_BACK:
            if (!(obj->animTime < 9.0f) && obj->animTime < 24.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(1080, WrapAngleS16(obj->rotY + 0x8000));
                obj->vel[2] = MulCos(1080, WrapAngleS16(obj->rotY + 0x8000));
            }
            break;
        case ANIM_IOLAUS_DODGE_SIDE_1:
            if (obj->animTime < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(1080, WrapAngleS16(obj->rotY - 0x4000));
                obj->vel[2] = MulCos(1080, WrapAngleS16(obj->rotY - 0x4000));
            } else if (obj->animTime < 20.0f) {
                obj->vel[1] = 237.0f;
                obj->vel[0] = MulSin(600, WrapAngleS16(obj->rotY - 0x4000));
                obj->vel[2] = MulCos(600, WrapAngleS16(obj->rotY - 0x4000));
            }
            break;
        case ANIM_IOLAUS_DODGE_SIDE_2:
            if (obj->animTime < 14.0f) {
                obj->vel[1] = 475.0f;
                obj->vel[0] = MulSin(1080, WrapAngleS16(obj->rotY + 0x4000));
                obj->vel[2] = MulCos(1080, WrapAngleS16(obj->rotY + 0x4000));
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

/* Continues the staff combo: in action state 2, 4 or 6 (an attack that accepts the next one)
 * blends into the next attack (0x86, 0x87, 0x88) and turns toward the nearest enemy (types
 * 0xE-0x1F within 1400) when D_801460C8 is set. Returns whether an attack followed. */
s32 Iolaus_ComboNext(Object *obj) {
    Object *target;

    if (obj->vars.iolaus.actionState == 2) {
        ModelActor_SetAnimAt(obj, ANIM_IOLAUS_COMBO_2, 720, obj->animTime, 0);
        obj->vars.iolaus.actionState = 3;
        if (D_801460C8 != 0) {
            target = Obj_FindNearestInCone(obj, 14, 31, 1400, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return TRUE;
    } else if (obj->vars.iolaus.actionState == 4) {
        ModelActor_SetAnimAt(obj, ANIM_IOLAUS_COMBO_3, 720, obj->animTime, 0);
        obj->vars.iolaus.actionState = 5;
        if (D_801460C8 != 0) {
            target = Obj_FindNearestInCone(obj, 14, 31, 1400, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return TRUE;
    } else if (obj->vars.iolaus.actionState == 6) {
        ModelActor_SetAnimAt(obj, ANIM_IOLAUS_COMBO_4, 720, obj->animTime, 0);
        obj->vars.iolaus.actionState = 7;
        if (D_801460C8 != 0) {
            target = Obj_FindNearestInCone(obj, 14, 31, 1400, 0x6000, 0);
            if (target != NULL) {
                Obj_TurnToward(obj, target, 1);
            }
        }
        return TRUE;
    }
    return FALSE;
}

/* Attack input on the ground (groundState 0 or -3): C-left starts the spin attack 0x89; with
 * gAPressed set, moving into an enemy (types 0xE-0x25 within 800) that Player_ChooseAttack marks
 * (attackChoice 2) starts the attack 0x93; with gBPressed set, B either starts the 130-health special
 * 0x8A (during a jump) or the first attack 0x85 of the combo. Returns whether the player is busy
 * (an attack started, or not on the ground and not jumping). */
s32 Iolaus_Attack(Object *obj) {
    Object *target;

    if (obj->vars.iolaus.groundState == 0 || obj->vars.iolaus.groundState == -3) {
        if ((gContPressed[CONTROLLER_1] & L_CBUTTONS) && obj->anim != ANIM_IOLAUS_SPIN_ATTACK) {
            Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
            ModelActor_StartAnim(obj, ANIM_IOLAUS_SPIN_ATTACK, 384);
            obj->vars.iolaus.actionState = 7;
            return TRUE;
        }
        if (gAPressed != 0 && obj->vars.iolaus.stickSpeed >= 6 && obj->vars.iolaus.actionState == 0) {
            target = Obj_FindNearestInCone(obj, 14, 37, 800, 0x7000, 0);
            if (target != NULL && target->vars.actor.downTimer > 0 && target->vars.actor.hold.h[1] == 0 &&
                target->draw != Obj_NoOp) {
                Player_ChooseAttack(obj, target);
                if (obj->vars.iolaus.attackChoice == 2) {
                    ModelActor_SetAnim(obj, ANIM_IOLAUS_DASH_ATTACK, 384);
                    obj->vars.iolaus.actionState = 7;
                    Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
                    return TRUE;
                }
            }
        }
        if (gBPressed != 0 && (gContHeld[CONTROLLER_1] & B_BUTTON)) {
            if (obj->vars.iolaus.attackChoice == 0 && gJumpRequest != 0 && obj->health >= 131) {
                Obj_TakeDamage(NULL, obj, 130);
                ModelActor_StartAnim(obj, ANIM_IOLAUS_JUMP_ATTACK, 720);
                obj->vars.iolaus.actionState = 7;
                gPlayerInvulnTimer = 15;
                gPlayerInvulnBlink = 0;
                return TRUE;
            }
            if (obj->vars.iolaus.actionState == 0) {
                Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
                if (D_801460C8 != 0) {
                    target = Obj_FindNearestInCone(obj, 14, 37, 800, 0x7000, 0);
                    if (target != NULL) {
                        Obj_TurnToward(obj, target, 1);
                    }
                }
                ModelActor_StartAnim(obj, ANIM_IOLAUS_COMBO_1, 720);
                obj->vars.iolaus.actionState = 1;
                obj->vars.iolaus.comboBlocked = 0;
                obj->vars.iolaus.trailBase->vars.trail.command = -40;
                return TRUE;
            }
        }
        return FALSE;
    }
    if (obj->vars.iolaus.groundState == 1) {
        return FALSE;
    }
    /* other ground states return no value ($v0 keeps the 1 of the test above, as in the ROM) */
}

/* Actions from the controls: C-down (not jumping or swimming) guards (0x8D) or, with the stick
 * pushed, dodges back/left/right (0x8E-0x90); then attacks (Iolaus_Attack); A in front of a vine
 * (type 0x22) grabs it and starts climbing, A at a type 0x23 object uses it (0x93); every 8th frame
 * marks the nearest enemy for the lock-on, and plays the movement animation for the stick (idle
 * 0x73, walk 0x7D, jog 0x79, run 0x7C). `animDone`: the jump animation 0x75 restarts while
 * airborne. Declared int but returns nothing (as the ROM's register use shows). */
s32 Iolaus_Actions(Object *obj, s32 animDone) {
    s32 angle;
    Object *target;
    Object *found;

    Player_ChooseAttack(obj, NULL);
    if ((gContHeld[CONTROLLER_1] & D_CBUTTONS) && obj->vars.iolaus.groundState != -2 && obj->vars.iolaus.groundState != 1) {
        obj->vars.iolaus.guarding = 1;
        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
        if (obj->vars.iolaus.stickSpeed >= 26 && gCamera->unk_28 != 3) {
            angle = WrapAngleS16(gStickWorldAngle - gPlayer->rotY);
            obj->vars.iolaus.actionState = 9;
            if (ABS(angle) > 0x6000) {
                ModelActor_RestartAnim(obj, ANIM_IOLAUS_DODGE_BACK, 384);
            } else if (angle < -0x2000) {
                ModelActor_RestartAnim(obj, ANIM_IOLAUS_DODGE_SIDE_1, 384);
            } else if (angle > 0x2000) {
                ModelActor_RestartAnim(obj, ANIM_IOLAUS_DODGE_SIDE_2, 384);
            } else {
                ModelActor_SetAnim(obj, ANIM_IOLAUS_GUARD, 384);
                obj->vars.iolaus.actionState = 0;
            }
            if (!(guRandom() & 1) && obj->anim != ANIM_IOLAUS_GUARD) {
                Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
            }
        } else if (IN_RANGE(obj->anim, ANIM_IOLAUS_DODGE_BACK, ANIM_IOLAUS_GUARD + 1)) {
            ModelActor_SetAnim(obj, ANIM_IOLAUS_GUARD, 384);
            obj->vars.iolaus.actionState = 0;
        } else {
            ModelActor_StartAnim(obj, ANIM_IOLAUS_GUARD_START, 384);
            obj->vars.iolaus.actionState = 7;
        }
        return;
    }
    obj->vars.iolaus.guarding = 0;
    if (Iolaus_Attack(obj)) {
        gHitEffect = 0;
        return;
    }
    if (obj->vars.iolaus.groundState == 1) {
        if (animDone) {
            ModelActor_StartAnim(obj, ANIM_IOLAUS_FALL, 256);
        }
        return;
    }
    if (obj->vars.iolaus.groundState == -2) {
        return;
    }
    if (gContHeld[CONTROLLER_1] & A_BUTTON) {
        target = Obj_FindNearestInCone(obj, 14, 56, 1400, 0x5000, 1);
        Player_ChooseAttack(obj, target);
        if (target != NULL) {
            if (gAPressed != 0 && target->type == OBJ_TYPE_CLIMBABLE) {
                if (obj->vars.iolaus.attackChoice != 2) {
                    goto lockon;
                }
                if (obj->vars.iolaus.groundState != 1 && obj->vars.iolaus.groundState != -1) {
                    ModelActor_SetAnim(obj, ANIM_IOLAUS_VINE_HOLD, gClimbAnimSpeed);
                    obj->vars.iolaus.actionState = 9;
                    obj->worldPos[0] = target->worldPos[0];
                    obj->worldPos[1] = target->worldPos[1];
                    obj->worldPos[2] = target->worldPos[2];
                    obj->rotY = target->rotY;
                    obj->worldPos[0] += MulSin(50, (obj->rotY + 0x8000) & 0xFFFF);
                    obj->worldPos[2] += MulCos(50, (obj->rotY + 0x8000) & 0xFFFF);
                    obj->vel[0] = 0.0f;
                    obj->vel[1] = 0.0f;
                    obj->vel[2] = 0.0f;
                    obj->vars.iolaus.move.climb.height = gDeltaTime * 128.0f;
                    obj->worldPos[1] += gDeltaTime * 128.0f;
                    obj->vars.iolaus.move.climb.top = target->vars.climbable.height - 150;
                    obj->vars.iolaus.landing.climbSurface = target->vars.climbable.surface;
                    gClimbStepDone = 0;
                    obj->vars.iolaus.groundState = -1;
                    Obj_SavePos(obj);
                    Camera_ResetDefault();
                    return;
                }
            }
            if (obj->vars.iolaus.attackChoice == 2 && target->type == OBJ_TYPE_PUSH_BLOCK && gAPressed != 0) {
                target->vars.pushBlock.pushRequested = 1;
                target->vars.pushBlock.pushHeading = obj->rotY;
                target->vars.pushBlock.pushDelay = 9;
                ModelActor_StartAnim(obj, ANIM_IOLAUS_DASH_ATTACK, 384);
                obj->vars.iolaus.actionState = 7;
                return;
            }
        }
    }
lockon:
    if (!(gFrameCount & 7)) {
        found = Obj_FindNearest(obj, 14, 56, 1400, 1, 0);
        if (found != NULL) {
            gCandidateMarker->vars.targetMarker.target = found;
        }
    }
    if (obj->vars.iolaus.lockTarget == NULL && (gCamera->unk_28 == 1 || gCamera->unk_28 == 6)) {
        Camera_SetMode(gCamera, 2, 0);
    }
    if (obj->vars.iolaus.stickSpeed >= 6) {
        if (obj->vars.iolaus.stickSpeed >= 61) {
            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_RUN, obj->vars.iolaus.stickSpeed * 4);
        } else if (obj->vars.iolaus.stickSpeed >= 26) {
            if (obj->lastAnim == ANIM_IOLAUS_WALK) {
                ModelActor_SwitchAnimBlend(obj, ANIM_IOLAUS_JOG, obj->vars.iolaus.stickSpeed * 8, 2, 1.0f);
                obj->vars.iolaus.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_JOG, obj->vars.iolaus.stickSpeed * 8);
        } else {
            if (obj->lastAnim == ANIM_IOLAUS_IDLE) {
                ModelActor_RestartAnim(obj, ANIM_IOLAUS_WALK, obj->vars.iolaus.stickSpeed * 19);
                obj->vars.iolaus.actionState = 0;
                return;
            }
            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_WALK, obj->vars.iolaus.stickSpeed * 19);
        }
    } else {
        ModelActor_SwitchAnim(obj, ANIM_IOLAUS_IDLE, 256);
    }
    obj->vars.iolaus.actionState = 0;
}

/* Jump: R (outside areas 0x18-0x2B and 0x37-0x3B, not guarding) starts a jump from the ground
 * (groundState 0 or -3) with animation 0x7A and a sound; then applies gravity, weaker while the jump
 * (groundState 1) lasts and none while climbing (groundState -1). */
void Iolaus_Jump(Object *obj) {
    gJumpRequest = 0;
    if (!IN_RANGE(gCurrentArea, AREA_ROOM1, AREA_ROOM20 + 1) && !IN_RANGE(gCurrentArea, AREA_ROOM21, AREA_ROOM25 + 1) &&
        obj->vars.iolaus.guarding == 0 && (gContPressed[CONTROLLER_1] & R_TRIG)) {
        gJumpRequest = 1;
    }
#if defined(VERSION_P2000)
    /* L: high jump */
    if (gContPressed[CONTROLLER_1] & L_TRIG) {
        gContPressed[CONTROLLER_1] &= ~L_TRIG;
        gJumpRequest = 2;
    }
#endif
    if (obj->vars.iolaus.actionState != 0) {
        gJumpRequest = 0;
    }
    if (gJumpRequest != 0 && (obj->vars.iolaus.groundState == 0 || obj->vars.iolaus.groundState == -3) && gBPressed == 0) {
#if defined(VERSION_P2000)
        if (gJumpRequest == 2) {
            gJumpRequest = 1;
            obj->vel[1] = 7600.0f;
        } else {
            obj->vel[1] = 3800.0f;
        }
        obj->vars.iolaus.groundState = 1;
        obj->worldPos[1] += 1.0f;
#else
        obj->vars.iolaus.groundState = 1;
        obj->worldPos[1] += 1.0f;
        obj->vel[1] = 3800.0f;
#endif
        ModelActor_StartAnim(obj, ANIM_IOLAUS_JUMP, 256);
        obj->vars.iolaus.actionState = 0;
        Audio_PlaySfxAt(SFX1_IOLAUS_JUMP, 1, 4000.0f, obj->worldPos, 0);
    }
    if (obj->vars.iolaus.groundState == 1) {
        obj->vel[1] += gDeltaTime * 475.0f;
    }
    if (obj->vars.iolaus.groundState != -1) {
        obj->vel[1] -= gDeltaTime * 11500.0f;
    }
}

/* Player update (update) while in control: frame counter while attackerSlots is 2, buttons
 * (A: gInteractPressed, B and Z held counters), stickSpeed (0-82, jittered by ScreenShake_GetLast)
 * and angle, the staff trails and swing sounds of the attack animations, actionState (1-6 combo,
 * 7 busy, 9 dodge, 10 hold pose, 11 no animation), the jump, turning towards the stick, the animation
 * step (vine and ledge climbing included), combo input and actions (Iolaus_Actions), then floor
 * handling: deadly floors, water (groundState -2), coloured ground (-3, gSurfaceObject) with footprints
 * and dust, steep slopes, landing and falls (scream from 4000), the collision scan, death,
 * triggers, sectors and the A-button dialog of a readable object ("DLOBJ_<area>_<n>"). */
void Iolaus_Update(Object *obj) {
    Object *trail0;
    Object *trail1;
    Object *trail2;
    s32 busy;
    s32 animDone;
    s32 landed;
    s32 stickX;
    s32 stickY;
    s32 jitter;
    s32 every;
    s32 angle;
    f32 mag;
    f32 height;
    s32 unused[24];
    u8 color[3];

    if (gPauseScreen != 0) {
        return;
    }
    Obj_SavePos(obj);
    if (obj->vars.iolaus.attackerSlots == 2) {
        gNoAttackerFrames++;
    } else {
        if (gNoAttackerFrames > 300) {
            Audio_PlaySfxAt(SFX0_UNK_144, 0, 0.0f, NULL, 0);
        }
        gNoAttackerFrames = 0;
    }
    if (gContPressed[CONTROLLER_1] & A_BUTTON) {
        gAPressed = 1;
        gInteractPressed = 1;
    } else {
        gInteractPressed = 0;
        gAPressed = 0;
    }
    if ((gContHeld[CONTROLLER_1] & B_BUTTON) && obj->vars.iolaus.guarding == 0) {
        gBHeldFrames++;
    } else {
        gBHeldFrames = 0;
    }
    if (gZLatch != 0) {
        gZPressed = 1;
        gZLatch = 0;
        gZPrevPressFrame = gZPressFrame;
        gZPressFrame = gFrameCount;
    } else {
        gZPressed = 0;
    }
    if (gContHeld[CONTROLLER_1] & Z_TRIG) {
        gZHeldFrames++;
    } else {
        gZHeldFrames = 0;
    }

    stickX = gContStickX[CONTROLLER_1];
    stickY = gContStickY[CONTROLLER_1];
    jitter = ScreenShake_GetLast();
    if (jitter != 0) {
        stickX += RandRange(-jitter, jitter);
        stickY += RandRange(-jitter, jitter);
    }
    mag = sqrtf(stickX * stickX + stickY * stickY) * 0.925f;
    if (mag > 82.0f) {
        mag = 82.0f;
    }
    obj->vars.iolaus.stickMag = mag;
    if (mag < 5.0f) {
        obj->vars.iolaus.stickSpeed = 0;
    } else {
        if (mag > 5.0f && obj->vars.iolaus.stickSpeed < 6) {
            obj->vars.iolaus.stickSpeed = 5;
        }
        obj->vars.iolaus.stickSpeed = obj->vars.iolaus.stickSpeed + (mag - obj->vars.iolaus.stickSpeed) * gDeltaTime / 0.34f;
        if (obj->vars.iolaus.stickSpeed > 82) {
            obj->vars.iolaus.stickSpeed = 82;
        }
        if (obj->vars.iolaus.stickSpeed < 0) {
            obj->vars.iolaus.stickSpeed = 0;
        }
    }
    if (obj->vars.iolaus.groundState == -2) {
        if (obj->vars.iolaus.stickSpeed > 30) {
            obj->vars.iolaus.stickSpeed = 30;
        }
    } else if (obj->vars.iolaus.groundState == -3 && obj->vars.iolaus.stickSpeed > 30) {
        obj->vars.iolaus.stickSpeed = 45;
    }
    if (obj->vars.iolaus.stickSpeed >= 6) {
        gStickIdleFrames = 0;
    } else {
        if (gStickIdleFrames >= 0) {
            gStickIdleFrames++;
        }
        obj->vars.iolaus.stickSpeed = 0;
    }
    gStickAngle = iatan2(stickX, stickY);
    gStickWorldAngle = gCamera->rotY + gStickAngle;
    if (obj->vars.iolaus.knockdownDamage > 0) {
        obj->vars.iolaus.knockdownDamage -= 2;
        if (obj->vars.iolaus.knockdownDamage < 0) {
            obj->vars.iolaus.knockdownDamage = 0;
        }
    }

    /* staff trails (trail state: -40 fading in, 0xFFFF shown, -60 fading out) and swing sounds */
    trail1 = obj->vars.iolaus.trailTip;
    trail0 = obj->vars.iolaus.trailBase;
    trail2 = obj->vars.iolaus.trailFull;
    switch (obj->anim) {
        case ANIM_IOLAUS_COMBO_1:
            if (!(obj->animTime < 6.0f) && obj->animTime < 36.0f) {
                if (trail0->vars.trail.command != -40) {
                    trail0->vars.trail.command = 0xFFFF;
                }
            } else if (trail0->vars.trail.command == -40) {
                trail0->vars.trail.command = -60;
            }
            if (!(obj->animTime < 18.0f) && obj->animTime < 22.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_IOLAUS_COMBO_2:
            if (!(obj->animTime < 40.0f) && obj->animTime < 76.0f) {
                if (trail1->vars.trail.command != -40) {
                    trail1->vars.trail.command = 0xFFFF;
                }
            } else if (trail1->vars.trail.command == -40) {
                trail1->vars.trail.command = -60;
            }
            if (!(obj->animTime < 57.0f) && obj->animTime < 61.0f) {
                if (guRandom() & 1) {
                    Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
                }
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_IOLAUS_COMBO_3:
            if (!(obj->animTime < 80.0f) && obj->animTime < 116.0f) {
                if (trail0->vars.trail.command != -40) {
                    trail0->vars.trail.command = 0xFFFF;
                }
            } else if (trail0->vars.trail.command == -40) {
                trail0->vars.trail.command = -60;
            }
            if (!(obj->animTime < 99.0f) && obj->animTime < 103.0f) {
                if (guRandom() & 1) {
                    Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
                }
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_IOLAUS_COMBO_4:
            if (!(obj->animTime < 130.0f) && obj->animTime < 176.0f) {
                if (trail2->vars.trail.command != -40) {
                    trail2->vars.trail.command = 0xFFFF;
                }
            } else if (trail2->vars.trail.command == -40) {
                trail2->vars.trail.command = -60;
            }
            if (!(obj->animTime < 145.0f) && obj->animTime < 149.0f) {
                if (guRandom() & 1) {
                    Audio_PlaySfxAt(guRandom() % 4 + SFX1_IOLAUS_GRUNT, 1, 4000.0f, obj->worldPos, 0);
                }
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_IOLAUS_JUMP_ATTACK:
            if (trail0->vars.trail.command != -40) {
                trail0->vars.trail.command = 0xFFFF;
            }
            if (!(obj->animTime < 48.0f) && obj->animTime < 54.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_IOLAUS_SPIN_ATTACK:
            if (!(obj->animTime < 6.0f) && obj->animTime < 15.0f && trail0->vars.trail.command != -40) {
                trail0->vars.trail.command = 0xFFFF;
            }
            if (!(obj->animTime < 9.0f) && obj->animTime < 13.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_IOLAUS_SWING, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        default:
            if (trail1->vars.trail.command == -40) {
                trail1->vars.trail.command = -60;
            }
            if (trail0->vars.trail.command == -40) {
                trail0->vars.trail.command = -60;
            }
            if (trail2->vars.trail.command == -40) {
                trail2->vars.trail.command = -60;
            }
            break;
    }

    switch (obj->vars.iolaus.actionState) {
        case 7:
            obj->vel[0] = 0.0f;
            obj->vel[2] = 0.0f;
            if (obj->anim == ANIM_IOLAUS_COMBO_4) {
                Iolaus_AnimMove(obj);
            }
            gInteractPressed = 0;
            busy = TRUE;
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
            Iolaus_AnimMove(obj);
            gInteractPressed = 0;
            busy = TRUE;
            break;
        case 0:
        case 8:
        case 10:
        default:
            busy = FALSE;
            break;
    }
    if (obj->vars.iolaus.guarding != 0 && (obj->anim == ANIM_IOLAUS_GUARD_START || obj->anim == ANIM_IOLAUS_GUARD)) {
        busy = TRUE;
    }
    gBPressed = 0;
    if (gContPressed[CONTROLLER_1] & B_BUTTON) {
        gBPressed = 1;
    }
    Iolaus_Jump(obj);
    if (!busy) {
        if (!(gCamera->unk_28 == 3 || gCamera->unk_28 == 4)) {
            if (obj->vars.iolaus.stickSpeed >= 6) {
                if (obj->vars.iolaus.groundState == 0 || obj->vars.iolaus.groundState == -2 || obj->vars.iolaus.groundState == -3) {
                    if (obj->vars.iolaus.stickSpeed >= 26) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 3);
                    } else if (obj->vars.iolaus.stickSpeed >= 20) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 6);
                    } else {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 2);
                    }
                } else {
                    angle = WrapAngleS16(gStickWorldAngle - obj->rotY);
                    if (angle < 0) {
                        angle = -angle;
                    }
                    if (angle < 0x4000) {
                        obj->rotY = AngleApproach(gStickWorldAngle, obj->rotY, 12);
                    } else {
                        obj->vars.iolaus.stickSpeed = 0;
                    }
                }
            }
        } else {
            obj->vars.iolaus.stickSpeed = 0;
        }
        Obj_SetForwardSpeed(obj, obj->vars.iolaus.stickSpeed * 16 + obj->vars.iolaus.stickSpeed * 4);
    }
    Obj_ApplyVelocityDt(obj);

    /* animation step: once in action states 1-10 (vine climbing with steps), none in state 11,
     * looped otherwise (the jump 0x7A once) */
    if (obj->vars.iolaus.actionState < 11) {
        if (obj->vars.iolaus.actionState > 0) {
            goto climb;
        }
        goto loop;
    }
    animDone = FALSE;
    if (obj->vars.iolaus.actionState == 11) {
        goto animated;
    }
    goto loop;

climb:
    if (obj->anim == ANIM_IOLAUS_VINE_UP) {
        /* climbing up the vine */
        if (obj->vars.iolaus.landing.climbSurface != 0) {
            Iolaus_Footsteps(obj, SFX0_UNK_49, 0);
        } else {
            Iolaus_Footsteps(obj, SFX1_CLIMB, 1);
        }
        animDone = FALSE;
        gClimbStepDone = ModelActor_AnimOnce(obj);
        if (gAPressed != 0) {
            animDone = TRUE;
            gAPressed = 0;
            gContPressed[CONTROLLER_1] ^= A_BUTTON;
            obj->vars.iolaus.groundState = 0;
        } else if (obj->vars.iolaus.move.climb.height >= obj->vars.iolaus.move.climb.top) {
            ModelActor_SetAnim(obj, ANIM_IOLAUS_VINE_OVER, 512);
        }
    } else if (obj->anim == ANIM_IOLAUS_VINE_DOWN) {
        /* climbing down the vine */
        if (obj->vars.iolaus.landing.climbSurface != 0) {
            Iolaus_Footsteps(obj, SFX0_UNK_49, 0);
        } else {
            Iolaus_Footsteps(obj, SFX1_CLIMB, 1);
        }
        animDone = FALSE;
        gClimbStepDone = ModelActor_AnimOnce(obj);
        if (gAPressed != 0) {
            animDone = TRUE;
            gAPressed = 0;
            gContPressed[CONTROLLER_1] ^= A_BUTTON;
            obj->vars.iolaus.groundState = 0;
        } else if (obj->vars.iolaus.move.climb.height < 251) {
            obj->vars.iolaus.groundState = 0;
            animDone = TRUE;
        }
    } else if (obj->anim == ANIM_IOLAUS_VINE_HOLD) {
        /* holding on to the vine */
        ModelActor_AnimLoop(obj);
        gClimbStepDone = 1;
        animDone = FALSE;
        if (gAPressed != 0) {
            animDone = TRUE;
            gAPressed = 0;
            gContPressed[CONTROLLER_1] ^= A_BUTTON;
            obj->vars.iolaus.groundState = 0;
        }
    } else if (obj->anim == ANIM_IOLAUS_VINE_OVER) {
        /* climbing over the top */
        if (obj->vars.iolaus.landing.climbSurface != 0) {
            Iolaus_Footsteps(obj, SFX0_UNK_49, 0);
        } else {
            Iolaus_Footsteps(obj, SFX1_CLIMB, 1);
        }
        animDone = ModelActor_AnimOnce(obj);
        if (animDone == TRUE) {
            obj->vars.iolaus.groundState = 0;
        }
    } else {
        animDone = ModelActor_AnimOnce(obj);
    }
    goto animated;

loop:
    if (obj->anim == ANIM_IOLAUS_JUMP) {
        animDone = ModelActor_AnimOnce(obj);
    } else {
        animDone = ModelActor_AnimLoop(obj);
    }
animated:
    if (!animDone) {
        switch (obj->vars.iolaus.actionState) {
            case 1:
                if ((gContPressed[CONTROLLER_1] & B_BUTTON) && obj->vars.iolaus.comboBlocked == 0 && obj->animTime >= 20.0f) {
                    obj->vars.iolaus.actionState = 2;
                }
                break;
            case 3:
                if ((gContPressed[CONTROLLER_1] & B_BUTTON) && obj->vars.iolaus.comboBlocked == 0 && obj->animTime >= 60.0f) {
                    obj->vars.iolaus.actionState = 4;
                }
                break;
            case 5:
                if ((gContPressed[CONTROLLER_1] & B_BUTTON) && obj->vars.iolaus.comboBlocked == 0 && obj->animTime >= 98.0f) {
                    obj->vars.iolaus.actionState = 6;
                }
                break;
            case 2:
            case 4:
            case 6:
                Iolaus_ComboNext(obj);
                break;
            case 10:
                if (obj->vars.iolaus.groundState == 0) {
                    if (obj->vars.iolaus.stickSpeed < 6) {
                        /* hold the pose at frame 32 */
                        if (obj->animTime < 32.0f) {
                            ModelActor_SetAnimAt(obj, obj->anim, 384, 32.0f, 1.0f);
                        }
                        obj->vel[0] = obj->vel[1] = obj->vel[2] = 0.0f;
                        obj->worldPos[0] = obj->prevPos[0];
                        obj->worldPos[1] = obj->prevPos[1];
                        obj->worldPos[2] = obj->prevPos[2];
                    } else {
                        Iolaus_Actions(obj, animDone);
                    }
                }
                break;
            case 7:
            case 9:
                break;
            case 0:
            case 8:
            default:
                Iolaus_Actions(obj, animDone);
                break;
        }
    } else if (obj->anim == ANIM_IOLAUS_KNOCKDOWN_2) {
        ModelActor_SetAnim(obj, ANIM_IOLAUS_GETUP_1, 256);
        return;
    } else if (obj->anim == ANIM_IOLAUS_KNOCKDOWN_1) {
        ModelActor_SetAnim(obj, ANIM_IOLAUS_GETUP_2, 256);
        return;
    } else {
        if (obj->anim == ANIM_IOLAUS_GETUP_1 || obj->anim == ANIM_IOLAUS_GETUP_2) {
            /* got up */
            gPlayerInvulnTimer = 30;
            gPlayerInvulnBlink = 1;
            obj->vars.iolaus.knockedDown = 0;
        }
        Iolaus_Actions(obj, animDone);
    }

    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    obj->floorNormal[0] = gFloorNormal[0];
    obj->floorNormal[1] = gFloorNormal[1];
    obj->floorNormal[2] = gFloorNormal[2];
    if (gScrollWallObject != NULL) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 3);
        Rumble_SendCmd(4, 0);
    }
    gIolausWallObject = gWallObject;
    if (gWallObject != NULL && gWallObject->vars.actor.floorKind == -999) {
        Obj_TakeDamage(NULL, obj, 99999);
    }
    if (landed && obj->vars.iolaus.groundState == 1) {
        Rumble_SendCmd(3, 0);
        Rumble_SendCmd(2, 4);
        Rumble_SendCmd(4, 0);
        ModelActor_StartAnim(obj, ANIM_IOLAUS_LAND, 256);
        obj->vars.iolaus.actionState = 7;
        if (gFallTimer != -50) {
            if (obj->vars.iolaus.landing.fell != 0) {
                obj->vars.iolaus.landing.fell = 0;
                Audio_PlaySfxAt(SFX1_UNK_41, 1, 4000.0f, obj->worldPos, 0);
            }
            if (gSurfaceObject != NULL) {
                Actor_PlayFootstep(obj, SFX0_UNK_77);
            } else if (gFloorObject != NULL) {
                Actor_PlayFootstep(obj, gFloorObject->unk_D8);
            } else {
                Actor_PlayFootstep(obj, gFootstepSfx);
            }
        }
    }
    obj->shadowSize = 120.0f;
    color[2] = 0;
    color[1] = 0;
    color[0] = 0;
    if (gSurfaceObject != NULL) {
        color[0] = gSurfaceObject->vars.surface.color[0];
        color[1] = gSurfaceObject->vars.surface.color[1];
        color[2] = gSurfaceObject->vars.surface.color[2];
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
            obj->vars.iolaus.groundState = 0;
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->vars.actor.floorKind == -998) {
            if ((obj->vars.iolaus.groundState != -2) & (obj->vars.iolaus.groundState == 1)) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Audio_PlaySfxAt(SFX0_UNK_128, 0, 6000.0f, obj->worldPos, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.iolaus.actionState = 0;
            obj->vars.iolaus.groundState = -2;
        } else if (gSurfaceObject != NULL) {
            if (obj->vars.iolaus.groundState != -4 && obj->vars.iolaus.groundState != -3 && obj->vars.iolaus.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                Splash_Create(obj, color, 1);
                Ripple_Create(obj, color);
            }
            obj->vars.iolaus.groundState = -3;
        } else if (obj->vars.iolaus.groundState == -3 || obj->vars.iolaus.groundState == -2) {
            obj->vars.iolaus.groundState = 0;
        }
        if (obj->floorNormal[1] < 0.8) {
            /* too steep: slide */
            obj->vars.iolaus.groundState = 1;
            ModelActor_SetAnim(obj, ANIM_IOLAUS_FALL, 256);
            Player_Slide(obj);
            obj->vel[0] = 0.0f;
            obj->vel[1] = 0.0f;
            obj->vel[2] = 0.0f;
        }
        if (gFloorObject != NULL && obj->health > 0) {
            gFallTimer = 0;
        }
    }
    if (obj->vars.iolaus.groundState == -2) {
        obj->shadowSize = 0.0f;
        if (obj->vars.iolaus.stickSpeed >= 6) {
            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_SWIM, obj->vars.iolaus.stickSpeed * 9);
        } else {
            ModelActor_SwitchAnim(obj, ANIM_IOLAUS_SWIM_IDLE, 256);
        }
    }
    if (obj->vars.iolaus.groundState == -3 || obj->vars.iolaus.groundState == -2) {
        if (obj->vars.iolaus.stickSpeed >= 6) {
            WadeRipple_Hide();
            if (obj->vars.iolaus.stickSpeed >= 31) {
                if (!(gFrameCount & 1)) {
                    Ripple_Create(obj, color);
                }
                every = gFrameCount & 3;
            } else if (obj->vars.iolaus.stickSpeed >= 11) {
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
        Iolaus_Footsteps(obj, SFX0_UNK_77, 0);
    } else {
        WadeRipple_Hide();
        if (gFloorObject != NULL) {
            Iolaus_Footsteps(obj, gFloorObject->unk_D8, 0);
        }
    }
    if (obj->vars.iolaus.groundState >= 0 || obj->vars.iolaus.groundState == -3) {
        if (landed) {
            if (obj->vars.iolaus.groundState == 1) {
                Rumble_SendCmd(3, 0);
                Rumble_SendCmd(2, 4);
                Rumble_SendCmd(4, 0);
                ModelActor_StartAnim(obj, ANIM_IOLAUS_LAND, 256);
                obj->vars.iolaus.actionState = 7;
            }
            Player_Land(obj, obj->floorY);
        } else if ((obj->vars.iolaus.actionState == 0 || obj->vars.iolaus.guarding != 0) && obj->worldPos[1] - obj->floorY > 500.0f) {
            if (obj->vars.iolaus.groundState == 0) {
                obj->vars.iolaus.groundState = 1;
                ModelActor_StartAnim(obj, ANIM_IOLAUS_FALL, 256);
                if (obj->vars.iolaus.guarding != 0) {
                    obj->vars.iolaus.actionState = 0;
                }
            }
            height = obj->worldPos[1] - obj->floorY;
            if (height > 4000.0f) {
                obj->vars.iolaus.landing.fell = 1;
                if (gFallTimer > 50) {
                    if (gLastFloorObject != NULL && gLastFloorObject->vars.actor.floorKind == -999) {
                        Camera_SetMode(gCamera, 12, 0);
                    }
                    Audio_PlaySfxAt(SFX1_IOLAUS_FALL, 1, 7000.0f, obj->worldPos, 0);
                    gFallTimer = -50;
                }
                if (gFallTimer != -50) {
                    gFallTimer += gDeltaTicks;
                }
            } else if (height > 700.0f) {
                obj->vars.iolaus.landing.fell = 1;
            }
        }
        Iolaus_ScanContacts(obj);
    }
    if (obj->health <= 0) {
        obj->health = 0;
        Obj_SavePos(obj);
        if (gCamera->unk_28 != 12) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_IOLAUS_DEATH, 1, 4000.0f, obj->worldPos, 0);
        }
        Iolaus_Die(obj);
        gLiftGauge = 0;
        Audio_SetMusicFade(-(gMusicVolume / 23));
        return;
    }
    Trigger_Update(0);
    Iolaus_UpdateSector(obj);
    if (gInteractPressed != 0 && gReadableObject != NULL && obj->health != 0) {
        obj->vel[0] = obj->vel[2] = 0.0f;
        sprintf(gDialogNameBuf, "DLOBJ_%s_%d", strupr(gLevelTable[gCurrentArea].name), gReadableObject->vars.readable.dialog);
        Dialog_LoadByName(gDialogNameBuf);
        gReadableObject = NULL;
    }
}

/* Sector change: finds the sector the character stands in (sector); entering a camera sector
 * (kind 1) starts its walk path (camera kind 0, path id - 1) or switches to its fixed camera
 * (kind 1); kind 3 sets gSectorWeather; leaving all sectors restores the follow camera. */
void Iolaus_UpdateSector(Object *obj) {
    s32 prev = obj->vars.iolaus.sector;
    s32 i;
    Object *cam;

    Obj_UpdateSector(obj, obj->worldPos[0], obj->worldPos[2]);
    if (prev == obj->vars.iolaus.sector) {
        return;
    }
    if (obj->vars.iolaus.sector >= 0) {
        if (gSectors[obj->vars.iolaus.sector].kind == 1) {
            for (i = 0; i < gGenObjCameraCount; i++) {
                cam = gGenObjCameras[i];
                if (cam->vars.genObjCamera.id == gSectors[obj->vars.iolaus.sector].id) {
                    switch (cam->vars.genObjCamera.kind) {
                        case 0:
                            Camera_SetMode(gCamera, 12, 0);
                            obj->vars.iolaus.pathPoint = 0;
                            obj->vars.iolaus.move.path = gSectors[obj->vars.iolaus.sector].id - 1;
                            if (obj->vars.iolaus.move.path < 0) {
                                fatal_error("Camera index: %d referes to invalid path.\n",
                                            gSectors[obj->vars.iolaus.sector].id);
                            }
                            obj->update = Iolaus_WalkPath;
                            break;
                        case 1:
                            gSectorCamera = cam;
                            gSectorCameraTarget = gPlayer;
                            gCamera->vars.camera.target = gPlayer;
                            gCamera->vars.camera.eye = cam;
                            gCamera->vars.camera.aimY = 0;
                            Camera_SetMode(gCamera, 10, 0);
                            break;
                    }
                    break;
                }
            }
        }
        if (gSectors[obj->vars.iolaus.sector].kind == 3) {
            gSectorWeather = gSectors[obj->vars.iolaus.sector].weather;
        }
        Camera_SetSectorPreset(gSectors[obj->vars.iolaus.sector].id);
    } else {
        gSectorCamera = NULL;
        if (gCamera->unk_28 != 9) {
            gCamera->unk_28 = -1;
            ModifyCamera(0);
            Camera_SetMode(gCamera, 2, 0);
        }
    }
}

/* Collision scan of the player against every object. During an attack animation, at its hit
 * frames, sets the staff's damage, reach and hit box (and HitEffect_Create's swing effect); the
 * enemies' contact handlers then apply it and report hits both ways. A hit taken while guarding
 * (guarding) costs 10 health with a spark; otherwise hurt sound and Iolaus_TakeHit. Then picks the
 * nearest object to interact with in front: townspeople and idle player characters (icon 0x10),
 * vine 0x22 (0x11), 0x23 (0x12), 0x39 (0x15, with a larger range for every object after it) or a
 * readable object of type 3/0x48 (0x15, gReadableObject). Sets the icon in interactIcon. Nothing while
 * knocked down or climbing a ledge. */
s32 Iolaus_ScanContacts(Object *obj) {
    Object *end;
    s32 best = 9999;
    Object *sel;
    s32 health;
    s32 knockDown = 0;
    s32 arg8 = 0;
    s32 canBlock;
    s32 bonus = 0;
    Object *first;
    Object *o;
    s32 damage;
    s32 arg5;
    s32 range[3];
    s32 reach;
    s32 pushOther;
    s32 hit;
    s32 hitSfx;
    s32 dist;

    gReadableObject = NULL;
    first = Obj_First(0);
    end = Obj_End(0);
    damage = 0;
    arg5 = 0;
    canBlock = 1;
    range[0] = 0;
    range[1] = 0;
    range[2] = 0;
    reach = 50;
    pushOther = 0;
    switch (obj->anim) {
        case ANIM_IOLAUS_KNOCKDOWN_1:
        case ANIM_IOLAUS_KNOCKDOWN_2:
        case ANIM_IOLAUS_GETUP_1:
        case ANIM_IOLAUS_GETUP_2:
            return 0;
        case ANIM_IOLAUS_COMBO_4:
            if (!(obj->animTime < 146.0) && obj->animTime < 174.0) {
                damage = 21;
                arg5 = 35;
                range[0] = 325;
                range[1] = 550;
                range[2] = 325;
                reach = 325;
                HitEffect_Create(obj, gIolausWallObject);
            }
        case ANIM_IOLAUS_COMBO_3:
            if (!(obj->animTime < 106.0) && obj->animTime < 116.0) {
                damage = 21;
                arg5 = 35;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                reach = 325;
                HitEffect_Create(obj, gIolausWallObject);
            }
        case ANIM_IOLAUS_COMBO_2:
            if (!(obj->animTime < 68.0) && obj->animTime < 80.0) {
                damage = 14;
                arg5 = 35;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                reach = 325;
                HitEffect_Create(obj, gIolausWallObject);
            }
        case ANIM_IOLAUS_COMBO_1:
            if (!(obj->animTime < 24.0) && obj->animTime < 40.0) {
                damage = 14;
                arg5 = 35;
                range[0] = 325;
                range[1] = 500;
                range[2] = 325;
                reach = 325;
                HitEffect_Create(obj, gIolausWallObject);
            }
            pushOther = 1;
            break;
        case ANIM_IOLAUS_JUMP_ATTACK:
            if (!(obj->animTime < 24.0) && obj->animTime < 57.0) {
                damage = 57;
                arg5 = 35;
                range[0] = 425;
                range[1] = 500;
                range[2] = 425;
                reach = 425;
                HitEffect_Create(obj, gIolausWallObject);
            }
            pushOther = 1;
            knockDown = 1;
            arg8 = 1;
            canBlock = 0;
            break;
        case ANIM_IOLAUS_DASH_ATTACK:
            if (!(obj->animTime < 21.0) && obj->animTime < 29.0) {
                damage = 52;
                arg5 = 35;
                range[0] = 375;
                range[1] = 600;
                range[2] = 375;
                reach = 375;
                HitEffect_Create(obj, gIolausWallObject);
            }
            pushOther = 1;
            break;
        case ANIM_IOLAUS_SPIN_ATTACK:
            if (!(obj->animTime < 13.0) && obj->animTime < 23.0) {
                damage = 23;
                arg5 = 35;
                range[0] = 375;
                range[1] = 500;
                range[2] = 375;
                reach = 375;
                HitEffect_Create(obj, gIolausWallObject);
            }
            pushOther = 1;
            knockDown = 0;
            arg8 = -1;
            break;
        default:
            sel = NULL;
            break;
    }
    sel = NULL;
    obj->scanReach = reach;
    if (obj->vars.iolaus.guarding != 0) {
        pushOther = 1;
    }
    for (o = first; o <= end; o++) {
        hit = 0;
        hitSfx = -1;
        health = obj->health;
        switch (o->type) {
            case OBJ_TYPE_MINOTAUR:
                hit = Minotaur_Collide(o, obj, range, reach, damage, arg5, pushOther, arg8);
                break;
            case OBJ_TYPE_CYCLOPS:
                hit = Cyclops_Collide(o, obj, range, reach, damage, arg5, pushOther, knockDown, arg8);
                break;
            case OBJ_TYPE_WARRIOR:
                hit = Warrior_Collide(o, obj, range, reach, damage, arg5, pushOther, knockDown, arg8,
                                    canBlock);
                break;
            case OBJ_TYPE_THIEF:
                hit = Thief_Contact(o, obj, range, reach, damage, arg5, pushOther, knockDown, arg8);
                break;
            case OBJ_TYPE_WOLF:
                hit = Wolf_Contact(o, obj, range, reach, damage, arg5, pushOther, arg8);
                break;
            case OBJ_TYPE_DUMMY:
                hit = Dummy_Hit(o, obj, range, reach, damage, arg5, pushOther, arg8);
                break;
            case OBJ_TYPE_SATYR:
                hit = Satyr_Collide(o, obj, range, reach, damage, arg5, pushOther, knockDown, arg8);
                break;
            case OBJ_TYPE_BREAKABLE:
                hit = Spawner_Contact(o, obj, damage, arg5, arg8);
                hitSfx = SFX0_UNK_130;
                break;
            case OBJ_TYPE_UNK_65:
                hit = ScriptObj_Contact(o, obj, damage, arg5, arg8);
                break;
            case OBJ_TYPE_PICKUP:
                hit = Pickup_Contact(o, obj);
                break;
            case OBJ_TYPE_CHEST:
                hit = Chest_Contact(o, obj);
                hitSfx = SFX0_UNK_130;
                break;
            case OBJ_TYPE_FIRE:
                hit = Fire_Contact(o, obj);
                break;
            case OBJ_TYPE_WITCH:
                hit = Witch_Contact(o, obj, range, reach, damage, arg5, pushOther, arg8);
                break;
            case OBJ_TYPE_HARPY:
                hit = Harpy_Contact(o, obj, range, reach, damage, arg5, pushOther, arg8);
                break;
            case OBJ_TYPE_THROWABLE:
                hit = Solid_Contact(o, obj, range, reach, damage);
                hitSfx = SFX0_UNK_130;
                break;
            default:
                if (IN_RANGE(o->type, 38, 61)) {
                    Npc_PushOut(o, obj);
                }
                break;
        }
        if (hit & 1) {
            if (o->type == OBJ_TYPE_THROWABLE) {
                Spark_Create(obj->worldPos[0], obj->worldPos[1] + obj->height - 50.0f, obj->worldPos[2]);
            }
            if ((obj->unk_D8 == 0) & (hitSfx != -1)) {
                Audio_PlaySfxAt(hitSfx, 0, 4000.0f, obj->worldPos, 0);
                obj->unk_D8 = 6;
            }
            if (obj->vars.iolaus.actionState == 9) {
                obj->vars.iolaus.actionState = 7;
            }
        }
        if (obj->vars.iolaus.guarding != 0) {
            obj->unk_28 = 0;
            obj->vars.iolaus.flashStep = 0;
            if ((hit & 2) && obj->cooldown == 0) {
                obj->vars.iolaus.guarding = 0;
                Obj_TakeDamage(NULL, obj, 10);
                obj->vars.iolaus.guarding = 1;
                Spark_Create(obj->worldPos[0], obj->worldPos[1] + obj->height - 50.0f, obj->worldPos[2]);
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_134, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 6;
            }
        } else if (hit & 2) {
            if (obj->cooldown == 0) {
                Audio_PlaySfxAt(guRandom() % 3 + SFX1_IOLAUS_HURT, 1, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 6;
            }
            Iolaus_TakeHit(o, obj, health);
        }
        if (IN_RANGE(o->type, 20, 58)) {
            if (o->type == OBJ_TYPE_CHEST) {
                bonus = 100;
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->vars.actor.range + 100) & (dist < best)) {
                    if (Obj_FacingEachOther(obj, o, 0x5000)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else if (o->type == OBJ_TYPE_CLIMBABLE) {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->vars.actor.range) & (dist < best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            } else {
                dist = Obj_Distance(obj, o, 1, 1);
                if ((dist <= o->vars.actor.range + bonus) & (dist < best)) {
                    if (Obj_InView(obj, o, 0x5000, 0)) {
                        best = dist;
                        sel = o;
                    }
                }
            }
        } else if ((o->type == OBJ_TYPE_SCENERY || o->type == OBJ_TYPE_UNK_3) && o->vars.readable.dialog > 0 && o->vars.readable.range > 0) {
            dist = Vec3_Distance(obj->worldPos, o->worldPos);
            if ((dist <= o->vars.readable.range) & (dist <= best)) {
                if (o->vars.readable.anyAngle != 0) {
                    best = dist;
                    sel = o;
                } else if (Obj_InView(obj, o, 0x5000, 0)) {
                    best = dist;
                    sel = o;
                }
            }
        }
    }
    obj->vars.iolaus.interactIcon = -1;
    if (sel != NULL) {
        switch (sel->type) {
            case OBJ_TYPE_WARRIOR:
                if (sel->update == Warrior_WaitDialog) {
                    obj->vars.iolaus.interactIcon = 16;
                }
                break;
            case OBJ_TYPE_CYCLOPS:
                if (sel->vars.cyclops.wakeState != 0) {
                    break;
                }
            case OBJ_TYPE_HERCULES_NPC:
            case OBJ_TYPE_CHIRON:
            case OBJ_TYPE_SALMONEUS:
            case OBJ_TYPE_IOLAUS_NPC:
            case OBJ_TYPE_APHRODITE:
            case OBJ_TYPE_SCRIBE:
            case OBJ_TYPE_UNK_45:
            case OBJ_TYPE_UNK_47:
            case OBJ_TYPE_LITTLE_GIRL:
            case OBJ_TYPE_SERENA_NPC:
            case OBJ_TYPE_MAYOR:
            case OBJ_TYPE_HEPHAESTUS:
            case OBJ_TYPE_BAKER:
            case OBJ_TYPE_ZEUS:
            case OBJ_TYPE_FARMER:
            case OBJ_TYPE_TAILOR:
                obj->vars.iolaus.interactIcon = 16;
                break;
            case OBJ_TYPE_CLIMBABLE:
                obj->vars.iolaus.interactIcon = 17;
                break;
            case OBJ_TYPE_CHEST:
                obj->vars.iolaus.interactIcon = 21;
                break;
            case OBJ_TYPE_PUSH_BLOCK:
                obj->vars.iolaus.interactIcon = 18;
                break;
            case OBJ_TYPE_UNK_3:
            case OBJ_TYPE_SCENERY:
                obj->vars.iolaus.interactIcon = 21;
                gReadableObject = sel;
                break;
        }
    }
    return 0;
}

/* Hit taken by `obj` from `attacker` (`health`: health before the hit): staggers (0x78) and
 * accumulates the damage; from 175 on it is knocked down (0x76 or 0x77 by the side hit and the
 * ground, Obj_CanMoveBack / Obj_CanMoveForward). Returns whether it is (or already was) knocked down. */
s32 Iolaus_TakeHit(Object *attacker, Object *obj, s32 health) {
    s32 down;

    if (obj->vars.iolaus.knockedDown != 0) {
        return TRUE;
    }
    if (obj->vars.iolaus.knockdownDamage >= 175) {
        if (Obj_InView(obj, attacker, 0x8000, 0)) {
            if (!Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, ANIM_IOLAUS_KNOCKDOWN_1, 256);
            } else {
                ModelActor_SetAnim(obj, ANIM_IOLAUS_KNOCKDOWN_2, 256);
            }
        } else if (Obj_CanMoveForward(obj)) {
            ModelActor_SetAnim(obj, ANIM_IOLAUS_KNOCKDOWN_1, 256);
        } else {
            ModelActor_SetAnim(obj, ANIM_IOLAUS_KNOCKDOWN_2, 256);
        }
        obj->vars.iolaus.knockdownDamage = 0;
        obj->vars.iolaus.knockedDown = 1;
        down = TRUE;
    } else {
        obj->vars.iolaus.knockdownDamage += health - obj->health;
        ModelActor_SetAnim(obj, ANIM_IOLAUS_STAGGER, 256);
        down = FALSE;
    }
    obj->vars.iolaus.actionState = 7;
    return down;
}

/* Update with the controls locked (unless climbing): the staff trails fade (trail state -40 -> -60)
 * when gDialogActive is set, idle animation, stay on the floor. */
void Iolaus_LockedUpdate(Object *obj) {
    if (obj->vars.iolaus.groundState != -1) {
        if (gDialogActive != 0) {
            Object *t1 = obj->vars.iolaus.trailTip;
            Object *t0 = obj->vars.iolaus.trailBase;
            Object *t2 = obj->vars.iolaus.trailFull;

            if (t1->vars.trail.command == -40) {
                t1->vars.trail.command = -60;
            }
            if (t0->vars.trail.command == -40) {
                t0->vars.trail.command = -60;
            }
            if (t2->vars.trail.command == -40) {
                t2->vars.trail.command = -60;
            }
        }
        ModelActor_AnimLoop(obj);
        ModelActor_SetAnim(obj, ANIM_IOLAUS_IDLE, 256);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->floorY = gFloorY;
        obj->worldPos[1] = gFloorY;
    }
}

/* Walks the scripted path move.path (sIolausPaths), point pathPoint, with the controls locked; after its
 * last point (one early in a demo, which then ends with gDemoEnded) hands control back to
 * Iolaus_Update and the follow camera. */
void Iolaus_WalkPath(Object *obj) {
    f32 dx;
    f32 dz;
    s32 demo;
    s32 skip;
    f32 px, pz;

    Obj_SavePos(obj);
    px = sIolausPaths[obj->vars.iolaus.move.path].pts[obj->vars.iolaus.pathPoint].x;
    pz = sIolausPaths[obj->vars.iolaus.move.path].pts[obj->vars.iolaus.pathPoint].z;
    dx = obj->worldPos[0] - px;
    dz = obj->worldPos[2] - pz;
    if (sqrtf(dx * dx + dz * dz) < 100.0f) {
        obj->vars.iolaus.pathPoint++;
        demo = gDemoPlaying;
        skip = demo != 0;
        if (obj->vars.iolaus.pathPoint >= sIolausPaths[obj->vars.iolaus.move.path].count - skip) {
            if (demo != 0) {
                gDemoEnded = 1;
            } else {
                gSectorCamera = NULL;
                obj->update = Iolaus_Update;
                obj->vars.iolaus.pathPoint = 0;
                gCamera->unk_28 = -1;
                Camera_SetMode(gCamera, 2, 0);
            }
            return;
        }
    }
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
    ModelActor_SwitchAnim(obj, ANIM_IOLAUS_RUN, 328);
    ModelActor_AnimLoop(obj);
    Obj_SetForwardSpeed(obj, 1640);
    Obj_ApplyVelocityDt(obj);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
    if (gFloorObject != NULL) {
        Iolaus_Footsteps(obj, gFloorObject->unk_D8, 0);
    } else {
        Iolaus_Footsteps(obj, gFootstepSfx, 0);
    }
}

/* Scripted walk paths: area 0x2E (paths 0-2 share points) and area 0x3C (14 points). */
static const Vec3f D_80005564 = { -3510.0f, 0.0f, -2720.0f };
static const Vec3f D_80005570 = { 595.0f, 0.0f, 2790.0f };
static const Vec3f D_8000557C = { 685.0f, 0.0f, 915.0f };
static const Vec3f D_80005588 = { -745.0f, 0.0f, 3490.0f };
static const Vec3f D_80005594 = { -1895.0f, 0.0f, 3570.0f };
static const Vec3f sIolausDemo2Path[14] = {
    { 290.0f, 0.0f, -3270.0f },
    { 290.0f, 0.0f, 4880.0f },
    { -3660.0f, 0.0f, 4880.0f },
    { -3660.0f, 0.0f, 8465.0f },
    { 795.0f, 0.0f, 8485.0f },
    { 795.0f, 0.0f, 11385.0f },
    { -75.0f, 0.0f, 11385.0f },
    { -75.0f, 0.0f, 9505.0f },
    { -3945.0f, 0.0f, 9505.0f },
    { -3945.0f, 0.0f, 13645.0f },
    { -5950.0f, 0.0f, 13645.0f },
    { -4945.0f, 0.0f, 15500.0f },
    { -8255.0f, 0.0f, 15500.0f },
    { -10790.0f, 0.0f, 16020.0f },
};

/* Sets up the area's scripted walk paths; in area 0x3C the character starts walking path 0. */
void Iolaus_InitPath(Object *obj) {
    switch (gCurrentArea) {
        case AREA_CAVE:
            sIolausPaths[0].count = 1;
            sIolausPaths[0].pts[0] = D_80005564;
            sIolausPaths[1].count = 2;
            sIolausPaths[1].pts[0] = D_80005570;
            sIolausPaths[1].pts[1] = D_8000557C;
            sIolausPaths[2].count = 3;
            sIolausPaths[2].pts[0] = D_80005570;
            sIolausPaths[2].pts[1] = D_80005588;
            sIolausPaths[2].pts[2] = D_80005594;
            break;
        case AREA_DEMO2:
            sIolausPaths[0].count = 14;
            sIolausPaths[0].pts[0] = sIolausDemo2Path[0];
            sIolausPaths[0].pts[1] = sIolausDemo2Path[1];
            sIolausPaths[0].pts[2] = sIolausDemo2Path[2];
            sIolausPaths[0].pts[3] = sIolausDemo2Path[3];
            sIolausPaths[0].pts[4] = sIolausDemo2Path[4];
            sIolausPaths[0].pts[5] = sIolausDemo2Path[5];
            sIolausPaths[0].pts[6] = sIolausDemo2Path[6];
            sIolausPaths[0].pts[7] = sIolausDemo2Path[7];
            sIolausPaths[0].pts[8] = sIolausDemo2Path[8];
            sIolausPaths[0].pts[9] = sIolausDemo2Path[9];
            sIolausPaths[0].pts[10] = sIolausDemo2Path[10];
            sIolausPaths[0].pts[11] = sIolausDemo2Path[11];
            sIolausPaths[0].pts[12] = sIolausDemo2Path[12];
            sIolausPaths[0].pts[13] = sIolausDemo2Path[13];
            obj->vars.iolaus.move.path = 0;
            obj->vars.iolaus.pathPoint = 0;
            obj->update = Iolaus_WalkPath;
            break;
    }
}

/* Footsteps: plays the surface's step sound (`surface`, -1 = the floor's gFootstepSfx; the next
 * effect number for the second step) at two frames of the walk, jog, run, vine-climb and
 * ledge-climb animations; swimming (0x8B, 0x8C) splashes instead (bank 2). */
void Iolaus_Footsteps(Object *obj, s32 surface, s32 bank) {
    s32 sfx = surface;
    f32 step1;
    f32 step2;

    if (sfx == -1) {
        sfx = gFootstepSfx;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case ANIM_IOLAUS_WALK:
            step1 = 9.0f;
            step2 = 25.0f;
            break;
        case ANIM_IOLAUS_JOG:
            step1 = 13.0f;
            step2 = 29.0f;
            break;
        case ANIM_IOLAUS_RUN:
            step1 = 15.0f;
            step2 = 31.0f;
            break;
        case ANIM_IOLAUS_VINE_UP:
            step1 = 1.0f;
            step2 = 17.0f;
            break;
        case ANIM_IOLAUS_VINE_DOWN:
            step1 = 5.0f;
            step2 = 21.0f;
            break;
        case ANIM_IOLAUS_VINE_OVER:
            step1 = 1.0f;
            step2 = 20.0f;
            break;
        case ANIM_IOLAUS_SWIM_IDLE:
            bank = 2;
            sfx = guRandom() % 2 + SFX2_SWIM_IDLE;
            step2 = 21.0f;
            break;
        case ANIM_IOLAUS_SWIM:
            bank = 2;
            sfx = guRandom() % 2 + SFX2_SWIM;
            step1 = 11.0f;
            step2 = 27.0f;
            break;
    }
    if (sfx == SFX0_UNK_139) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && obj->animTime < step2 && sIolausStepAPlayed == 0) {
            sIolausStepAPlayed = 1;
            sIolausStepBPlayed = 0;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && sIolausStepBPlayed == 0) {
            sIolausStepAPlayed = 0;
            sIolausStepBPlayed = 1;
            Audio_PlaySfxAt(sfx + 1, bank, 5000.0f, obj->worldPos, 0);
        }
    } else {
        if (obj->animTime >= step1 && obj->animTime < step2 && sIolausStepAPlayed == 0) {
            sIolausStepAPlayed = 1;
            sIolausStepBPlayed = 0;
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && sIolausStepBPlayed == 0) {
            sIolausStepAPlayed = 0;
            sIolausStepBPlayed = 1;
            Audio_PlaySfxAt(sfx, bank, 5000.0f, obj->worldPos, 0);
        }
    }
}

