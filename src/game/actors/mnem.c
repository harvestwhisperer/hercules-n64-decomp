#include "common.h"
#include "ultra64.h"

static s32 sMnemHurtTimer; /* countdown to the hurt cry */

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

/* Boss of the "DLHIND_MNEM" dialogs (object type OBJ_TYPE_MNEM, stored in gBoss by
 * actor_spawn). It rises from below once gDialogVars.mnemStep reaches 7, then picks one of three
 * attacks (vars.mnem.state): throw a rock (OBJ_TYPE_THROWABLE object, vars.mnemRock, held in
 * hold.carried until thrown) or two projectile attacks (ParticleGen_Create, also held in
 * hold.carried). Fields in vars.mnem (MnemVars); sound is a sound emitter while rising. */

extern s32 gMnemPalmMtxLocal;
extern s32 gMnemHeadMtxLocal;
extern s32 gMnemPalmMtx;

/* Creates the boss at (x, y, z) with model `model`, 1450 units below its resting height. */
Object *Mnem_Create(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *child;

    gModelSlotObj[model] = obj;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y - 1450;
    obj->worldPos[2] = z;
    obj->vars.mnem.restY = y;
    obj->floorY = y;
    obj->vars.mnem.state = 0;

    child = GlowDisc_Create(NULL, NULL, 16, 12.0f);
    child->vars.disc.g = 32;
    child->vars.disc.r = 0xFF;
    child->vars.disc.b = 0;
    child->vars.disc.parent = obj;
    child->attachMtx = &gMnemPalmMtxLocal;
    child->alpha = 0;
    obj->vars.mnem.palmGlow = child;

    obj->update = Mnem_Update;
    obj->vars.mnem.hold.carried = NULL;
    obj->unk_28 = 0;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = OBJ_TYPE_MNEM;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 32.0f;
    ModelActor_SetAnim(obj, ANIM_UNK_44, 256);
    obj->height = obj->radius = 300.0f;
    obj->shadowSize = 200.0f;
    ModelSlot_LoadWithGeom(MSLOT_UNK_101, MODEL_UNK_1768, 0, 0, 0, 0);
    Resource_LoadModel(MSLOT_UNK_76, MODEL_UNK_1769);
    return obj;
}

/* Defeated: death animation and cries, stops the area music; at its end frees itself, resets
 * the camera and starts "DLHIND_MNEM_DEFEATED" if the player is alive. */
