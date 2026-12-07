#include "common.h"
#include "ultra64.h"
#include "types/actor.h"
#include "types/object.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static f32 sThrowStrength;
s32 gZLatch;
s32 gClimbAnimSpeed; /* climbing animation speed */
s32 gInteractPressed;
s32 gStickAngle; /* stick angle */
s32 gStickWorldAngle; /* stick angle in the world */
LockOnEntry gLockOnList[10]; /* lock-on candidates, nearest first (LockOn_Next) */
s32 D_801460C8; /* 0: hit arcs are halved (Obj_InHitArc) */
Object *gReadableObject; /* readable object in front of the player */
s32 gZHeldFrames;
s32 gActiveSpell; /* spell cast: 1 C-right, 2 C-left, 4 C-down, 8 C-up */
s32 gLiftAnim;
s32 gJumpRequest; /* jump requested */
f32 gThrowSpeed;
Object *gThrownObject; /* object thrown last (Obj_Throw) */
s32 gNoAttackerFrames;
s32 gZPressed; /* Z pressed this frame */
s32 gBHeldFrames; /* frames B has been held */
s32 D_801460F4;
s32 gClimbStepDone;
s32 gBPressed;
s32 gLastShotFrame; /* frame of the last shot */
s32 gLiftAnimTimer;

#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/actors/cyclops.h"
#include "src/game/ui/dialog.h"
#include "src/game/actors/harpy.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/gfx/model.h"
#include "src/game/world/mojo.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/rumble.h"
#include "src/game/world/level.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/actors/wolf.h"
#include "src/game/actors/satyr.h"
#include "src/game/world/pushblock.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "src/game/actors/witch.h"
#include "types/actor.h"
#include "types/geometry.h"
#include "types/math.h"

extern Mtx gCarryMtx;

static s16 sLockOnIndex = 0;

/* Distance between two objects' positions, horizontal only unless `with3d`; stored in both
 * objects' dist when `store`. */
s32 Obj_Distance(Object *a, Object *b, s32 with3d, s32 store) {
    f32 dx = a->worldPos[0] - b->worldPos[0];
    f32 dz = a->worldPos[2] - b->worldPos[2];
    f32 dist;

    if (!with3d) {
        dist = sqrtf(dx * dx + dz * dz);
    } else {
        f32 dy = a->worldPos[1] - b->worldPos[1];
        dist = sqrtf(dx * dx + dz * dz + dy * dy);
    }
    if (store) {
        b->dist = a->dist = dist;
    }
    return dist;
}

/* Horizontal distance from the object to (x, z). */
s32 Obj_DistanceXZ(Object *obj, f32 x, f32 z) {
    f32 dx = obj->worldPos[0] - x;
    f32 dz = obj->worldPos[2] - z;

    return sqrtf(dx * dx + dz * dz);
}

/* Distance from the object to (x, y, z). */
s32 Obj_DistanceTo(Object *obj, f32 x, f32 y, f32 z) {
    f32 dx = obj->worldPos[0] - x;
    f32 dy = obj->worldPos[1] - y;
    f32 dz = obj->worldPos[2] - z;

    return sqrtf(dx * dx + dy * dy + dz * dz);
}

f32 Vec3_Distance(f32 *a, f32 *b) {
    f32 dx = a[0] - b[0];
    f32 dy = a[1] - b[1];
    f32 dz = a[2] - b[2];

    return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* Puts `a` at `num / den` of its horizontal offset from `b` (pushes it out of `b`), lands it,
 * and snaps it to the floor unless it is OBJ_TYPE_WITCH. */
void Obj_PushOut(Object *a, Object *b, s32 num, s32 den) {
    if (den > 0) {
        Obj_SavePos(a);
        a->worldPos[0] = b->worldPos[0] + (f32)num * (a->worldPos[0] - b->worldPos[0]) / (f32)den;
        a->worldPos[2] = b->worldPos[2] + (f32)num * (a->worldPos[2] - b->worldPos[2]) / (f32)den;
        gFloorY = a->floorY;
        Obj_MoveAndLand(a, 0);
        a->floorY = gFloorY;
        if (a->type != OBJ_TYPE_WITCH) {
            if (a->type == OBJ_TYPE_WARRIOR || a->type == OBJ_TYPE_THIEF || a->type == OBJ_TYPE_WOLF || a->type == OBJ_TYPE_MINOTAUR) {
                Actor_FloorHazard(a);
            }
            a->worldPos[1] = gFloorY;
        }
    }
}

void PushBlock_Init(Object *obj) {
    obj->type = OBJ_TYPE_PUSH_BLOCK;
    obj->update = PushBlock_Update;
    obj->health = obj->maxHealth = 100;
    obj->vars.pushBlock.throwHeading = 0;
    obj->vars.pushBlock.hold.w = 0;
    obj->attachMtx = NULL;
    obj->collision = 1;
    obj->radius = 175.0f;
    obj->height = 300.0f;
}

/* Sets up an object as OBJ_TYPE_THROWABLE updated by Throwable_Update. */
void Throwable_Init(Object *obj) {
    obj->collision = 1;
    obj->type = OBJ_TYPE_THROWABLE;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->vars.throwable.dropItem = -1;
    obj->vars.throwable.throwHeading = 0;
    obj->vars.throwable.hold.w = 0;
    obj->update = Throwable_Update;
    obj->floorY = 1.0f;
    obj->radius = 150.0f;
    obj->height = 300.0f;
}

/* Flight of a thrown object, by hold.w: 0 idle (returns 0), 1 held (returns 1), 2 launch
 * (speed from the weight, strength from the player), 3 in the air at throwHeading
 * (-999999: straight down) until it lands, then 5 frames of sliding; returns 2 while moving.
 * On landing an OBJ_TYPE_THROWABLE object of kind 0..2 or 7 breaks into the piece model
 * gBreakableActors[8 + kind] (gBreakableActors[7] for kind 7), and a splash or dust effect is
 * spawned. */
s32 Throwable_Fly(Object *obj) {
    s32 state = obj->vars.actor.hold.w;
    u8 color[3];
    s32 landed;

    if (state == 0) {
        return 0;
    }
    if (state == 1) {
        return 1;
    }
    Obj_SavePos(obj);
    if (gThrowSpeed == -1.0) {
        s32 weight = obj->vars.actor.weight;

        if (weight < 200) {
            weight = 200;
        }
        weight -= 200;
        weight = weight / 9800.0f * 300.0f + 200.0f;
        gThrowSpeed = 125.0f / weight;
    }
    if (state == 2) {
        s32 vy;

        vy = gThrowSpeed * 3800.0f;
        obj->floorY = obj->worldPos[1] = obj->worldPos[1] + 1.0f;
        if (vy < 0) {
            vy = 0;
        }
        obj->vel[1] = vy;
        if (gPlayer->vid == MSLOT_HERCULES_1 || gPlayer->vid == MSLOT_HERCULES_2) {
            state = 3;
            sThrowStrength = gPlayer->vars.hercules.stickMag / 82.0f;
        } else {
            state = 3;
            sThrowStrength = 1.0f;
        }
        obj->vars.actor.hold.w = state;
    } else if (state == 3) {
        if (obj->vars.actor.throwHeading != -999999) {
            obj->vel[0] = MulSin((sThrowStrength * 3000.0f + 1500.0f) * gThrowSpeed, obj->vars.actor.throwHeading);
            obj->vel[2] = MulCos((sThrowStrength * 3000.0f + 1500.0f) * gThrowSpeed, obj->vars.actor.throwHeading);
            obj->worldPos[0] += obj->vel[0] * gDeltaTicks / 100.0f;
            obj->worldPos[2] += obj->vel[2] * gDeltaTicks / 100.0f;
        }
        obj->vel[1] -= gDeltaTime * 11500.0f;
        obj->worldPos[1] += obj->vel[1] * gDeltaTime;
        gFloorY = obj->floorY;
        landed = Obj_MoveAndLand(obj, 0);
        obj->floorY = gFloorY;
        if (gWallObject != NULL) {
            obj->vars.actor.throwHeading = -999999;
        }
        if (obj->type == OBJ_TYPE_WARRIOR || obj->type == OBJ_TYPE_THIEF || obj->type == OBJ_TYPE_WOLF || obj->type == OBJ_TYPE_MINOTAUR) {
            Actor_FloorHazard(obj);
        }
        if (landed) {
            obj->vel[1] = 0.0f;
            state = (obj->vars.actor.throwHeading != -999999) ? 5 : 0;
            obj->worldPos[1] = gFloorY;
            if (obj->type == OBJ_TYPE_THROWABLE && (obj->vars.throwable.kind < 3 || obj->vars.throwable.kind == 7)) {
                Object *piece;

                obj->draw = Obj_NoOp;
                if (obj->vars.throwable.kind == 0 || obj->vars.throwable.kind == 7) {
                    Audio_PlaySfxAt(SFX0_UNK_123, 0, 6000.0f, obj->worldPos, 0);
                } else {
                    Audio_PlaySfxAt(SFX0_UNK_122, 0, 6000.0f, obj->worldPos, 0);
                }
                obj->collision = 0;
                if (obj->vars.throwable.kind < 3) {
                    piece = gBreakableActors[8 + obj->vars.throwable.kind];
                    ModelActor_RestartAnim(piece, obj->vars.throwable.kind + 3, 256);
                } else {
                    piece = gBreakableActors[7];
                    ModelActor_RestartAnim(piece, ANIM_UNK_6, 384);
                }
                piece->draw = ModelActor_Draw;
                piece->alpha = 0xFF;
                piece->update = BreakAnim_Update;
                piece->vars.breakAnim.host = obj;
                piece->worldPos[0] = obj->worldPos[0];
                piece->worldPos[1] = obj->worldPos[1];
                piece->worldPos[2] = obj->worldPos[2];
                piece->rotY = obj->rotY;
                piece->rotZ = obj->rotZ;
                piece->rotX = obj->rotX;
            }
            if ((gFloorObject != NULL && gFloorObject->vars.prop.floorKind == -998) || gSurfaceObject != NULL) {
                color[1] = 0xFF;
                color[2] = 0xFF;
                color[0] = 0xFF;
                if (gSurfaceObject != NULL) {
                    color[0] = gSurfaceObject->vars.surface.color[0];
                    color[1] = gSurfaceObject->vars.surface.color[1];
                    color[2] = gSurfaceObject->vars.surface.color[2];
                }
                if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                }
                Ripple_Create(obj, color);
                Audio_PlaySfxAt(SFX0_UNK_128, 0, 6000.0f, obj->worldPos, 0);
                Splash_Create(obj, color, 1);
            } else {
                if (obj->type != OBJ_TYPE_THROWABLE || obj->vars.throwable.kind >= 3) {
                    Audio_PlaySfxAt(SFX0_UNK_67, 0, 10000.0f, obj->worldPos, 0);
                }
                ParticleGen_Create(3, obj->worldPos, &obj->rotY, 4, 0, 0, (Object *)6,
                              (Object *)obj->vars.actor.weight, 0, 160, 0, NULL, 0);
            }
        }
        obj->vars.actor.hold.w = state;
    } else if (state >= 4) {
        state--;
        if (obj->vars.actor.throwHeading != -999999) {
            obj->vel[0] = MulSin((sThrowStrength * 3000.0f + 1800.0f) * gThrowSpeed, obj->vars.actor.throwHeading);
            obj->vel[2] = MulCos((sThrowStrength * 3000.0f + 1800.0f) * gThrowSpeed, obj->vars.actor.throwHeading);
            obj->worldPos[0] += obj->vel[0] * gDeltaTicks / 100.0f;
            obj->worldPos[2] += obj->vel[2] * gDeltaTicks / 100.0f;
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 0);
            obj->floorY = gFloorY;
            if (gWallObject != NULL) {
                obj->vars.actor.throwHeading = -999999;
                state = 0;
            }
            if (obj->type == OBJ_TYPE_WARRIOR || obj->type == OBJ_TYPE_THIEF || obj->type == OBJ_TYPE_WOLF || obj->type == OBJ_TYPE_MINOTAUR) {
                Actor_FloorHazard(obj);
            }
        } else {
            state = 0;
        }
        if (state == 3) {
            state = 0;
        }
        obj->vars.actor.hold.w = state;
    } else {
        obj->vars.actor.hold.w = state;
    }
    return 2;
}

