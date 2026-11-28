#include "common.h"
#include "src/game/actors/mnem.h"
#include "src/game/core/audio.h"
#include "src/game/gfx/camera.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/main.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/gfx/effects.h"

/* Boss of the "DLHIND_MNEM" dialogs (object type 0x12, stored in gBoss by actor_spawn). It rises
 * from below once gDialogVars.mnemStep reaches 7, then picks one of three attacks. unk_68 is the
 * state: 0 waiting, 1 rising, 2 choose an attack, 3 throw a rock (type 0x20 object held in
 * unk_4C until thrown), 4 and 5 two projectile attacks (ParticleGen_Create, also held in unk_4C).
 * unk_78 is a glow child object, sound a sound emitter while rising. */

extern s32 gMnemPalmMtxLocal;
extern s32 gMnemHeadMtxLocal;
extern s32 gMnemPalmMtx;
extern s32 sMnemHurtTimer; /* countdown to the hurt cry */

/* Creates the boss at (x, y, z) with model `model`, 1450 units below its resting height. */
Object *Mnem_Create(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *child;

    D_800BCA38[model] = obj;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y - 1450;
    obj->worldPos[2] = z;
    obj->vars.raw.unk_6C = y;
    obj->floorY = y;
    obj->vars.raw.unk_68 = 0;

    child = func_80081F48(NULL, NULL, 16, 12.0f);
    child->vars.raw.unk_30 = 32;
    child->vars.raw.unk_2C = 0xFF;
    child->vars.raw.unk_34 = 0;
    child->vars.raw.unk_5C = (s32)obj;
    child->attachMtx = &gMnemPalmMtxLocal;
    child->alpha = 0;
    obj->vars.raw.unk_78 = (s32)child;

    obj->update = Mnem_Update;
    obj->vars.raw.unk_4C.w = 0;
    obj->unk_28 = 0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = 0x12;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, 0x2C, 0x100);
    obj->height = obj->radius = 300.0f;
    obj->shadowSize = 200.0f;
#if defined(VERSION_PAL)
    ModelSlot_LoadWithGeom(0x65, 0x6C9, 0, 0, 0, 0);
    Resource_LoadModel(0x4C, 0x6CA);
#else
    ModelSlot_LoadWithGeom(0x65, 0x6E8, 0, 0, 0, 0);
    Resource_LoadModel(0x4C, 0x6E9);
#endif
    return obj;
}

/* Defeated: death animation and cries, stops the area music; at its end frees itself, resets
 * the camera and starts "DLHIND_MNEM_DEFEATED" if the player is alive. */
