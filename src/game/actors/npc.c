#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "types/actor.h"
#include "types/math.h"

/* Town NPCs and animals. Each is created in its model slot (ModelActor_Create), kept in
 * D_800BCA38[model] and, when dialogs point the camera at it, in gDialogCamTargets; most add a
 * proximity trigger (Trigger_Add kind 6) that starts their dialog and keep its range at
 * range. */

extern char *gChironDialogs[64];  /* Chiron's trigger dialog, by area */
extern f32 gCatTarget[3];     /* where the cat runs to (x, y, z) */
extern s32 gNpcStepAPlayed;        /* first footstep of the cycle played */
extern s32 gNpcStepBPlayed;        /* second footstep of the cycle played */
extern f32 gCatHome[3];     /* cat home position (x, y, z) */
extern s32 gCatHomeToTarget[3];     /* cat home to target (x, y unused, z) */
extern WalkPath gChironPaths[2];
extern s32 gCatHomeHeading;        /* cat home heading */

INCLUDE_RODATA("src/game/actors/npc", D_80003EF0);

INCLUDE_RODATA("src/game/actors/npc", D_80003F00);

/* Keeps `other` out of `npc`: when within the NPC's box (x, z, then y) and radius, pushes it
 * out to the radius.
 * NON_MATCHING: abs temporaries get $v1 instead of $v0. */
#ifdef NON_MATCHING
void Npc_PushOut(Object *npc, Object *other) {
    s32 rangeX;
    s32 rangeY;
    s32 rangeZ;
    s32 radius;
    s32 d;
    s32 dist;

    switch (npc->type) {
        case 0x32:
            if (npc->vars.npc.glow != NULL && gDialogVars.mayorGem == 0) {
                rangeX = 270;
                rangeY = 500;
                rangeZ = 270;
                radius = 270;
                break;
            }
            /* fallthrough */
        case 0x27:
        case 0x29:
        case 0x2A:
        case 0x2B:
        case 0x2C:
        case 0x2D:
        case 0x2F:
        case 0x30:
        case 0x33:
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
            rangeX = 100;
            rangeY = 500;
            rangeZ = 100;
            radius = 100;
            break;
        case 0x3B:
            rangeX = 50;
            rangeY = 50;
            rangeZ = 50;
            radius = 50;
            break;
        case 0x3C:
            rangeX = 75;
            rangeY = 75;
            rangeZ = 75;
            radius = 75;
            break;
        case 0x31:
            rangeX = 150;
            rangeY = 500;
            rangeZ = 150;
            radius = 150;
            break;
        default:
            rangeX = 200;
            rangeY = 500;
            rangeZ = 200;
            radius = 200;
            break;
    }
    d = other->worldPos[0] - npc->worldPos[0];
    if (d < 0) {
        d = -d;
    }
    if (d > rangeX) {
        return;
    }
    d = other->worldPos[2] - npc->worldPos[2];
    if (d < 0) {
        d = -d;
    }
    if (d > rangeZ) {
        return;
    }
    d = other->worldPos[1] - npc->worldPos[1];
    if (d < 0) {
        d = -d;
    }
    if (d > rangeY) {
        return;
    }
    dist = Obj_Distance(other, npc, 0, 0);
    if (dist <= radius) {
        Obj_PushOut(other, npc, radius, dist);
    }
}
#else
INCLUDE_ASM("src/game/actors/npc", Npc_PushOut);
#endif

/* Creates Salmoneus (model 0x28, type 0x29) at (x, y, z); trigger "DLSALMO_SHOPPING".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Salmoneus_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x28, x, y, z);

    D_800BCA38[0x28] = obj;
    gDialogCamTargets[3] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Salmoneus_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x29;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 150.0f;
    ModelActor_SetAnim(obj, 0x137, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLSALMO_SHOPPING", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Salmoneus_Create);
#endif

/* Salmoneus: idle animation, facing the player. */
void Salmoneus_Update(Object *obj) {
    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 2200) == 0) {
        Obj_SavePos(obj);
        gTriggers[obj->vars.npc.triggerIndex].range = obj->vars.npc.range;
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
        } else {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, 0x137, 0x100);
        }
    }
}

#ifdef NON_MATCHING
/* Chiron's two walking paths. */
static const Vec3f sChironPath1[5] = {
    { -1633.0f, 0.0f, -995.0f },
    { -782.0f, 0.0f, -372.0f },
    { 199.0f, 0.0f, 123.0f },
    { -176.0f, 0.0f, 759.0f },
    { -340.0f, 0.0f, 280.0f },
};
static const Vec3f sChironPath2[4] = {
    { -1012.0f, 0.0f, 1537.0f },
    { -2724.0f, 0.0f, 2418.0f },
    { -2922.0f, 0.0f, 4071.0f },
    { -2826.0f, 0.0f, 3098.0f },
};
#else
INCLUDE_RODATA("src/game/actors/npc", D_80003F84);
INCLUDE_RODATA("src/game/actors/npc", D_80003F90);
INCLUDE_RODATA("src/game/actors/npc", D_80003F9C);
INCLUDE_RODATA("src/game/actors/npc", D_80003FA8);
INCLUDE_RODATA("src/game/actors/npc", D_80003FB4);
INCLUDE_RODATA("src/game/actors/npc", D_80003FC0);
INCLUDE_RODATA("src/game/actors/npc", D_80003FCC);
INCLUDE_RODATA("src/game/actors/npc", D_80003FD8);
INCLUDE_RODATA("src/game/actors/npc", D_80003FE4);
#endif