/* `obj` is picked up by `carrier`: holding state 1, carried by Carried_Update, drawn by the
 * model's own draw function. */
void Obj_PickUp(Object *obj, Object *carrier) {
    obj->unk_28 = 0;
    if (obj->vars.actor.weight == 0) {
        obj->vars.actor.weight = 200;
    }
    if (obj->vars.actor.flashStep < 0) {
        obj->vars.actor.flashStep = 0;
    }
    obj->vars.actor.hold.w = 1;
    obj->update = Carried_Update;
    obj->collision = 0;
    carrier->vars.actor.hold.carried = obj;
    gThrowSpeed = -1.0f;
    switch (obj->type) {
        case OBJ_TYPE_DUMMY:
        case OBJ_TYPE_THROWABLE:
            obj->anim = -1;
            obj->draw = Obj_DrawAttached;
            break;
        case OBJ_TYPE_WARRIOR:
            obj->vars.actor.downTimer = 0;
            obj->draw = Warrior_DrawHeld;
            break;
        case OBJ_TYPE_THIEF:
        case OBJ_TYPE_SATYR:
            obj->vars.actor.downTimer = 0;
            obj->draw = ModelActor_DrawAttached;
            break;
        default:
            obj->draw = ModelActor_DrawAttached;
            break;
    }
}

/* Releases the object `carrier` holds: it gets its own update function back by type. */
void Obj_Release(Object *carrier) {
    Object *held = carrier->vars.actor.hold.carried;

    if (held == NULL) {
        carrier->vars.actor.hold.carried = NULL;
    } else {
        held->collision = 0;
        held->vars.actor.hold.w = 0;
        carrier->vars.actor.hold.carried = NULL;
        held->draw = ModelActor_Draw;
        switch (held->type) {
            case OBJ_TYPE_MINOTAUR:
                held->update = Minotaur_Update;
                break;
            case OBJ_TYPE_CYCLOPS:
                held->update = Cyclops_Update;
                break;
            case OBJ_TYPE_WARRIOR:
                if (held->vid == MSLOT_ARES && held->vars.warrior.phase.ares == 1) {
                    held->update = Ares_SummonWaves;
                } else if (held->vid == MSLOT_ARES && held->vars.warrior.phase.ares == 2) {
                    held->update = Ares_Split;
                } else {
                    held->update = Warrior_Update;
                }
                held->draw = Warrior_Draw;
                break;
            case OBJ_TYPE_THIEF:
                held->update = Thief_Update;
                break;
            case OBJ_TYPE_SATYR:
                held->update = Satyr_Update;
                break;
            case OBJ_TYPE_DUMMY:
            case OBJ_TYPE_THROWABLE:
                held->update = Obj_FallToFloor;
                held->draw = (void (*)(Object *))Obj_DrawModelProp;
                break;
            default:
                held->update = Obj_NoOp;
                held->draw = (void (*)(Object *))Obj_DrawModelProp;
                break;
        }
    }
}

/* Puts down what `carrier` holds (Obj_Release); `throwIt` throws it (Actor_PlaceInFront). In area 0,
 * an object with liftKind == -99 marks the current trigger when gDialogVars.chironStep is 1. */
void Obj_PutDown(Object *carrier, s32 throwIt) {
    Object *held = carrier->vars.actor.hold.carried;

    if (held == NULL) {
        carrier->vars.actor.hold.carried = NULL;
        return;
    }
    if (gCurrentArea == AREA_FARM && held->vars.throwable.liftKind == -99) {
        if (gTriggers[gTrigChironDropRock].activated == 0 && gDialogVars.chironStep == 1) {
            gTriggers[gTrigChironDropRock].activated = gDialogVars.chironStep;
        }
    }
    Obj_Release(carrier);
    if (held->type == OBJ_TYPE_THROWABLE && held->vars.throwable.kind == 2) {
        Audio_PlaySfxAt(SFX0_UNK_122, 0, 6000.0f, carrier->worldPos, 0);
    }
    if (throwIt) {
        Actor_PlaceInFront(carrier, held);
    }
}

/* Throws the object `carrier` holds: it starts its flight (state 2 of Throwable_Fly) from the
 * carrier's hand (or from the carrier's position raised by its height, for OBJ_TYPE_THROWABLE), heading
 * the carrier's way, and becomes gThrownObject. Carried actors take damage from the throw. */
void Obj_Throw(Object *carrier) {
    s32 heldW = carrier->vars.actor.hold.w;
    s32 height = 0;

    if (heldW != 0) {
        Object *held = (Object *)heldW;

        held->vars.actor.hold.w = 2;
        held->draw = ModelActor_Draw;
        switch (held->type) {
            case OBJ_TYPE_THROWABLE:
                held->draw = (void (*)(Object *))Obj_DrawModelProp;
                height = carrier->height;
                break;
            case OBJ_TYPE_DUMMY:
                held->draw = (void (*)(Object *))Obj_DrawModelProp;
                held->shadowSize = 0.0f;
                break;
            case OBJ_TYPE_MINOTAUR:
            case OBJ_TYPE_THIEF:
            case OBJ_TYPE_SATYR:
                Obj_TakeDamage(carrier, held, 200);
                break;
            case OBJ_TYPE_WARRIOR:
                switch (held->vid) {
                    case MSLOT_UNK_14:
                    case MSLOT_UNK_15:
                    case MSLOT_UNK_16:
                    case MSLOT_UNK_17:
                    case MSLOT_UNK_18:
                    case MSLOT_ARES:
                    case MSLOT_UNK_23:
                    case MSLOT_UNK_24:
                    case MSLOT_UNK_25:
                    case MSLOT_MORRIGAN:
                    case MSLOT_UNK_27:
                    case MSLOT_UNK_28:
                    case MSLOT_UNK_29:
                    case MSLOT_UNK_30:
                    case MSLOT_UNK_31:
                    case MSLOT_UNK_32:
                        Obj_TakeDamage(carrier, held, 300);
                        break;
                    case MSLOT_UNK_20:
                        Obj_TakeDamage(carrier, held, 400);
                        break;
                    case MSLOT_SKELETON:
                        Obj_TakeDamage(carrier, held, 500);
                        break;
                }
                held->draw = Warrior_Draw;
                break;
        }
        if (height == -1) {
            Obj_GetMtxWorldPos(carrier, held->worldPos, &gCarryMtx, 0);
        } else {
            held->worldPos[0] = carrier->worldPos[0];
            held->worldPos[1] = carrier->worldPos[1] + height;
            held->worldPos[2] = carrier->worldPos[2];
        }
        held->vars.actor.throwHeading = carrier->rotY;
        gThrownObject = held;
        held->rotY = (carrier->rotY - 0x8000) & 0xFFFF;
        carrier->vars.actor.hold.w = 0;
    }
}

/* Per-frame update of a carried or thrown object (update while carried). While it flies
 * (Throwable_Fly) carried actors play their held/thrown animations and hit what they meet
 * (Obj_BumpActors); the Minotaur regains health and breaks free when downTimer runs out. Once it
 * stops, each actor type gets up and returns to its own update. */
void Carried_Update(Object *obj) {
    s32 result;
    s32 damage;

    if ((obj->vars.actor.hold.w & 0xFFFF) > 0) {
        result = Throwable_Fly(obj);
        switch (obj->type) {
            case OBJ_TYPE_MINOTAUR:
                obj->health += 5;
                if (obj->health > obj->maxHealth) {
                    obj->health = obj->maxHealth;
                }
                if (obj->vars.actor.downTimer != 0) {
                    obj->vars.actor.downTimer--;
                    ModelActor_AnimLoop(obj);
                    if (result == 2) {
                        ModelActor_SetAnim(obj, ANIM_UNK_159, 400);
                        Obj_BumpActors(obj, 200, 200, 200, 200, 1000);
                    } else if (obj->vars.actor.downTimer < 40) {
                        ModelActor_SetAnim(obj, ANIM_UNK_155, 400);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_UNK_163, 256);
                    }
                } else {
                    Obj_PutDown(gPlayer, 1);
                }
                break;
            case OBJ_TYPE_WARRIOR:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, obj->vars.actor.animBase + 203, 400);
                    switch (obj->vid) {
                        case MSLOT_UNK_14:
                        case MSLOT_UNK_15:
                        case MSLOT_UNK_16:
                        case MSLOT_UNK_17:
                        case MSLOT_UNK_18:
                        case MSLOT_ARES:
                        case MSLOT_UNK_23:
                        case MSLOT_UNK_24:
                        case MSLOT_UNK_25:
                        case MSLOT_MORRIGAN:
                        case MSLOT_UNK_27:
                        case MSLOT_UNK_28:
                        case MSLOT_UNK_29:
                        case MSLOT_UNK_30:
                        case MSLOT_UNK_31:
                        case MSLOT_UNK_32:
                            damage = 500;
                            break;
                        case MSLOT_UNK_20:
                        case MSLOT_SKELETON:
                            damage = 800;
                            break;
                    }
                    Obj_BumpActors(obj, 100, 100, 100, 100, damage);
                } else {
                    ModelActor_SetAnim(obj, obj->vars.actor.animBase + 198, 400);
                }
                break;
            case OBJ_TYPE_THIEF:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, ANIM_THIEF_KNOCKED_FORWARD, 256);
                    Obj_BumpActors(obj, 100, 100, 100, 100, 400);
                } else {
                    ModelActor_SetAnim(obj, ANIM_THIEF_KNOCKED_BACK, 256);
                }
                break;
            case OBJ_TYPE_SATYR:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, ANIM_SATYR_KNOCKED_FORWARD, 256);
                    Obj_BumpActors(obj, 100, 100, 100, 100, 600);
                } else {
                    ModelActor_SetAnim(obj, ANIM_SATYR_KNOCKED_BACK, 256);
                }
                break;
            default:
                if (result == 2) {
                    Obj_BumpActors(obj, 150, 150, 150, 150, obj->vars.actor.weight * 2);
                }
                break;
        }
    } else {
        obj->collision = 0;
        switch (obj->type) {
            case OBJ_TYPE_SATYR:
                if (obj->health <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, ANIM_SATYR_FALL1, 300);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_SATYR_FALL2, 300);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, ANIM_SATYR_GET_UP1, 300);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_SATYR_GET_UP2, 300);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->update = Satyr_Update;
                }
                break;
            case OBJ_TYPE_MINOTAUR:
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->floorY = gFloorY;
                ModelActor_SetAnim(obj, ANIM_UNK_160, 256);
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->update = Minotaur_Update;
                    Actor_FloorHazard(obj);
                }
                break;
            case OBJ_TYPE_WARRIOR:
                if (obj->health <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, obj->vars.actor.animBase + 204, 384);
                    } else {
                        ModelActor_SetAnim(obj, obj->vars.actor.animBase + 205, 384);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, obj->vars.actor.animBase + 206, 256);
                    } else {
                        ModelActor_SetAnim(obj, obj->vars.actor.animBase + 207, 256);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    if (obj->vid == MSLOT_ARES) {
                        if (obj->vars.warrior.phase.ares == 1) {
                            obj->update = Ares_SummonWaves;
                        } else if (obj->vars.warrior.phase.ares == 2) {
                            obj->update = Ares_Split;
                        } else {
                            obj->update = Warrior_Update;
                        }
                    } else {
                        obj->update = Warrior_Update;
                    }
                }
                break;
            case OBJ_TYPE_THIEF:
                if (obj->health <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, ANIM_THIEF_FALL1, 384);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_THIEF_FALL2, 384);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, ANIM_THIEF_GET_UP1, 256);
                    } else {
                        ModelActor_SetAnim(obj, ANIM_THIEF_GET_UP2, 256);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->update = Thief_Update;
                }
                break;
            case OBJ_TYPE_THROWABLE:
                if (gCurrentArea == AREA_FARM && obj->vars.throwable.liftKind == -1 &&
                    (gDialogVars.chironStep == 1 || gDialogVars.chironStep == 2)) {
                    if (++gDialogVars.rocksThrown >= 8) {
                        gTriggers[gTrigChironRocksDone].activated = 1;
                    }
                    if (gTriggers[gTrigChironThrow].activated == 0 && gDialogVars.chironStep == 1) {
                        gTriggers[gTrigChironThrow].activated = gDialogVars.chironStep;
                    }
                }
                obj->update = Obj_NoOp;
                break;
            case OBJ_TYPE_DUMMY: {
                s32 diff;
                s32 offset;

                obj->update = Obj_NoOp;
                obj->health = 0;
                diff = WrapAngleS16(obj->vars.dummy.throwHeading - obj->rotY);
                offset = 0x4000 - ABS(diff);
                obj->vars.dummy.slideFrames = ABS(offset) >> 11;
                if (Obj_InView(obj, gPlayer, 0x8000, 0) ? !Obj_CanMoveBack(obj)
                                                               : Obj_CanMoveForward(obj)) {
                    obj->vars.dummy.knockState = -1;
                    obj->vars.dummy.throwHeading = obj->rotY;
                } else {
                    obj->vars.dummy.knockState = -2;
                    obj->vars.dummy.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
                }
                Dummy_KnockOver(obj);
                obj->update = Dummy_KnockOver;
                break;
            }
            default:
                obj->update = Obj_NoOp;
                break;
        }
        obj->vel[1] = 0.0f;
    }
}