void Mnem_Defeated(Object *obj) {
    Object *other;

    if (obj->update != Mnem_Defeated) {
        ModelActor_SetAnim(obj, 0x31, 0x100);
        Audio_PlaySfxAt(0x15, 1, 7000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(guRandom() % 3 + 0x11, 2, 7000.0f, obj->worldPos, 0);
        obj->update = Mnem_Defeated;
        Audio_PlayAreaSong(gCurrentArea);
        other = (Object *)obj->vars.raw.unk_78;
        if (other != NULL) {
            other->destroy(other);
        }
        if (obj->vars.raw.unk_4C.w != 0) {
            other = (Object *)obj->vars.raw.unk_4C.w;
            obj->vars.raw.unk_4C.w = 0;
            if (other->type == 0x56) {
                other->vars.raw.unk_68 = 3;
            } else {
                if ((Object *)other->vars.raw.unk_88 != NULL) {
                    ((Object *)other->vars.raw.unk_88)->destroy((Object *)other->vars.raw.unk_88);
                }
                other->destroy(other);
            }
        }
    }
    if (ModelActor_AnimOnce(obj) == 1) {
        gCameraFov = 45.0f;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
        obj->destroy(obj);
        if (gPlayer->health > 0) {
            Dialog_LoadByName("DLHIND_MNEM_DEFEATED");
        }
    }
}

/* Main update: dies when out of health, faces the player and runs the state (unk_68). */
#ifdef NON_MATCHING
/* Scheduling of the stores that set up the picked-up rock differs (10 instructions). */
void Mnem_Update(Object *obj) {
    Object *rock;
    Object *child;
    f32 d[3];
    f32 dist;
    s32 done;

    if (obj->health <= 0) {
        Mnem_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    /* Animations 0x2E..0x30 and 0x32 play once, the others loop. */
    switch (obj->anim) {
        case 0x2E:
        case 0x2F:
        case 0x30:
        case 0x32:
            done = ModelActor_AnimOnce(obj);
            break;
        default:
            done = ModelActor_AnimLoop(obj);
            break;
    }
    if (Actor_OutOfRange(obj,
                      (gPlayer->health <= 0 && Obj_Distance(obj, gPlayer, 1, 1) < 3000)
                          ? 3000
                          : Obj_Distance(obj, gPlayer, 1, 1),
                      10000)) {
        return;
    }
    Obj_TurnToward(obj, gPlayer, 4);

    switch (obj->vars.raw.unk_68) {
        case 0:
            if (gDialogVars.mnemStep >= 7) {
                Audio_PlaySfxAt(0xB, 2, 8000.0f, obj->worldPos, 0);
                obj->vars.raw.unk_68 = 1;
            }
            break;

        case 1:
            if (obj->worldPos[1] < obj->vars.raw.unk_6C) {
                obj->worldPos[1] += 11.0f;
                if (obj->vars.raw.unk_6C < obj->worldPos[1]) {
                    obj->worldPos[1] = obj->vars.raw.unk_6C;
                }
            } else {
                if (done == 1 && obj->anim == 0x2E) {
                    obj->sound->destroy(obj->sound);
                    obj->vars.raw.unk_68 = 2;
                    obj->vars.raw.unk_4C.w = 0;
                    Audio_SendCmd(4, 0);
                    Audio_SendCmd(3, 14);
                }
                ModelActor_SetAnim(obj, 0x2E, 0xC4);
                if (obj->cooldown == 0 && !(obj->animTime < 26.0f) && obj->animTime < 30.0f) {
                    Audio_PlaySfxAt(0x1B, 1, 8000.0f, obj->worldPos, 0);
                    obj->cooldown = 4;
                }
            }
            ScreenShake(10);
            if (obj->sound == NULL) {
                obj->sound = SoundEmitter_Create(0x15, 0, 0);
            }
            break;

        case 2:
            switch (guRandom() % 3) {
                case 0:
                    obj->vars.raw.unk_68 = 3;
                    ModelActor_RestartAnim(obj, 0x30, 0x100);
                    Audio_PlaySfxAt(0xF, 2, 7000.0f, obj->worldPos, 0);
                    break;
                case 1:
                    obj->vars.raw.unk_68 = 4;
                    ModelActor_RestartAnim(obj, 0x2F, 0x100);
                    break;
                case 2:
                    obj->vars.raw.unk_68 = 5;
                    ModelActor_RestartAnim(obj, 0x32, 0x100);
                    break;
            }
            break;

        case 3:
            if (done == 1 && obj->anim == 0x30) {
                obj->vars.raw.unk_68 = 2;
                if (obj->vars.raw.unk_4C.w != 0) {
                    rock = (Object *)obj->vars.raw.unk_4C.w;
                    if ((Object *)rock->vars.raw.unk_88 != NULL) {
                        ((Object *)rock->vars.raw.unk_88)->destroy((Object *)rock->vars.raw.unk_88);
                    }
                    rock->destroy(rock);
                }
                obj->vars.raw.unk_4C.w = 0;
                break;
            }
            ModelActor_StartAnim(obj, 0x30, 0x100);
            if (obj->vars.raw.unk_4C.w == 0 && obj->animTime >= 30.0f && obj->animTime < 67.0f) {
                /* Picks up a rock. */
                rock = Obj_CreateModel(0x65);
                rock->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                rock->priority = 2;
                rock->type = 0x20;
                obj->vars.raw.unk_50 = 0;
                rock->vars.raw.unk_4C.w = 0;
                rock->attachMtx = &gMnemPalmMtx;
                rock->vars.raw.unk_2C = 4000;
                rock->floorY = obj->worldPos[1];
                rock->radius = 120.0f;
                rock->height = 250.0f;
                rock->collision = 0;
                rock->vars.raw.unk_30 = 1;
                rock->vars.raw.unk_54 = 0;
                rock->unk_28 = 0;
                rock->alpha = 0xFF;
                Obj_PickUp(rock, obj);
                child = ModelActor_Create(0x4C, 0, 0, 0);
                child->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                child->update = Obj_NoOp;
                child->draw = Obj_NoOp;
                child->type = 0x45;
                child->collision = 0;
                child->scale[2] = child->scale[1] = child->scale[0] = 16.0f;
                rock->vars.raw.unk_88 = (s32)child;
            } else if (obj->animTime >= 68.0f && obj->vars.raw.unk_4C.w != 0) {
                /* Throws the rock at the player. */
                rock = (Object *)obj->vars.raw.unk_4C.w;
                rock->vars.raw.unk_4C.w = 2;
                rock->draw = func_80014044;
                Obj_GetMtxWorldPos(obj, rock->worldPos, 0, gMnemPalmMtxLocal);
                d[0] = gPlayer->worldPos[0] - rock->worldPos[0];
                d[1] = gPlayer->worldPos[1] - 100.0f - rock->worldPos[1];
                d[2] = gPlayer->worldPos[2] - rock->worldPos[2];
                dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
                rock->rotY = atan2s(d[0], d[2]);
                rock->rotZ = guRandom() % 0xFFFF;
                rock->rotX = atan2s(d[1], dist);
                rock->update = Mnem_RockUpdate;
                rock->vars.raw.unk_50 = 6000;
                rock->vars.raw.unk_80 = RandRange(-0x200, 0x200);
                rock->floorY = rock->worldPos[1];
                obj->vars.raw.unk_4C.w = 0;
            }
            if (obj->cooldown == 0 && !(obj->animTime < 61.0f) && obj->animTime < 70.0f) {
                Audio_PlaySfxAt(0x1C, 1, 7000.0f, obj->worldPos, 0);
                obj->cooldown = 8;
            }
            break;

        case 4:
            if (done == 1 && obj->anim == 0x2F) {
                obj->vars.raw.unk_68 = 2;
                obj->vars.raw.unk_4C.w = 0;
                break;
            }
            ModelActor_StartAnim(obj, 0x2F, 0x100);
            if (obj->vars.raw.unk_4C.w == 0 && obj->animTime >= 58.0f) {
                Audio_PlaySfxAt(0x13, 1, 7000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(0xC, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.raw.unk_4C.w = (s32)ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, gPlayer, 3100, 20,
                                                   gPlayer->height - 100.0f, &gMnemPalmMtxLocal, 32);
                ((Object *)obj->vars.raw.unk_78)->alpha = 0xFF;
            } else if (obj->animTime >= 130.0f) {
                ((Object *)obj->vars.raw.unk_78)->alpha = 0;
                ((Object *)obj->vars.raw.unk_4C.w)->vars.raw.unk_68 = 3;
            }
            break;

        case 5:
            if (done == 1 && obj->anim == 0x32) {
                obj->vars.raw.unk_68 = 2;
                obj->vars.raw.unk_4C.w = 0;
                break;
            }
            ModelActor_StartAnim(obj, 0x32, 0x100);
            if (obj->vars.raw.unk_4C.w == 0 && obj->animTime >= 28.0f) {
                Audio_PlaySfxAt(0x14, 1, 7000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(0xD, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.raw.unk_4C.w = (s32)ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, gPlayer, 3100, 20,
                                                   gPlayer->height - 100.0f, &gMnemHeadMtxLocal, 26);
            } else if (obj->animTime >= 68.0f && obj->vars.raw.unk_4C.w != 0) {
                ((Object *)obj->vars.raw.unk_4C.w)->vars.raw.unk_68 = 3;
            }
            break;
    }
}
#else
INCLUDE_ASM("src/game/actors/mnem", Mnem_Update);
#endif

/* Hurt: hides the glow, after 12 frames plays a hurt cry, releases what it holds. */
void Mnem_Hurt(Object *obj) {
    Object *held;

    if (obj->update != Mnem_Hurt) {
        obj->update = Mnem_Hurt;
        sMnemHurtTimer = 12;
        ((Object *)obj->vars.raw.unk_78)->alpha = 0;
    }
    if (sMnemHurtTimer != 0 && --sMnemHurtTimer == 0) {
        ModelActor_SetAnim(obj, 0x2D, 0x100);
        Audio_PlaySfxAt(guRandom() % 4 + 0x16, 1, 7000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(0x14, 2, 7000.0f, obj->worldPos, 0);
    }
    held = (Object *)obj->vars.raw.unk_4C.w;
    if (held != NULL) {
        obj->vars.raw.unk_4C.w = 0;
        if (held->type == 0x56) {
            held->vars.raw.unk_68 = 3;
        } else {
            if ((Object *)held->vars.raw.unk_88 != NULL) {
                ((Object *)held->vars.raw.unk_88)->destroy((Object *)held->vars.raw.unk_88);
            }
            held->destroy(held);
        }
    }
    ModelActor_AnimLoop(obj);
}

/* Back to choosing an attack (set by tu_0A450 when the boss is hit). */
void Mnem_Resume(Object *obj) {
    obj->vars.raw.unk_68 = 2;
    obj->update = Mnem_Update;
}

/* Thrown rock: spins, flies along its heading and pitch, follows the floor; when the collision
 * check reports a hit, plays an impact and frees itself and its child. */
void Mnem_RockUpdate(Object *obj) {
    s32 hit;

    Obj_SavePos(obj);
    obj->rotZ += obj->vars.raw.unk_80;
    obj->vel[0] = MulSin(obj->vars.raw.unk_50, obj->rotY);
    obj->vel[1] = MulSin(obj->vars.raw.unk_50, obj->rotX);
    obj->vel[2] = MulCos(obj->vars.raw.unk_50, obj->rotY);
    Obj_ApplyVelocity(obj);
    gFloorY = obj->floorY;
    hit = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    func_80010800(obj, gPlayer);
    if (hit) {
        Audio_PlaySfxAt(0x10, 2, 7000.0f, obj->worldPos, 0);
        obj->vel[1] = 0.0f;
        obj->vars.raw.unk_6C = 0;
        obj->draw = Obj_NoOp;
        obj->update = Obj_NoOp;
        obj->worldPos[1] = gFloorY;
        obj->destroy(obj);
        obj = (Object *)obj->vars.raw.unk_88;
        obj->destroy(obj);
    }
}
