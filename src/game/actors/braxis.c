#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/actors/braxis.h"
#include "src/game/gfx/camera.h"
#include "src/game/ui/dialog.h"
#include "src/game/world/game.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/gfx/effects.h"
#include "src/game/actors/harpy.h"

/* Braxis (model 9, object type 0x13). unk_74 is the state: 1 face the player and attack,
 * 2 close by, 3/4 turn left/right; unk_68 is the attack object from ParticleGen_Create, unk_90 a
 * child object from func_80081F48 shown while attacking. */

/* Creates Braxis at (x, y, z). */
#ifdef NON_MATCHING
/* Callee-saved register allocation and scheduling of the first stores differ. */
Object *Braxis_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(9, x, y, z);
    Object *child;

    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->priority = 8;
    obj->vars.raw.unk_74 = 3;
    obj->update = Braxis_Update;
    obj->alpha = 0xFF;
    obj->vars.raw.unk_6C = x;
    obj->vars.raw.unk_70 = z;
    obj->floorY = y;
    obj->vars.raw.unk_68 = 0;
    obj->unk_28 = 0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = 0x13;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, 0x36, 0x100);
    obj->height = obj->radius = 300.0f;
    obj->shadowSize = 2000.0f;

    child = func_80081F48(NULL, NULL, 16, 3.0f);
    child->vars.raw.unk_2C = 0xFF;
    child->vars.raw.unk_30 = 0;
    child->vars.raw.unk_34 = 0;
    child->vars.raw.unk_5C = (s32)obj;
    child->attachMtx = &gBraxisJawMtxLocal;
    child->alpha = 0;
    obj->vars.raw.unk_90 = (s32)child;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/braxis", Braxis_Create);
#endif

/* Defeated: plays the death animation, falls, fades out, then frees itself, resets the
 * camera and starts the "DLSTR04_BRAXIS_DEFEATED" dialog if the player is alive. */
void Braxis_Defeated(Object *obj) {
    Object *child;
    s32 done;

    obj->unk_28 = 0;
    if (obj->vars.raw.unk_68 != 0) {
        ((Object *)obj->vars.raw.unk_68)->vars.raw.unk_68 = 3;
        obj->vars.raw.unk_68 = 0;
    }
    if (obj->update != Braxis_Defeated) {
        obj->update = Braxis_Defeated;
        ModelActor_SetAnim(obj, 0x3C, 0x100);
        Audio_PlaySfxAt(0x3E, 2, 16000.0f, obj->worldPos, 0);
        child = (Object *)obj->vars.raw.unk_90;
        if (child != NULL) {
            child->alpha = 0;
            child->destroy(child);
        }
    }
    Obj_SavePos(obj);
    obj->vel[0] = obj->vel[2] = 0.0f;
    if (obj->anim == 0x3C) {
        done = ModelActor_AnimOnce(obj);
        obj->vel[1] = -300.0f;
        if (done == 1) {
            ModelActor_SwitchAnim(obj, 0x3D, 0x100);
        }
    } else {
        ModelActor_AnimLoop(obj);
        obj->priority = 8;
        obj->vel[1] = -900.0f;
        obj->alpha -= 3;
    }
    Obj_ApplyVelocity(obj);
    if (obj->alpha <= 0) {
        obj->alpha = 1;
        obj->destroy(obj);
        gCameraFov = 45.0f;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
        if (gPlayer->health > 0) {
            Dialog_LoadByName("DLSTR04_BRAXIS_DEFEATED");
        }
    }
}

/* Hit: plays the hurt animation and a cry while sliding forward, then returns to
 * Braxis_Update; goes to Braxis_Defeated when out of health. */
void Braxis_Hurt(Object *obj) {
    if (obj->update != Braxis_Hurt) {
        if (obj->vars.raw.unk_68 != 0) {
            return;
        }
        if (obj->health <= 0) {
            Braxis_Defeated(obj);
            return;
        }
        obj->update = Braxis_Hurt;
        ModelActor_SetAnim(obj, 0x3B, 0x100);
        Audio_PlaySfxAt(guRandom() % 3 + 0x43, 2, 16000.0f, obj->worldPos, 0);
        if (obj->vars.raw.unk_90 != 0) {
            ((Object *)obj->vars.raw.unk_90)->alpha = 0;
        }
    }
    obj->vel[0] = MulSin(0x60E, obj->rotY);
    obj->vel[1] = 0.0f;
    obj->vel[2] = MulCos(0x60E, obj->rotY);
    Obj_ApplyVelocity(obj);
    if (ModelActor_AnimOnce(obj)) {
        obj->update = Braxis_Update;
    }
}

