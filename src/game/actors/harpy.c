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
#include "src/game/actors/harpy.h"
#include "src/game/math/vecmath.h"

/* Harpy enemy (model slot MSLOT_HARPY, object type OBJ_TYPE_HARPY). It hovers around its spawn
 * point (homeX/Y/Z), flies to random points near it (wanderX/Y/Z) and swoops at the player.
 * Fields in vars.harpy (HarpyVars). */

/* Creates a harpy at (x, y, z). */
Object *Harpy_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(MSLOT_HARPY, x, y, z);

    gModelSlotObj[MSLOT_HARPY] = obj;
    obj->shadowSize = 0.0f;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->height = 350.0f;
    obj->worldPos[0] = obj->vars.harpy.homeX = x;
    obj->worldPos[2] = z;
    obj->vars.harpy.homeY = y;
    obj->vars.harpy.homeZ = z;
    obj->floorY = y;
    obj->vars.harpy.dropItem = -1;
    obj->vars.harpy.deathState = 0;
    obj->vars.harpy.state = 0;
    obj->update = Harpy_Update;
    obj->unk_28 = 0;
    obj->radius = 110.0f;
    obj->worldPos[1] = y - obj->height;
    obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = OBJ_TYPE_HARPY;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 16.0f;
    ModelActor_SetAnim(obj, ANIM_HARPY_HOVER, 256);
    return obj;
}

/* Defeated: counts the kill, plays the death animation, falls to the ground, then fades
 * out and destroys itself. */
void Harpy_Defeated(Object *obj) {
    s32 done;

    if (obj->update != Harpy_Defeated) {
        Audio_PlaySfxAt(SFX1_HARPY_DEATH, 1, 4000.0f, obj->worldPos, 0);
        obj->update = Harpy_Defeated;
    }
    if (obj->vars.harpy.spawnGroup > 0) {
        gSpawnGroupKills[obj->vars.harpy.spawnGroup - 1]++;
        obj->vars.harpy.spawnGroup = 0;
    }

    switch (obj->vars.harpy.deathState) {
        case 0:
            ModelActor_StartAnim(obj, ANIM_HARPY_DEATH, 256);
            done = ModelActor_AnimOnce(obj);
            if (done == 1) {
                obj->vars.harpy.deathState = done;
            }
            break;

        case 1:
            ModelActor_SetAnim(obj, ANIM_HARPY_FALL, 256);
            ModelActor_AnimLoop(obj);
            Obj_SavePos(obj);
            obj->vel[0] = obj->vel[2] = 0.0f;
            obj->vel[1] = -600.0f;
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            done = Obj_MoveAndLand(obj, 1);
            obj->floorY = gFloorY;
            if (done || gFloorObject != NULL) {
                obj->vars.harpy.deathState = 2;
                obj->worldPos[1] = gFloorY + 75.0f;
                if (gSurfaceObject != NULL) {
                    Actor_PlayFootstep(obj, SFX0_UNK_77);
                } else if (gFloorObject != NULL) {
                    Actor_PlayFootstep(obj, gFloorObject->unk_D8);
                } else {
                    Actor_PlayFootstep(obj, gFootstepSfx);
                }
            }
            break;

        case 2:
            ModelActor_StartAnim(obj, ANIM_HARPY_DEAD, 256);
            done = ModelActor_AnimOnce(obj);
            if (done == 1) {
                obj->alpha -= 6;
                if (obj->alpha <= 0) {
                    obj->alpha = done;
                    Obj_DropItem(obj);
                    obj->destroy(obj);
                }
            }
            break;
    }
}

/* Picks a random point within 1000 of the spawn point. */
void Harpy_PickWanderPoint(Object *obj) {
    obj->vars.harpy.wanderX = obj->vars.harpy.homeX + RandRange(-1000, 1000);
    obj->vars.harpy.wanderY = obj->vars.harpy.homeY + RandRange(-1000, 1000);
    obj->vars.harpy.wanderZ = obj->vars.harpy.homeZ + RandRange(-1000, 1000);
}