/* Stores in other->viewAngle the angle of `other` seen from `obj`, relative to obj's heading;
 * returns whether it is on the positive side (0 when `other` has no health left). */
s32 Obj_SideOf(Object *obj, Object *other) {
    s32 angle;

    if (other->health > 0) {
        angle = WrapAngleS16(atan2s(other->worldPos[0] - obj->worldPos[0], other->worldPos[2] - obj->worldPos[2]) -
                             obj->rotY);
        other->viewAngle = angle;
        return angle >= 0;
    }
    return 0;
}

/* Whether `target` lies within the cone `fov` wide around obj's heading (the absolute angle is
 * stored in target->viewAngle) and, if `checkSight`, nothing blocks the line between their heads
 * (positions raised by height). A target with max health but none left only counts as
 * OBJ_TYPE_CYCLOPS. */
s32 Obj_InView(Object *obj, Object *target, s32 fov, s32 checkSight) {
    s32 angle;

    if (target->maxHealth > 0 && target->type != OBJ_TYPE_CYCLOPS && target->health <= 0) {
        return 0;
    }
    angle = WrapAngleS16(atan2s(target->worldPos[0] - obj->worldPos[0], target->worldPos[2] - obj->worldPos[2]) -
                         obj->rotY);
    target->viewAngle = ABS(angle);
    if (target->viewAngle > fov >> 1) {
        return 0;
    }
    if (checkSight) {
        obj->worldPos[1] += obj->height;
        target->worldPos[1] += target->height;
        if (Collision_SegmentBlocked((Vec3f *)obj->worldPos, (Vec3f *)target->worldPos)) {
            obj->worldPos[1] -= obj->height;
            target->worldPos[1] -= target->height;
            return 0;
        }
        obj->worldPos[1] -= obj->height;
        target->worldPos[1] -= target->height;
    }
    return 1;
}

/* Whether (targetX, targetZ) lies within the cone of width `range` (16-bit angle) around
 * `angle` as seen from (x, z). */
s32 PointInCone(f32 x, f32 z, s32 angle, f32 targetX, f32 targetZ, s32 range) {
    s32 diff = WrapAngleS16(atan2s(targetX - x, targetZ - z) - angle);

    return ABS(diff) <= (range >> 1);
}

/* Whether `target` is alive, within `dist` (3D) of `obj` and inside the cone of width `angle`
 * around obj's heading. */
s32 Obj_CanHit(Object *obj, Object *target, s32 angle, s32 dist) {
    s32 diff;

    if (target->health <= 0 || dist < Obj_Distance(target, obj, 1, 0)) {
        return FALSE;
    }
    diff = WrapAngleS16(atan2s(target->worldPos[0] - obj->worldPos[0], target->worldPos[2] - obj->worldPos[2]) - obj->rotY);
    return ABS(diff) <= (angle >> 1);
}

/* Whether `obj` and `target` face each other (each within the other's cone of width `angle`). */
s32 Obj_FacingEachOther(Object *obj, Object *target, s32 angle) {
    if (target == NULL || obj == NULL) {
        return FALSE;
    }
    if (!Obj_InView(obj, target, angle, 0) || !Obj_InView(target, obj, angle, 0)) {
        return FALSE;
    }
    return TRUE;
}

/* Nearest object of type lo..hi within `range` (horizontal) inside obj's cone of width `angle`;
 * when there is none and `orBehind`, the nearest one within `range` outside the cone. */
Object *Obj_FindNearestInCone(Object *obj, s32 lo, s32 hi, s32 range, s32 angle, s32 orBehind) {
    Object *best = NULL;
    Object *cur = NULL;
    Object *bestBehind = NULL;
    s32 bestBehindDist = range + 1;
    s32 bestDist = bestBehindDist;
    s32 dist;

    while ((cur = Obj_FindTypeRange(lo, hi, cur, 0)) != NULL) {
        if (Obj_InView(obj, cur, angle, 0)) {
            dist = Obj_Distance(cur, obj, 0, 0);
            if (dist < range && dist < bestDist) {
                best = cur;
                bestDist = dist;
            }
        } else if (best == NULL) {
            dist = Obj_Distance(cur, obj, 0, 0);
            if (dist < range && dist < bestBehindDist) {
                bestBehind = cur;
                bestBehindDist = dist;
            }
        }
    }
    if (orBehind) {
        return best != NULL ? best : bestBehind;
    }
    return best;
}

/* Nearest object of type lo..hi within `range` (horizontal) of `obj`; Obj_FindTypeRange's
 * flag is `arg4`; with `checkLine`, only objects not hidden behind a wall. */
Object *Obj_FindNearest(Object *obj, s32 lo, s32 hi, s32 range, s32 arg4, s32 checkLine) {
    Object *best = NULL;
    Object *cur = NULL;
    s32 bestDist = range + 1;
    s32 dist;

    while ((cur = Obj_FindTypeRange(lo, hi, cur, arg4)) != NULL) {
        if (checkLine && Collision_SegmentBlocked((Vec3f *)obj->worldPos, (Vec3f *)cur->worldPos)) {
            continue;
        }
        dist = Obj_Distance(cur, obj, 0, 0);
        if (dist < range && dist < bestDist) {
            best = cur;
            bestDist = dist;
        }
    }
    return best;
}

/* Lock-on cycling: collects the objects of type lo..hi within `range` of `obj` into
 * gLockOnList sorted by distance, then returns the next one after the previous choice (the
 * nearest when the nearest changed or the list wrapped). */
Object *LockOn_Next(Object *obj, Object *current, s32 lo, s32 hi, s32 range, s32 arg5) {
    Object *prevNearest;
    Object *cur = NULL;
    s32 count = 0;
    s32 i;
    s32 dist;

    prevNearest = gLockOnList[0].obj;
    for (i = 0; i < 10; i++) {
        gLockOnList[i].obj = NULL;
        gLockOnList[i].dist = range + 1;
    }
    Obj_Distance(current, obj, 0, 0);
    while ((cur = Obj_FindTypeRange(lo, hi, cur, arg5)) != NULL) {
        dist = Obj_Distance(cur, obj, 0, 0);
        if (dist < range) {
            gLockOnList[count].obj = cur;
            gLockOnList[count].dist = dist;
            count++;
        }
    }
    if (count >= 2) {
        LockOn_Sort(gLockOnList, 0, count);
        if (gLockOnList[0].obj != prevNearest || ++sLockOnIndex >= count) {
            sLockOnIndex = 0;
        }
        return gLockOnList[sLockOnIndex].obj;
    }
    return gLockOnList[0].obj;
}

/* Quicksort of list[left..right] by distance (K&R qsort). */
void LockOn_Sort(LockOnEntry *list, s32 left, s32 right) {
    s32 i;
    s32 last;

    if (left < right) {
        LockOn_Swap(list, left, (left + right) >> 1);
        last = left;
        for (i = left + 1; i <= right; i++) {
            if (list[i].dist < list[left].dist) {
                LockOn_Swap(list, ++last, i);
            }
        }
        LockOn_Swap(list, left, last);
        LockOn_Sort(list, left, last - 1);
        LockOn_Sort(list, last + 1, right);
    }
}

/* Swaps list[i] and list[j]. */
void LockOn_Swap(LockOnEntry *list, s32 i, s32 j) {
    LockOnEntry tmp;

    tmp.obj = list[i].obj;
    tmp.dist = list[i].dist;
    list[i].obj = list[j].obj;
    list[i].dist = list[j].dist;
    list[j].obj = tmp.obj;
    list[j].dist = tmp.dist;
}

/* `attacker` hits `target` for `damage`: unless the target is the player and is invulnerable
 * (gPlayerInvulnTimer, or shielded per character), rumbles for the player, lowers health (not
 * below 0) and shows the enemy health bar (not for OBJ_TYPE_PLAYER). Returns TRUE when the hit kills. */
s32 Obj_TakeDamage(Object *attacker, Object *target, s32 damage) {
    gNoAttackerFrames = 0;
    if (target->health > 0) {
        if (target == gPlayer) {
            if (gPlayerInvulnTimer != 0) {
                return FALSE;
            }
            switch (target->vid) {
                case MSLOT_HERCULES_1:
                case MSLOT_HERCULES_2:
                    if (target->vars.hercules.guarding != 0) {
                        return FALSE;
                    }
                    break;
                case MSLOT_IOLAUS_1:
                case MSLOT_IOLAUS_2:
                    if (target->vars.player.busy != 0) {
                        return FALSE;
                    }
                    break;
                case MSLOT_SERENA:
                default:
                    break;
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 3);
            Rumble_SendCmd(4, 0);
        }
        target->health -= damage;
        if (target->health < 0) {
            target->health = 0;
        }
        if (target->type != OBJ_TYPE_PLAYER) {
            gEnemyHealthBar->vars.enemyHealthBar.target = target;
            gEnemyHealthBar->vars.enemyHealthBar.health = target->health;
            gEnemyHealthBar->vars.enemyHealthBar.maxHealth = target->maxHealth;
            gEnemyHealthBar->vars.enemyHealthBar.timer = 160;
        }
        if (target->health == 0) {
            target->alpha = 0xFF;
            return TRUE;
        }
        if (target->hitDamage != 0) {
            target->hitFrames--;
        } else {
            target->hitFrames = 0;
        }
        target->hitDamage -= damage;
    }
    return FALSE;
}