/* Creates Chiron (model 0x27, type 0x28) at (x, y, z), home (homeX, homeZ); his trigger's
 * dialog depends on the area (gChironDialogs). Sets up his two paths (dialog variable 0).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Chiron_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x27, x, y, z);

    D_800BCA38[0x27] = obj;
    gDialogCamTargets[2] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.chiron.weight = 1000;
    obj->vars.chiron.sector = -1;
    obj->vars.chiron.homeX = x;
    obj->worldPos[1] = y;
    obj->vars.chiron.homeZ = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->vars.chiron.wanderHeading = 0;
    obj->vars.chiron.wanderTimers = 0;
    obj->vars.chiron.spawnGroup = 0;
    obj->vars.chiron.hold.w = 0;
    obj->vars.chiron.pathPoint = 0;
    obj->unk_28 = 0;
    obj->dialogAnim = 0;
    obj->update = Chiron_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 400;
    obj->type = 0x28;
    obj->draw = ModelActor_Draw;
    obj->scale[0] = 17.0f;
    obj->scale[1] = 17.0f;
    obj->scale[2] = 17.0f;
    ModelActor_SetAnim(obj, 0x135, 0x100);
    obj->vars.chiron.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, gChironDialogs[gCurrentArea], NULL);
    gChironPaths[0].count = 5;
    gChironPaths[0].pts[0] = sChironPath1[0];
    gChironPaths[0].pts[1] = sChironPath1[1];
    gChironPaths[0].pts[2] = sChironPath1[2];
    gChironPaths[0].pts[3] = sChironPath1[3];
    gChironPaths[0].pts[4] = sChironPath1[4];
    gChironPaths[1].count = 4;
    gChironPaths[1].pts[0] = sChironPath2[0];
    gChironPaths[1].pts[1] = sChironPath2[1];
    gChironPaths[1].pts[2] = sChironPath2[2];
    gChironPaths[1].pts[3] = sChironPath2[3];
    gDialogVars.chironPath = 0;
    if (gDialogVars.chironStarted != 0) {
        gDialogVars.chironStep = 4;
        obj->worldPos[0] = -2826.0f;
        obj->worldPos[1] = 67.0f;
        obj->worldPos[2] = 3098.0f;
    }
    obj->radius = 150.0f;
    obj->height = 350.0f;
    obj->shadowSize = 200.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Chiron_Create);
#endif

/* Chiron: walks the path selected by dialog variable 0 (> 0), wanders around home (< 0) or
 * stands facing the player (0); plays his steps for the ground below him. */
void Chiron_Update(Object *obj) {
    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 2200) == 0) {
        Obj_SavePos(obj);
        gTriggers[obj->vars.chiron.triggerIndex].range = obj->vars.chiron.range;
        if (obj->dialogAnim == 1) {
            Obj_TurnToward(obj, gPlayer, 6);
            obj->dialogAnim = 0;
        } else if (gDialogVars.chironPath > 0) {
            Chiron_WalkPath(obj);
        } else if (gDialogVars.chironPath < 0) {
            Chiron_Wander(obj, obj->vars.chiron.wanderRadius, obj->vars.chiron.homeX, obj->vars.chiron.homeZ);
        } else {
            Obj_TurnToward(obj, gPlayer, 4);
            ModelActor_SetAnim(obj, 0x135, 0x100);
            ModelActor_AnimLoop(obj);
        }
        if (gFloorObject != NULL) {
            Npc_Footsteps(obj, gFloorObject->unk_D8);
        } else {
            Npc_Footsteps(obj, gFootstepSfx);
        }
    }
}

/* Chiron walks to point pathPoint of the path in dialog variable 0; after its last point clears
 * the variable and advances dialog variable 1. */
void Chiron_WalkPath(Object *obj) {
    s32 path = gDialogVars.chironPath - 1;
    f32 dx = obj->worldPos[0] - (s32)gChironPaths[path].pts[obj->vars.chiron.pathPoint].x;
    f32 dz = obj->worldPos[2] - (s32)gChironPaths[path].pts[obj->vars.chiron.pathPoint].z;

    if ((s32)sqrtf(dx * dx + dz * dz) < 100) {
        obj->vars.chiron.pathPoint++;
        if (obj->vars.chiron.pathPoint >= gChironPaths[path].count) {
            obj->vars.chiron.pathPoint = 0;
            gDialogVars.chironPath = 0;
            gDialogVars.chironStep++;
            return;
        }
    }
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
    ModelActor_SetAnim(obj, 0x136, 0x140);
    ModelActor_AnimLoop(obj);
    obj->vel[0] = MulSin(128, obj->rotY) * 8;
    obj->vel[2] = MulCos(128, obj->rotY) * 8;
    Obj_ApplyVelocity(obj);
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->worldPos[1] = obj->floorY = gFloorY;
}

/* Chiron wanders around (homeX, homeZ): walks with random turns, heads home when farther than
 * `radius`. wanderTimers = walk timer << 16 | turn timer, wanderHeading low half = heading.
 * NON_MATCHING: walk timer and heading swap $s2/$s3. */
#ifdef NON_MATCHING
void Chiron_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 heading;
    f32 dx;
    f32 dz;
    s32 dist;

    heading = obj->vars.chiron.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.chiron.wanderTimers >> 16;
    turnTimer = obj->vars.chiron.wanderTimers & 0xFFFF;
    hi48 = (u32)obj->vars.chiron.wanderHeading >> 16;
    if (walkTimer > 0) {
        walkTimer--;
        if (obj->anim == 0x136) {
            dx = obj->worldPos[0] - homeX;
            dz = obj->worldPos[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                heading = atan2s(dx, dz) & 0xFFFF;
                obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
            } else {
                turnTimer = RandRange(70, 190);
                heading = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            }
            obj->vel[0] = MulSin(120, obj->rotY) * 2;
            obj->vel[2] = MulCos(120, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 1);
            obj->worldPos[1] = obj->floorY = gFloorY;
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, 0x136, 0xA0);
        } else {
            ModelActor_SetAnim(obj, 0x135, 0x100);
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 70);
    }
    obj->vars.chiron.wanderHeading = (hi48 << 16) | heading;
    obj->vars.chiron.wanderTimers = (walkTimer << 16) | turnTimer;
    ModelActor_AnimLoop(obj);
}
#else
INCLUDE_ASM("src/game/actors/npc", Chiron_Wander);
#endif

