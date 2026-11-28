#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/core/main.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/quadruped.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"

/* Leaping enemy (model slot 0x23, 0x24 or 0x25, object type 0xF): wanders around its home,
 * runs at the player and attacks with a leap (0x119). Fields in vars.quadruped
 * (QuadrupedVars). */


/* Creates the enemy with model `model` at (x, y, z). */
#ifdef NON_MATCHING
/* Scheduling of the first stores differs (as in Witch_Create). */
Object *Quadruped_Create(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);

    obj->priority = 2;
    obj->worldPos[0] = x;
    obj->alpha = 0xFF;
    obj->vars.quadruped.weight = 200;
    obj->vars.quadruped.dropItem = -1;
    obj->update = Quadruped_Update;
    obj->vars.quadruped.homeX = x;
    obj->worldPos[1] = y;
    obj->vars.quadruped.homeZ = z;
    obj->worldPos[2] = z;
    obj->vars.quadruped.wanderHeading = 0;
    obj->vars.quadruped.wanderTimers = 0;
    obj->vars.quadruped.spawnGroup = 0;
    obj->vars.quadruped.state = 0;
    obj->vars.quadruped.hold.w = 0;
    obj->floorY = y;
    obj->vars.quadruped.extraKnockbacks = 0;
    obj->vars.quadruped.attackSlots = 0;
    obj->unk_28 = 0;
    if (model == 0x24) {
        obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    } else {
        obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    }
    obj->health = obj->maxHealth = 1;
    obj->type = 0xF;
    obj->draw = ModelActor_Draw;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    ModelActor_SetAnim(obj, 0x118, 0x100);
    obj->radius = 200.0f;
    obj->height = 150.0f;
    obj->shadowSize = 200.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/quadruped", Quadruped_Create);
#endif

/* Defeated: death animation 0x11B and cry, thrown backwards (falling) between animation times
 * 7 and 21; when the animation ends counts it in gSpawnGroupKills[spawnGroup - 1], then (after
 * extraKnockbacks more runs) fades out and destroys itself. */
void Quadruped_Defeated(Object *obj) {
    s32 done;

    if (obj->update != Quadruped_Defeated) {
        ModelActor_StartAnim(obj, 0x11B, 0x100);
        obj->update = Quadruped_Defeated;
        Audio_PlaySfxAt(0x76, 1, 4000.0f, obj->worldPos, 0);
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->vars.quadruped.extraKnockbacks != 0) {
        obj->vars.quadruped.extraKnockbacks--;
    }
    if (!(obj->animTime < 7.0f) && obj->animTime < 21.0f) {
        obj->vel[0] = MulSin(1200, (obj->rotY + 0x8000) & 0xFFFF);
        obj->vel[2] = MulCos(1200, (obj->rotY + 0x8000) & 0xFFFF);
        obj->worldPos[0] += obj->vel[0] * gDeltaTicks / 100.0f;
        obj->vel[1] -= gDeltaTime * 11500.0f;
        obj->worldPos[1] += obj->vel[1] * gDeltaTime;
        obj->worldPos[2] += obj->vel[2] * gDeltaTicks / 100.0f;
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->floorY = gFloorY;
        Obj_BumpActors(obj, 100, 50, 100, 100, 0);
    }
    if (done == 1) {
        if (obj->vars.quadruped.spawnGroup > 0) {
            gSpawnGroupKills[obj->vars.quadruped.spawnGroup - 1]++;
            obj->vars.quadruped.spawnGroup = 0;
        }
        if (obj->vars.quadruped.extraKnockbacks == 0) {
            obj->priority = 8;
            obj->alpha -= 6;
        }
    }
    if (obj->alpha <= 0) {
        obj->alpha = 1;
        Obj_DropItem(obj);
        obj->destroy(obj);
    }
}

/* Wanders around (homeX, homeZ) within `radius` with random turns, using one of the three walk
 * animations (0x117, 0x120, 0x121); faces the player instead while within 2400 (1600 for model
 * 0x24) of them. */