/* Spawns the spinning daze effect (slot MSLOT_DAZE_FX, OBJ_TYPE_UNK_69) above `obj`; its height depends on
 * obj's type. */
void DazeFx_Spawn(Object *obj) {
    Object *fx = Obj_CreateModel(MSLOT_DAZE_FX);

    fx->update = DazeFx_Update;
    fx->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    fx->type = OBJ_TYPE_UNK_69;
    fx->vars.dazeFx.owner = obj;
    fx->alpha = 0xFF;
    fx->scale[0] += 128.0f;
    fx->scale[1] += 128.0f;
    fx->scale[2] += 128.0f;
    fx->rotY = RandRange(0, 0xFFFF);
    switch (obj->type) {
        case OBJ_TYPE_MINOTAUR:
        case OBJ_TYPE_CYCLOPS:
            fx->vars.dazeFx.height = 450;
            break;
        case OBJ_TYPE_DUMMY:
            fx->vars.dazeFx.height = 380;
            break;
        default:
            fx->vars.dazeFx.height = 330;
            break;
    }
}

/* Daze effect update: spins above its owner and destroys itself once the owner is
 * dead, gone, locked on by the player, or no longer dazed. */
void DazeFx_Update(Object *obj) {
    Object *owner = obj->vars.dazeFx.owner;
    s32 done = FALSE;

    if (owner != NULL) {
        if (owner->health <= 0 || gPlayer->vars.player.hold.carried == owner || owner->update == Actor_HeldUpdate ||
            owner->alpha == 0 || owner->draw == Obj_NoOp) {
            done = TRUE;
        }
    }
    if (obj->vars.dazeFx.owner == NULL) {
        done = TRUE;
    } else {
        obj->rotY = (obj->rotY + 0x1100) & 0xFFFF;
        obj->worldPos[0] = owner->worldPos[0];
        obj->worldPos[1] = owner->worldPos[1] + (f32)obj->vars.dazeFx.height;
        obj->worldPos[2] = owner->worldPos[2];
        if (owner->type == OBJ_TYPE_DUMMY) {
            if (owner->vars.dummy.knockState >= 0) {
                done = TRUE;
            }
        } else if (owner->vars.actor.downTimer <= 0) {
            done = TRUE;
        }
    }
    if (done) {
        obj->destroy(obj);
    }
}

/* Every other frame, finds the first actor (types OBJ_TYPE_WOLF..OBJ_TYPE_DUMMY, 38..55, OBJ_TYPE_FIRE) other than `obj`
 * whose position is within obj's box (half sizes `rangeX`, `rangeY`, `rangeZ`) and horizontal
 * distance `dist`, each widened by the actor's size; pushes it out of obj and applies the
 * actor's contact handler with `damage` (OBJ_TYPE_FIRE instead hurts obj). Returns that actor,
 * NULL if none; on the skipped frames it returns no value. */
Object *Obj_BumpActors(Object *obj, s32 rangeX, s32 rangeY, s32 rangeZ, s32 dist, s32 damage) {
    Object *other;
    Object *first;
    Object *end;
    s32 boxX;
    s32 boxY;
    s32 boxZ;
    s32 radius;
    s32 d;

    if (!(gFrameCount & 1)) {
        first = Obj_First(0);
        end = Obj_End(0);
        for (other = first; other <= end; other++) {
            if (other == obj) {
                continue;
            }
            do {
                switch (other->type) {
                    case OBJ_TYPE_CYCLOPS:
                        boxX = rangeX + 250;
                        boxY = rangeY + 250;
                        boxZ = rangeZ + 250;
                        radius = dist + 250;
                        break;
                    case OBJ_TYPE_MINOTAUR:
                    case OBJ_TYPE_THIEF:
                        boxX = rangeX + 150;
                        boxY = rangeY + 150;
                        boxZ = rangeZ + 150;
                        radius = dist + 150;
                        break;
                    case OBJ_TYPE_WOLF:
                        boxX = rangeX + 100;
                        boxY = rangeY + 50;
                        boxZ = rangeZ + 100;
                        radius = dist + 100;
                        break;
                    case OBJ_TYPE_WITCH:
                    case OBJ_TYPE_HARPY:
                    case OBJ_TYPE_WARRIOR:
                    case OBJ_TYPE_SATYR:
                    case OBJ_TYPE_DUMMY:
                        boxX = rangeX + 100;
                        boxY = rangeY + 100;
                        boxZ = rangeZ + 100;
                        radius = dist + 100;
                        break;
                    case OBJ_TYPE_FIRE:
                        boxX = rangeX;
                        boxY = rangeY;
                        radius = dist;
                        boxZ = rangeZ;
                        break;
                    default:
                        if (!IN_RANGE(other->type, 38, 56)) {
                            goto next;
                        }
                        boxX = rangeX + 200;
                        boxY = rangeY + 200;
                        boxZ = rangeZ + 200;
                        radius = dist;
                        radius += 200;
                        break;
                }
            } while (0);
            if (fabsf(obj->worldPos[0] - other->worldPos[0]) > boxX) {
                continue;
            }
            if (fabsf(obj->worldPos[2] - other->worldPos[2]) > boxZ) {
                continue;
            }
            if (fabsf(obj->worldPos[1] - other->worldPos[1]) > boxY) {
                continue;
            }
            d = Obj_Distance(obj, other, 0, 0);
            if (radius < d) {
                continue;
            }
            Obj_PushOut(other, obj, radius, d);
            switch (other->type) {
                case OBJ_TYPE_MINOTAUR:
                    Minotaur_Collide(other, NULL, NULL, 0, damage, 35, 0, TRUE);
                    break;
                case OBJ_TYPE_CYCLOPS:
                    Cyclops_Collide(other, NULL, NULL, 0, damage, 35, 0, TRUE, TRUE);
                    break;
                case OBJ_TYPE_WARRIOR:
                    Warrior_Collide(other, NULL, NULL, 0, damage, 35, 0, TRUE, TRUE, 0);
                    break;
                case OBJ_TYPE_THIEF:
                    Thief_Contact(other, NULL, NULL, 0, damage, 35, 0, TRUE, TRUE);
                    break;
                case OBJ_TYPE_WOLF:
                    Wolf_Contact(other, NULL, NULL, 0, damage, 35, 0, TRUE);
                    break;
                case OBJ_TYPE_DUMMY:
                    Dummy_Hit(other, NULL, NULL, 0, damage, 35, 0, TRUE);
                    break;
                case OBJ_TYPE_SATYR:
                    Satyr_Collide(other, NULL, NULL, 0, damage, 35, 0, TRUE, TRUE);
                    break;
                case OBJ_TYPE_WITCH:
                    Witch_Contact(other, NULL, NULL, 0, damage, 35, 0, TRUE);
                    break;
                case OBJ_TYPE_HARPY:
                    Harpy_Contact(other, NULL, NULL, 0, damage, 35, 0, TRUE);
                    break;
                case OBJ_TYPE_FIRE:
                    if (Obj_TakeDamage(other, obj, 25)) {
                        obj->unk_28 = 0;
                    }
                    break;
            }
            return other;
        next:;
        }
        return NULL;
    }
}

/* Turns obj's heading toward `target` by AngleApproach steps of `speed`. */
void Obj_TurnToward(Object *obj, Object *target, s32 speed) {
    s32 angle = atan2s(obj->worldPos[0] - target->worldPos[0], obj->worldPos[2] - target->worldPos[2]) & 0xFFFF;

    obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, speed);
}

/* Actor spawner (FOTENT*, OBJ_TYPE_BREAKABLE): state 0 waits until spawn group spawnGroup has a kill
 * to replace (gSpawnGroupKills[spawnGroup - 1]), 1 waits 105 frames, 2 spawns actor type actorType at
 * (spawnX, y, spawnZ) with the spawner's overrides and turns it to the player; spawnsLeft is the
 * number of spawns left (state 3 = done). */
void Spawner_Update(Object *obj) {
    Object *actor;

    switch (obj->vars.spawner.state) {
        case 0:
            if (gSpawnGroupKills[obj->vars.spawner.spawnGroup - 1] >= 0) {
                gSpawnGroupKills[obj->vars.spawner.spawnGroup - 1]--;
                obj->vars.spawner.delay = 105;
                obj->vars.spawner.state = 1;
                obj->vars.spawner.spawnsLeft--;
            }
            break;
        case 1:
            if (obj->vars.spawner.delay != 0) {
                obj->vars.spawner.delay--;
            } else {
                obj->vars.spawner.state = 2;
            }
            break;
        case 2:
            actor = actor_spawn(obj->vars.spawner.actorType, obj->vars.spawner.spawnX, obj->worldPos[1], obj->vars.spawner.spawnZ);
            if (actor != NULL) {
                actor->collision = 0;
                Actor_SetParams(actor, NULL, obj->vars.spawner.actorType);
                if (obj->vars.spawner.actorWeight != 0) {
                    actor->vars.actor.weight = obj->vars.spawner.actorWeight;
                }
                if (obj->vars.spawner.actorHealth != 0) {
                    actor->health = obj->vars.spawner.actorHealth;
                    actor->maxHealth = obj->vars.spawner.actorHealth;
                }
                actor->vars.actor.spawnGroup = obj->vars.spawner.spawnGroup;
                if (obj->vars.spawner.actorKnockdown != 0) {
                    actor->vars.actor.knockdownDamage = obj->vars.spawner.actorKnockdown;
                }
                if (obj->vars.spawner.actorRange != 0) {
                    actor->vars.actor.range = obj->vars.spawner.actorRange;
                }
                actor->vars.actor.dropItem = MSLOT_DINARS;
                switch (obj->vars.spawner.actorType) {
                    case ACTOR_UNK_2:
                    case ACTOR_UNK_50:
                        actor->vars.actor.dropAmount = 10;
                        break;
                    case ACTOR_UNK_34:
                        actor->vars.actor.dropAmount = 20;
                        break;
                    default:
                        actor->vars.actor.dropAmount = 5;
                        break;
                }
                actor->vars.actor.sector = -1;
                Obj_UpdateSector(actor, obj->vars.spawner.spawnX, obj->vars.spawner.spawnZ);
                Obj_TurnToward(actor, gPlayer, 1);
            }
            if (obj->vars.spawner.spawnsLeft <= 0) {
                obj->vars.spawner.state = 3;
            } else {
                obj->vars.spawner.state = 0;
            }
            break;
    }
}

/* Creates the model actor in slot MSLOT_UNK_63 at `src`'s position (OBJ_TYPE_UNK_69, update SpawnerModel_Update),
 * with src's rotX/rotZ and health, heading from src's headingDeg, animation 12. */
Object *Spawner_CreateModel(Object *src) {
    Object *obj = ModelActor_Create(MSLOT_UNK_63, src->worldPos[0], src->worldPos[1], src->worldPos[2]);

    obj->renderState = RenderState_Pack(0, 1, 2, 3, 0, 0, 1, 0);
    obj->rotZ = src->rotZ;
    obj->rotX = src->rotX;
    obj->rotY = src->vars.spawner.headingDeg * -0xFFFF / 360;
    obj->collision = 0;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->priority = 2;
    obj->type = OBJ_TYPE_UNK_69;
    obj->update = SpawnerModel_Update;
    obj->health = src->health;
    obj->maxHealth = src->maxHealth;
    ModelActor_SetAnim(obj, ANIM_UNK_12, 256);
    return obj;
}