/* Creates Aphrodite (model 0x29, type 0x2B) at (x, y, z); trigger "DLAPHRO_FIRSTCONTACT".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Aphrodite_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x29, x, y, z);

    D_800BCA38[0x29] = obj;
    gDialogCamTargets[4] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x2B;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x58;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x58, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLAPHRO_FIRSTCONTACT", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Aphrodite_Create);
#endif

/* Creates the scribe (model 0x2A, type 0x2C) at (x, y, z), hidden in area 0x31; trigger
 * "DLSCRIB_FIRST" in area 0x3B, else "DLSCRIB_SAVE".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Scribe_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2A, x, y, z);

    D_800BCA38[0x2A] = obj;
    gDialogCamTargets[5] = obj;
    if (gCurrentArea == 0x31) {
        obj->vars.npc.distanceFade = 0;
        obj->alpha = 0;
        obj->priority = 14;
    } else {
        obj->vars.npc.distanceFade = 1;
        obj->alpha = 0xFF;
        obj->priority = 2;
    }
    obj->worldPos[0] = x;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x2C;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x5C;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x5C, 0x100);
    if (gCurrentArea == 0x3B) {
        obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLSCRIB_FIRST", NULL);
    } else {
        obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLSCRIB_SAVE", NULL);
    }
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Scribe_Create);
#endif

/* Creates an NPC (model 0x2B, type 0x2D) at (x, y, z), without a trigger.
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_800597B4(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2B, x, y, z);

    D_800BCA38[0x2B] = obj;
    gDialogCamTargets[6] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x2D;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x55;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 130.0f;
    ModelActor_SetAnim(obj, 0x55, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_800597B4);
#endif

/* Creates the cat (model 0x2C, type 0x2E) at (x, y, z); trigger kind 3 "DLCAT_START".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Cat_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2C, x, y, z);

    D_800BCA38[0x2C] = obj;
    gDialogCamTargets[7] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.cat.sector = -1;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Cat_Update;
    obj->vars.cat.state = 0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x2E;
    obj->health = obj->maxHealth = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 100.0f;
    obj->vars.cat.triggerIndex = Trigger_Add(obj, 3, 0, 300, 0, "DLCAT_START", NULL);
    obj->vars.cat.homeSaved = 0;
    ModelActor_SetAnim(obj, 0x53, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Cat_Create);
#endif

/* The cat (state): 0 sits at home; when the player comes near it runs to gCatTarget
 * (1), waits there until the player is far (2), runs home (3; back to 1 if the player comes
 * near). With dialog variable 0x17 set it stays (5) until the player comes near, then clears
 * variable 0x18 (6). Once item 4 is owned it is parked out of the way.
 * NON_MATCHING: stack frame 0x10 smaller, register allocation. */
#ifdef NON_MATCHING
void Cat_Update(Object *obj) {
    u32 state = obj->vars.cat.state;

    ModelActor_AnimLoop(obj);
    if (gItems[4].count != 0) {
        obj->draw = Obj_NoOp;
        obj->worldPos[1] = 0.0f;
        obj->worldPos[0] = -10078.0f;
        obj->worldPos[2] = 2919.0f;
        return;
    }
    if (obj->vars.cat.homeSaved == 0) {
        obj->vars.cat.homeSaved = 1;
        gCatHome[0] = obj->worldPos[0];
        gCatHome[1] = obj->worldPos[1];
        gCatHome[2] = obj->worldPos[2];
    }
    if (obj->cooldown == 0) {
        Audio_PlaySfxAt(0x30, 0, 4000.0f, obj->worldPos, 0);
        obj->cooldown = RandRange(40, 90);
    }
    switch (state) {
        case 0:
            if (Obj_Distance(obj, gPlayer, 0, 1) < 500) {
                if (gDialogVars.catSearch == 0) {
                    gCatHome[0] = obj->worldPos[0];
                    gCatHome[1] = obj->worldPos[1];
                    gCatHomeHeading = obj->rotY;
                    gCatHomeToTarget[0] = gCatTarget[0] - gCatHome[0];
                    gCatHome[2] = obj->worldPos[2];
                    gCatHomeToTarget[2] = gCatTarget[2] - gCatHome[2];
                    state = 1;
                    obj->rotY = atan2s(gCatHomeToTarget[0], gCatHomeToTarget[2]);
                    ModelActor_SetAnim(obj, 0x54, 0x200);
                    obj->vars.cat.state = state;
                    return;
                }
                gTriggers[obj->vars.cat.triggerIndex].done = 0;
                state = 5;
            }
            break;
        case 1:
            gTriggers[obj->vars.cat.triggerIndex].done = 0;
            obj->vel[0] = MulSin(1100, obj->rotY);
            obj->vel[1] = 0.0f;
            obj->vel[2] = MulCos(1100, obj->rotY);
            Obj_ApplyVelocity(obj);
            if (Obj_DistanceXZ(obj, gCatTarget[0], gCatTarget[2]) < 100) {
                ModelActor_SetAnim(obj, 0x53, 0x100);
                state = 2;
            }
            break;
        case 2:
            obj->rotY = atan2s(gPlayer->worldPos[0] - obj->worldPos[0], gPlayer->worldPos[2] - obj->worldPos[2]);
            if (Obj_Distance(obj, gPlayer, 0, 1) > 2500) {
                state = 3;
                obj->rotY = atan2s(-gCatHomeToTarget[0], -gCatHomeToTarget[2]);
                ModelActor_SetAnim(obj, 0x54, 0x200);
                obj->vars.cat.state = state;
                return;
            }
            break;
        case 3:
            obj->vel[0] = MulSin(1100, obj->rotY);
            obj->vel[1] = 0.0f;
            obj->vel[2] = MulCos(1100, obj->rotY);
            Obj_ApplyVelocity(obj);
            if (Obj_Distance(obj, gPlayer, 0, 1) < 500) {
                state = 1;
                obj->rotY = atan2s(gCatHomeToTarget[0], gCatHomeToTarget[2]);
            } else if (Obj_DistanceXZ(obj, gCatHome[0], gCatHome[2]) < 100) {
                state = 0;
                obj->worldPos[0] = gCatHome[0];
                obj->worldPos[1] = gCatHome[1];
                obj->worldPos[2] = gCatHome[2];
                obj->rotY = gCatHomeHeading;
                ModelActor_SetAnim(obj, 0x53, 0x100);
                obj->vars.cat.state = state;
                return;
            }
            break;
        case 4:
            break;
        case 5:
            if (Obj_Distance(obj, gPlayer, 0, 1) < 300) {
                gDialogVars.catReturned = 0;
                state = 6;
            }
            break;
        case 6:
            break;
    }
    obj->vars.cat.state = state;
}
#else
INCLUDE_ASM("src/game/actors/npc", Cat_Update);
#endif

