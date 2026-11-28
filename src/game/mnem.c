#include "common.h"
#include "src/game/mnem.h"
#include "src/game/audio.h"
#include "src/game/camera.h"
#include "src/game/collision.h"
#include "src/game/dialog.h"
#include "src/game/main.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_7A8B0.h"
#include "types/unknown.h"

/* Boss of the "DLHIND_MNEM" dialogs (object type 0x12, stored in gBoss by actor_spawn). It rises
 * from below once gDialogVars.unk_94 reaches 7, then picks one of three attacks. unk_68 is the
 * state: 0 waiting, 1 rising, 2 choose an attack, 3 throw a rock (type 0x20 object held in
 * unk_4C until thrown), 4 and 5 two projectile attacks (ParticleGen_Create, also held in unk_4C).
 * unk_78 is a glow child object, unk_190 a sound emitter while rising. */

extern Object *D_800BCA38[]; /* object of each model slot */
extern s32 D_800BD460;
extern s32 D_800BDAC0;
extern s32 D_800BDD54;
extern s32 sMnemHurtTimer; /* countdown to the hurt cry */

/* Creates the boss at (x, y, z) with model `model`, 1450 units below its resting height. */
Object *Mnem_Create(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *child;

    D_800BCA38[model] = obj;
    obj->priority = 2;
    obj->unk_18 = 0xFF;
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y - 1450;
    obj->unk_FC[2] = z;
    obj->unk_6C = y;
    obj->unk_138 = y;
    obj->unk_68 = 0;

    child = func_80081F48(NULL, NULL, 16, 12.0f);
    child->unk_30 = 32;
    child->unk_2C = 0xFF;
    child->unk_34 = 0;
    child->unk_5C = (s32)obj;
    child->unk_AC = &D_800BD460;
    child->unk_18 = 0;
    obj->unk_78 = (s32)child;

    obj->unk_170 = Mnem_Update;
    obj->unk_4C.w = 0;
    obj->unk_28 = 0;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_B4 = obj->unk_B8 = 10000;
    obj->type = 0x12;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, 0x2C, 0x100);
    obj->unk_12C = obj->unk_128 = 300.0f;
    obj->unk_130 = 200.0f;
#if defined(VERSION_PAL)
    func_8001B068(0x65, 0x6C9, 0, 0, 0, 0);
    Resource_LoadModel(0x4C, 0x6CA);
#else
    func_8001B068(0x65, 0x6E8, 0, 0, 0, 0);
    Resource_LoadModel(0x4C, 0x6E9);
#endif
    return obj;
}

/* Defeated: death animation and cries, stops the area music; at its end frees itself, resets
 * the camera and starts "DLHIND_MNEM_DEFEATED" if the player is alive. */