/* Wrecked spawner model: plays the damage animation once per hit (ANIM_UNK_12..14 by remaining
 * health, ANIM_UNK_15 and a crash sound at 0), then fades out and is destroyed after the collapse. */
void SpawnerModel_Update(Object *obj) {
    if (obj->vars.damageModel.animDone == 0) {
        obj->vars.damageModel.animDone = ModelActor_AnimOnce(obj);
    } else if (obj->vars.damageModel.hitPending != 0) {
        obj->vars.damageModel.hitPending = 0;
        obj->vars.damageModel.animDone = 0;
        if (obj->health == 0) {
            ModelActor_SetAnim(obj, ANIM_UNK_15, 256);
            Audio_PlaySfxAt(SFX2_UNK_64, 2, 5000.0f, obj->worldPos, 0);
        } else {
            f32 max = obj->maxHealth;

            if ((s32)(max / 3.0f) >= obj->health) {
                ModelActor_SetAnim(obj, ANIM_UNK_14, 256);
            } else if ((s32)(max * 0.66f) >= obj->health) {
                ModelActor_SetAnim(obj, ANIM_UNK_13, 256);
            } else {
                ModelActor_RestartAnim(obj, ANIM_UNK_12, 256);
            }
        }
    }
    if (obj->vars.damageModel.animDone == 1 && obj->anim == ANIM_UNK_15) {
        obj->priority = 7;
        obj->alpha -= 6;
        if (obj->alpha <= 0) {
            obj->alpha = 0;
            obj->destroy(obj);
        }
    }
}

/* Destroyed spawner: kinds 1..3 (debrisKind) leave debris model MSLOT_UNK_60..62; otherwise fades out,
 * drops its item and is destroyed. */
void Spawner_Destroyed(Object *obj) {
    obj->collision = 0;
    if (obj->vars.breakable.debrisKind == 1) {
        Obj_SpawnDebris(obj, MSLOT_UNK_60, ANIM_UNK_9);
        obj->destroy(obj);
    } else if (obj->vars.breakable.debrisKind == 2) {
        Obj_SpawnDebris(obj, MSLOT_UNK_61, ANIM_UNK_10);
        obj->destroy(obj);
    } else if (obj->vars.breakable.debrisKind == 3) {
        Obj_SpawnDebris(obj, MSLOT_UNK_62, ANIM_UNK_11);
        obj->destroy(obj);
    } else {
        obj->priority = 8;
        obj->alpha -= 6;
        if (obj->alpha < 0) {
            obj->alpha = 0;
            Obj_DropItem(obj);
            obj->destroy(obj);
        }
    }
}

/* Hit handler of the spawner (Spawner_Update): creates its damage model on the first hit, takes
 * `damage` from `other`; destroyed → Spawner_Destroyed, else the model plays its hurt animation. */
s32 Spawner_Contact(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4) {
    s32 result = 0;
    Object *model;

    if (damage != 0 && (other == NULL || gWallObject == obj)) {
        obj->unk_28 = 0xC4;
        obj->vars.breakable.flashStep = arg3;
        if (obj->update == Spawner_Update && obj->vars.breakable.damageModel == NULL) {
            obj->draw = Obj_NoOp;
            obj->vars.breakable.damageModel = Spawner_CreateModel(obj);
        }
        if (Obj_TakeDamage(other, obj, damage)) {
            if (obj->cooldown == 0) {
                Audio_PlaySfxAt(guRandom() % 2 + 128, 1, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 5;
            }
            if (obj->vars.breakable.damageModel != NULL) {
                model = obj->vars.breakable.damageModel;
                model->unk_28 = 0;
                model->vars.damageModel.flashStep = arg3;
                model->vars.damageModel.hitPending = 1;
                model->health = 0;
            }
            obj->unk_28 = 0;
            obj->update = Spawner_Destroyed;
            Spawner_Destroyed(obj);
        } else if (obj->vars.breakable.damageModel != NULL) {
            if (obj->cooldown == 0) {
                Audio_PlaySfxAt(guRandom() % 2 + 128, 1, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 5;
            }
            model = obj->vars.breakable.damageModel;
            model->unk_28 = 0x94;
            model->vars.damageModel.flashStep = arg3;
            model->vars.damageModel.hitPending = 1;
            model->health = obj->health;
        }
        result |= 1;
        return result;
    }
}

/* Hit handler of the level objects held in gAstrGong0..gAstrGong2 (only flinch, set
 * gAstrFire's rise timer to 600) and gGrypStatue0..gGrypStatue3 (take damage; when destroyed call
 * GrypSlider_Update(slider) and Spawner_Destroyed). Needs `other` to face `obj` (Obj_InHitArc). */
s32 ScriptObj_Contact(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4) {
    s32 result = 0;
    s32 killed;

    if (damage != 0 && gWallObject == obj) {
        if (Obj_InHitArc(other, obj, arg4, 0xA000)) {
            if (obj == (Object *)gAstrGong0 || obj == (Object *)gAstrGong1 || obj == (Object *)gAstrGong2) {
                obj->unk_28 = 0xC4;
                obj->vars.breakable.flashStep = arg3;
                if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(SFX2_UNK_22, 2, 6000.0f, other->worldPos, 0);
                    obj->cooldown = 9;
                }
                result |= 1;
                ((Object *)gAstrFire)->vars.astrLift.riseTimer = 600;
            } else if (obj == (Object *)gGrypStatue0 || obj == (Object *)gGrypStatue1 || obj == (Object *)gGrypStatue2 ||
                       obj == (Object *)gGrypStatue3) {
                obj->unk_28 = 0xC4;
                obj->vars.breakable.flashStep = arg3;
                killed = Obj_TakeDamage(other, obj, damage);
                result |= 1;
                if (killed) {
                    GrypSlider_Update(obj->vars.breakable.slider);
                    obj->unk_28 = 0;
                    obj->update = Spawner_Destroyed;
                    Spawner_Destroyed(obj);
                }
            }
        }
        return result;
    }
}

/* Whether the object's (x, z) lies inside sector number `sector` (even-odd test against the
 * sector's polygon). */
s32 ObjectisInSector(Object *obj, s32 sector) {
    s32 pt[2];
    Sector *found;
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 ok = FALSE;
    s32 i;
    s32 inside = 0;
    s32 above;
    s32 curAbove;

    for (i = 0; i < gSectorMax; i++) {
        if (i == sector) {
            ok = TRUE;
            found = &gSectors[i];
            break;
        }
    }
    if (!ok) {
        fatal_error("ObjectisInSector(): Couldn't find sector id:%d\n");
    }
    pt[0] = obj->worldPos[0];
    pt[1] = obj->worldPos[2];
    prev = found->points;
    above = pt[1] >= prev[0][1];
    for (i = 1; i < found->count; i++) {
        cur = &found->points[i];
        curAbove = pt[1] >= cur[0][1];
        if (above != curAbove) {
            if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                inside = !inside;
            }
        }
        prev = cur;
        above = curAbove;
    }
    return inside;
}

/* Whether the object's (x, z) lies inside any sector whose kind is `kind`. */
s32 Obj_InSectorKind(Object *obj, s32 kind) {
    s32 pt[2];
    Sector *s;
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 i;
    s32 j;
    s32 inside = 0;
    s32 above;
    s32 curAbove;

    for (i = 0; i < gSectorMax; i++) {
        if (gSectors[i].kind == kind) {
            s = &gSectors[i];
            pt[0] = obj->worldPos[0];
            pt[1] = obj->worldPos[2];
            prev = s->points;
            above = pt[1] >= prev[0][1];
            for (j = 1; j < s->count; j++) {
                cur = &s->points[j];
                curAbove = pt[1] >= cur[0][1];
                if (above != curAbove) {
                    if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                        inside = !inside;
                    }
                }
                prev = cur;
                above = curAbove;
            }
            if (inside) {
                return inside;
            }
        }
    }
    return inside;
}

/* Whether (x, z) lies inside sector `sector`. */
s32 PointInSector(s32 x, s32 z, s32 sector) {
    s32 pt[2];
    Sector *s = &gSectors[sector];
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 j;
    s32 inside;
    s32 above;
    s32 curAbove;

    pt[0] = x;
    pt[1] = z;
    prev = s->points;
    inside = 0;
    above = pt[1] >= prev[0][1];
    for (j = 1; j < s->count; j++) {
        cur = &s->points[j];
        curAbove = pt[1] >= cur[0][1];
        if (above != curAbove) {
            if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                inside = !inside;
            }
        }
        prev = cur;
        above = curAbove;
    }
    return inside;
}

/* Stores in sector the first sector containing (x, z): sectors of kind 4 are skipped, the
 * player also skips kind 2 (and gets -1 when outside the first candidate), other objects only
 * consider kind 0. */
void Obj_UpdateSector(Object *obj, s32 x, s32 z) {
    s32 i;

    for (i = 0; i < gSectorMax; i++) {
        if (gSectors[i].kind != 4) {
            if (obj == gPlayer) {
                if (gSectors[i].kind != 2) {
                    if (PointInSector(x, z, i)) {
                        obj->vars.actor.sector = i;
                        return;
                    }
                    obj->vars.actor.sector = -1;
                }
            } else if (gSectors[i].kind == 0 && PointInSector(x, z, i)) {
                obj->vars.actor.sector = i;
                return;
            }
        }
    }
}

/* Moves a bouncing pickup: gravity plus `bounce` / 4 upward, horizontal velocity, landing; on
 * landing it bounces again at 3/4 of `bounce`. Returns the new bounce speed. */
s32 Pickup_Bounce(Object *obj, s32 bounce) {
    f32 ticks;
    s32 landed;
    s32 ret;

    Obj_SavePos(obj);
    ticks = gDeltaTicks;
    obj->vel[1] = obj->vel[1] + (f32)(bounce >> 2) * gDeltaTime - gDeltaTime * 11500.0f;
    obj->worldPos[0] += obj->vel[0] * ticks / 100.0f;
    gFloorY = obj->floorY;
    obj->worldPos[1] += obj->vel[1] * gDeltaTime;
    obj->worldPos[2] += obj->vel[2] * ticks / 100.0f;
    landed = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    ret = bounce;
    if (landed) {
        obj->worldPos[1] = gFloorY + 1.0f;
        ret = ret * 0.75;
        obj->vel[1] = ret;
    }
    return ret;
}

/* Pickup update: spins; counts down its lifetime (> 0) and fades out at 0; a pickup with
 * lifetime 0 is taken (Obj_StartFadeOut); bounces while bounce > 100. */
void Pickup_Update(Object *obj) {
    obj->rotY = (obj->rotY + 0x300) & 0xFFFF;
    if (obj->vars.pickup.lifetime > 0) {
        obj->vars.pickup.lifetime--;
        if (obj->vars.pickup.lifetime == 0) {
            Obj_StartFadeOut(obj, 0, 32);
            return;
        }
    } else if (obj->vars.pickup.lifetime == 0) {
        obj->draw = Obj_NoOp;
        Obj_StartFadeOut(obj, 0, 256);
        return;
    }
    if (obj->vars.pickup.bounce > 100) {
        obj->vars.pickup.bounce = Pickup_Bounce(obj, obj->vars.pickup.bounce);
    }
}

/* Drops the object's item (object slot dropItem, amount dropAmount) at its position as a bouncing
 * pickup (OBJ_TYPE_PICKUP); dinars (MSLOT_DINARS) or an amount of 0 vanish after 200 frames. */
