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

/* Harpy enemy (model slot 0x22, object type 0x11). It hovers around its spawn point
 * (unk_68, unk_6C, unk_70), flies to random points near it (unk_78, unk_7C, unk_80) and
 * swoops at the player. unk_74 is the state: 0 hover, 1 fly to the point, 2 swoop, 3 attack,
 * 4 fly back; unk_88 counts the swoop frames, unk_8C is the death sub-state. */

extern Object *gHarpy;

/* Creates a harpy at (x, y, z). */
#ifdef NON_MATCHING
/* Scheduling of the first stores differs, as in Witch_Create. */
Object *Harpy_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x22, x, y, z);

    gHarpy = obj;
    obj->priority = 2;
    obj->height = 350.0f;
    obj->worldPos[0] = x;
    obj->worldPos[2] = z;
    obj->alpha = 0xFF;
    obj->vars.raw.unk_84 = -1;
    obj->update = Harpy_Update;
    obj->shadowSize = 0.0f;
    obj->vars.raw.unk_68 = x;
    obj->vars.raw.unk_6C = y;
    obj->vars.raw.unk_70 = z;
    obj->floorY = y;
    obj->vars.raw.unk_8C = 0;
    obj->vars.raw.unk_74 = 0;
    obj->unk_28 = 0;
    obj->radius = 110.0f;
    obj->worldPos[1] = y - obj->height;
    obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    obj->health = obj->maxHealth = 10000;
    obj->type = 0x11;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 16.0f;
    ModelActor_SetAnim(obj, 0x23, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/harpy", Harpy_Create);
#endif

/* Defeated: counts the kill, plays the death animation, falls to the ground, then fades
 * out and destroys itself. */
void Harpy_Defeated(Object *obj) {
    s32 done;

    if (obj->update != Harpy_Defeated) {
        Audio_PlaySfxAt(0x21, 1, 4000.0f, obj->worldPos, 0);
        obj->update = Harpy_Defeated;
    }
    if (obj->vars.raw.unk_34 > 0) {
        gSpawnGroupKills[obj->vars.raw.unk_34 - 1]++;
        obj->vars.raw.unk_34 = 0;
    }

    switch (obj->vars.raw.unk_8C) {
        case 0:
            ModelActor_StartAnim(obj, 0x28, 0x100);
            done = ModelActor_AnimOnce(obj);
            if (done == 1) {
                obj->vars.raw.unk_8C = done;
            }
            break;

        case 1:
            ModelActor_SetAnim(obj, 0x29, 0x100);
            ModelActor_AnimLoop(obj);
            Obj_SavePos(obj);
            obj->vel[0] = obj->vel[2] = 0.0f;
            obj->vel[1] = -600.0f;
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            done = Obj_MoveAndLand(obj, 1);
            obj->floorY = gFloorY;
            if (done || gFloorObject != NULL) {
                obj->vars.raw.unk_8C = 2;
                obj->worldPos[1] = gFloorY + 75.0f;
                if (D_800BDCE0 != NULL) {
                    Actor_PlayFootstep(obj, 0x4D);
                } else if (gFloorObject != NULL) {
                    Actor_PlayFootstep(obj, gFloorObject->unk_D8);
                } else {
                    Actor_PlayFootstep(obj, gFootstepSfx);
                }
            }
            break;

        case 2:
            ModelActor_StartAnim(obj, 0x24, 0x100);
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
    obj->vars.raw.unk_78 = obj->vars.raw.unk_68 + RandRange(-1000, 1000);
    obj->vars.raw.unk_7C = obj->vars.raw.unk_6C + RandRange(-1000, 1000);
    obj->vars.raw.unk_80 = obj->vars.raw.unk_70 + RandRange(-1000, 1000);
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
    if (obj->anim < 0x28 ? obj->anim >= 0x25 : FALSE) {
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
        ModelActor_SetAnim(obj, 0x23, 0x100);
        return;
    }
    if (obj->alerted != 0) {
        ModelActor_StartAnim(obj, 0x26, 0x100);
        obj->vars.raw.unk_74 = 2;
    }

    switch (obj->vars.raw.unk_74) {
        case 0:
            ModelActor_SetAnim(obj, 0x23, 0x100);
            if (dist < 5800) {
                if (guRandom() % 40 == 0) {
                    if (Obj_TakeAttackSlot(obj)) {
                        ModelActor_StartAnim(obj, 0x26, 0x100);
                        obj->vars.raw.unk_74 = 2;
                    } else if (!(guRandom() & 0xF)) {
                        Harpy_PickWanderPoint(obj);
                        obj->vars.raw.unk_74 = 1;
                    }
                } else if (guRandom() % 56 == 0) {
                    Harpy_PickWanderPoint(obj);
                    obj->vars.raw.unk_74 = 1;
                }
            }
            break;

        case 1:
            ModelActor_SetAnim(obj, 0x23, 0x100);
            if (Obj_MoveTowards(obj, obj->vars.raw.unk_78, obj->vars.raw.unk_7C, obj->vars.raw.unk_80, 200, 500, 0)) {
                obj->vars.raw.unk_74 = 0;
            }
            break;

        case 2:
            if (obj->anim == 0x26) {
                if (Obj_MoveTowards(obj, gPlayer->worldPos[0],
                                  gPlayer->worldPos[1] + gPlayer->height,
                                  gPlayer->worldPos[2], 550, 1400, 0)) {
                    ModelActor_StartAnim(obj, 0x27, 0x100);
                    obj->vars.raw.unk_88 = 0;
                    obj->alerted = 0;
                }
            } else if (obj->anim == 0x27) {
                obj->vars.raw.unk_88++;
                if (Obj_MoveTowards(obj, gPlayer->worldPos[0],
                                  gPlayer->worldPos[1] + gPlayer->height,
                                  gPlayer->worldPos[2], 150, 1100, 0)) {
                    ModelActor_StartAnim(obj, 0x25, 0x100);
                    obj->vars.raw.unk_74 = 3;
                    Audio_PlaySfxAt(guRandom() % 2 + 0x1F, 1, 4000.0f, obj->worldPos, 0);
                } else if (obj->vars.raw.unk_88 >= 29) {
                    Obj_ReleaseAttackSlot(obj);
                    Harpy_PickWanderPoint(obj);
                    obj->vars.raw.unk_74 = 4;
                }
            } else {
                ModelActor_StartAnim(obj, 0x26, 0x100);
            }
            break;

        case 3:
            Obj_MoveTowards(obj, gPlayer->worldPos[0], gPlayer->worldPos[1] + gPlayer->height,
                          gPlayer->worldPos[2], 150, 500, 0);
            if (done == 1) {
                Obj_ReleaseAttackSlot(obj);
                Harpy_PickWanderPoint(obj);
                obj->vars.raw.unk_74 = 4;
            }
            break;

        case 4:
            ModelActor_SetAnim(obj, 0x2A, 0x100);
            if (Obj_MoveTowards(obj, obj->vars.raw.unk_78, obj->vars.raw.unk_7C, obj->vars.raw.unk_80, 200, 700, 0)) {
                obj->vars.raw.unk_74 = 0;
            }
            break;
    }
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
}

/* Plays an impact sound that depends on the player character (types 1-2 and 3-4). */
void Harpy_PlayHitSounds(Object *obj) {
    s32 type = gPlayer->vid;

    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 6000.0f, obj->worldPos, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 6000.0f, obj->worldPos, 0);
    }
}

