#include "common.h"
#include "src/game/audio.h"
#include "src/game/braxis.h"
#include "src/game/camera.h"
#include "src/game/dialog.h"
#include "src/game/tu_0A450.h"
#include "src/game/renderstate.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/harpy.h"

/* Braxis (model 9, object type 0x13). unk_74 is the state: 1 face the player and attack,
 * 2 close by, 3/4 turn left/right; unk_68 is the attack object from ParticleGen_Create, unk_90 a
 * child object from func_80081F48 shown while attacking. */

/* Creates Braxis at (x, y, z). */
#ifdef NON_MATCHING
/* Callee-saved register allocation and scheduling of the first stores differ. */
Object *Braxis_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(9, x, y, z);
    Object *child;

    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->priority = 8;
    obj->unk_74 = 3;
    obj->unk_170 = Braxis_Update;
    obj->unk_18 = 0xFF;
    obj->unk_6C = x;
    obj->unk_70 = z;
    obj->unk_138 = y;
    obj->unk_68 = 0;
    obj->unk_28 = 0;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_B4 = obj->unk_B8 = 10000;
    obj->type = 0x13;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, 0x36, 0x100);
    obj->unk_12C = obj->unk_128 = 300.0f;
    obj->unk_130 = 2000.0f;

    child = func_80081F48(NULL, NULL, 16, 3.0f);
    child->unk_2C = 0xFF;
    child->unk_30 = 0;
    child->unk_34 = 0;
    child->unk_5C = (s32)obj;
    child->unk_AC = &D_800C81AC;
    child->unk_18 = 0;
    obj->unk_90 = (s32)child;
    return obj;
}
#else
INCLUDE_ASM("src/game/braxis", Braxis_Create);
#endif

/* Defeated: plays the death animation, falls, fades out, then frees itself, resets the
 * camera and starts the "DLSTR04_BRAXIS_DEFEATED" dialog if the player is alive. */
void Braxis_Defeated(Object *obj) {
    Object *child;
    s32 done;

    obj->unk_28 = 0;
    if (obj->unk_68 != 0) {
        ((Object *)obj->unk_68)->unk_68 = 3;
        obj->unk_68 = 0;
    }
    if (obj->unk_170 != Braxis_Defeated) {
        obj->unk_170 = Braxis_Defeated;
        ModelActor_SetAnim(obj, 0x3C, 0x100);
        Audio_PlaySfxAt(0x3E, 2, 16000.0f, obj->unk_FC, 0);
        child = (Object *)obj->unk_90;
        if (child != NULL) {
            child->unk_18 = 0;
            child->destroy(child);
        }
    }
    Obj_SavePos(obj);
    obj->vel[0] = obj->vel[2] = 0.0f;
    if (obj->unk_A4 == 0x3C) {
        done = ModelActor_AnimOnce(obj);
        obj->vel[1] = -300.0f;
        if (done == 1) {
            func_8003FF54(obj, 0x3D, 0x100);
        }
    } else {
        ModelActor_AnimLoop(obj);
        obj->priority = 8;
        obj->vel[1] = -900.0f;
        obj->unk_18 -= 3;
    }
    Obj_ApplyVelocity(obj);
    if (obj->unk_18 <= 0) {
        obj->unk_18 = 1;
        obj->destroy(obj);
        gCameraFov = 45.0f;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
        if (D_800BD2D0->unk_B4 > 0) {
            Dialog_LoadByName("DLSTR04_BRAXIS_DEFEATED");
        }
    }
}

/* Hit: plays the hurt animation and a cry while sliding forward, then returns to
 * Braxis_Update; goes to Braxis_Defeated when out of health. */
void Braxis_Hurt(Object *obj) {
    if (obj->unk_170 != Braxis_Hurt) {
        if (obj->unk_68 != 0) {
            return;
        }
        if (obj->unk_B4 <= 0) {
            Braxis_Defeated(obj);
            return;
        }
        obj->unk_170 = Braxis_Hurt;
        ModelActor_SetAnim(obj, 0x3B, 0x100);
        Audio_PlaySfxAt(guRandom() % 3 + 0x43, 2, 16000.0f, obj->unk_FC, 0);
        if (obj->unk_90 != 0) {
            ((Object *)obj->unk_90)->unk_18 = 0;
        }
    }
    obj->vel[0] = func_8001C724(0x60E, obj->unk_8);
    obj->vel[1] = 0.0f;
    obj->vel[2] = func_8001C6E4(0x60E, obj->unk_8);
    Obj_ApplyVelocity(obj);
    if (ModelActor_AnimOnce(obj)) {
        obj->unk_170 = Braxis_Update;
    }
}