/* Sets up a townsperson object (type 0x1E).
 * NON_MATCHING: field stores are scheduled in another order. */
#ifdef NON_MATCHING
void Dummy_Init(Object *obj) {
    obj->type = 0x1E;
    obj->collision = 1;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->vars.dummy.knockdownDamage = 50;
    obj->vars.dummy.throwHeading = 0;
    obj->vars.dummy.hold.w = 0;
    obj->attachMtx = NULL;
    obj->health = obj->maxHealth = 100;
    obj->vars.dummy.weight = 100;
    obj->vars.dummy.variant = 0;
    obj->vars.dummy.speed = 0;
    obj->vars.dummy.spawnGroup = 0;
    obj->vars.dummy.hold.w = 0;
    obj->vars.dummy.unused58 = 0;
    obj->vars.dummy.knockState = 0;
    obj->unk_28 = 0;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->floorY = 1.0f;
    obj->radius = 120.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
}
#else
INCLUDE_ASM("src/game/actors/npc", Dummy_Init);
#endif

/* An attack by `attacker` (NULL: the player) on townsperson `obj`: pushes the attacker out of
 * a 150-unit radius; with `damage`, a hit within `range` (x, y, z) and `maxDist` that lands
 * from the front (Obj_InHitArc, `angle`) sets flashStep = `arg5`, plays the hit sound and, if
 * it hurts (Obj_TakeDamage), knocks the townsperson over (Dummy_KnockOver). Returns whether it
 * was hit.
 * NON_MATCHING: block layout of the early returns, register allocation. */
#ifdef NON_MATCHING
s32 Dummy_Hit(Object *obj, Object *attacker, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 arg6, s32 angle) {
    s32 push = TRUE;
    s32 hit = FALSE;
    s32 radiusX;
    s32 radiusY;
    s32 radiusZ;
    Object *source;
    f32 d;
    s32 dist;
    s32 diff;

    if ((obj->vars.dummy.hold.w & 0xFFFF) > 0) {
        return FALSE;
    }
    if (obj->health <= 0) {
        return FALSE;
    }
    source = attacker;
    if (attacker != NULL) {
        radiusX = 150;
        radiusZ = 150;
        radiusY = 500;
        d = source->worldPos[0] - obj->worldPos[0];
        if (fabsf(d) > radiusX) {
            if (!damage || fabsf(d) > range[0]) {
                return FALSE;
            }
            push = FALSE;
        }
        d = attacker->worldPos[2] - obj->worldPos[2];
        if (fabsf(d) > radiusZ) {
            if (!damage || fabsf(d) > range[2]) {
                return hit;
            }
            push = FALSE;
        }
        d = attacker->worldPos[1] - obj->worldPos[1];
        if (fabsf(d) > radiusY) {
            if (!damage || fabsf(d) > range[1]) {
                return hit;
            }
            push = FALSE;
        }
        dist = Obj_Distance(attacker, obj, 0, 0);
        if (dist > radiusX) {
            if (!damage || dist > maxDist) {
                return hit;
            }
            push = FALSE;
        }
        if (push) {
            Obj_PushOut(attacker, obj, radiusX, dist);
        }
    } else {
        source = gPlayer;
    }
    if (obj->vars.dummy.group == 0x5E && gTriggers[gTrigChironPoint8].done == 0) {
        return hit;
    }
    if (!damage) {
        return hit;
    }
    if (obj->update != Dummy_KnockOver && Obj_InHitArc(attacker, obj, angle, 0x8000)) {
        obj->unk_28 = 0xC4;
        obj->vars.dummy.flashStep = arg5;
        if (obj->cooldown == 0) {
            obj->cooldown = 4;
            Audio_PlaySfxAt(0x78, 0, 4000.0f, obj->worldPos, 0);
        }
        if (Obj_TakeDamage(attacker, obj, damage) && (obj->vars.dummy.knockState == -5 || obj->vars.dummy.knockState == 0)) {
            diff = WrapAngleS16(source->rotY - obj->rotY);
            if (diff < 0) {
                diff = -diff;
            }
            diff = 0x4000 - diff;
            if (diff < 0) {
                diff = -diff;
            }
            obj->vars.dummy.slideFrames = diff >> 11;
            if (Obj_InView(obj, source, 0x8000, 0)) {
                obj->vars.dummy.knockState = -2;
                obj->vars.dummy.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
            } else {
                obj->vars.dummy.knockState = -1;
                obj->vars.dummy.throwHeading = obj->rotY;
            }
            Dummy_KnockOver(obj);
        }
        hit |= TRUE;
    }
    return hit;
}
#else
INCLUDE_ASM("src/game/actors/npc", Dummy_Hit);
#endif

/* Knocked over (knockState): slides along throwHeading for slideFrames frames while tipping rotX to
 * +-0x4000 (-1 backwards, -2 forwards), finishes tipping (-3, -4), then (-6) counts towards
 * the triggers of groups 0x5F/0x5E (group) and fades out (Obj_FadeOut). */