void Obj_DropItem(Object *obj) {
    Object *item;

    if (obj != NULL && obj->vars.actor.dropItem != -1) {
        item = Obj_CreateModel(obj->vars.actor.dropItem);
        item->renderState = RenderState_Pack(0, 1, 2, 3, 0, 0, 1, 0);
        item->type = OBJ_TYPE_PICKUP;
        item->update = Pickup_Update;
        item->worldPos[0] = obj->worldPos[0];
        item->worldPos[1] = obj->worldPos[1];
        item->worldPos[2] = obj->worldPos[2];
        item->shadowSize = 100.0f;
        item->health = 100;
        item->vars.pickup.bounce = 2850;
        item->dist = 1;
        item->vel[1] = 2850.0f;
        item->alpha = 0xFF;
        item->floorY = item->worldPos[1];
        if (obj->vars.actor.dropAmount != 0) {
            item->vars.pickup.amount = obj->vars.actor.dropAmount;
            if (obj->vars.actor.dropItem != MSLOT_DINARS) {
                item->vars.pickup.lifetime = -1;
            } else {
                item->vars.pickup.lifetime = 200;
            }
        } else {
            item->vars.pickup.lifetime = 200;
        }
        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_145, 1, 6000.0f, item->worldPos, 0);
    }
}

/* Pickup touched by `other` (the player) within 100: applies item vid (model slot 83 dinars, 84..87
 * health, 88 silver key, 89..92 potions) with its on-screen message and sound. */