/* Main state: moves forward, breathes at the player when in range, turns away when far. */
void Braxis_Update(Object *obj) {
    s32 dist;

    if (obj->unk_B4 <= 0) {
        Braxis_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    ModelActor_AnimLoop(obj);
    dist = Obj_Distance(obj, D_800BD2D0, 0, 1);
    obj->vel[0] = func_8001C724(0xC1C, obj->unk_8);
    obj->vel[1] = 0.0f;
    obj->vel[2] = func_8001C6E4(0xC1C, obj->unk_8);
    Obj_ApplyVelocity(obj);

    switch (obj->unk_74) {
        case 1:
            Obj_TurnToward(obj, D_800BD2D0, 4);
            if (dist < 1000) {
                obj->unk_74 = 2;
                ModelActor_SetAnim(obj, 0x36, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x41, 2, 8000.0f, obj->unk_FC, 0);
            } else if (dist < 10000) {
                ModelActor_SetAnim(obj, 0x39, 0x100);
                if (obj->unk_68 == 0 && obj->unk_124 > 6.0f) {
                    Audio_PlaySfxAt(0x3C, 2, 16000.0f, obj->unk_FC, 0);
                    obj->unk_68 = (s32)ParticleGen_Create(7, 0, 0, 250, 6, 0, gBoss, D_800BD2D0, 3600, 36,
                                                     D_800BD2D0->unk_12C - 100.0f, &D_800C81AC, 48);
                    ((Object *)obj->unk_90)->unk_18 = 0xFF;
                }
            } else {
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;

        case 2:
            ModelActor_SetAnim(obj, 0x36, 0x100);
            if (obj->unk_68 != 0) {
                ((Object *)obj->unk_90)->unk_18 = 0;
                ((Object *)obj->unk_68)->unk_68 = 3;
                obj->unk_68 = 0;
            }
            Obj_PlayAnimCycleSfx(obj);
            if (dist > 16000) {
                if (guRandom() % 2) {
                    obj->unk_74 = 3;
                    obj->unk_78 = (obj->unk_8 - 0x4000) & 0xFFFF;
                    obj->unk_7C = RandRange(120, 240);
                    ModelActor_SetAnim(obj, 0x37, 0x100);
                } else {
                    obj->unk_74 = 4;
                    obj->unk_78 = (obj->unk_8 + 0x4000) & 0xFFFF;
                    obj->unk_7C = RandRange(120, 240);
                    ModelActor_SetAnim(obj, 0x38, 0x100);
                }
            }
            break;

        case 3:
            ModelActor_SetAnim(obj, 0x37, 0x100);
            if (obj->unk_68 != 0) {
                ((Object *)obj->unk_90)->unk_18 = 0;
                ((Object *)obj->unk_68)->unk_68 = 3;
                obj->unk_68 = 0;
            }
            /* Turns towards unk_7C (the remaining turn time) rather than unk_78. */
            if (obj->unk_7C != 0) {
                obj->unk_8 = AngleApproach(obj->unk_7C, obj->unk_8, 16);
                obj->unk_7C--;
            } else {
                obj->unk_8 = (obj->unk_8 - 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, D_800BD2D0, 0x2000, 0)) {
                obj->unk_74 = 1;
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;

        case 4:
            ModelActor_SetAnim(obj, 0x38, 0x100);
            if (obj->unk_68 != 0) {
                ((Object *)obj->unk_90)->unk_18 = 0;
                ((Object *)obj->unk_68)->unk_68 = 3;
                obj->unk_68 = 0;
            }
            if (obj->unk_7C != 0) {
                obj->unk_8 = AngleApproach(obj->unk_7C, obj->unk_8, 16);
                obj->unk_7C--;
            } else {
                obj->unk_8 = (obj->unk_8 + 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, D_800BD2D0, 0x2000, 0)) {
                obj->unk_74 = 1;
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;
    }
}