void Mnem_Defeated(Object *obj) {
    Object *other;

    if (obj->unk_170 != Mnem_Defeated) {
        ModelActor_SetAnim(obj, 0x31, 0x100);
        Audio_PlaySfxAt(0x15, 1, 7000.0f, obj->unk_FC, 0);
        Audio_PlaySfxAt(guRandom() % 3 + 0x11, 2, 7000.0f, obj->unk_FC, 0);
        obj->unk_170 = Mnem_Defeated;
        func_800243E0(D_800BCC58);
        other = (Object *)obj->unk_78;
        if (other != NULL) {
            other->destroy(other);
        }
        if (obj->unk_4C.w != 0) {
            other = (Object *)obj->unk_4C.w;
            obj->unk_4C.w = 0;
            if (other->type == 0x56) {
                other->unk_68 = 3;
            } else {
                if ((Object *)other->unk_88 != NULL) {
                    ((Object *)other->unk_88)->destroy((Object *)other->unk_88);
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
        if (D_800BD2D0->unk_B4 > 0) {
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

    if (obj->unk_B4 <= 0) {
        Mnem_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    /* Animations 0x2E..0x30 and 0x32 play once, the others loop. */
    switch (obj->unk_A4) {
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
                      (D_800BD2D0->unk_B4 <= 0 && Obj_Distance(obj, D_800BD2D0, 1, 1) < 3000)
                          ? 3000
                          : Obj_Distance(obj, D_800BD2D0, 1, 1),
                      10000)) {
        return;
    }
    Obj_TurnToward(obj, D_800BD2D0, 4);

    switch (obj->unk_68) {
        case 0:
            if (gDialogVars.unk_94 >= 7) {
                Audio_PlaySfxAt(0xB, 2, 8000.0f, obj->unk_FC, 0);
                obj->unk_68 = 1;
            }
            break;

        case 1:
            if (obj->unk_FC[1] < obj->unk_6C) {
                obj->unk_FC[1] += 11.0f;
                if (obj->unk_6C < obj->unk_FC[1]) {
                    obj->unk_FC[1] = obj->unk_6C;
                }
            } else {
                if (done == 1 && obj->unk_A4 == 0x2E) {
                    ((Object *)obj->unk_190)->destroy((Object *)obj->unk_190);
                    obj->unk_68 = 2;
                    obj->unk_4C.w = 0;
                    Audio_SendCmd(4, 0);
                    Audio_SendCmd(3, 14);
                }
                ModelActor_SetAnim(obj, 0x2E, 0xC4);
                if (obj->unk_DC == 0 && !(obj->unk_124 < 26.0f) && obj->unk_124 < 30.0f) {
                    Audio_PlaySfxAt(0x1B, 1, 8000.0f, obj->unk_FC, 0);
                    obj->unk_DC = 4;
                }
            }
            ScreenShake(10);
            if (obj->unk_190 == 0) {
                obj->unk_190 = (s32)SoundEmitter_Create(0x15, 0, 0);
            }
            break;

        case 2:
            switch (guRandom() % 3) {
                case 0:
                    obj->unk_68 = 3;
                    ModelActor_RestartAnim(obj, 0x30, 0x100);
                    Audio_PlaySfxAt(0xF, 2, 7000.0f, obj->unk_FC, 0);
                    break;
                case 1:
                    obj->unk_68 = 4;
                    ModelActor_RestartAnim(obj, 0x2F, 0x100);
                    break;
                case 2:
                    obj->unk_68 = 5;
                    ModelActor_RestartAnim(obj, 0x32, 0x100);
                    break;
            }
            break;

        case 3:
            if (done == 1 && obj->unk_A4 == 0x30) {
                obj->unk_68 = 2;
                if (obj->unk_4C.w != 0) {
                    rock = (Object *)obj->unk_4C.w;
                    if ((Object *)rock->unk_88 != NULL) {
                        ((Object *)rock->unk_88)->destroy((Object *)rock->unk_88);
                    }
                    rock->destroy(rock);
                }
                obj->unk_4C.w = 0;
                break;
            }
            func_8003FD98(obj, 0x30, 0x100);
            if (obj->unk_4C.w == 0 && obj->unk_124 >= 30.0f && obj->unk_124 < 67.0f) {
                /* Picks up a rock. */
                rock = func_80026748(0x65);
                rock->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                rock->priority = 2;
                rock->type = 0x20;
                obj->unk_50 = 0;
                rock->unk_4C.w = 0;
                rock->unk_AC = &D_800BDD54;
                rock->unk_2C = 4000;
                rock->unk_138 = obj->unk_FC[1];
                rock->unk_128 = 120.0f;
                rock->unk_12C = 250.0f;
                rock->unk_C0 = 0;
                rock->unk_30 = 1;
                rock->unk_54 = 0;
                rock->unk_28 = 0;
                rock->unk_18 = 0xFF;
                Obj_PickUp(rock, obj);
                child = ModelActor_Create(0x4C, 0, 0, 0);
                child->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                child->unk_170 = Obj_NoOp;
                child->update = Obj_NoOp;
                child->type = 0x45;
                child->unk_C0 = 0;
                child->scale[2] = child->scale[1] = child->scale[0] = 16.0f;
                rock->unk_88 = (s32)child;
            } else if (obj->unk_124 >= 68.0f && obj->unk_4C.w != 0) {
                /* Throws the rock at the player. */
                rock = (Object *)obj->unk_4C.w;
                rock->unk_4C.w = 2;
                rock->update = func_80014044;
                Obj_GetMtxWorldPos(obj, rock->unk_FC, 0, D_800BD460);
                d[0] = D_800BD2D0->unk_FC[0] - rock->unk_FC[0];
                d[1] = D_800BD2D0->unk_FC[1] - 100.0f - rock->unk_FC[1];
                d[2] = D_800BD2D0->unk_FC[2] - rock->unk_FC[2];
                dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
                rock->unk_8 = atan2s(d[0], d[2]);
                rock->unk_C = guRandom() % 0xFFFF;
                rock->unk_4 = atan2s(d[1], dist);
                rock->unk_170 = Mnem_RockUpdate;
                rock->unk_50 = 6000;
                rock->unk_80 = RandRange(-0x200, 0x200);
                rock->unk_138 = rock->unk_FC[1];
                obj->unk_4C.w = 0;
            }
            if (obj->unk_DC == 0 && !(obj->unk_124 < 61.0f) && obj->unk_124 < 70.0f) {
                Audio_PlaySfxAt(0x1C, 1, 7000.0f, obj->unk_FC, 0);
                obj->unk_DC = 8;
            }
            break;

        case 4:
            if (done == 1 && obj->unk_A4 == 0x2F) {
                obj->unk_68 = 2;
                obj->unk_4C.w = 0;
                break;
            }
            func_8003FD98(obj, 0x2F, 0x100);
            if (obj->unk_4C.w == 0 && obj->unk_124 >= 58.0f) {
                Audio_PlaySfxAt(0x13, 1, 7000.0f, obj->unk_FC, 0);
                Audio_PlaySfxAt(0xC, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_4C.w = (s32)ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, D_800BD2D0, 3100, 20,
                                                   D_800BD2D0->unk_12C - 100.0f, &D_800BD460, 32);
                ((Object *)obj->unk_78)->unk_18 = 0xFF;
            } else if (obj->unk_124 >= 130.0f) {
                ((Object *)obj->unk_78)->unk_18 = 0;
                ((Object *)obj->unk_4C.w)->unk_68 = 3;
            }
            break;

        case 5:
            if (done == 1 && obj->unk_A4 == 0x32) {
                obj->unk_68 = 2;
                obj->unk_4C.w = 0;
                break;
            }
            func_8003FD98(obj, 0x32, 0x100);
            if (obj->unk_4C.w == 0 && obj->unk_124 >= 28.0f) {
                Audio_PlaySfxAt(0x14, 1, 7000.0f, obj->unk_FC, 0);
                Audio_PlaySfxAt(0xD, 2, 7000.0f, obj->unk_FC, 0);
                obj->unk_4C.w = (s32)ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, D_800BD2D0, 3100, 20,
                                                   D_800BD2D0->unk_12C - 100.0f, &D_800BDAC0, 26);
            } else if (obj->unk_124 >= 68.0f && obj->unk_4C.w != 0) {
                ((Object *)obj->unk_4C.w)->unk_68 = 3;
            }
            break;
    }
}
#else
INCLUDE_ASM("src/game/mnem", Mnem_Update);
#endif

/* Hurt: hides the glow, after 12 frames plays a hurt cry, releases what it holds. */
void Mnem_Hurt(Object *obj) {
    Object *held;

    if (obj->unk_170 != Mnem_Hurt) {
        obj->unk_170 = Mnem_Hurt;
        sMnemHurtTimer = 12;
        ((Object *)obj->unk_78)->unk_18 = 0;
    }
    if (sMnemHurtTimer != 0 && --sMnemHurtTimer == 0) {
        ModelActor_SetAnim(obj, 0x2D, 0x100);
        Audio_PlaySfxAt(guRandom() % 4 + 0x16, 1, 7000.0f, obj->unk_FC, 0);
        Audio_PlaySfxAt(0x14, 2, 7000.0f, obj->unk_FC, 0);
    }
    held = (Object *)obj->unk_4C.w;
    if (held != NULL) {
        obj->unk_4C.w = 0;
        if (held->type == 0x56) {
            held->unk_68 = 3;
        } else {
            if ((Object *)held->unk_88 != NULL) {
                ((Object *)held->unk_88)->destroy((Object *)held->unk_88);
            }
            held->destroy(held);
        }
    }
    ModelActor_AnimLoop(obj);
}

/* Back to choosing an attack (set by tu_0A450 when the boss is hit). */
void Mnem_Resume(Object *obj) {
    obj->unk_68 = 2;
    obj->unk_170 = Mnem_Update;
}

/* Thrown rock: spins, flies along its heading and pitch, follows the floor; when the collision
 * check reports a hit, plays an impact and frees itself and its child. */
void Mnem_RockUpdate(Object *obj) {
    s32 hit;

    Obj_SavePos(obj);
    obj->unk_C += obj->unk_80;
    obj->vel[0] = func_8001C724(obj->unk_50, obj->unk_8);
    obj->vel[1] = func_8001C724(obj->unk_50, obj->unk_4);
    obj->vel[2] = func_8001C6E4(obj->unk_50, obj->unk_8);
    Obj_ApplyVelocity(obj);
    gFloorY = obj->unk_138;
    hit = Obj_MoveAndLand(obj, 0);
    obj->unk_138 = gFloorY;
    func_80010800(obj, D_800BD2D0);
    if (hit) {
        Audio_PlaySfxAt(0x10, 2, 7000.0f, obj->unk_FC, 0);
        obj->vel[1] = 0.0f;
        obj->unk_6C = 0;
        obj->update = Obj_NoOp;
        obj->unk_170 = Obj_NoOp;
        obj->unk_FC[1] = gFloorY;
        obj->destroy(obj);
        obj = (Object *)obj->unk_88;
        obj->destroy(obj);
    }
}