/* Main state machine (see the states above). */
void Harpy_Update(Object *obj) {
    s32 dist;
    s32 done;

    if (obj->health <= 0) {
        Obj_ReleaseAttackSlot(obj);
        Harpy_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->spellHit = 0;
    if (obj->anim < ANIM_HARPY_DEATH ? obj->anim >= ANIM_HARPY_ATTACK : FALSE) {
        done = ModelActor_AnimOnce(obj);
    } else {
        done = ModelActor_AnimLoop(obj);
    }

    /* A dead player counts as at least 5900 away. */
    if (gPlayer->health <= 0 && Obj_Distance(obj, gPlayer, 1, 1) < 5900) {
        dist = 5900;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (obj->alerted == 0 && Actor_OutOfRange(obj, dist, 5800)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    Obj_PlayAnimCycleSfx(obj);
    Obj_TurnToward(obj, gPlayer, 4);
    if (gDialogActive != 0) {
        ModelActor_SetAnim(obj, ANIM_HARPY_HOVER, 256);
        return;
    }
    if (obj->alerted != 0) {
        ModelActor_StartAnim(obj, ANIM_HARPY_SWOOP_START, 256);
        obj->vars.harpy.state = 2;
    }

    switch (obj->vars.harpy.state) {
        case 0:
            ModelActor_SetAnim(obj, ANIM_HARPY_HOVER, 256);
            if (dist < 5800) {
                if (guRandom() % 40 == 0) {
                    if (Obj_TakeAttackSlot(obj)) {
                        ModelActor_StartAnim(obj, ANIM_HARPY_SWOOP_START, 256);
                        obj->vars.harpy.state = 2;
                    } else if (!(guRandom() & 0xF)) {
                        Harpy_PickWanderPoint(obj);
                        obj->vars.harpy.state = 1;
                    }
                } else if (guRandom() % 56 == 0) {
                    Harpy_PickWanderPoint(obj);
                    obj->vars.harpy.state = 1;
                }
            }
            break;

        case 1:
            ModelActor_SetAnim(obj, ANIM_HARPY_HOVER, 256);
            if (Obj_MoveTowards(obj, obj->vars.harpy.wanderX, obj->vars.harpy.wanderY, obj->vars.harpy.wanderZ, 200, 500, 0)) {
                obj->vars.harpy.state = 0;
            }
            break;

        case 2:
            if (obj->anim == ANIM_HARPY_SWOOP_START) {
                if (Obj_MoveTowards(obj, gPlayer->worldPos[0],
                                  gPlayer->worldPos[1] + gPlayer->height,
                                  gPlayer->worldPos[2], 550, 1400, 0)) {
                    ModelActor_StartAnim(obj, ANIM_HARPY_SWOOP, 256);
                    obj->vars.harpy.swoopFrames = 0;
                    obj->alerted = 0;
                }
            } else if (obj->anim == ANIM_HARPY_SWOOP) {
                obj->vars.harpy.swoopFrames++;
                if (Obj_MoveTowards(obj, gPlayer->worldPos[0],
                                  gPlayer->worldPos[1] + gPlayer->height,
                                  gPlayer->worldPos[2], 150, 1100, 0)) {
                    ModelActor_StartAnim(obj, ANIM_HARPY_ATTACK, 256);
                    obj->vars.harpy.state = 3;
                    Audio_PlaySfxAt(guRandom() % 2 + SFX1_HARPY_ATTACK, 1, 4000.0f, obj->worldPos, 0);
                } else if (obj->vars.harpy.swoopFrames >= 29) {
                    Obj_ReleaseAttackSlot(obj);
                    Harpy_PickWanderPoint(obj);
                    obj->vars.harpy.state = 4;
                }
            } else {
                ModelActor_StartAnim(obj, ANIM_HARPY_SWOOP_START, 256);
            }
            break;

        case 3:
            Obj_MoveTowards(obj, gPlayer->worldPos[0], gPlayer->worldPos[1] + gPlayer->height,
                          gPlayer->worldPos[2], 150, 500, 0);
            if (done == 1) {
                Obj_ReleaseAttackSlot(obj);
                Harpy_PickWanderPoint(obj);
                obj->vars.harpy.state = 4;
            }
            break;

        case 4:
            ModelActor_SetAnim(obj, ANIM_HARPY_FLY_BACK, 256);
            if (Obj_MoveTowards(obj, obj->vars.harpy.wanderX, obj->vars.harpy.wanderY, obj->vars.harpy.wanderZ, 200, 700, 0)) {
                obj->vars.harpy.state = 0;
            }
            break;
    }
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
}

/* Plays an impact sound that depends on the player character (types 1-2 and 3-4). */
void Harpy_PlayHitSounds(Object *obj) {
    s32 type = gPlayer->vid;

    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + SFX1_UNK_126, 1, 6000.0f, obj->worldPos, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 6000.0f, obj->worldPos, 0);
    }
}

/* Hurt: cry, hurt animation and hit effect, then back to Harpy_Update when the animation
 * ends. */
void Harpy_Hurt(Object *obj) {
    if (obj->update != Harpy_Hurt) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX1_HARPY_HURT, 1, 4000.0f, obj->worldPos, 0);
        ModelActor_StartAnim(obj, ANIM_HARPY_HURT, 256);
        Harpy_PlayHitSounds(obj);
        obj->update = Harpy_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    if (ModelActor_AnimOnce(obj) == 1) {
        obj->update = Harpy_Update;
    }
}

