#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/gfx/effects.h"
#include "src/game/actors/witch.h"
#include "src/game/math/vecmath.h"

/* Witch enemy (model slot MSLOT_WITCH, object type OBJ_TYPE_WITCH). It rises out of the ground
 * to its spawn height (restY) and sinks back down by up to height. Fields in vars.witch
 * (WitchVars). */

/* Creates a witch at (x, y, z), sunk below y. */
Object *Witch_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(MSLOT_WITCH, x, y, z);

    gModelSlotObj[MSLOT_WITCH] = obj;
    obj->shadowSize = 0.0f;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->height = 350.0f;
    obj->worldPos[0] = obj->vars.witch.homeX = x;
    obj->worldPos[2] = z;
    obj->vars.witch.restY = y;
    obj->vars.witch.homeZ = z;
    obj->floorY = y;
    obj->vars.witch.attackSlots = 0;
    obj->vars.witch.damageTaken = 0;
    obj->vars.witch.attackDelay = 0;
    obj->update = Witch_Update;
    obj->unk_28 = 0;
    obj->radius = 110.0f;
    obj->worldPos[1] = y - obj->height;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = OBJ_TYPE_WITCH;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 16.0f;
    ModelActor_SetAnim(obj, ANIM_WITCH_MOVE, 256);
    return obj;
}

/* Main state: rises and attacks when the player is close, sinks when far away, and drifts
 * forward while moving. */
void Witch_Update(Object *obj) {
    u8 color[3];
    s32 dist;
    s32 moving = FALSE;
    s32 done;

    if (obj->health <= 0) {
        Obj_ReleaseAttackSlot(obj);
        obj->update = Witch_Defeated;
        Witch_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->spellHit = 0;
    if (obj->vars.witch.damageTaken > 0) {
        obj->vars.witch.damageTaken -= 2;
        if (obj->vars.witch.damageTaken < 0) {
            obj->vars.witch.damageTaken = 0;
        }
    }

    if (obj->anim == ANIM_WITCH_ATTACK) {
        /* Attacking. */
        Obj_TurnToward(obj, gPlayer, 4);
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0 && !(obj->animTime < 22.0f) && obj->animTime < 25.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_118, 0, 4000.0f, obj->worldPos, 0);
            obj->cooldown = 3;
        }
        if (!(gFrameCount & 0xF) && guRandom() % 3 == 0) {
            Audio_PlaySfxAt(SFX2_UNK_93, 2, 4000.0f, obj->worldPos, 0);
        }
        obj->vel[0] = MulSin(320, obj->rotY);
        obj->vel[2] = MulCos(320, obj->rotY);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->floorY = gFloorY;
        if (gSurfaceObject != NULL) {
            color[0] = gSurfaceObject->vars.surface.color[0];
            color[1] = gSurfaceObject->vars.surface.color[1];
            color[2] = gSurfaceObject->vars.surface.color[2];
            if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                color[2] = color[1] = color[0] = 0xFF;
            }
            if (!(gFrameCount & 1)) {
                Ripple_Create(obj, color);
            }
        }
        Obj_BumpActors(obj, 100, 100, 100, 100, 0);
        if (obj->worldPos[1] > obj->vars.witch.restY) {
            Obj_RestorePosKeepRot(obj);
            obj->worldPos[1] = obj->vars.witch.restY;
        } else if (obj->worldPos[1] < obj->vars.witch.restY - obj->height) {
            Obj_RestorePosKeepRot(obj);
            obj->worldPos[1] = obj->vars.witch.restY - obj->height;
        }
        if (!done) {
            return;
        }
    } else {
        ModelActor_AnimLoop(obj);
    }

    /* A dead player counts as at least 3100 away. */
    if (gPlayer->health <= 0 && Obj_Distance(obj, gPlayer, 1, 1) < 3100) {
        dist = 3100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 3000)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    Obj_TurnToward(obj, gPlayer, 4);

    if (dist <= 320) {
        if (obj->vars.witch.attackDelay != 0) {
            obj->vars.witch.attackDelay--;
        }
        Witch_Rise(obj, 24);
        if (obj->vars.witch.attackDelay == 0) {
            ModelActor_RestartAnim(obj, ANIM_WITCH_ATTACK, 384);
            obj->vars.witch.attackDelay = RandRange(16, 36);
        } else {
            ModelActor_SetAnim(obj, ANIM_WITCH_MOVE, 256);
        }
    } else {
        if (dist <= 1400) {
            if (Obj_TakeAttackSlot(obj)) {
                moving = TRUE;
                Witch_Rise(obj, 16);
            }
        } else {
            moving = TRUE;
            Witch_Sink(obj, 24);
        }
        if (gPlayer->health <= 0) {
            moving = FALSE;
            Witch_Sink(obj, 8);
        }
        if (moving) {
            if (!(gFrameCount & 0xF) && guRandom() % 3 == 0) {
                Audio_PlaySfxAt(SFX2_UNK_93, 2, 4000.0f, obj->worldPos, 0);
            }
            ModelActor_SetAnim(obj, ANIM_WITCH_MOVE, 256);
            obj->vel[0] = MulSin(600, obj->rotY);
            obj->vel[2] = MulCos(600, obj->rotY);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 0);
            obj->floorY = gFloorY;
            if (gSurfaceObject != NULL) {
                color[0] = gSurfaceObject->vars.surface.color[0];
                color[1] = gSurfaceObject->vars.surface.color[1];
                color[2] = gSurfaceObject->vars.surface.color[2];
                if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                    color[2] = color[1] = color[0] = 0xFF;
                }
                if (!(gFrameCount & 1)) {
                    Ripple_Create(obj, color);
                }
            }
        }
    }
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (obj->worldPos[1] > obj->vars.witch.restY) {
        Obj_RestorePosKeepRot(obj);
        obj->worldPos[1] = obj->vars.witch.restY;
    } else if (obj->worldPos[1] < obj->vars.witch.restY - obj->height) {
        Obj_RestorePosKeepRot(obj);
        obj->worldPos[1] = obj->vars.witch.restY - obj->height;
    }
}