void Quadruped_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    s32 state;
    s32 range;
    f32 dx;
    f32 dz;
    s32 dist;

    Obj_ReleaseAttackSlot(obj);
    hi48 = (u32)obj->vars.quadruped.wanderHeading >> 16;
    facing = obj->vars.quadruped.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.quadruped.wanderTimers >> 16;
    turnTimer = obj->vars.quadruped.wanderTimers & 0xFFFF;
    state = obj->vars.quadruped.state & 0xFFFF;
    range = 2400;
    if (obj->vid == 0x24) {
        range = 1600;
    }

    if (obj->dist <= range && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
        switch (guRandom() % 3) {
            case 0:
                ModelActor_SetAnim(obj, 0x117, 0x140);
                break;
            case 1:
                ModelActor_SetAnim(obj, 0x120, 0x140);
                break;
            case 2:
                ModelActor_SetAnim(obj, 0x121, 0x140);
                break;
        }
        obj->vars.quadruped.wanderHeading = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (obj->anim == 0x117 || obj->anim == 0x121 || obj->anim == 0x120) {
            dx = obj->worldPos[0] - homeX;
            dz = obj->worldPos[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                facing = atan2s(dx, dz) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
            } else {
                turnTimer = RandRange(70, 190);
                facing = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            }
            obj->vel[0] = MulSin(180, obj->rotY) * 2;
            obj->vel[2] = MulCos(180, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                Obj_TurnToward(obj, gPlayer, 4);
                ModelActor_SetAnim(obj, 0x118, 0x100);
            }
        }
    } else if (state == 3) {
        if (obj->anim == 0x11A) {
            switch (guRandom() % 3) {
                case 0:
                    ModelActor_SetAnim(obj, 0x117, 0x140);
                    break;
                case 1:
                    ModelActor_SetAnim(obj, 0x120, 0x140);
                    break;
                case 2:
                    ModelActor_SetAnim(obj, 0x121, 0x140);
                    break;
            }
            facing = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_SetAnim(obj, 0x118, 0x100);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            switch (guRandom() % 3) {
                case 0:
                    ModelActor_SetAnim(obj, 0x117, 0x140);
                    break;
                case 1:
                    ModelActor_SetAnim(obj, 0x120, 0x140);
                    break;
                case 2:
                    ModelActor_SetAnim(obj, 0x121, 0x140);
                    break;
            }
        } else {
            if (state == 4) {
                switch (guRandom() % 3) {
                    case 0:
                        ModelActor_SetAnim(obj, 0x117, 0x140);
                        break;
                    case 1:
                        ModelActor_SetAnim(obj, 0x120, 0x140);
                        break;
                    case 2:
                        ModelActor_SetAnim(obj, 0x121, 0x140);
                        break;
                }
            } else {
                ModelActor_SetAnim(obj, 0x118, 0x100);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == 0x118) {
        obj->vars.quadruped.state &= 0xFFFF0000;
    }
    obj->vars.quadruped.wanderHeading = (hi48 << 16) | facing;
    obj->vars.quadruped.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Fights the player at distance `dist`: beyond 500 runs at them (0x11A) when there is a free
 * path; within 500 leaps at them (0x119, upward speed 1900, cry) unless blocked. Faces them
 * while they are busy (viewAngle >= 0xA80). */
#ifdef NON_MATCHING
/* anim = 0x11A lands in the delay slot of the Obj_TakeAttackSlot call instead of the branch after it,
 * and the 4000.0f argument of the leap cry is loaded earlier. */
void Quadruped_Fight(Object *obj, s32 dist) {
    s32 hi48;
    s32 lo48;
    s32 walkTimer;
    s32 turnTimer;
    s32 speed = 0;
    s32 anim;
    s32 leap;
    s32 angle;

    hi48 = (u32)obj->vars.quadruped.wanderHeading >> 16;
    lo48 = obj->vars.quadruped.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.quadruped.wanderTimers >> 16;
    turnTimer = obj->vars.quadruped.wanderTimers & 0xFFFF;

    if (dist > 500) {
        anim = 0x11A;
        if (Obj_TakeAttackSlot(obj)) {
            speed = 0x180;
            angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
            obj->vel[0] = MulSin(1200, obj->rotY);
            obj->vel[2] = MulCos(1200, obj->rotY);
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                Obj_TurnToward(obj, gPlayer, 4);
                anim = 0x118;
                speed = 0x100;
            }
        } else {
            anim = 0x118;
            if (gPlayer->viewAngle >= 0xA80) {
                anim = 0x117;
                speed = 0x8C;
                angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
                obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
            } else {
                speed = 0x100;
            }
        }
    } else if (gPlayer->viewAngle < 0xA80) {
        Obj_SavePos(obj);
        obj->vel[0] = MulSin(1200, obj->rotY);
        obj->vel[2] = MulCos(1200, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_TurnToward(obj, gPlayer, 4);
            anim = 0x118;
            speed = 0x100;
        } else {
            anim = 0x119;
            Audio_PlaySfxAt(guRandom() % 2 + 0x74, 1, 4000.0f, obj->worldPos, 0);
            speed = 0x100;
            leap = TRUE;
            obj->vel[1] = 1900.0f;
        }
        Obj_RestorePosKeepRot(obj);
    } else {
        anim = 0x117;
        speed = 0x8C;
        angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
    }
    if (speed != 0) {
        if (leap) {
            ModelActor_StartAnim(obj, anim, speed);
        } else {
            ModelActor_SetAnim(obj, anim, speed);
        }
    }
    obj->vars.quadruped.wanderHeading = (hi48 << 16) | lo48;
    obj->vars.quadruped.wanderTimers = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/actors/quadruped", Quadruped_Fight);
#endif

/* Hurt cry (0x76) and the player's impact sound, by player character type (3-4 and 1-2). */
void Quadruped_PlayHitSounds(Object *obj) {
    s32 type;

    Audio_PlaySfxAt(0x76, 1, 4000.0f, obj->worldPos, 0);
    type = gPlayer->vid;
    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->worldPos, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
    }
}

/* Hurt: cry and hit effect; while knocked back (0x11D) is thrown backwards between animation
 * times 7 and 21 and lands (Actor_PlayFootstep) at 19..24; then recovers (0x11E) and returns to
 * Quadruped_Update. */
void Quadruped_Hurt(Object *obj) {
    s32 done;

    Obj_SavePos(obj);
    Obj_ReleaseAttackSlot(obj);
    if (obj->update != Quadruped_Hurt) {
        Quadruped_PlayHitSounds(obj);
        obj->update = Quadruped_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->anim == 0x11D) {
        if (!(obj->animTime < 7.0f) && obj->animTime < 21.0f) {
            obj->vel[0] = MulSin(1600, (obj->rotY + 0x8000) & 0xFFFF);
            obj->vel[2] = MulCos(1600, (obj->rotY + 0x8000) & 0xFFFF);
            obj->worldPos[0] += obj->vel[0] * gDeltaTicks / 100.0f;
            obj->vel[1] -= gDeltaTime * 11500.0f;
            obj->worldPos[1] += obj->vel[1] * gDeltaTime;
            obj->worldPos[2] += obj->vel[2] * gDeltaTicks / 100.0f;
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 0);
            obj->floorY = gFloorY;
            Actor_FloorHazard(obj);
            Obj_BumpActors(obj, 100, 50, 100, 100, 0);
        }
        if (obj->cooldown == 0 && !(obj->animTime < 19.0f) && obj->animTime < 24.0f) {
            Actor_PlayFootstep(obj, -1);
            obj->cooldown = 5;
        }
    }
    if (done == 1) {
        if (obj->vars.quadruped.extraKnockbacks != 0) {
            obj->vars.quadruped.extraKnockbacks--;
        } else if (obj->anim == 0x11D) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x79, 1, 4000.0f, obj->worldPos, 0);
            ModelActor_StartAnim(obj, 0x11E, 0x100);
        } else {
            obj->update = Quadruped_Update;
            ModelActor_SetAnim(obj, 0x118, 0x100);
        }
    }
}