s32 Pickup_Contact(Object *obj, Object *other) {
    s32 range;
    s32 dist;
    s32 *count;

    if (obj->vars.pickup.lifetime == 0) {
        return 0;
    }
    range = 100;
    if (fabsf(other->worldPos[0] - obj->worldPos[0]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[2] - obj->worldPos[2]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[1] - obj->worldPos[1]) > range) {
        return 0;
    }
    dist = Obj_Distance(other, obj, FALSE, FALSE);
    obj->dist = 1;
    if (dist > range) {
        return 0;
    }
    switch (obj->vid) {
        case MSLOT_DINARS:
            gItems[ITEM_DINARS].count += obj->vars.pickup.amount;
            gDinarEffect->vars.dinar.sfx = SFX0_UNK_91;
            gDinarEffect->vars.dinar.coinsLeft += 5;
            gDinarEffect->worldPos[0] = other->worldPos[0];
            gDinarEffect->worldPos[1] = other->worldPos[1];
            gDinarEffect->worldPos[2] = other->worldPos[2];
            gMessageTimer = 45;
            sprintf(gMessageText, "%d Dinars", obj->vars.pickup.amount);
            gMessageColor[0] = 0xFF;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0xFF;
            obj->vars.pickup.lifetime = 0;
            break;
        case MSLOT_APPLE:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            gPlayer->health += 100;
            if (gPlayer->health >= gPlayer->maxHealth) {
                gPlayer->health = gPlayer->maxHealth;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+100 Health");
            }
            obj->vars.pickup.lifetime = 0;
            Audio_PlaySfxAt(SFX0_UNK_93, 0, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_ALE:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            gPlayer->health += 200;
            if (gPlayer->health >= gPlayer->maxHealth) {
                gPlayer->health = gPlayer->maxHealth;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+200 Health");
            }
            obj->vars.pickup.lifetime = 0;
            Audio_PlaySfxAt(SFX0_UNK_92, 0, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_BREAD:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            gPlayer->health += 300;
            if (gPlayer->health >= gPlayer->maxHealth) {
                gPlayer->health = gPlayer->maxHealth;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+300 Health");
            }
            obj->vars.pickup.lifetime = 0;
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_136, 1, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_TURKEY:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            gPlayer->health += 450;
            if (gPlayer->health >= gPlayer->maxHealth) {
                gPlayer->health = gPlayer->maxHealth;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+450 Health");
            }
            obj->vars.pickup.lifetime = 0;
            Audio_PlaySfxAt(SFX1_UNK_138, 1, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_SILVER_KEY:
            __builtin_strcpy(gMessageText, "Silver Key");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            gMessageTimer = 45;
            obj->vars.pickup.lifetime = 0;
            gItems[obj->vars.pickup.amount].count = -1;
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, other->worldPos, 0);
            Dialog_LoadByName("DLKEY");
            return 0;
        case MSLOT_EARTH_POTION:
            __builtin_strcpy(gMessageText, "Earth Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->vars.pickup.lifetime = 0;
            gMessageTimer = 45;
            gItems[ITEM_EARTH_POTION].count++;
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_FIRE_POTION:
            __builtin_strcpy(gMessageText, "Fire Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->vars.pickup.lifetime = 0;
            gMessageTimer = 45;
            gItems[ITEM_FIRE_POTION].count++;
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_LIGHTNING_POTION:
            __builtin_strcpy(gMessageText, "Lightning Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->vars.pickup.lifetime = 0;
            gMessageTimer = 45;
            gItems[ITEM_LIGHTNING_POTION].count++;
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, other->worldPos, 0);
            break;
        case MSLOT_ICE_POTION:
            __builtin_strcpy(gMessageText, "Ice Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->vars.pickup.lifetime = 0;
            gMessageTimer = 45;
            gItems[ITEM_ICE_POTION].count++;
            Audio_PlaySfxAt(SFX0_UNK_94, 0, 4000.0f, other->worldPos, 0);
            break;
    }
    return 0;
}

/* Whether attacker `a` can hit `b`: arc test Obj_InView with half of `angle` while
 * D_801460C8 is 0; `dir` 0 = in front, 1 = always, else from behind. A NULL attacker always hits. */
s32 Obj_InHitArc(Object *a, Object *b, s32 dir, s32 angle) {
    s32 heading;
    s32 result;

    if (a != NULL) {
        if (D_801460C8 == 0) {
            angle >>= 1;
        }
        if (dir == 0) {
            return Obj_InView(a, b, angle, 0);
        }
        if (dir != 1) {
            heading = a->rotY;
            a->rotY = (heading + 0x8000) & 0xFFFF;
            result = Obj_InView(a, b, angle, 0);
            a->rotY = heading;
            return result;
        }
        /* dir 1 returns nothing; callers get the 1 left in $v0 */
    } else {
        return TRUE;
    }
}

/* Takes one of the player's attacker slots (attackerSlots) unless the object holds one already
 * or has alerted set; returns whether the object may attack. */
s32 Obj_TakeAttackSlot(Object *obj) {
    if (obj->alerted != 0) {
        return TRUE;
    }
    if (obj->vars.actor.attackSlots > 0) {
        return TRUE;
    }
    if (gPlayer->vars.player.attackerSlots > 0) {
        obj->vars.actor.attackSlots = 1;
        gPlayer->vars.player.attackerSlots--;
        return TRUE;
    }
    return FALSE;
}

/* Gives the object's attacker slot back to the player. */
void Obj_ReleaseAttackSlot(Object *obj) {
    if (obj->vars.actor.attackSlots != 0) {
        gPlayer->vars.player.attackerSlots++;
        obj->vars.actor.attackSlots = 0;
    }
}

/* Solid cylinder of radius 150: pushes `other` out of `obj`. */
s32 Chest_Contact(Object *obj, Object *other) {
    s32 range = 150;
    s32 dist;

    if (fabsf(other->worldPos[0] - obj->worldPos[0]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[2] - obj->worldPos[2]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[1] - obj->worldPos[1]) > range) {
        return 0;
    }
    dist = Obj_Distance(other, obj, FALSE, FALSE);
    if (dist <= range) {
        Obj_PushOut(other, obj, range, dist);
    }
    return 0;
}

/* Damaging zone: when `other` is within hurtRadius horizontally and hurtHeight vertically
 * (and gPlayerInvulnTimer is clear), deals 25 damage; on a hit it disarms itself (unk_74, unk_78,
 * hurtRadius = 0).
 * Returns 2 when in range. */
s32 Fire_Contact(Object *obj, Object *other) {
    s32 range;
    s32 height;

    if (gPlayerInvulnTimer != 0) {
        return 0;
    }
    range = obj->vars.fire.hurtRadius;
    height = obj->vars.fire.hurtHeight;
    if (fabsf(other->worldPos[0] - obj->worldPos[0]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[2] - obj->worldPos[2]) > range) {
        return 0;
    }
    if (fabsf(other->worldPos[1] - obj->worldPos[1]) > height) {
        return 0;
    }
    if (Obj_Distance(other, obj, FALSE, FALSE) > range) {
        return 0;
    }
    if (Obj_TakeDamage(obj, other, 25)) {
        other->unk_28 = 0;
        obj->vars.fire.unk_74 = 0;
        obj->vars.fire.unk_78 = 0;
        obj->vars.fire.hurtRadius = 0;
    }
    return 2;
}

/* Spawns model `model` at `src`'s position with `src`'s rotX/rotZ, facing `src`'s headingDeg
 * degrees (clockwise), plays animation `anim` once and fades out (Debris_Update). */
void Obj_SpawnDebris(Object *src, s32 model, s32 anim) {
    Object *obj = ModelActor_Create(model, src->worldPos[0], src->worldPos[1], src->worldPos[2]);

    obj->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->rotZ = src->rotZ;
    obj->rotX = src->rotX;
    obj->rotY = src->vars.breakable.headingDeg * -0xFFFF / 360;
    obj->collision = 0;
    obj->priority = 2;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->vars.damageModel.hitPending = 0;
    obj->vars.damageModel.animDone = 1;
    obj->type = OBJ_TYPE_UNK_69;
    obj->update = Debris_Update;
    ModelActor_SetAnim(obj, anim, 256);
    Audio_PlaySfxAt(SFX0_UNK_122, 0, 9000.0f, obj->worldPos, 0);
}

/* Once the animation has ended: fades out by 6 per frame, then destroys the object. */
void Debris_Update(Object *obj) {
    if (ModelActor_AnimOnce(obj) == 1) {
        obj->priority = 7;
        obj->alpha -= 6;
        if (obj->alpha <= 0) {
            obj->alpha = 0;
            obj->destroy(obj);
        }
    }
}

/* Sets and returns visible: the object is within 16000 (dist), on screen, and the segment
 * from the camera to its top (worldPos + height up) is not blocked. */
s32 Obj_UpdateVisible(Object *obj) {
    s32 screen[2];
    s32 unused[2];
    f32 top[3];
    s32 visible;

    if (obj->dist > 16000) {
        visible = FALSE;
    } else {
        WorldToScreen(obj->worldPos, screen);
        if (IN_RANGE(screen[0], 0, 320) && IN_RANGE(screen[1], 0, 240)) {
            top[0] = obj->worldPos[0];
            top[1] = obj->worldPos[1] + obj->height;
            top[2] = obj->worldPos[2];
            visible = !Collision_SegmentBlocked((Vec3f *)gCamera->worldPos, (Vec3f *)top);
        } else {
            visible = FALSE;
        }
    }
    return obj->visible = visible;
}

/* Out of range: returns 1 when `dist` exceeds `range + 1300` and the object is not visible
 * (always in camera modes other than 4, clearing visible); 0 while alerted is set. */
s32 Actor_OutOfRange(Object *obj, s32 dist, s32 range) {
    if (obj->alerted != 0) {
        return 0;
    }
    if (dist > range + 1300) {
        if (gCamera->unk_28 == 4) {
            return 1 - Obj_UpdateVisible(obj);
        }
        obj->visible = 0;
        return 1;
    }
    obj->visible = 1;
    return 0;
}

/* Idle wander around (homeX, homeZ): timers = timer << 16 | turn countdown, heading = wander
 * heading. While the timer runs and `walkAnim` plays, steers towards the heading (a new random
 * one every 50..100 frames) at speed 240, heads back home when it leaves its sector facing
 * away from home, and stops (`standAnim`) on Obj_InSectorKind(obj, 4). When the timer expires,
 * picks walk (1/2, 10..90 frames) or stand (10..80 frames). Walking lands on the floor and
 * resolves contacts. */
void Actor_Wander(Object *obj, s32 walkAnim, s32 standAnim, s32 homeX, s32 homeZ) {
    s32 heading = obj->vars.wander.heading & 0xFFFF;
    s32 timer = (u32)obj->vars.wander.timers >> 16;
    s32 turn = obj->vars.wander.timers & 0xFFFF;
    f32 hz;
    f32 hx;
    s32 dx;
    s32 dz;

    if (timer > 0) {
        timer--;
        if (obj->anim == walkAnim) {
            if (turn != 0) {
                turn--;
                obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            } else {
                turn = RandRange(50, 100);
                heading = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            }
            obj->vel[0] = MulSin(120, obj->rotY) * 2;
            obj->vel[2] = MulCos(120, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
            if (!ObjectisInSector(obj, obj->vars.wander.sector)) {
                hz = homeZ;
                hx = homeX;
                if (!PointInCone(obj->worldPos[0], obj->worldPos[2], (heading + 0x8000) & 0xFFFF, hx, hz,
                                   0x4000)) {
                    dx = obj->worldPos[0] - hx;
                    dz = obj->worldPos[2] - hz;
                    turn = RandRange(100, 210);
                    heading = atan2s(dx, dz) & 0xFFFF;
                    obj->rotY = AngleApproach((heading + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
                    Obj_RestorePos(obj);
                    obj->vel[0] = MulSin(120, obj->rotY) * 2;
                    obj->vel[2] = MulCos(120, obj->rotY) * 2;
                    Obj_ApplyVelocity(obj);
                }
            }
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                ModelActor_SetAnim(obj, standAnim, 160);
            }
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, walkAnim, 160);
            timer = RandRange(10, 90);
        } else {
            ModelActor_SetAnim(obj, standAnim, 160);
            turn = 0;
            timer = RandRange(10, 80);
        }
    }
    obj->vars.wander.heading = heading;
    obj->vars.wander.timers = (timer << 16) | turn;
    if (obj->anim == walkAnim) {
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->floorY = gFloorY;
        obj->worldPos[1] = gFloorY;
        if (gWallObject != NULL) {
            obj->vars.wander.timers &= 0xFFFF0000;
        }
        if (obj->type == OBJ_TYPE_WARRIOR || obj->type == OBJ_TYPE_THIEF || obj->type == OBJ_TYPE_WOLF || obj->type == OBJ_TYPE_MINOTAUR) {
            Actor_FloorHazard(obj);
        }
        Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    }
}

/* Grabbed by `holder` (holder->vars.player.heldActor = obj): clears unk_28, makes the object
 * idle with Actor_HeldUpdate as update, and per type sets the draw and animation. */
void Actor_Grabbed(Object *obj, Object *holder) {
    obj->unk_28 = 0;
    if (obj->vars.actor.flashStep < 0) {
        obj->vars.actor.flashStep = 0;
    }
    Obj_ReleaseAttackSlot(obj);
    obj->vars.actor.hold.w = 1;
    obj->update = Actor_HeldUpdate;
    obj->collision = 0;
    holder->vars.player.heldActor = obj;
    switch (obj->type) {
        case OBJ_TYPE_WARRIOR:
            obj->draw = Warrior_DrawHeld;
            ModelActor_SetAnim(obj, obj->vars.actor.animBase + 213, 384);
            return;
        case OBJ_TYPE_THIEF:
            ModelActor_SetAnim(obj, ANIM_UNK_277, 384);
            break;
        case OBJ_TYPE_SATYR:
            ModelActor_SetAnim(obj, ANIM_SATYR_KNOCKED_BACK, 256);
            break;
    }
    obj->draw = ModelActor_DrawAttached;
}

/* Held object's update: when its animation ends (or health has run out) acts on the hold
 * state hold.w (5 thrown/let go after the last hit, 6 dropped, 7 knocked down): puts it back
 * in front of the player and restores its per-type update. */
void Actor_HeldUpdate(Object *obj) {

    if (ModelActor_AnimOnce(obj) == 1 || obj->health <= 0) {
        if (obj->vars.actor.hold.w == 5) {
            obj->draw = ModelActor_Draw;
            obj->collision = 0;
            obj->vars.actor.hold.w = 0;
            switch (obj->type) {
                case OBJ_TYPE_MINOTAUR:
                    Actor_PlaceInFront(gPlayer, obj);
                    obj->update = Minotaur_Update;
                    break;
                case OBJ_TYPE_WARRIOR:
                    obj->draw = Warrior_Draw;
                    /* fallthrough */
                case OBJ_TYPE_THIEF:
                    obj->vars.actor.hold.w = 7;
                    break;
                case OBJ_TYPE_DUMMY: {
                    s32 diff;
                    s32 side;

                    Actor_PlaceInFront(gPlayer, obj);
                    obj->draw = (void *)Obj_DrawModelProp;
                    obj->collision = 1;
                    obj->update = Obj_NoOp;
                    obj->health = 0;
                    diff = WrapAngleS16(obj->vars.dummy.throwHeading - obj->rotY);
                    side = 0x4000 - ABS(diff);
                    obj->vars.dummy.slideFrames = ABS(side) >> 11;
                    if (Obj_InView(obj, gPlayer, 0x8000, 0) ? !Obj_CanMoveBack(obj)
                                                                  : Obj_CanMoveForward(obj)) {
                        obj->vars.dummy.knockState = -1;
                        obj->vars.dummy.throwHeading = obj->rotY;
                    } else {
                        obj->vars.dummy.knockState = -2;
                        obj->vars.dummy.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
                    }
                    Dummy_KnockOver(obj);
                    obj->update = Dummy_KnockOver;
                    break;
                }
                default:
                    Actor_PlaceInFront(gPlayer, obj);
                    obj->update = Obj_NoOp;
                    break;
            }
        } else if (obj->vars.actor.hold.w == 6) {
            obj->collision = 0;
            obj->draw = ModelActor_Draw;
            obj->vars.actor.hold.w = 0;
            Actor_PlaceInFront(gPlayer, obj);
            switch (obj->type) {
                case OBJ_TYPE_MINOTAUR:
                    obj->update = Minotaur_Update;
                    break;
                case OBJ_TYPE_WARRIOR:
                    obj->draw = Warrior_Draw;
                    if (obj->vid == MSLOT_ARES) {
                        if (obj->vars.warrior.phase.ares == 1) {
                            obj->update = Ares_SummonWaves;
                        } else if (obj->vars.warrior.phase.ares == 2) {
                            obj->update = Ares_Split;
                        } else {
                            obj->update = Warrior_Update;
                        }
                    } else {
                        obj->update = Warrior_Update;
                    }
                    break;
                case OBJ_TYPE_THIEF:
                    obj->update = Thief_Update;
                    break;
                case OBJ_TYPE_DUMMY:
                    obj->draw = (void *)Obj_DrawModelProp;
                    obj->collision = 1;
                    obj->update = Obj_NoOp;
                    break;
                default:
                    obj->update = Obj_NoOp;
                    break;
            }
        } else if (obj->vars.actor.hold.w == 7) {
            obj->vars.actor.hold.w = 0;
            Actor_PlaceInFront(gPlayer, obj);
            switch (obj->type) {
                case OBJ_TYPE_WARRIOR:
                    obj->vars.actor.downTimer = 1;
                    obj->vars.warrior.damageTaken = -2;
                    obj->vars.actor.throwHeading = gPlayer->rotY;
                    obj->vars.warrior.flag.skipDaze = 1;
                    Warrior_KnockedDown(obj);
                    break;
                case OBJ_TYPE_THIEF:
                    obj->vars.actor.downTimer = 1;
                    obj->vars.thief.damageTaken = -2;
                    obj->vars.actor.throwHeading = gPlayer->rotY;
                    obj->vars.thief.skipDaze = 1;
                    Thief_KnockedDown(obj);
                    obj->update = Thief_KnockedDown;
                    break;
            }
        }
    }
}

/* A hit on the object `holder` holds (heldActor): counts it in the held object's hold.w
 * (the fifth releases it, Actor_Release), plays its hurt animation and sound, and spawns the
 * hit effect 150 in front of the holder. */
void Actor_HeldHit(Object *holder) {
    Object *held = holder->vars.player.heldActor;
    s32 released = FALSE;
    f32 pos[3];

    if (++held->vars.actor.hold.w == 5) {
        released = TRUE;
        Actor_Release(holder);
    }
    switch (held->type) {
        case OBJ_TYPE_MINOTAUR:
            ModelActor_RestartAnim(held, ANIM_MINOTAUR_HURT1, 256);
            break;
        case OBJ_TYPE_WARRIOR:
            if (!released) {
                ModelActor_RestartAnim(held, held->vars.actor.animBase + 214, 256);
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, held->worldPos, 0);
            }
            break;
        case OBJ_TYPE_THIEF:
            if (!released) {
                ModelActor_RestartAnim(held, ANIM_UNK_278, 256);
                Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, held->worldPos, 0);
            }
            break;
        default:
            held->update = Obj_NoOp;
            break;
    }
    pos[0] = holder->worldPos[0] + MulSin(150, holder->rotY);
    pos[1] = held->worldPos[1];
    pos[2] = holder->worldPos[2] + MulCos(150, holder->rotY);
    ParticleGen_Create(6, pos, 0, 16, 16, 0, (Object *)11, (Object *)(s32)(held->height / 2.0f), 300,
                  150, -1300, (void *)15, 1);
}

/* Lets go of the held object (heldActor): hold state 6 (dropped) unless it is being
 * thrown (5). */
void Actor_Release(Object *holder) {
    Object *held = holder->vars.player.heldActor;

    if (held->vars.actor.hold.w != 5) {
        held->vars.actor.hold.w = 6;
    }
    holder->vars.player.heldActor = NULL;
}

/* Puts `held` on the floor in front of `holder` (200 + weight / 32 away), facing it,
 * stopped. */
void Actor_PlaceInFront(Object *holder, Object *held) {
    Obj_SavePos(held);
    held->worldPos[0] = holder->worldPos[0] + MulSin((held->vars.actor.weight >> 5) + 200, holder->rotY);
    held->worldPos[1] = holder->worldPos[1];
    held->worldPos[2] = holder->worldPos[2] + MulCos((held->vars.actor.weight >> 5) + 200, holder->rotY);
    gFloorY = held->floorY;
    held->rotY = (holder->rotY - 0x8000) & 0xFFFF;
    held->collision = 0;
    held->vel[0] = held->vel[1] = held->vel[2] = 0.0f;
    Obj_MoveAndLand(held, 0);
    held->floorY = gFloorY;
    held->worldPos[1] = gFloorY;
    if (held->type == OBJ_TYPE_WARRIOR || held->type == OBJ_TYPE_THIEF || held->type == OBJ_TYPE_WOLF || held->type == OBJ_TYPE_MINOTAUR) {
        Actor_FloorHazard(held);
    }
}

/* Falls at 300 until it lands on the floor or an object, then stops (Obj_NoOp, collision = 1). */
void Obj_FallToFloor(Object *obj) {
    s32 landed;

    Obj_SavePos(obj);
    obj->vel[0] = obj->vel[2] = 0.0f;
    obj->vel[1] = -300.0f;
    Obj_ApplyVelocity(obj);
    gFloorY = obj->floorY;
    landed = Obj_MoveAndLand(obj, 1);
    obj->floorY = gFloorY;
    obj->worldPos[1] = gFloorY;
    if (landed || gFloorObject != NULL) {
        obj->update = Obj_NoOp;
        obj->collision = 1;
    }
}

/* Contact between `other` and this solid object: per size class kind, `other` is pushed out
 * when within the class's x/z/y extents and distance; with `damage` (kind 7 only) it is also
 * hit (Obj_TakeDamage) when facing the object. Outside the extents but within `range` (x, y,
 * z) and `maxDist` it is not pushed. Returns 1 when a hit was dealt; bails out (no value)
 * while the object is inactive (draw Obj_NoOp). */
s32 Solid_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage) {
    s32 result = 0;
    s32 push = TRUE;
    s32 sizeX;
    s32 size;
    s32 sizeZ;
    s32 sizeY;
    f32 d;
    s32 dist;

    if (obj->vars.throwable.hold.w != 0) {
        return 0;
    }
    if (obj->draw == Obj_NoOp) {
        return;
    }
    switch (obj->vars.throwable.kind) {
        case 0:
            sizeX = 100;
            sizeY = 70;
            sizeZ = 100;
            size = 100;
            break;
        case 1:
            sizeX = 250;
            sizeY = 250;
            sizeZ = 250;
            size = 250;
            break;
        case 2:
            sizeX = 400;
            sizeY = 400;
            sizeZ = 400;
            size = 400;
            break;
        case 3:
            sizeX = 75;
            sizeY = 200;
            sizeZ = 75;
            size = 75;
            break;
        case 4:
            sizeX = 100;
            sizeY = 300;
            sizeZ = 100;
            size = 100;
            break;
        case 5:
            sizeX = 150;
            sizeY = 700;
            sizeZ = 150;
            size = 150;
            break;
        case 6:
            sizeX = 110;
            sizeY = 150;
            sizeZ = 110;
            size = 110;
            break;
        case 7:
            sizeX = 50;
            sizeY = 200;
            sizeZ = 50;
            size = 50;
            break;
        default:
            sizeX = 100;
            sizeY = 50;
            sizeZ = 100;
            size = 100;
            break;
    }
    d = other->worldPos[0] - obj->worldPos[0];
    if (fabsf(d) > sizeX) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[0]) {
            return result;
        }
        push = FALSE;
    }
    d = other->worldPos[2] - obj->worldPos[2];
    if (fabsf(d) > sizeZ) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[2]) {
            return result;
        }
        push = FALSE;
    }
    d = other->worldPos[1] - obj->worldPos[1];
    if (fabsf(d) > sizeY) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[1]) {
            return result;
        }
        push = FALSE;
    }
    dist = Obj_Distance(other, obj, 1, 0);
    if (dist > size) {
        if (damage) {
            if (dist <= maxDist) {
                push = FALSE;
            } else {
                return result;
            }
        } else {
            return result;
        }
    }
    if (push) {
        Obj_PushOut(other, obj, size, dist);
    }
    if (damage) {
        if (obj->vars.throwable.kind != 7) {
            return result;
        }
        if (Obj_InHitArc(other, obj, 0, 0xA000)) {
            Obj_TakeDamage(other, obj, damage);
            result |= 1;
            if (gWallObject != obj) {
                HitEffect_Create(other, obj);
            }
        }
    }
    return result;
}

