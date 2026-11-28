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

/* Braxis (model slot MSLOT_BRAXIS, object type OBJ_TYPE_BRAXIS). Fields in vars.braxis
 * (BraxisVars). */

/* Creates Braxis at (x, y, z). */
Object *Braxis_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(MSLOT_BRAXIS, x, y, z);
    Object *child;

    obj->priority = 8;
    obj->alpha = 0xFF;
    obj->worldPos[0] = obj->vars.braxis.homeX = x;
    obj->worldPos[1] = y;
    obj->worldPos[2] = obj->vars.braxis.homeZ = z;
    obj->floorY = y;
    obj->vars.braxis.state = 3;
    obj->update = Braxis_Update;
    obj->vars.braxis.attack = NULL;
    obj->unk_28 = 0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = OBJ_TYPE_BRAXIS;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, ANIM_BRAXIS_IDLE, 256);
    obj->height = obj->radius = 300.0f;
    obj->shadowSize = 2000.0f;

    child = GlowDisc_Create(NULL, NULL, 16, 3.0f);
    child->vars.disc.r = 0xFF;
    child->vars.disc.g = 0;
    child->vars.disc.b = 0;
    child->vars.disc.parent = obj;
    child->attachMtx = &gBraxisJawMtxLocal;
    child->alpha = 0;
    obj->vars.braxis.jawGlow = child;
    return obj;
}

/* Defeated: plays the death animation, falls, fades out, then frees itself, resets the
 * camera and starts the "DLSTR04_BRAXIS_DEFEATED" dialog if the player is alive. */