/* Player out of reach: turns towards the player (state 2 for 40 frames, then 1) with a random
 * walk animation; from other states goes back to wandering (state 4, Quadruped_Wander). */
void Quadruped_TurnToPlayer(Object *obj) {
    s32 toPlayer;
    s32 turnTimer;
    s32 state;
    s32 stateTimer;
    s32 hi48;
    s32 hi44;
    s32 heading;

    Obj_ReleaseAttackSlot(obj);
    toPlayer = obj->vars.quadruped.wanderHeading & 0xFFFF;
    turnTimer = obj->vars.quadruped.wanderTimers & 0xFFFF;
    state = obj->vars.quadruped.state & 0xFFFF;
    stateTimer = (u32)obj->vars.quadruped.state >> 16;
    hi48 = (u32)obj->vars.quadruped.wanderHeading >> 16;
    hi44 = (u32)obj->vars.quadruped.wanderTimers >> 16;
    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else {
        if (state != 2) {
            obj->vars.quadruped.state = state = 4;
            Quadruped_Wander(obj, obj->vars.quadruped.wanderRadius, obj->vars.quadruped.homeX, obj->vars.quadruped.homeZ);
            return;
        }
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->vars.quadruped.state = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->rotY & 0xFFFF;
        turnTimer--;
        if (toPlayer + 0x2000 >= heading && heading >= toPlayer - 0x2000) {
            turnTimer = 0;
        } else {
            obj->rotY = AngleApproach(toPlayer, heading, 10);
        }
    } else {
        toPlayer = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((toPlayer + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 4);
        switch (guRandom() % 3) {
            case 0:
                ModelActor_SetAnim(obj, 0x117, 0x140);
                break;
            case 1:
                ModelActor_SetAnim(obj, 0x120, 0x140);
                break;
            case 2:
                ModelActor_SetAnim(obj, 0x121, 0x140);
                break;
        }
    }
    obj->vars.quadruped.wanderHeading = (hi48 << 16) | toPlayer;
    obj->vars.quadruped.wanderTimers = (hi44 << 16) | turnTimer;
}

/* Main state: dies when killed (Quadruped_Defeated); finishes the leap (0x119: flies forward with
 * gravity between animation times 6 and 25, lands at 24..29) and the cheer after killing the
 * player (0x11C); otherwise wanders beyond its range (2400, 1600 for model 0x24), fights the
 * player when facing them (Quadruped_Fight) or turns to them (Quadruped_TurnToPlayer), with random
 * growls. */
void Quadruped_Update(Object *obj) {
    s32 range;
    s32 dist;

    if (obj->health <= 0) {
        Obj_ReleaseAttackSlot(obj);
        Quadruped_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->spellHit = 0;
    if (!ModelActor_AnimLoop(obj)) {
        switch (obj->anim) {
            case 0x119:
                if (!(obj->animTime < 6.0f) && obj->animTime < 25.0f) {
                    obj->vel[0] = MulSin(1200, obj->rotY);
                    obj->vel[2] = MulCos(1200, obj->rotY);
                    obj->worldPos[0] += obj->vel[0] * gDeltaTicks / 100.0f;
                    obj->vel[1] += gDeltaTime * 3800.0f;
                    obj->vel[1] -= gDeltaTime * 11500.0f;
                    obj->worldPos[1] += obj->vel[1] * gDeltaTime;
                    obj->worldPos[2] += obj->vel[2] * gDeltaTicks / 100.0f;
                    if (Obj_InSectorKind(obj, 4)) {
                        Obj_RestorePosKeepY(obj);
                    }
                    gFloorY = obj->floorY;
                    Obj_MoveAndLand(obj, 0);
                    obj->floorY = gFloorY;
                    Actor_FloorHazard(obj);
                    Obj_BumpActors(obj, 100, 50, 100, 100, 0);
                }
                if (obj->cooldown == 0 && !(obj->animTime < 24.0f) && obj->animTime < 29.0f) {
                    Actor_PlayFootstep(obj, -1);
                    obj->cooldown = 5;
                }
                return;
            case 0x11C:
                if (obj->cooldown == 0) {
                    Audio_PlaySfxAt(0x23, 0, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 30;
                }
                return;
        }
    } else if (gPlayer->health <= 0 && obj->anim == 0x119) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x77, 1, 6000.0f, obj->worldPos, 0);
        ModelActor_StartAnim(obj, 0x11C, 0x100);
        return;
    }

    range = 2400;
    if (obj->vid == 0x24) {
        range = 1600;
    }
    if (gPlayer->health <= 0 && range + 100 > Obj_Distance(obj, gPlayer, 1, 1)) {
        dist = range + 100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, range)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    if (gDialogActive != 0) {
        ModelActor_SetAnim(obj, 0x118, 0x100);
        return;
    }
    if (obj->alerted == 0 && dist > range) {
        if (!(guRandom() & 0xFF)) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x77, 1, 6000.0f, obj->worldPos, 0);
        }
        Quadruped_Wander(obj, obj->vars.quadruped.wanderRadius, obj->vars.quadruped.homeX, obj->vars.quadruped.homeZ);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
    } else {
        if (obj->alerted != 0 || Obj_InView(obj, gPlayer, 0x5000, 1)) {
            if (!(guRandom() & 0xFF)) {
                Audio_PlaySfxAt(guRandom() % 3 + 0x7B, 1, 4000.0f, obj->worldPos, 0);
            }
            obj->vars.quadruped.wanderTimers = obj->vars.quadruped.wanderHeading = 0;
            obj->vars.quadruped.state = (obj->vars.quadruped.state & 0xFFFF0000) | 3;
            Quadruped_Fight(obj, dist);
        } else {
            if (!(guRandom() & 0xFF)) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x79, 1, 4000.0f, obj->worldPos, 0);
            }
            Quadruped_TurnToPlayer(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
    }
    obj->worldPos[1] = obj->floorY = gFloorY;
    Actor_FloorHazard(obj);
    if (gWallObject != NULL) {
        obj->vars.quadruped.wanderTimers &= 0xFFFF0000;
    }
    Obj_BumpActors(obj, 100, 50, 100, 100, 0);
    if (gFloorObject != NULL) {
        Quadruped_Footsteps(obj, gFloorObject->unk_D8);
    } else {
        Quadruped_Footsteps(obj, gFootstepSfx);
    }
}