/* Plays an impact sound that depends on the player character (types 1-2 and 3-4). */
void Witch_PlayHitSounds(Object *obj) {
    s32 type = gPlayer->vid;

    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + SFX1_UNK_126, 1, 4000.0f, obj->worldPos, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
    }
}

/* Hurt: hurt animation and hit effect, then retreats backwards while sinking for
 * retreatFrames frames before returning to Witch_Update. */
void Witch_Hurt(Object *obj) {
    u8 color[3];
    s32 done;

    if (obj->update != Witch_Hurt) {
        ModelActor_StartAnim(obj, ANIM_WITCH_HURT, 256);
        Witch_PlayHitSounds(obj);
        obj->update = Witch_Hurt;
        obj->vars.witch.hurtState = 0;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }

    switch (obj->vars.witch.hurtState) {
        case 0:
            done = ModelActor_AnimOnce(obj);
            if (done == 1) {
                ModelActor_SetAnim(obj, ANIM_WITCH_MOVE, 256);
                obj->vars.witch.hurtState = done;
            }
            break;

        case 1:
            ModelActor_AnimLoop(obj);
            if (obj->vars.witch.retreatFrames != 0) {
                Obj_SavePos(obj);
                Witch_Sink(obj, 32);
                obj->vars.witch.retreatFrames--;
                Obj_TurnToward(obj, gPlayer, 4);
                if (!(gFrameCount & 0xF) && guRandom() % 3 == 0) {
                    Audio_PlaySfxAt(SFX2_UNK_93, 2, 4000.0f, obj->worldPos, 0);
                }
                obj->vel[0] = MulSin(700, (obj->rotY + 0x8000) & 0xFFFF);
                obj->vel[2] = MulCos(700, (obj->rotY + 0x8000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->floorY = gFloorY;
                if (gSurfaceObject != NULL) {
                    color[0] = gSurfaceObject->vars.surface.color[0];
                    color[1] = gSurfaceObject->vars.surface.color[1];
                    color[2] = gSurfaceObject->vars.surface.color[2];
                    if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                        color[2] = color[1] = color[0] = 0xFF;
                    }
                    if (!(gFrameCount & 1)) {
                        Ripple_Create(obj, color);
                    }
                }
                Obj_BumpActors(obj, 100, 100, 100, 100, 0);
                if (obj->worldPos[1] > obj->vars.witch.restY) {
                    Obj_RestorePosKeepRot(obj);
                    obj->worldPos[1] = obj->vars.witch.restY;
                } else if (obj->worldPos[1] < obj->vars.witch.restY - obj->height) {
                    Obj_RestorePosKeepRot(obj);
                    obj->worldPos[1] = obj->vars.witch.restY - obj->height;
                }
            } else {
                obj->update = Witch_Update;
            }
            break;
    }
}

/* Rises by step, up to the spawn height. */
void Witch_Rise(Object *obj, s32 step) {
    if (obj->worldPos[1] < obj->vars.witch.restY) {
        obj->worldPos[1] += step;
        if (obj->worldPos[1] > obj->vars.witch.restY) {
            obj->worldPos[1] = obj->vars.witch.restY;
        }
        obj->floorY = obj->worldPos[1];
    }
}

/* Sinks by step, down to height below the spawn height. */
void Witch_Sink(Object *obj, s32 step) {
    if (obj->worldPos[1] > obj->vars.witch.restY - obj->height) {
        obj->worldPos[1] -= step;
        if (obj->worldPos[1] < obj->vars.witch.restY - obj->height) {
            obj->worldPos[1] = obj->vars.witch.restY - obj->height;
        }
        obj->floorY = obj->worldPos[1];
    }
}

/* Defeated: counts the kill, plays the hurt animation, then sinks into the ground and
 * destroys itself. */
void Witch_Defeated(Object *obj) {
    if (obj->vars.witch.spawnGroup > 0) {
        gSpawnGroupKills[obj->vars.witch.spawnGroup - 1]++;
        obj->vars.witch.spawnGroup = 0;
    }
    ModelActor_SetAnim(obj, ANIM_WITCH_HURT, 256);
    if (ModelActor_AnimOnce(obj) == 1) {
        Witch_Sink(obj, 16);
        if (obj->worldPos[1] == obj->vars.witch.restY - obj->height) {
            obj->destroy(obj);
        }
    }
}

/* Contact between the witch and `other` (a player character, or NULL). During its attack
 * animation the witch's attack hits `other` (Obj_TakeDamage with 95). Within 200 (x, z),
 * 600 (y) and distance 200 the pair goes to Obj_PushOut, in the order chosen by `push`;
 * `range` (x, y, z) and `maxDist` extend those limits when `damage` is given. When risen and
 * not retreating the witch then takes `damage` from `other`: defeated, or hurt.
 * Returns bit 0 when the witch was hit, bit 1 when its attack hit `other`. */
s32 Witch_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 push, s32 arg7) {
    s32 canHit = TRUE;
    s32 pushOther = push;
    s32 inRange = TRUE;
    s32 result = 0;
    s32 busy = FALSE;
    s32 type;
    s32 rangeX;
    s32 rangeY;
    s32 rangeZ;
    s32 rangeDist;
    f32 d;
    s32 dist;

    if (obj->health <= 0) {
        return 0;
    }
    if (other != NULL) {
        type = other->vid;
        if (type == 1 || type == 2) {
            if (other->vars.hercules.guarding != 0 || gDialogActive != 0) {
                busy = TRUE;
            }
        } else if (type == 3 || type == 4) {
            if (other->vars.player.busy != 0 || gDialogActive != 0) {
                busy = TRUE;
            }
        } else if (type == 5) {
            if (gDialogActive != 0) {
                busy = TRUE;
            }
        }

        if (obj->update != Actor_SpellHitUpdate) {
            switch (obj->anim) {
                case ANIM_WITCH_ATTACK:
                    /* The attack lands between animation times 25 and 33. */
                    if (!(obj->animTime < 25.0) && obj->animTime < 33.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x6000, 320)) {
                        if (obj->cooldown == 0 && !busy) {
                            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 4;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150,
                                          -1300, (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if (Obj_TakeDamage(obj, other, 95) != 0) {
                            other->unk_28 = 0;
                        } else {
                            result |= 2;
                        }
                    }
                    rangeX = 200;
                    rangeY = 600;
                    rangeZ = 200;
                    rangeDist = 200;
                    break;

                case ANIM_WITCH_MOVE:
                    if (obj->health <= 0) {
                        pushOther = FALSE;
                    }
                    /* fallthrough */
                default:
                    rangeX = 200;
                    rangeY = 600;
                    rangeZ = 200;
                    rangeDist = 200;
                    break;
            }
        } else {
            rangeX = 200;
            rangeY = 600;
            rangeZ = 200;
            rangeDist = 200;
        }

        d = other->worldPos[0] - obj->worldPos[0];
        if (fabsf(d) > rangeX) {
            if (damage == 0 || fabsf(d) > range[0]) {
                return result;
            }
            inRange = FALSE;
        }
        d = other->worldPos[2] - obj->worldPos[2];
        if (fabsf(d) > rangeZ) {
            if (damage == 0 || fabsf(d) > range[2]) {
                return result;
            }
            inRange = FALSE;
        }
        d = other->worldPos[1] - obj->worldPos[1];
        if (fabsf(d) > rangeY) {
            if (damage == 0 || fabsf(d) > range[1]) {
                return result;
            }
            inRange = FALSE;
        }
        dist = Obj_Distance(other, obj, 0, 0);
        if (dist > rangeDist) {
            if (damage != 0) {
                if (dist > maxDist) {
                    return result;
                }
                inRange = FALSE;
            } else {
                return result;
            }
        }
        if (inRange) {
            if (pushOther) {
                Obj_PushOut(obj, other, rangeDist, dist);
            } else {
                Obj_PushOut(other, obj, rangeDist, dist);
            }
        }
    }

    if (obj->worldPos[1] < obj->vars.witch.restY) {
        canHit = FALSE;
    }
    if (obj->vars.witch.retreatFrames > 0) {
        canHit = FALSE;
    }
    if (damage != 0 && canHit && Obj_InHitArc(other, obj, arg7, 0xA000)) {
        obj->unk_28 = 0xC4;
        obj->vars.witch.flashStep = arg5;
        Obj_ReleaseAttackSlot(obj);
        if (Obj_TakeDamage(other, obj, damage)) {
            obj->unk_28 = 0;
            obj->update = Witch_Defeated;
            Witch_PlayHitSounds(obj);
            Witch_Defeated(obj);
        } else {
            obj->vars.witch.damageTaken += damage;
            if (obj->vars.witch.damageTaken >= 60) {
                obj->vars.witch.retreatFrames = RandRange(30, 90);
            } else {
                obj->vars.witch.retreatFrames = 0;
            }
            Witch_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}