/* Plays the sound of a hit with weapon/effect kind `kind` at the object (default SFX0_UNK_67). */
void Actor_PlayFootstep(Object *obj, s32 kind) {
    s32 sfx = SFX0_UNK_67;

    switch (kind) {
        case SFX0_UNK_61:
            break;
        case SFX0_UNK_77:
            sfx = SFX0_UNK_128;
            break;
        case SFX0_UNK_65:
        case SFX0_UNK_71:
            sfx = SFX0_UNK_68;
            break;
        case SFX0_UNK_75:
            sfx = SFX0_UNK_69;
            break;
        case SFX0_UNK_139:
            sfx = SFX0_UNK_70;
            break;
    }
    Audio_PlaySfxAt(sfx, 0, 5000.0f, obj->worldPos, 0);
}

/* Moves towards (x, y, z) at `speed` (turning by `turn` steps per frame and pitching when
 * `turn` is non-zero) while farther than `minDist`; returns 1 once within it. */
s32 Obj_MoveTowards(Object *obj, f32 x, f32 y, f32 z, s32 minDist, s32 speed, s32 turn) {
    f32 dx;
    f32 dz;
    f32 dy;
    f32 horiz;
    s32 yaw;
    s32 pitch;

    if (Obj_DistanceTo(obj, x, y, z) <= minDist) {
        return 1;
    }
    dx = obj->worldPos[0] - x;
    dz = obj->worldPos[2] - z;
    dy = obj->worldPos[1] - y;
    horiz = sqrtf(dx * dx + dz * dz);
    yaw = (atan2s(dx, dz) + 0x8000) & 0xFFFF;
    if (turn) {
        yaw = AngleApproach(yaw, obj->rotY, turn);
        obj->rotY = yaw;
    }
    pitch = (atan2s(dy, horiz) + 0x8000) & 0xFFFF;
    if (turn) {
        obj->rotX = (pitch + 0x8000) & 0xFFFF;
    }
    obj->vel[0] = MulSin(speed, yaw);
    obj->vel[1] = MulSin(speed, pitch);
    obj->vel[2] = MulCos(speed, yaw);
    Obj_ApplyVelocity(obj);
    return 0;
}

/* Stuns the actor: update = Actor_SpellHitUpdate with `damage` pending in pendingDamage (spellStun = 1). */
void Actor_SpellHit(Object *obj, s32 damage) {
    obj->update = Actor_SpellHitUpdate;
    obj->vars.actor.spellStun = 1;
    obj->vars.actor.pendingDamage = damage;
    Obj_ReleaseAttackSlot(obj);
}

/* Like Actor_SpellHit for an object handled by Breakable_SpellHitUpdate. */
void Breakable_SpellHit(Object *obj, s32 damage) {
    obj->update = Breakable_SpellHitUpdate;
    obj->vars.breakable.spellStun = 1;
    obj->vars.breakable.pendingDamage = damage;
}

/* Stunned enemy: shakes (unk_28 random 130..190 one frame in three) until spellStun is cleared,
 * then takes the pending damage through the type's contact function and goes back to
 * its update. */
void Actor_SpellHitUpdate(Object *obj) {
    if (obj->vars.actor.flashStep != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
    }
    if (obj->vars.actor.spellStun == 0) {
        switch (obj->type) {
            case OBJ_TYPE_MINOTAUR:
                Minotaur_Collide(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Minotaur_Update;
                }
                break;
            case OBJ_TYPE_CYCLOPS:
                if (gDialogVars.cyclopsState != 2) {
                    obj->update = Cyclops_Update;
                } else {
                    Cyclops_Collide(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1, 1);
                    if (obj->update == Actor_SpellHitUpdate) {
                        obj->update = Cyclops_Update;
                    }
                }
                break;
            case OBJ_TYPE_THIEF:
                Thief_Contact(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Thief_Update;
                }
                break;
            case OBJ_TYPE_WOLF:
                obj->vars.wolf.extraKnockbacks = 6;
                Wolf_Contact(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Wolf_Update;
                }
                break;
            case OBJ_TYPE_SATYR:
                Satyr_Collide(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Satyr_Update;
                }
                break;
            case OBJ_TYPE_WITCH:
                Witch_Contact(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Witch_Update;
                }
                break;
            case OBJ_TYPE_HARPY:
                Harpy_Contact(obj, NULL, NULL, 0, obj->vars.actor.pendingDamage, 35, 0, 1);
                if (obj->update == Actor_SpellHitUpdate) {
                    obj->update = Harpy_Update;
                }
                break;
        }
        obj->unk_28 = 0;
        obj->vars.actor.flashStep = 0;
    }
}

/* Stunned breakable object: shakes like Actor_SpellHitUpdate (unless flashStep is -1), then takes the
 * pending damage (Spawner_Contact) and switches to Spawner_Update for a spawner (actorType). */
void Breakable_SpellHitUpdate(Object *obj) {
    if (obj->vars.breakable.flashStep != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
    }
    if (obj->vars.breakable.spellStun == 0) {
        obj->unk_28 = 0;
        obj->vars.breakable.actorHealth = 0;
        Spawner_Contact(obj, NULL, obj->vars.breakable.pendingDamage, 35, 1);
        if (obj->vars.breakable.actorType != 0) {
            obj->update = Spawner_Update;
        }
    }
}

/* Breakable object of kind 7 (Throwable_Init): once its health is gone and the piece
 * model gBreakableActors[7] is free, deactivates itself and starts the piece animation
 * (BreakAnim_Update) at its place. */
void Throwable_Update(Object *obj) {
    Object *piece;

    if (obj->vars.throwable.kind == 7) {
        piece = gBreakableActors[7];
        if (obj->health <= 0 && piece->update == Obj_NoOp) {
            obj->update = obj->draw = piece->update;
            obj->collision = 0;
            Audio_PlaySfxAt(SFX0_UNK_123, 0, 6000.0f, obj->worldPos, 0);
            ModelActor_RestartAnim(piece, ANIM_UNK_6, 384);
            piece->draw = ModelActor_Draw;
            piece->alpha = 0xFF;
            piece->update = BreakAnim_Update;
            piece->vars.breakAnim.host = obj;
            piece->worldPos[0] = obj->worldPos[0];
            piece->worldPos[1] = obj->worldPos[1];
            piece->worldPos[2] = obj->worldPos[2];
            piece->rotY = obj->rotY;
            piece->rotZ = obj->rotZ;
            piece->rotX = obj->rotX;
        }
    }
}

/* Applies the effect of the floor object stood on (gFloorObject floorKind): -999 kills the
 * object (99999 damage), -998 calls Obj_RestorePosKeepRot. */
void Actor_FloorHazard(Object *obj) {
    if (gFloorObject != NULL) {
        if (gFloorObject->vars.prop.floorKind == -999) {
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->vars.prop.floorKind == -998) {
            Obj_RestorePosKeepRot(obj);
        }
    }
}

/* Returns whether the way back is clear: no wall between the object's middle (height / 2
 * up) and the point height behind it. */
s32 Obj_CanMoveBack(Object *obj) {
    f32 mid[3];
    f32 back[3];

    mid[0] = obj->worldPos[0];
    mid[1] = obj->worldPos[1] + obj->height / 2.0f;
    mid[2] = obj->worldPos[2];
    back[0] = obj->worldPos[0] + MulSin(obj->height, (obj->rotY + 0x8000) & 0xFFFF);
    back[1] = mid[1];
    back[2] = obj->worldPos[2] + MulCos(obj->height, (obj->rotY + 0x8000) & 0xFFFF);
    return !Collision_SegmentBlocked((Vec3f *)back, (Vec3f *)mid);
}

/* Returns whether the way ahead is clear: like Obj_CanMoveBack for the point height in front. */
s32 Obj_CanMoveForward(Object *obj) {
    f32 mid[3];
    f32 front[3];

    mid[0] = obj->worldPos[0];
    mid[1] = obj->worldPos[1] + obj->height / 2.0f;
    mid[2] = obj->worldPos[2];
    front[0] = obj->worldPos[0] + MulSin(obj->height, obj->rotY);
    front[1] = mid[1];
    front[2] = obj->worldPos[2] + MulCos(obj->height, obj->rotY);
    return !Collision_SegmentBlocked((Vec3f *)front, (Vec3f *)mid);
}