/* Collision with `other` (NULL: the player): the leap (0x119, animation times 8..19) hits
 * `other`; pushes the two apart when within range (`other` is not pushed during 0x11B/0x11E);
 * when `damage` is non-zero and `other` hits it: dies (Quadruped_Defeated) or is hurt
 * (Quadruped_Hurt): knocked back (0x11D, from frame 11) during a leap, else 0x122/0x123 by
 * whether the player is in front. Returns bit 0 = took a hit, bit 1 = hit `other`. */
#ifdef NON_MATCHING
/* Register allocation differs, as in Witch_Contact. */
s32 Quadruped_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7) {
    s32 push = TRUE;
    s32 result = 0;
    s32 shielded = FALSE;
    s32 type;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    f32 d;
    s32 dist;

    if ((obj->vars.quadruped.hold.w & 0xFFFF) > 0 || obj->health <= 0) {
        return 0;
    }
    if (other != NULL) {
        type = other->vid;
        if (type == 1 || type == 2) {
            if (other->vars.hercules.guarding != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (type == 3 || type == 4) {
            if (other->vars.player.busy != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (type == 5) {
            if (gDialogActive != 0) {
                shielded = TRUE;
            }
        }

        if (obj->update != Actor_SpellHitUpdate) {
            switch (obj->anim) {
                case 0x119:
                    if (!(obj->animTime < 8.0) && obj->animTime < 19.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x6000, 500)) {
                        if ((obj->cooldown == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 8;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                          (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if (!Obj_TakeDamage(obj, other, 14)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->vars.quadruped.state = 0;
                            obj->vars.quadruped.wanderTimers = 0;
                            obj->vars.quadruped.wanderHeading = 0;
                        }
                    }
                    break;
                case 0x11B:
                case 0x11E:
                    pushOther = FALSE;
                    break;
            }
        }

        sizeX = 200;
        sizeY = 500;
        sizeZ = 200;
        minDist = 200;
        d = other->worldPos[0] - obj->worldPos[0];
        if (fabsf(d) > sizeX) {
            if (damage == 0 || fabsf(d) > range[0]) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[2] - obj->worldPos[2];
        if (fabsf(d) > sizeZ) {
            if (damage == 0 || fabsf(d) > range[2]) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[1] - obj->worldPos[1];
        if (fabsf(d) > sizeY) {
            if (damage == 0 || fabsf(d) > range[1]) {
                return result;
            }
            push = FALSE;
        }
        dist = Obj_Distance(other, obj, 0, 0);
        if (dist > minDist) {
            if (damage == 0 || dist > maxDist) {
                return result;
            }
            push = FALSE;
        }
        if (push) {
            if (pushOther) {
                Obj_PushOut(obj, other, minDist, dist);
            } else {
                Obj_PushOut(other, obj, minDist, dist);
            }
        }
    }

    if (damage != 0 && Obj_InHitArc(other, obj, arg7, 0x8000)) {
        obj->unk_28 = 0x80;
        obj->vars.quadruped.flashStep = arg5;
        obj->vars.quadruped.wanderTimers = obj->vars.quadruped.wanderHeading = 0;
        obj->vars.quadruped.state = (obj->vars.quadruped.state & 0xFFFF0000) | 3;
        if (Obj_TakeDamage(other, obj, damage)) {
            Obj_ReleaseAttackSlot(obj);
            obj->unk_28 = 0;
            Quadruped_PlayHitSounds(obj);
            Quadruped_Defeated(obj);
        } else {
            if (obj->anim == 0x119) {
                ModelActor_SetAnimAt(obj, 0x11D, 0x100, 11.0f, 0);
            } else if (Obj_InView(obj, gPlayer, 0x5000, 0)) {
                ModelActor_StartAnim(obj, 0x123, 0x100);
            } else {
                ModelActor_StartAnim(obj, 0x122, 0x100);
            }
            Quadruped_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/actors/quadruped", Quadruped_Contact);
#endif

/* Footsteps: plays `sfx` (-1: gFootstepSfx) and `sfx + 1` at the two step frames of the walk
 * (0x117, 0x120, 0x121) and run (0x11A) animations; unk_D8 = step 2 played << 16 | step 1
 * played. */
void Quadruped_Footsteps(Object *obj, s32 sfx) {
    s32 bank = 0;
    s32 fx;
    s32 first;
    s32 second;
    f32 step1;
    f32 step2;

    if (obj->unk_D8 == -1) {
        obj->unk_D8 = 0;
    }
    fx = sfx;
    first = obj->unk_D8 & 0xFFFF;
    second = (u32)obj->unk_D8 >> 16;
    if (fx == -1) {
        fx = gFootstepSfx;
    }
    step1 = 0.0f;
    switch (obj->anim) {
        case 0x117:
        case 0x120:
        case 0x121:
            step1 = 28.0f;
            step2 = 58.0f;
            break;
        case 0x11A:
            step1 = 14.0f;
            step2 = 24.0f;
            break;
    }
    if (fx == 0x8B) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && (obj->animTime < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 3000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + 1, bank, 3000.0f, obj->worldPos, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}