/* Main state: moves forward, breathes at the player when in range, turns away when far. */
void Braxis_Update(Object *obj) {
    s32 dist;

    if (obj->health <= 0) {
        Braxis_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    ModelActor_AnimLoop(obj);
    dist = Obj_Distance(obj, gPlayer, 0, 1);
    obj->vel[0] = MulSin(0xC1C, obj->rotY);
    obj->vel[1] = 0.0f;
    obj->vel[2] = MulCos(0xC1C, obj->rotY);
    Obj_ApplyVelocity(obj);

    switch (obj->vars.raw.unk_74) {
        case 1:
            Obj_TurnToward(obj, gPlayer, 4);
            if (dist < 1000) {
                obj->vars.raw.unk_74 = 2;
                ModelActor_SetAnim(obj, 0x36, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x41, 2, 8000.0f, obj->worldPos, 0);
            } else if (dist < 10000) {
                ModelActor_SetAnim(obj, 0x39, 0x100);
                if (obj->vars.raw.unk_68 == 0 && obj->animTime > 6.0f) {
                    Audio_PlaySfxAt(0x3C, 2, 16000.0f, obj->worldPos, 0);
                    obj->vars.raw.unk_68 = (s32)ParticleGen_Create(7, 0, 0, 250, 6, 0, gBoss, gPlayer, 3600, 36,
                                                     gPlayer->height - 100.0f, &gBraxisJawMtxLocal, 48);
                    ((Object *)obj->vars.raw.unk_90)->alpha = 0xFF;
                }
            } else {
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;

        case 2:
            ModelActor_SetAnim(obj, 0x36, 0x100);
            if (obj->vars.raw.unk_68 != 0) {
                ((Object *)obj->vars.raw.unk_90)->alpha = 0;
                ((Object *)obj->vars.raw.unk_68)->vars.raw.unk_68 = 3;
                obj->vars.raw.unk_68 = 0;
            }
            Obj_PlayAnimCycleSfx(obj);
            if (dist > 16000) {
                if (guRandom() % 2) {
                    obj->vars.raw.unk_74 = 3;
                    obj->vars.raw.unk_78 = (obj->rotY - 0x4000) & 0xFFFF;
                    obj->vars.raw.unk_7C = RandRange(120, 240);
                    ModelActor_SetAnim(obj, 0x37, 0x100);
                } else {
                    obj->vars.raw.unk_74 = 4;
                    obj->vars.raw.unk_78 = (obj->rotY + 0x4000) & 0xFFFF;
                    obj->vars.raw.unk_7C = RandRange(120, 240);
                    ModelActor_SetAnim(obj, 0x38, 0x100);
                }
            }
            break;

        case 3:
            ModelActor_SetAnim(obj, 0x37, 0x100);
            if (obj->vars.raw.unk_68 != 0) {
                ((Object *)obj->vars.raw.unk_90)->alpha = 0;
                ((Object *)obj->vars.raw.unk_68)->vars.raw.unk_68 = 3;
                obj->vars.raw.unk_68 = 0;
            }
            /* Turns towards unk_7C (the remaining turn time) rather than unk_78. */
            if (obj->vars.raw.unk_7C != 0) {
                obj->rotY = AngleApproach(obj->vars.raw.unk_7C, obj->rotY, 16);
                obj->vars.raw.unk_7C--;
            } else {
                obj->rotY = (obj->rotY - 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, gPlayer, 0x2000, 0)) {
                obj->vars.raw.unk_74 = 1;
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;

        case 4:
            ModelActor_SetAnim(obj, 0x38, 0x100);
            if (obj->vars.raw.unk_68 != 0) {
                ((Object *)obj->vars.raw.unk_90)->alpha = 0;
                ((Object *)obj->vars.raw.unk_68)->vars.raw.unk_68 = 3;
                obj->vars.raw.unk_68 = 0;
            }
            if (obj->vars.raw.unk_7C != 0) {
                obj->rotY = AngleApproach(obj->vars.raw.unk_7C, obj->rotY, 16);
                obj->vars.raw.unk_7C--;
            } else {
                obj->rotY = (obj->rotY + 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, gPlayer, 0x2000, 0)) {
                obj->vars.raw.unk_74 = 1;
                ModelActor_SetAnim(obj, 0x3A, 0x100);
            }
            break;
    }
}