void Dummy_KnockOver(Object *obj) {
    s32 boost = 0;

    if (obj->update != Dummy_KnockOver) {
        obj->update = Dummy_KnockOver;
    }
    Obj_SavePos(obj);
    if (obj->vars.dummy.knockState == -1 || obj->vars.dummy.knockState == -2) {
        if (gPlayer->anim == 0x14F) {
            boost = 700;
        }
        obj->vars.dummy.slideFrames--;
        obj->vel[0] = MulSin(boost + 1000, obj->vars.dummy.throwHeading);
        obj->vel[2] = MulCos(boost + 1000, obj->vars.dummy.throwHeading);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (obj->vars.dummy.knockState == -1) {
            obj->rotX += 0x700;
            if (obj->rotX > 0x4000) {
                obj->rotX = 0x4000;
            }
        } else {
            obj->rotX -= 0x700;
            if (obj->rotX < -0x4000) {
                obj->rotX = -0x4000;
            }
        }
        if (obj->vars.dummy.slideFrames <= 0) {
            if (obj->vars.dummy.knockState == -1) {
                obj->vars.dummy.knockState = -3;
            } else {
                obj->vars.dummy.knockState = -4;
            }
        }
    } else if (obj->vars.dummy.knockState == -3 || obj->vars.dummy.knockState == -4) {
        if (obj->vars.dummy.knockState == -3) {
            obj->rotX += 0x700;
            if (obj->rotX > 0x4000) {
                obj->rotX = 0x4000;
            }
        } else {
            obj->rotX -= 0x700;
            if (obj->rotX < -0x4000) {
                obj->rotX = -0x4000;
            }
        }
        if (obj->rotX <= -0x4000 || obj->rotX >= 0x4000) {
            obj->vars.dummy.knockState = -6;
        }
    } else if (obj->vars.dummy.knockState == -6) {
        if (obj->vars.dummy.group == 0x5F) {
            if (++gDummyThrowDown >= gDummyThrowCount && gTriggers[gTrigChironDummyThrowDone].activated == 0) {
                gTriggers[gTrigChironDummyThrowDone].activated = 1;
            }
        } else if (obj->vars.dummy.group == 0x5E) {
            if (++gDummyRunDown >= gDummyRunCount && gDummyRunTimer >= 0 && gTriggers[gTrigChironSucceed].done == 0
                && gTriggers[gTrigChironFail].done == 0) {
                gTriggers[gTrigChironSucceed].activated = 1;
            }
        }
        Obj_FadeOut(obj);
        obj->update = Obj_FadeOut;
    }
}

/* Fades the object out, then frees it. */
void Obj_FadeOut(Object *obj) {
    obj->collision = 0;
    obj->priority = 8;
    obj->alpha -= 6;
    if (obj->alpha <= 0) {
        obj->alpha = 1;
        obj->destroy(obj);
    }
}

/* Creates an NPC (model 0x2D, type 0x2F) at (x, y, z), without behaviour or trigger.
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_8005A608(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2D, x, y, z);

    D_800BCA38[0x2D] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Obj_NoOp;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x2F;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005A608);
#endif

/* Creates an NPC (model 0x2E, type 0x30) at (x, y, z); trigger "DLLG_START".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *LittleGirl_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2E, x, y, z);

    D_800BCA38[0x2E] = obj;
    gDialogCamTargets[9] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = LittleGirl_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x30;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 110.0f;
    ModelActor_SetAnim(obj, 0x4F, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLLG_START", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", LittleGirl_Create);
#endif

/* The "DLLG" NPC: animation 0x52 with an occasional sound 0x1D while dialog variable 0x18 is
 * 0, else animation 0x4F. */
void LittleGirl_Update(Object *obj) {
    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 2200) == 0) {
        Obj_SavePos(obj);
        gTriggers[obj->vars.npc.triggerIndex].range = obj->vars.npc.range;
        Obj_TurnToward(obj, gPlayer, 6);
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
            return;
        }
        ModelActor_AnimLoop(obj);
        if (gDialogVars.catReturned == 0) {
            ModelActor_SetAnim(obj, 0x52, 0x100);
            if (obj->cooldown == 0 && !(guRandom() & 3)) {
                Audio_PlaySfxAt(0x1D, 1, 4000.0f, obj->worldPos, 0);
                obj->cooldown = RandRange(120, 220);
            }
        } else {
            ModelActor_SetAnim(obj, 0x4F, 0x100);
        }
    }
}

/* Creates the mayor (model 0x2F, type 0x32) at (x, y, z); trigger "DLMAYOR_START". While
 * dialog variable 0x33 is 0 he has a glow (glow), a light (light) and a sound (sound).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Mayor_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x2F, x, y, z);
    f32 fx = x;
    f32 fy = y;
    f32 fz = z;
    Object *child;
    Object *sound;
    u8 color[3];

    D_800BCA38[0x2F] = obj;
    gDialogCamTargets[0xD] = obj;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[0] = fx;
    obj->worldPos[1] = fy;
    obj->worldPos[2] = fz;
    obj->floorY = fy;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x32;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x46;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x46, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLMAYOR_START", NULL);
    if (gDialogVars.mayorGem == 0) {
        child = func_80083B1C(0x70);
        child->worldPos[0] = fx;
        child->worldPos[1] = y + 20;
        child->worldPos[2] = fz;
        obj->vars.npc.glow = child;
        color[0] = 0;
        color[1] = 0;
        color[2] = 0xFF;
        color[0] = 0xFF;
        child = func_80081F48(NULL, color, 16, 16.0f);
        child->worldPos[0] = fx;
        child->worldPos[1] = y + 100;
        child->worldPos[2] = fz;
        obj->vars.npc.light = child;
        sound = SoundEmitter_Create(0x87, 1, 0);
        obj->sound = sound;
        sound->worldPos[0] = fx;
        sound->worldPos[1] = fy;
        sound->worldPos[2] = fz;
    } else {
        obj->vars.npc.glow = NULL;
        obj->sound = NULL;
    }
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Mayor_Create);
#endif

/* Shared update of the talking NPCs: adds the trigger of dialog D_800C7FA8[dialogIndex] once
 * (lateTrigger = -1); the mayor's glow and light fade out once dialog variable 0x33 is 1; faces
 * the player (except in area 0x31) and loops animation idleAnim. */