/* Contact between the harpy and `other` (a player character, or NULL), as Witch_Contact:
 * the harpy's attack (animation ANIM_HARPY_ATTACK) hits with 26, the limits are 100, and the
 * harpy can be hit at any time. */
s32 Harpy_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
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
                case ANIM_HARPY_ATTACK:
                    if (gPlayerInvulnTimer == 0 && Obj_CanHit(obj, other, 0x6000, 320)) {
                        if (obj->cooldown == 0 && !busy) {
                            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 4;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                               (Object *)(s32)(other->height - 50.0f), 300, 150,
                                               -1300, (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if (Obj_TakeDamage(obj, other, 26) != 0) {
                            other->unk_28 = 0;
                        } else {
                            do {
                                result |= 2;
                            } while (0);
                        }
                    }
                    rangeX = 100;
                    rangeY = 100;
                    rangeZ = 100;
                    rangeDist = 100;
                    break;
                default:
                    rangeX = 100;
                    rangeY = 100;
                    rangeZ = 100;
                    rangeDist = 100;
                    break;
            }
        } else {
            rangeX = 100;
            rangeY = 100;
            rangeZ = 100;
            rangeDist = 100;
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

    if (damage != 0 && canHit && Obj_InHitArc(other, obj, arg7, 0xA000)) {
        obj->unk_28 = 0xC4;
        obj->vars.harpy.flashStep = arg5;
        Obj_ReleaseAttackSlot(obj);
        if (Obj_TakeDamage(other, obj, damage)) {
            obj->unk_28 = 0;
            Harpy_PlayHitSounds(obj);
            Harpy_Defeated(obj);
        } else {
            Harpy_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}

/* Plays the two sounds of an animation cycle: `fx` when the animation time enters
 * [start, end), `fx + 1` when it leaves it. unk_D8 keeps which of the two was played last
 * (low and high halfword). Used by the harpy (wing beats) and by Braxis. */
void Obj_PlayAnimCycleSfx(Object *obj) {
    f32 range;
    f32 start;
    f32 end;
    s32 bank = 0;
    s32 fx;
    u32 playedIn;
    u32 playedOut;

    if (obj->unk_D8 == -1) {
        obj->unk_D8 = 0;
    }
    range = 5000.0f;
    start = 0.0f;
    playedIn = obj->unk_D8 & 0xFFFF;
    playedOut = (u32)obj->unk_D8 >> 16;

    switch (obj->anim) {
        case ANIM_HARPY_HOVER:
            start = 14.0f;
            end = 34.0f;
            fx = SFX0_UNK_142;
            break;

        case ANIM_HARPY_FLY_BACK:
            start = 10.0f;
            end = 25.0f;
            fx = SFX0_UNK_142;
            break;

        case ANIM_HARPY_ATTACK:
            start = 4.0f;
            end = 19.0f;
            fx = SFX0_UNK_140;
            break;

        case ANIM_BRAXIS_IDLE:
            fx = SFX2_UNK_63;
            range = 12000.0f;
            start = 7.0f;
            end = 30.0f;
            bank = 2;
            break;
    }

    if (start > 0.0f) {
        if (obj->animTime >= start && obj->animTime < end && !playedIn) {
            playedIn = TRUE;
            playedOut = FALSE;
            Audio_PlaySfxAt(fx, bank, range, obj->worldPos, 0);
        }
        if ((obj->animTime >= end || obj->animTime < start) && !playedOut) {
            playedIn = FALSE;
            playedOut = TRUE;
            Audio_PlaySfxAt(fx + 1, bank, range, obj->worldPos, 0);
        }
        obj->unk_D8 = (playedOut << 16) | playedIn;
    }
}