void Mnem_Defeated(Object *obj) {
    Object *other;

    if (obj->update != Mnem_Defeated) {
        ModelActor_SetAnim(obj, ANIM_MNEM_DEATH, 256);
        Audio_PlaySfxAt(SFX1_MNEM_DEATH, 1, 7000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(guRandom() % 3 + SFX2_UNK_17, 2, 7000.0f, obj->worldPos, 0);
        obj->update = Mnem_Defeated;
        Audio_PlayAreaSong(gCurrentArea);
        other = obj->vars.mnem.palmGlow;
        if (other != NULL) {
            other->destroy(other);
        }
        if (obj->vars.mnem.hold.carried != NULL) {
            other = obj->vars.mnem.hold.carried;
            obj->vars.mnem.hold.carried = NULL;
            if (other->type == OBJ_TYPE_PARTICLE_GEN) {
                other->vars.pgen.state = 3;
            } else {
                if (other->vars.mnemRock.ownerModel != NULL) {
                    other->vars.mnemRock.ownerModel->destroy(other->vars.mnemRock.ownerModel);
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

/* Main update: dies when out of health, faces the player and runs the state. */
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
    /* The rise and attack animations play once, the others loop. */
    switch (obj->anim) {
        case ANIM_MNEM_RISE:
        case ANIM_MNEM_PALM_ATTACK:
        case ANIM_MNEM_THROW:
        case ANIM_MNEM_HEAD_ATTACK:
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

    switch (obj->vars.mnem.state) {
        case 0:
            if (gDialogVars.mnemStep >= 7) {
                Audio_PlaySfxAt(SFX2_UNK_11, 2, 8000.0f, obj->worldPos, 0);
                obj->vars.mnem.state = 1;
            }
            break;

        case 1:
            if (obj->worldPos[1] < obj->vars.mnem.restY) {
                obj->worldPos[1] += 11.0f;
                if (obj->vars.mnem.restY < obj->worldPos[1]) {
                    obj->worldPos[1] = obj->vars.mnem.restY;
                }
            } else {
                if (done == 1 && obj->anim == ANIM_MNEM_RISE) {
                    obj->sound->destroy(obj->sound);
                    obj->vars.mnem.state = 2;
                    obj->vars.mnem.hold.carried = NULL;
                    Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
                    Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_MNEM);
                }
                ModelActor_SetAnim(obj, ANIM_MNEM_RISE, 196);
                if (obj->cooldown == 0 && !(obj->animTime < 26.0f) && obj->animTime < 30.0f) {
                    Audio_PlaySfxAt(SFX1_UNK_27, 1, 8000.0f, obj->worldPos, 0);
                    obj->cooldown = 4;
                }
            }
            ScreenShake(10);
            if (obj->sound == NULL) {
                obj->sound = SoundEmitter_Create(SFX0_UNK_21, 0, 0);
            }
            break;

        case 2:
            switch (guRandom() % 3) {
                case 0:
                    obj->vars.mnem.state = 3;
                    ModelActor_RestartAnim(obj, ANIM_MNEM_THROW, 256);
                    Audio_PlaySfxAt(SFX2_UNK_15, 2, 7000.0f, obj->worldPos, 0);
                    break;
                case 1:
                    obj->vars.mnem.state = 4;
                    ModelActor_RestartAnim(obj, ANIM_MNEM_PALM_ATTACK, 256);
                    break;
                case 2:
                    obj->vars.mnem.state = 5;
                    ModelActor_RestartAnim(obj, ANIM_MNEM_HEAD_ATTACK, 256);
                    break;
            }
            break;

        case 3:
            if (done == 1 && obj->anim == ANIM_MNEM_THROW) {
                obj->vars.mnem.state = 2;
                if (obj->vars.mnem.hold.carried != NULL) {
                    rock = obj->vars.mnem.hold.carried;
                    if (rock->vars.mnemRock.ownerModel != NULL) {
                        rock->vars.mnemRock.ownerModel->destroy(rock->vars.mnemRock.ownerModel);
                    }
                    rock->destroy(rock);
                }
                obj->vars.mnem.hold.carried = NULL;
                break;
            }
            ModelActor_StartAnim(obj, ANIM_MNEM_THROW, 256);
            if (obj->vars.mnem.hold.carried == NULL && obj->animTime >= 30.0f && obj->animTime < 67.0f) {
                /* Picks up a rock. */
                rock = Obj_CreateModel(MSLOT_UNK_101);
                rock->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                rock->priority = 2;
                rock->type = OBJ_TYPE_THROWABLE;
                obj->vars.mnem.unk_50 = 0;
                rock->vars.mnemRock.hold.w = 0;
                rock->attachMtx = &gMnemPalmMtx;
                rock->floorY = obj->worldPos[1];
                rock->radius = 120.0f;
                rock->height = 250.0f;
                rock->collision = 0;
                rock->vars.mnemRock.weight = 4000;
                rock->vars.mnemRock.kind = 1;
                rock->vars.mnemRock.alpha = 0;
                rock->unk_28 = 0;
                rock->alpha = 0xFF;
                Obj_PickUp(rock, obj);
                child = ModelActor_Create(MSLOT_UNK_76, 0, 0, 0);
                child->renderState = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
                child->update = Obj_NoOp;
                child->draw = Obj_NoOp;
                child->type = OBJ_TYPE_UNK_69;
                child->collision = 0;
                child->scale[2] = child->scale[1] = child->scale[0] = 16.0f;
                rock->vars.mnemRock.ownerModel = child;
            } else if (obj->animTime >= 68.0f && obj->vars.mnem.hold.carried != NULL) {
                /* Throws the rock at the player. */
                rock = obj->vars.mnem.hold.carried;
                rock->vars.mnemRock.hold.w = 2;
                rock->draw = Obj_DrawModelProp;
                Obj_GetMtxWorldPos(obj, rock->worldPos, 0, gMnemPalmMtxLocal);
                d[0] = gPlayer->worldPos[0] - rock->worldPos[0];
                d[1] = gPlayer->worldPos[1] - 100.0f - rock->worldPos[1];
                d[2] = gPlayer->worldPos[2] - rock->worldPos[2];
                dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
                rock->rotY = atan2s(d[0], d[2]);
                rock->rotZ = guRandom() % 0xFFFF;
                rock->rotX = atan2s(d[1], dist);
                rock->update = Mnem_RockUpdate;
                rock->vars.mnemRock.speed = 6000;
                rock->vars.mnemRock.spin = RandRange(-0x200, 0x200);
                rock->floorY = rock->worldPos[1];
                obj->vars.mnem.hold.carried = NULL;
            }
            if (obj->cooldown == 0 && !(obj->animTime < 61.0f) && obj->animTime < 70.0f) {
                Audio_PlaySfxAt(SFX1_UNK_28, 1, 7000.0f, obj->worldPos, 0);
                obj->cooldown = 8;
            }
            break;

        case 4:
            if (done == 1 && obj->anim == ANIM_MNEM_PALM_ATTACK) {
                obj->vars.mnem.state = 2;
                obj->vars.mnem.hold.carried = NULL;
                break;
            }
            ModelActor_StartAnim(obj, ANIM_MNEM_PALM_ATTACK, 256);
            if (obj->vars.mnem.hold.carried == NULL && obj->animTime >= 58.0f) {
                Audio_PlaySfxAt(SFX1_UNK_19, 1, 7000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(SFX2_UNK_12, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnem.hold.carried = ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, gPlayer, 3100, 20,
                                                   gPlayer->height - 100.0f, &gMnemPalmMtxLocal, 32);
                obj->vars.mnem.palmGlow->alpha = 0xFF;
            } else if (obj->animTime >= 130.0f) {
                obj->vars.mnem.palmGlow->alpha = 0;
                obj->vars.mnem.hold.carried->vars.pgen.state = 3;
            }
            break;

        case 5:
            if (done == 1 && obj->anim == ANIM_MNEM_HEAD_ATTACK) {
                obj->vars.mnem.state = 2;
                obj->vars.mnem.hold.carried = NULL;
                break;
            }
            ModelActor_StartAnim(obj, ANIM_MNEM_HEAD_ATTACK, 256);
            if (obj->vars.mnem.hold.carried == NULL && obj->animTime >= 28.0f) {
                Audio_PlaySfxAt(SFX1_UNK_20, 1, 7000.0f, obj->worldPos, 0);
                Audio_PlaySfxAt(SFX2_UNK_13, 2, 7000.0f, obj->worldPos, 0);
                obj->vars.mnem.hold.carried = ParticleGen_Create(7, 0, 0, 640, 30, 0, gBoss, gPlayer, 3100, 20,
                                                   gPlayer->height - 100.0f, &gMnemHeadMtxLocal, 26);
            } else if (obj->animTime >= 68.0f && obj->vars.mnem.hold.carried != NULL) {
                obj->vars.mnem.hold.carried->vars.pgen.state = 3;
            }
            break;
    }
}

/* Hurt: hides the glow, after 12 frames plays a hurt cry, releases what it holds. */
void Mnem_Hurt(Object *obj) {
    Object *held;

    if (obj->update != Mnem_Hurt) {
        obj->update = Mnem_Hurt;
        sMnemHurtTimer = 12;
        obj->vars.mnem.palmGlow->alpha = 0;
    }
    if (sMnemHurtTimer != 0 && --sMnemHurtTimer == 0) {
        ModelActor_SetAnim(obj, ANIM_MNEM_HURT, 256);
        Audio_PlaySfxAt(guRandom() % 4 + SFX1_MNEM_HURT, 1, 7000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(SFX2_UNK_20, 2, 7000.0f, obj->worldPos, 0);
    }
    held = obj->vars.mnem.hold.carried;
    if (held != NULL) {
        obj->vars.mnem.hold.carried = NULL;
        if (held->type == OBJ_TYPE_PARTICLE_GEN) {
            held->vars.pgen.state = 3;
        } else {
            if (held->vars.mnemRock.ownerModel != NULL) {
                held->vars.mnemRock.ownerModel->destroy(held->vars.mnemRock.ownerModel);
            }
            held->destroy(held);
        }
    }
    ModelActor_AnimLoop(obj);
}

/* Back to choosing an attack (set by tu_0A450 when the boss is hit). */
void Mnem_Resume(Object *obj) {
    obj->vars.mnem.state = 2;
    obj->update = Mnem_Update;
}

/* Thrown rock: spins, flies along its heading and pitch, follows the floor; when the collision
 * check reports a hit, plays an impact and frees itself and its child. */
void Mnem_RockUpdate(Object *obj) {
    s32 hit;

    Obj_SavePos(obj);
    obj->rotZ += obj->vars.mnemRock.spin;
    obj->vel[0] = MulSin(obj->vars.mnemRock.speed, obj->rotY);
    obj->vel[1] = MulSin(obj->vars.mnemRock.speed, obj->rotX);
    obj->vel[2] = MulCos(obj->vars.mnemRock.speed, obj->rotY);
    Obj_ApplyVelocity(obj);
    gFloorY = obj->floorY;
    hit = Obj_MoveAndLand(obj, 0);
    obj->floorY = gFloorY;
    Obj_HitPlayerInRange(obj, gPlayer);
    if (hit) {
        Audio_PlaySfxAt(SFX2_UNK_16, 2, 7000.0f, obj->worldPos, 0);
        obj->vel[1] = 0.0f;
        obj->vars.mnemRock.unk_6C = 0;
        obj->draw = Obj_NoOp;
        obj->update = Obj_NoOp;
        obj->worldPos[1] = gFloorY;
        obj->destroy(obj);
        obj = obj->vars.mnemRock.ownerModel;
        obj->destroy(obj);
    }
}