void Npc_Update(Object *obj) {
    Object *child;
    Object *light;

    if (obj->vars.npc.lateTrigger == -1) {
        obj->vars.npc.lateTrigger = Trigger_Add(obj, 6, 1, 400, 1, D_800C7FA8[obj->vars.npc.dialogIndex], NULL);
    }
    if (obj->vid == 0x2F && obj->vars.npc.glow != NULL && gDialogVars.mayorGem == 1) {
        if (obj->sound != NULL) {
            child = obj->sound;
            child->destroy(child);
            obj->sound = NULL;
            Audio_PlaySfxAt(0x86, 1, 4000.0f, obj->worldPos, 0);
        }
        light = obj->vars.npc.glow;
        light->alpha -= 12;
        if (light->alpha < 0) {
            light->alpha = 0;
        }
        light = obj->vars.npc.light;
        light->alpha -= 12;
        if (light->alpha < 0) {
            light->alpha = 0;
        }
    }
    if (gCurrentArea != 0x31) {
        if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 2200) != 0) {
            return;
        }
        Obj_TurnToward(obj, gPlayer, 6);
    }
    Obj_SavePos(obj);
    gTriggers[obj->vars.npc.triggerIndex].range = obj->vars.npc.range;
    if (obj->dialogAnim == 1) {
        obj->dialogAnim = 0;
    } else if (obj->vars.npc.idleAnim != 0) {
        ModelActor_SetAnim(obj, obj->vars.npc.idleAnim, 0x100);
        ModelActor_AnimLoop(obj);
    }
}

/* Creates Hephaestus (model 0x30, type 0x33) at (x, y, z); his trigger calls Hephaestus_Talk.
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Hephaestus_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x30, x, y, z);

    D_800BCA38[0x30] = obj;
    gDialogCamTargets[0x12] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->alpha = 0xFF;
    obj->vars.hephaestus.sector = -1;
    obj->vars.hephaestus.weight = 200;
    obj->worldPos[2] = z;
    obj->vars.hephaestus.workHeading = -100000;
    obj->unk_28 = 0;
    obj->update = Hephaestus_Update;
    obj->shadowSize = 125.0f;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x33;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    ModelActor_SetAnim(obj, 0x44, 0x100);
    obj->vars.hephaestus.triggerIndex = Trigger_Add(obj, 6, 1, 400, 0, NULL, Hephaestus_Talk);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Hephaestus_Create);
#endif

/* Hephaestus at work: keeps his heading (workHeading, the first one), strikes (animation 0x44,
 * hammer sound in frames 14..17) or pauses (0x43, 0x45); idle (0x42) while a dialog runs. */
void Hephaestus_Update(Object *obj) {
    if (obj->vars.hephaestus.workHeading == -100000) {
        obj->vars.hephaestus.workHeading = obj->rotY;
    }
    if (Actor_OutOfRange(obj, Obj_Distance(obj, gPlayer, 1, 1), 2200) == 0) {
        gTriggers[obj->vars.hephaestus.triggerIndex].range = obj->vars.hephaestus.range;
        switch (obj->anim) {
            case 0x43:
                obj->rotY = AngleApproach(obj->vars.hephaestus.workHeading, obj->rotY, 6);
                break;
            case 0x44:
                obj->rotY = AngleApproach(obj->vars.hephaestus.workHeading, obj->rotY, 6);
                if (obj->cooldown == 0 && !(obj->animTime < 14.0) && obj->animTime < 17.0) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x24, 0, 3000.0f, obj->worldPos, 0);
                    obj->cooldown = 3;
                }
                break;
        }
        if (obj->dialogAnim == 1) {
            obj->dialogAnim = 0;
            return;
        }
        if (gDialogActive != 0) {
            ModelActor_AnimLoop(obj);
            ModelActor_SetAnim(obj, 0x42, 0x100);
            return;
        }
        if (ModelActor_AnimOnce(obj) != 0) {
            switch (obj->anim) {
                case 0x44:
                    if (guRandom() % 3 == 0) {
                        ModelActor_RestartAnim(obj, 0x45, 0x100);
                    } else {
                        ModelActor_RestartAnim(obj, 0x44, 0x100);
                    }
                    break;
                case 0x43:
                case 0x45:
                    ModelActor_RestartAnim(obj, 0x44, 0x100);
                    break;
                default:
                    ModelActor_SetAnim(obj, 0x43, 0x100);
                    obj->rotY = AngleApproach(obj->vars.hephaestus.workHeading, obj->rotY, 6);
                    break;
            }
        }
    }
}

/* Hephaestus' trigger: once a dialog may start, stops the player and turns to him with
 * animation 0x40, then starts "DLHEPH_START" (frees the player if it does not start). */
void Hephaestus_Talk(Object *obj) {
    f32 dx;
    f32 dz;

    if (obj->update != Hephaestus_Talk) {
#if defined(VERSION_PAL)
        if (!Dialog_CanStart(0)) {
#else
        if (!Dialog_CanStart()) {
#endif
            return;
        }
        obj->update = Hephaestus_Talk;
        Player_TakeControl(gPlayer);
        ModelActor_SetAnim(obj, 0x40, 0x100);
    }
    dx = obj->worldPos[0] - gPlayer->worldPos[0];
    dz = obj->worldPos[2] - gPlayer->worldPos[2];
    obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0xC000) & 0xFFFF, obj->rotY, 6);
    if (ModelActor_AnimOnce(obj) != 0) {
        obj->rotY = AngleApproach(((atan2s(dx, dz) & 0xFFFF) + 0xC000) & 0xFFFF, obj->rotY, 1);
        obj->update = Hephaestus_Update;
        if (Dialog_LoadByName("DLHEPH_START") == 0) {
            Player_GiveControl(gPlayer);
        }
    }
}