/* Hurt: cry, hurt animation and hit effect, then back to Harpy_Update when the animation
 * ends. */
void Harpy_Hurt(Object *obj) {
    if (obj->update != Harpy_Hurt) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x22, 1, 4000.0f, obj->worldPos, 0);
        ModelActor_StartAnim(obj, 0x2B, 0x100);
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
 * the harpy's attack (animation 0x25) hits with 26, the limits are 100, and the harpy can
 * be hit at any time. */
#ifdef NON_MATCHING
/* Register allocation differs: the ROM keeps the four range limits in separate saved
 * registers and spills arguments instead. */
s32 Harpy_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 push, s32 arg7) {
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
            if (other->vars.raw.unk_7C != 0 || gDialogActive != 0) {
                busy = TRUE;
            }
        } else if (type == 3 || type == 4) {
            if (other->vars.raw.unk_50 != 0 || gDialogActive != 0) {
                busy = TRUE;
            }
        } else if (type == 5) {
            if (gDialogActive != 0) {
                busy = TRUE;
            }
        }

        if (obj->update != Actor_SpellHitUpdate && obj->anim == 0x25 && gPlayerInvulnTimer == 0 &&
            Obj_CanHit(obj, other, 0x6000, 320)) {
            if (obj->cooldown == 0 && !busy) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 4;
                ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                              (Object *)(s32)(other->height - 50.0f), 300, 150, -1300, (void *)15,
                              1);
            }
            other->unk_28 = 0xAA;
            other->vars.raw.unk_30 = 40;
            if (Obj_TakeDamage(obj, other, 26) == 0) {
                result |= 2;
            } else {
                other->unk_28 = 0;
            }
        }

        rangeX = 100;
        rangeY = 100;
        rangeZ = 100;
        rangeDist = 100;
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
            if (damage == 0 || dist > maxDist) {
                return result;
            }
            inRange = FALSE;
        }
        if (inRange) {
            /* Called with three arguments: $a3 is left as it is. */
            if (push) {
                ((void (*)())Obj_PushOut)(obj, other, rangeDist);
            } else {
                ((void (*)())Obj_PushOut)(other, obj, rangeDist);
            }
        }
    }

    if (damage != 0 && Obj_InHitArc(other, obj, arg7, 0xA000)) {
        obj->unk_28 = 0xC4;
        obj->vars.raw.unk_30 = arg5;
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
#else
INCLUDE_ASM("src/game/actors/harpy", Harpy_Contact);
#endif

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
        case 0x23:
            start = 14.0f;
            end = 34.0f;
            fx = 0x8E;
            break;

        case 0x2A:
            start = 10.0f;
            end = 25.0f;
            fx = 0x8E;
            break;

        case 0x25:
            start = 4.0f;
            end = 19.0f;
            fx = 0x8C;
            break;

        case 0x36:
            fx = 0x3F;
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