void Braxis_Defeated(Object *obj) {
    Object *child;
    s32 done;

    obj->unk_28 = 0;
    if (obj->vars.braxis.attack != NULL) {
        obj->vars.braxis.attack->vars.pgen.state = 3;
        obj->vars.braxis.attack = NULL;
    }
    if (obj->update != Braxis_Defeated) {
        obj->update = Braxis_Defeated;
        ModelActor_SetAnim(obj, ANIM_BRAXIS_DEATH, 256);
        Audio_PlaySfxAt(SFX2_BRAXIS_DEATH, 2, 16000.0f, obj->worldPos, 0);
        child = obj->vars.braxis.jawGlow;
        if (child != NULL) {
            child->alpha = 0;
            child->destroy(child);
        }
    }
    Obj_SavePos(obj);
    obj->vel[0] = obj->vel[2] = 0.0f;
    if (obj->anim == ANIM_BRAXIS_DEATH) {
        done = ModelActor_AnimOnce(obj);
        obj->vel[1] = -300.0f;
        if (done == 1) {
            ModelActor_SwitchAnim(obj, ANIM_UNK_61, 256);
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
        if (obj->vars.braxis.attack != NULL) {
            return;
        }
        if (obj->health <= 0) {
            Braxis_Defeated(obj);
            return;
        }
        obj->update = Braxis_Hurt;
        ModelActor_SetAnim(obj, ANIM_BRAXIS_HURT, 256);
        Audio_PlaySfxAt(guRandom() % 3 + SFX2_BRAXIS_HURT, 2, 16000.0f, obj->worldPos, 0);
        if (obj->vars.braxis.jawGlow != NULL) {
            obj->vars.braxis.jawGlow->alpha = 0;
        }
    }
    obj->vel[0] = MulSin(1550, obj->rotY);
    obj->vel[1] = 0.0f;
    obj->vel[2] = MulCos(1550, obj->rotY);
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
    obj->vel[0] = MulSin(3100, obj->rotY);
    obj->vel[1] = 0.0f;
    obj->vel[2] = MulCos(3100, obj->rotY);
    Obj_ApplyVelocity(obj);

    switch (obj->vars.braxis.state) {
        case 1:
            Obj_TurnToward(obj, gPlayer, 4);
            if (dist < 1000) {
                obj->vars.braxis.state = 2;
                ModelActor_SetAnim(obj, ANIM_BRAXIS_IDLE, 256);
                Audio_PlaySfxAt(guRandom() % 2 + SFX2_UNK_65, 2, 8000.0f, obj->worldPos, 0);
            } else if (dist < 10000) {
                ModelActor_SetAnim(obj, ANIM_BRAXIS_ATTACK, 256);
                if (obj->vars.braxis.attack == NULL && obj->animTime > 6.0f) {
                    Audio_PlaySfxAt(SFX2_BRAXIS_ATTACK, 2, 16000.0f, obj->worldPos, 0);
                    obj->vars.braxis.attack = ParticleGen_Create(7, 0, 0, 250, 6, 0, gBoss, gPlayer, 3600, 36,
                                                     gPlayer->height - 100.0f, &gBraxisJawMtxLocal, 48);
                    obj->vars.braxis.jawGlow->alpha = 0xFF;
                }
            } else {
                ModelActor_SetAnim(obj, ANIM_UNK_58, 256);
            }
            break;

        case 2:
            ModelActor_SetAnim(obj, ANIM_BRAXIS_IDLE, 256);
            if (obj->vars.braxis.attack != NULL) {
                obj->vars.braxis.jawGlow->alpha = 0;
                obj->vars.braxis.attack->vars.pgen.state = 3;
                obj->vars.braxis.attack = NULL;
            }
            Obj_PlayAnimCycleSfx(obj);
            if (dist > 16000) {
                if (guRandom() % 2) {
                    obj->vars.braxis.state = 3;
                    obj->vars.braxis.turnTarget = (obj->rotY - 0x4000) & 0xFFFF;
                    obj->vars.braxis.turnFrames = RandRange(120, 240);
                    ModelActor_SetAnim(obj, ANIM_UNK_55, 256);
                } else {
                    obj->vars.braxis.state = 4;
                    obj->vars.braxis.turnTarget = (obj->rotY + 0x4000) & 0xFFFF;
                    obj->vars.braxis.turnFrames = RandRange(120, 240);
                    ModelActor_SetAnim(obj, ANIM_UNK_56, 256);
                }
            }
            break;

        case 3:
            ModelActor_SetAnim(obj, ANIM_UNK_55, 256);
            if (obj->vars.braxis.attack != NULL) {
                obj->vars.braxis.jawGlow->alpha = 0;
                obj->vars.braxis.attack->vars.pgen.state = 3;
                obj->vars.braxis.attack = NULL;
            }
            /* Turns towards turnFrames (the remaining turn time) rather than turnTarget. */
            if (obj->vars.braxis.turnFrames != 0) {
                obj->rotY = AngleApproach(obj->vars.braxis.turnFrames, obj->rotY, 16);
                obj->vars.braxis.turnFrames--;
            } else {
                obj->rotY = (obj->rotY - 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, gPlayer, 0x2000, 0)) {
                obj->vars.braxis.state = 1;
                ModelActor_SetAnim(obj, ANIM_UNK_58, 256);
            }
            break;

        case 4:
            ModelActor_SetAnim(obj, ANIM_UNK_56, 256);
            if (obj->vars.braxis.attack != NULL) {
                obj->vars.braxis.jawGlow->alpha = 0;
                obj->vars.braxis.attack->vars.pgen.state = 3;
                obj->vars.braxis.attack = NULL;
            }
            if (obj->vars.braxis.turnFrames != 0) {
                obj->rotY = AngleApproach(obj->vars.braxis.turnFrames, obj->rotY, 16);
                obj->vars.braxis.turnFrames--;
            } else {
                obj->rotY = (obj->rotY + 0x180) & 0xFFFF;
            }
            if (Obj_InView(obj, gPlayer, 0x2000, 0)) {
                obj->vars.braxis.state = 1;
                ModelActor_SetAnim(obj, ANIM_UNK_58, 256);
            }
            break;
    }
}