/* Footsteps of a walking object (animation 0x136): step sound `fx` once per cycle inside
 * frames 8..24 and `fx + 1` once outside them; `fx` comes from the ground type `ground`
 * (-1: gFootstepSfx). */
void Npc_Footsteps(Object *obj, s32 ground) {
    f32 start;
    f32 end;
    s32 bank = 0;
    s32 fx = ground;

    if (fx == -1) {
        fx = gFootstepSfx;
    }
    switch (fx) {
        case 0x41:
            fx = 0x69;
            break;
        case 0x8B:
            fx = 0x6F;
            break;
        case 0x3D:
            fx = 0x67;
            break;
        case 0x47:
            fx = 0x6B;
            break;
        case 0x4B:
            fx = 0x6D;
            break;
    }
    start = 0.0f;
    if (obj->anim == 0x136) {
        start = 8.0f;
        end = 24.0f;
    }
    if (fx == 0x8B) {
        bank = 1;
    }
    if (start > 0.0f) {
        if (start <= obj->animTime && obj->animTime < end && gNpcStepAPlayed == 0) {
            gNpcStepAPlayed = 1;
            gNpcStepBPlayed = 0;
            Audio_PlaySfxAt(fx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((end <= obj->animTime || obj->animTime < start) && gNpcStepBPlayed == 0) {
            gNpcStepAPlayed = 0;
            gNpcStepBPlayed = 1;
            Audio_PlaySfxAt(fx + 1, bank, 5000.0f, obj->worldPos, 0);
        }
    }
}

/* Creates the baker (model 0x31, type 0x34) at (x, y, z); trigger "DLBAKER_START".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Baker_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x31, x, y, z);

    D_800BCA38[0x31] = obj;
    gDialogCamTargets[0xE] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x34;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x1A;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x1A, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLBAKER_START", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Baker_Create);
#endif

/* Creates Zeus (model 0x35, type 0x35) at (x, y, z); trigger "DLZEUS_START".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Zeus_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x35, x, y, z);

    D_800BCA38[0x35] = obj;
    gDialogCamTargets[0xF] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x35;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x18;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x18, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLZEUS_START", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Zeus_Create);
#endif

/* Creates the farmer (model 0x36, type 0x36) at (x, y, z); trigger "DLFARMR_START".
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *Farmer_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x36, x, y, z);

    D_800BCA38[0x36] = obj;
    gDialogCamTargets[0x10] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x36;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x10;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x10, 0x100);
    obj->vars.npc.triggerIndex = Trigger_Add(obj, 6, 1, 400, 1, "DLFARMR_START", NULL);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", Farmer_Create);
#endif

/* Creates an NPC (model 0x37, type 0x37) at (x, y, z); its trigger is added on its first
 * update (lateTrigger = -1, dialog D_800C7FA8[dialogIndex]).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_8005B854(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x37, x, y, z);

    D_800BCA38[0x37] = obj;
    gDialogCamTargets[0x11] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.npc.sector = -1;
    obj->vars.npc.lateTrigger = -1;
    obj->vars.npc.weight = 200;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = Npc_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x37;
    obj->health = obj->maxHealth = 1;
    obj->vars.npc.idleAnim = 0x14;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->shadowSize = 125.0f;
    ModelActor_SetAnim(obj, 0x14, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005B854);
#endif

/* Creates a roaming animal (model 0x33, type 0x3D) at (x, y, z); it walks between its start
 * (startX, startY, startZ) and three points set by its spawner (point).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_8005B994(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x33, x, y, z);

    D_800BCA38[0x33] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.roamer.sector = -1;
    obj->vars.roamer.startX = x;
    obj->vars.roamer.point[0][0] = 200;
    obj->vars.roamer.startY = y;
    obj->worldPos[1] = y;
    obj->vars.roamer.startZ = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->vars.roamer.arrived = 1;
    obj->vars.roamer.pointIndex = 0;
    obj->update = func_8005BACC;
    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x3D;
    obj->shadowSize = 0.0f;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    ModelActor_SetAnim(obj, 0x1F, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005B994);
#endif

/* Roaming animal: on arrival (arrived) picks one of the other three points (pointIndex),
 * copies it to target and walks there (Obj_MoveTowards).
 * NON_MATCHING: one temporary of the `% 4` in $a1 instead of $v0. */
#ifdef NON_MATCHING
void func_8005BACC(Object *obj) {
    s32 next;

    Obj_Distance(obj, gPlayer, 1, 1);
    Obj_SavePos(obj);
    if (obj->vars.roamer.arrived == 1) {
        next = (obj->vars.roamer.pointIndex + guRandom() % 3 + 1) % 4;
        switch (next) {
            case 0:
                obj->vars.roamer.arrived = 0;
                obj->vars.roamer.pointIndex = 0;
                obj->vars.roamer.target[0] = obj->vars.roamer.startX;
                obj->vars.roamer.target[1] = obj->vars.roamer.startY;
                obj->vars.roamer.target[2] = obj->vars.roamer.startZ;
                break;
            case 1:
                obj->vars.roamer.arrived = 0;
                obj->vars.roamer.pointIndex = next;
                obj->vars.roamer.target[0] = obj->vars.roamer.point[0][0];
                obj->vars.roamer.target[1] = obj->vars.roamer.point[0][1];
                obj->vars.roamer.target[2] = obj->vars.roamer.point[0][2];
                break;
            case 2:
                obj->vars.roamer.arrived = 0;
                obj->vars.roamer.pointIndex = next;
                obj->vars.roamer.target[0] = obj->vars.roamer.point[1][0];
                obj->vars.roamer.target[1] = obj->vars.roamer.point[1][1];
                obj->vars.roamer.target[2] = obj->vars.roamer.point[1][2];
                break;
            case 3:
                obj->vars.roamer.arrived = 0;
                obj->vars.roamer.pointIndex = next;
                obj->vars.roamer.target[0] = obj->vars.roamer.point[2][0];
                obj->vars.roamer.target[1] = obj->vars.roamer.point[2][1];
                obj->vars.roamer.target[2] = obj->vars.roamer.point[2][2];
                break;
        }
    }
    if (ModelActor_AnimOnce(obj) != 0 && !(guRandom() & 1)) {
        ModelActor_RestartAnim(obj, 0x1F, 0x100);
    }
    if (Obj_MoveTowards(obj, obj->vars.roamer.target[0], obj->vars.roamer.target[1], obj->vars.roamer.target[2], 600, 900, 24)) {
        obj->vars.roamer.arrived = 1;
    }
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005BACC);
#endif

/* Creates a hopping animal (model 0x32, type 0x3B) at (x, y, z), home (home).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_8005BC8C(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x32, x, y, z);

    D_800BCA38[0x32] = obj;
    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.hopper.sector = -1;
    obj->vars.hopper.weight = 200;
    obj->vars.hopper.home[0] = x;
    obj->vars.hopper.home[1] = y;
    obj->worldPos[1] = y;
    obj->vars.hopper.home[2] = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->vars.hopper.hopDone = 0;
    obj->unk_28 = 0;
    obj->update = func_8005BDD0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x3B;
    obj->shadowSize = 0.0f;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 50.0f;
    obj->height = 50.0f;
    ModelActor_SetAnim(obj, 0x1E, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005BC8C);
#endif

/* Hopping animal: moves while a hop runs; after a hop, hops again sometimes (1 in 60) or
 * always with the player within 300: away from the player when near, back home when farther
 * than 1000 from it, else in a random direction. */
void func_8005BDD0(Object *obj) {
    s32 dist = Obj_Distance(obj, gPlayer, 1, 1);
    s32 done;
    f32 dx;
    f32 dz;

    if (Actor_OutOfRange(obj, dist, 2200) == 0) {
        Obj_SavePos(obj);
        done = ModelActor_AnimOnce(obj);
        if (done == 1 && obj->vars.hopper.hopDone == 0) {
            obj->vel[0] = MulSin(1100, obj->rotY);
            obj->vel[2] = MulCos(1100, obj->rotY);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 1);
            obj->worldPos[1] = obj->floorY = gFloorY;
        }
        obj->vars.hopper.hopDone = done;
        if (done != 0 && (guRandom() % 60 == 0 || dist < 300)) {
            ModelActor_RestartAnim(obj, 0x1E, 0x100);
            if (dist < 300) {
                obj->rotY = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            } else {
                dx = obj->worldPos[0] - obj->vars.hopper.home[0];
                dz = obj->worldPos[2] - obj->vars.hopper.home[2];
                if ((s32)sqrtf(dx * dx + dz * dz) > 1000.0f) {
                    obj->rotY = (atan2s(dx, dz) + 0x8000) & 0xFFFF;
                } else {
                    obj->rotY = guRandom() % 65535;
                }
            }
        }
    }
}

/* Creates a small animal in model slot 0x34 (type 0x3C) at (x, y, z), home
 * (home).
 * NON_MATCHING: the x/y/z conversions are scheduled after other field stores. */
#ifdef NON_MATCHING
Object *func_8005C028(s32 x, s32 y, s32 z) {
    Object *obj = Obj_CreateModel(0x34);

    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.critter.weight = 200;
    obj->vars.critter.home[0] = x;
    obj->vars.critter.home[1] = y;
    obj->worldPos[1] = y;
    obj->vars.critter.home[2] = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->update = func_8005C128;
    obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 1;
    obj->type = 0x3C;
    obj->shadowSize = 0.0f;
    obj->radius = 50.0f;
    obj->height = 50.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/npc", func_8005C028);
#endif

/* Small animal: runs home when farther than 600 from it, away from the player within 300,
 * else every 20..60 frames picks a random heading and walks (1 in 3) or stands. */
void func_8005C128(Object *obj) {
    s32 dist = Obj_Distance(obj, gPlayer, 1, 1);
    f32 dx;
    f32 dz;

    if (Actor_OutOfRange(obj, dist, 2200) == 0) {
        Obj_SavePos(obj);
        if (obj->vars.critter.moveTimer != 0) {
            obj->vars.critter.moveTimer--;
        }
        dx = obj->worldPos[0] - obj->vars.critter.home[0];
        dz = obj->worldPos[2] - obj->vars.critter.home[2];
        if ((s32)sqrtf(dx * dx + dz * dz) > 600.0f) {
            obj->vars.critter.walking = 1;
            obj->vars.critter.heading = atan2s(dx, dz);
        } else if (dist < 300) {
            obj->vars.critter.moveTimer = 0;
            obj->vars.critter.walking = 1;
            obj->vars.critter.heading = (atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) + 0x8000) & 0xFFFF;
        } else if (obj->vars.critter.moveTimer == 0) {
            obj->vars.critter.moveTimer = RandRange(20, 60);
            obj->vars.critter.heading = guRandom() % 65535;
            if (guRandom() % 3 == 0) {
                obj->vars.critter.walking = 1;
            } else {
                obj->vars.critter.walking = 0;
            }
        }
        obj->rotY = AngleApproach(obj->vars.critter.heading, obj->rotY, 16);
        if (obj->vars.critter.walking != 0) {
            obj->vel[0] = MulSin(370, (obj->rotY + 0x8000) & 0xFFFF);
            obj->vel[2] = MulCos(370, (obj->rotY + 0x8000) & 0xFFFF);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 1);
            obj->worldPos[1] = obj->floorY = gFloorY;
        }
    }
}
