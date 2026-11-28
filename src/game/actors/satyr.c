#include "common.h"
#include "src/game/actors/ares.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/actors/cyclops.h"
#include "src/game/actors/harpy.h"
#include "src/game/core/main.h"
#include "src/game/actors/minotaur.h"
#include "src/game/actors/npc.h"
#include "src/game/world/object.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/actors/thief.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/setup.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/quadruped.h"
#include "src/game/actors/satyr.h"
#include "src/game/player/iolaus.h"
#include "src/game/player/hercules.h"
#include "src/game/player/serena.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"
#include "src/game/actors/witch.h"
#include "src/game/ui/dialog.h"

/* Archer enemy (object type 0x1B, model slot 0x26) and the arrow object (type 0x4A) that it
 * and the player shoot. The archer runs a state machine: each state function (state in
 * vars.satyr.aiState) returns the next state. Fields in vars.satyr (SatyrVars) and vars.arrow
 * (ArrowVars). */

extern s32 D_80146580;
extern s32 D_80146584;
extern s32 D_80146588;
extern s32 D_8014658C;
extern s32 D_80146590;
extern s32 D_800BDD58;
extern s32 D_800BDA94[];
extern s32 D_800C8170; /* aiming pitch (16-bit angle) */
extern const f32 D_80003EE8; /* 18.0f, defined after the last function */

/* Sets the distance limits of the AI's distance classes (on level load; `area` unused). */
void Satyr_InitRanges(s32 area) {
    D_8014658C = 1000;
    D_80146590 = 1700;
    D_80146580 = 5000;
    D_80146588 = 6000;
    D_80146584 = 6000;
}

/* Distance class of `dist` (to the player): 4 shoot (< 1000 or 1700..5000), 5 too close
 * (1000..1700), 3 approach (5000..6000), 2 face (< D_80146584), 1 wander. */
s32 Satyr_DistanceClass(s32 dist) {
    s32 class;

    if (dist < D_8014658C) {
        class = 4;
    } else if (dist < D_80146590) {
        class = 5;
    } else if (dist < D_80146580) {
        class = 4;
    } else if (dist < D_80146588) {
        class = 3;
    } else if (dist < D_80146584) {
        class = 2;
    } else {
        class = 1;
    }
    return class;
}

/* State 0: stands. */
s32 Satyr_Stand(Object *obj) {
    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    return 0;
}

/* State 1: walks along its heading; on leaving its sector steps back and turns away by
 * 90..180 degrees (state 8, then state 1), or state 11 when still outside. */
s32 Satyr_Walk(Object *obj) {
    s32 next;

    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    next = Satyr_DistanceClass(Obj_Distance(obj, gPlayer, 1, 1));
    if (next == 1) {
        obj->vel[0] = MulSin(350, obj->rotY);
        obj->vel[2] = MulCos(350, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
                next = 11;
            } else {
                if (guRandom() & 1) {
                    obj->vars.satyr.turnTarget = obj->rotY + (guRandom() % 0x4000 + 0x4000);
                } else {
                    obj->vars.satyr.turnTarget = obj->rotY - (guRandom() % 0x4000 + 0x4000);
                }
                obj->vars.satyr.stateAfterTurn = 1;
                next = 8;
            }
        }
    }
    return next;
}

/* State 2: stands facing the player. */
s32 Satyr_FacePlayer(Object *obj) {
    s32 next;

    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    next = Satyr_DistanceClass(Obj_Distance(obj, gPlayer, 1, 1));
    if (next == 2) {
        obj->rotY = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                            gPlayer->worldPos[2] - obj->worldPos[2]);
    }
    return next;
}

/* State 3: runs towards the player; on leaving its sector steps back (state 6), or state 11
 * when still outside. */
#ifdef NON_MATCHING
/* Register allocation: the class and the heading swap $s1/$s2. */
s32 Satyr_Charge(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x131, 0x100);
    ModelActor_AnimLoop(obj);
    next = Satyr_DistanceClass(Obj_Distance(obj, gPlayer, 1, 1));
    if (next == 3) {
        angle = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                       gPlayer->worldPos[2] - obj->worldPos[2]);
        obj->rotY = angle;
        obj->vel[0] = MulSin(500, angle);
        obj->vel[2] = MulCos(500, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
                next = 11;
            } else {
                obj->rotY = angle;
                next = 6;
            }
        }
    }
    return next;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_Charge);
#endif

/* State 4: shoots at the player: draws (0x126, random speed; creak in frames 20..24), then
 * releases (0x127) an arrow (Arrow_Create). */
#ifdef NON_MATCHING
/* Register allocation: the class and the animation-done flag swap $s1/$s2. */
s32 Satyr_Shoot(Object *obj) {
    s32 next;
    s32 dist;

    dist = gPlayer->health > 0 ? Obj_Distance(obj, gPlayer, 1, 1) : 99999;
    next = Satyr_DistanceClass(dist);
    if (next == 4 || next == D_8014658C) {
        if (obj->anim == 0x126 || obj->anim != 0x127) {
            s32 done;

            if (obj->anim != 0x126) {
                ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
            }
            done = ModelActor_AnimOnce(obj);
            if (obj->cooldown == 0 && !(obj->animTime < 20.0f) && obj->animTime < 24.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 4;
            }
            if (done == 1) {
                ModelActor_RestartAnim(obj, 0x127, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->worldPos, 0);
                Arrow_Create(obj, gPlayer);
            }
        } else if (obj->anim == 0x127 && ModelActor_AnimOnce(obj) == 1) {
            ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        obj->rotY = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                            gPlayer->worldPos[2] - obj->worldPos[2]);
    }
    return next;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_Shoot);
#endif

/* State 5: runs away along the player's heading; on leaving its sector turns around and
 * shoots (state 10), or state 11 when still outside. */
s32 Satyr_BackOff(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x131, 0x100);
    ModelActor_AnimLoop(obj);
    next = Satyr_DistanceClass(Obj_Distance(obj, gPlayer, 1, 1));
    if (next == 5) {
        obj->rotY = angle = gPlayer->rotY;
        obj->vel[0] = MulSin(500, angle);
        obj->vel[2] = MulCos(500, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
                next = 11;
            } else {
                next = 10;
                obj->rotY += 0x8000;
            }
        }
    }
    return next;
}

/* State 10: shoots at the player (as state 4) while too close (class 5). */
#ifdef NON_MATCHING
/* Register allocation: the class and the animation-done flag swap $s1/$s2. */
s32 Satyr_ShootClose(Object *obj) {
    s32 next;
    s32 done;
    s32 dist;

    dist = gPlayer->health > 0 ? Obj_Distance(obj, gPlayer, 1, 1) : 99999;
    next = Satyr_DistanceClass(dist);
    if (next == 5) {
        next = 10;
        if (obj->anim == 0x126 || obj->anim != 0x127) {
            if (obj->anim != 0x126) {
                ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
            }
            done = ModelActor_AnimOnce(obj);
            if (obj->cooldown == 0 && !(obj->animTime < 20.0f) && obj->animTime < 24.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 4;
            }
            if (done == 1) {
                ModelActor_RestartAnim(obj, 0x127, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->worldPos, 0);
                Arrow_Create(obj, gPlayer);
            }
        } else if (obj->anim == 0x127 && ModelActor_AnimOnce(obj) == 1) {
            ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        obj->rotY = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                            gPlayer->worldPos[2] - obj->worldPos[2]);
    }
    return next;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_ShootClose);
#endif

/* State 6: as state 3 with the standing animation. */
#ifdef NON_MATCHING
/* Register allocation: the class and the heading swap $s1/$s2. */
s32 Satyr_ChargeBlocked(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    next = Satyr_DistanceClass(Obj_Distance(obj, gPlayer, 1, 1));
    if (next == 3) {
        angle = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                       gPlayer->worldPos[2] - obj->worldPos[2]);
        obj->rotY = angle;
        obj->vel[0] = MulSin(500, angle);
        obj->vel[2] = MulCos(500, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->vars.satyr.sector)) {
                next = 11;
            } else {
                obj->rotY = angle;
                next = 6;
            }
        }
    }
    return next;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_ChargeBlocked);
#endif

/* State 11 (left its sector): shoots at the player (as state 4) while within D_80146588,
 * else stands; always faces the player and stays in state 11. */
#ifdef NON_MATCHING
/* One float register differs in the atan2s arguments. */
s32 Satyr_Stranded(Object *obj) {
    s32 dist;
    s32 done;

    dist = gPlayer->health > 0 ? Obj_Distance(obj, gPlayer, 1, 1) : 99999;
    if (dist > D_80146588) {
        ModelActor_SetAnim(obj, 0x12B, 0x100);
        ModelActor_AnimLoop(obj);
        Obj_Distance(obj, gPlayer, 1, 1);
    } else if (obj->anim == 0x126 || obj->anim != 0x127) {
        if (obj->anim != 0x126) {
            ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0 && !(obj->animTime < 20.0f) && obj->animTime < 24.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->worldPos, 0);
            obj->cooldown = 4;
        }
        if (done == 1) {
            ModelActor_RestartAnim(obj, 0x127, 0x100);
            Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->worldPos, 0);
            Arrow_Create(obj, gPlayer);
        }
    } else if (obj->anim == 0x127 && ModelActor_AnimOnce(obj) == 1) {
        ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
    }
    obj->rotY = atan2s(gPlayer->worldPos[0] - obj->worldPos[0],
                        gPlayer->worldPos[2] - obj->worldPos[2]);
    return 11;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_Stranded);
#endif

/* State 7: walks on the spot. */
s32 Satyr_WalkInPlace(Object *obj) {
    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    return 7;
}

/* State 8: turns towards turnTarget; once within 0x400 of it switches to stateAfterTurn. */
s32 Satyr_Turn(Object *obj) {
    s32 angle;
    s32 next;
    s32 diff;

    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    next = 8;
    angle = AngleApproach(obj->vars.satyr.turnTarget, obj->rotY, 5);
    diff = WrapAngleS16(angle - obj->vars.satyr.turnTarget);
    if (diff < 0) {
        diff = -diff;
    }
    if (diff < 0x400) {
        angle = obj->vars.satyr.turnTarget;
        next = obj->vars.satyr.stateAfterTurn;
    }
    obj->rotY = angle;
    return next;
}

/* State 9: does nothing. */
s32 Satyr_Freeze(Object *obj) {
    return 9;
}

/* Creates the archer at (x, y, z) (model slot 0x26, one hit point, state 1). */
#ifdef NON_MATCHING
/* Scheduling of the int to float conversions among the field stores (as the other creators). */
Object *Satyr_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x26, x, y, z);

    if (D_800BDD58 > 0) {
        D_800BCA38[38] = obj;
        gDialogCamTargets[10] = obj;
    }
    obj->alpha = 0xFF;
    obj->priority = 1;
    obj->update = Satyr_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->worldPos[0] = x;
    obj->type = 0x1B;
    obj->vars.satyr.weight = 200;
    obj->vars.satyr.wanderRadius = 500;
    obj->vars.satyr.dropItem = -1;
    obj->health = obj->maxHealth = 1;
    obj->worldPos[1] = y;
    obj->worldPos[2] = z;
    obj->vars.satyr.flashStep = 0;
    obj->vars.satyr.spawnGroup = 0;
    obj->vars.satyr.aiState = 1;
    obj->floorY = y;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->vars.satyr.hold.w = 0;
    obj->unk_28 = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 200.0f;
    obj->height = 300.0f;
    obj->shadowSize = 125.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_Create);
#endif

/* Main update: runs the current AI state (aiState) unless a dialog is active or the player is
 * out of range (Actor_OutOfRange), then ground snap, collision and footsteps; defeated at 0
 * health. */
void Satyr_Update(Object *obj) {
    s32 state;
    s32 next;
    s32 dist;

    if (gDialogActive != 0 || obj->dialogAnim == 1) {
        obj->dialogAnim = 0;
        return;
    }
    if (obj->health <= 0) {
        Satyr_Defeated(obj);
        return;
    }
    state = obj->vars.satyr.aiState;
    Obj_SavePos(obj);
    obj->spellHit = 0;
    /* a dead player counts as at least 6600 away */
    if (gPlayer->health > 0) {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1) < 6600 ? 6600 : Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 6500)) {
        return;
    }
    switch (state) {
        case 0:
            next = Satyr_Stand(obj);
            break;
        case 1:
            next = Satyr_Walk(obj);
            break;
        case 2:
            next = Satyr_FacePlayer(obj);
            break;
        case 3:
            next = Satyr_Charge(obj);
            break;
        case 4:
            next = Satyr_Shoot(obj);
            break;
        case 5:
            next = Satyr_BackOff(obj);
            break;
        case 6:
            next = Satyr_ChargeBlocked(obj);
            break;
        case 7:
            next = Satyr_WalkInPlace(obj);
            break;
        case 8:
            next = Satyr_Turn(obj);
            break;
        case 9:
            next = Satyr_Freeze(obj);
            break;
        case 10:
            next = Satyr_ShootClose(obj);
            break;
        case 11:
            next = Satyr_Stranded(obj);
            break;
        default:
            fatal_error("Unknown AI state:%d\n", state);
            break;
    }
    obj->vars.satyr.aiState = next;
    gFloorY = obj->floorY;
    Obj_MoveAndLand(obj, 1);
    obj->worldPos[1] = obj->floorY = gFloorY;
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (gFloorObject != NULL) {
        Satyr_Footsteps(obj, gFloorObject->unk_D8);
    } else {
        Satyr_Footsteps(obj, gFootstepSfx);
    }
}

/* Defeated: death animation (0x12D or 0x12E by Obj_CanMoveBack/Obj_CanMoveForward with 7 in 8
 * chance, else 0x124) unless already falling; thud in frames 18..23; marks D_800BDA94[unk_C8]
 * 1; fades out once the animation ends, then counts it in gSpawnGroupKills[spawnGroup - 1], marks
 * D_800BDA94[unk_C8] 2 and destroys itself. */
void Satyr_Defeated(Object *obj) {
    s32 done;

    if (obj->update != Satyr_Defeated) {
        obj->update = Satyr_Defeated;
        if (!(obj->anim == 0x12D || obj->anim == 0x12E) && obj->anim != 0x124) {
            if (RandRange(-1, 7) == 0) {
                ModelActor_SetAnim(obj, 0x124, 0x100);
            } else if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, 0x12D, 0x12C);
            } else if (Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, 0x12E, 0x12C);
            } else {
                ModelActor_SetAnim(obj, 0x124, 0x100);
            }
        }
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->cooldown == 0 && !(obj->animTime < 18.0f) && obj->animTime < 23.0f) {
        Actor_PlayFootstep(obj, gFootstepSfx);
        obj->cooldown = 5;
    }
    if (obj->unk_C8 > 0) {
        D_800BDA94[obj->unk_C8] = 1;
    }
    if (done == 1) {
        obj->priority = 8;
        if ((obj->alpha -= 6) <= 0) {
            obj->alpha = 0;
            if (obj->vars.satyr.spawnGroup > 0) {
                gSpawnGroupKills[obj->vars.satyr.spawnGroup - 1]++;
                obj->vars.satyr.spawnGroup = 0;
            }
            if (obj->unk_C8 > 0) {
                D_800BDA94[obj->unk_C8] = 2;
            }
            Obj_DropItem(obj);
            obj->destroy(obj);
        }
    }
}

/* Hit sounds: a cry chosen by the player character's type. */
void Satyr_PlayHitSounds(Object *obj) {
    if (gPlayer->vid == 3 || gPlayer->vid == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->worldPos, 0);
    } else if (gPlayer->vid == 1 || gPlayer->vid == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
    }
}

/* Hurt: animation 0x128, hit sounds and hit effect; back to the main update when it ends. */
void Satyr_Hurt(Object *obj) {
    s32 done;

    if (obj->update != Satyr_Hurt) {
        ModelActor_SetAnim(obj, 0x128, 0x180);
        Satyr_PlayHitSounds(obj);
        obj->update = Satyr_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    obj->vars.satyr.downTimer = 0;
    if (done == 1) {
        obj->update = Satyr_Update;
    }
}

/* Knocked down, by damageTaken: -1/-2 slides along throwHeading (faster while the player plays
 * 0x14F) for downTimer frames, -3 falls (0x12D/0x12E; dies here at 0 health), -4 gets up
 * (0x129/0x12A), -5 stays down for 70 frames unless knocked down by a blow (skipDaze). */
#ifdef NON_MATCHING
/* Register allocation: obj and the speed/done locals swap $s0/$s1. */
void Satyr_KnockedDown(Object *obj) {
    s32 speed = 0;
    s32 done;

    if (obj->update != Satyr_KnockedDown) {
        obj->update = Satyr_KnockedDown;
        Satyr_PlayHitSounds(obj);
    }
    Obj_SavePos(obj);
    if (obj->vars.satyr.damageTaken == -1 || obj->vars.satyr.damageTaken == -2) {
        if (gPlayer->anim == 0x14F) {
            speed = 500;
        }
        obj->vars.satyr.downTimer--;
        if (obj->vars.satyr.damageTaken == -1) {
            ModelActor_SetAnim(obj, 0x12F, 0x12C);
        } else {
            ModelActor_SetAnim(obj, 0x132, 0x12C);
        }
        ModelActor_AnimLoop(obj);
        speed += 1200;
        if (obj->vars.satyr.downTimer >= 0) {
            obj->vel[0] = MulSin(speed, obj->vars.satyr.throwHeading);
            obj->vel[2] = MulCos(speed, obj->vars.satyr.throwHeading);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 0);
            obj->floorY = gFloorY;
            if (obj->vars.satyr.downTimer > 0) {
                return;
            }
        }
        if (obj->vars.satyr.damageTaken == -1) {
            if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, 0x12D, 0x12C);
            } else {
                ModelActor_SetAnim(obj, 0x12E, 0x12C);
            }
        } else if (Obj_CanMoveForward(obj)) {
            ModelActor_SetAnim(obj, 0x12E, 0x12C);
        } else {
            ModelActor_SetAnim(obj, 0x12D, 0x12C);
        }
        obj->vars.satyr.damageTaken = -3;
    } else if (obj->vars.satyr.damageTaken == -3) {
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0 && !(obj->animTime < 17.0f) && obj->animTime < 22.0f) {
            Actor_PlayFootstep(obj, gFootstepSfx);
            obj->cooldown = 5;
        }
        if (done == 1) {
            if (obj->health <= 0) {
                Satyr_Defeated(obj);
            } else {
                obj->vars.satyr.damageTaken = -4;
                if (obj->anim == 0x12D) {
                    ModelActor_SetAnim(obj, 0x12A, 0x12C);
                } else {
                    ModelActor_SetAnim(obj, 0x129, 0x12C);
                }
            }
        }
    } else if (obj->vars.satyr.damageTaken == -4) {
        if (ModelActor_AnimOnce(obj) == 1) {
            if (obj->vars.satyr.skipDaze != 0) {
                obj->vars.satyr.downTimer = 0;
                obj->vars.satyr.damageTaken = 0;
                obj->update = Satyr_Update;
            } else {
                obj->vars.satyr.damageTaken = -5;
                obj->vars.satyr.downTimer = 70;
                DazeFx_Spawn(obj);
            }
        }
    } else if (obj->vars.satyr.damageTaken == -5) {
        obj->vars.satyr.downTimer--;
        ModelActor_SetAnim(obj, 0x125, 0x100);
        ModelActor_AnimLoop(obj);
        if (obj->vars.satyr.downTimer == 0) {
            obj->vars.satyr.damageTaken = 0;
        }
    } else {
        obj->update = Satyr_Update;
    }
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_KnockedDown);
#endif

/* Collision with `other` (NULL for an arrow hit): pushes the two apart within 200; when
 * `damage` hits it (Obj_InHitArc; while knocked down only in phase -5): dies at 0 health
 * unless `knockDown`, is knocked down once its damageTaken reaches knockdownDamage or with
 * `knockDown` (sliding away from or along the hitter's facing), else is hurt. Returns 1 when
 * hit. */
#ifdef NON_MATCHING
/* Register allocation: the ROM keeps the size limits and flags in separate saved registers and stack slots (as Cyclops_Collide). */
s32 Satyr_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8) {
    s32 push = TRUE;
    s32 hittable = TRUE;
    s32 result = 0;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    s32 dist;
    Object *hitter;
    f32 d;

    if ((obj->vars.satyr.hold.w & 0xFFFF) > 0 || obj->health <= 0) {
        return 0;
    }
    if (other != NULL) {
        hitter = other;
        sizeY = 500;
        sizeX = 200;
        sizeZ = 200;
        minDist = 200;
        d = other->worldPos[0] - obj->worldPos[0];
        if (sizeX < fabsf(d)) {
            if (damage == 0 || range[0] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[2] - obj->worldPos[2];
        if (sizeZ < fabsf(d)) {
            if (damage == 0 || range[2] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        d = other->worldPos[1] - obj->worldPos[1];
        if (sizeY < fabsf(d)) {
            if (damage == 0 || range[1] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        dist = Vec3_Distance(other->worldPos, obj->worldPos);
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
    } else {
        hitter = gPlayer;
    }

    if (obj->update == Satyr_KnockedDown) {
        hittable &= -(obj->vars.satyr.damageTaken == -5);
    }
    if (damage != 0 && hittable && Obj_InHitArc(other, obj, arg8, 0x8000)) {
        obj->unk_28 = 0xC4;
        obj->vars.satyr.flashStep = arg5;
        if (!knockDown && Obj_TakeDamage(other, obj, damage)) {
            obj->unk_28 = 0;
            Satyr_PlayHitSounds(obj);
            Satyr_Defeated(obj);
        } else {
            if (knockDown) {
                Obj_TakeDamage(other, obj, damage);
            }
            if (obj->vars.satyr.damageTaken >= obj->vars.satyr.knockdownDamage || knockDown) {
                obj->vars.satyr.downTimer = 0;
                if (Obj_InView(obj, hitter, 0x8000, 0)) {
                    obj->vars.satyr.damageTaken = -2;
                    obj->vars.satyr.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
                } else {
                    obj->vars.satyr.damageTaken = -1;
                    obj->vars.satyr.throwHeading = obj->rotY;
                }
                obj->vars.satyr.skipDaze = knockDown;
                Satyr_KnockedDown(obj);
            } else if (obj->vars.satyr.damageTaken == -5 || obj->vars.satyr.damageTaken >= 0) {
                obj->vars.satyr.damageTaken += damage;
                Satyr_Hurt(obj);
            }
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/actors/satyr", Satyr_Collide);
#endif

/* Destroy callback of the arrow: flags its trail effect to end, then frees the
 * slot as Obj_Free does. */
void Arrow_Destroy(Object *obj) {
    if (obj->type != 0) {
        if (obj->vars.arrow.trail != NULL) {
            obj->vars.arrow.trail->vars.pgen.spawnTotal = 1;
        }
        obj->draw = Obj_NoOp;
        obj->update = Obj_NoOp;
        obj->destroy = Obj_Free;
        gObjCount--;
    }
    obj->type = 0;
}

/* Shoots an arrow (object type 0x4A, model slot 0x62) from `shooter` (the player) at
 * `target`, or straight ahead when NULL, with a trail effect. The pitch comes from `aim`
 * (-1 down, -2 level, -3 up) or the camera (D_800C8170); the speed is 6500 with the 27 degree
 * field of view, else 4000. Types 0x1C/0x1D are aimed at their origin with a 250 hit radius. */
Object *Arrow_CreatePlayer(Object *shooter, Object *target, s32 aim) {
    f32 dir[3];
    Object *arrow;
    s32 speed;
    s32 hspeed;
    s32 launchY;
    s32 aimY;
    s32 tx;
    s32 ty;
    s32 tz;
    f32 unused;

    arrow = Obj_CreateModel(0x62);
    arrow->destroy = Arrow_Destroy;
    arrow->collision = -1;
    arrow->priority = 3;
    arrow->alpha = 0xFF;
    arrow->update = Arrow_Update;
    arrow->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    arrow->type = 0x4A;
    arrow->vars.arrow.unk_54 = 0;
    arrow->scale[0] += 64.0f;
    arrow->scale[1] += 64.0f;
    arrow->scale[2] += 64.0f;
    arrow->height = 75.0f;
    arrow->radius = 150.0f;
    if (gCamera->unk_28 == 2) {
        Audio_PlaySfxAt(0x28, 0, 5000.0f, shooter->worldPos, 0);
    } else {
        Audio_PlaySfxAt(0x29, 0, 5000.0f, shooter->worldPos, 0);
    }
    speed = gCameraFov == 27.0f ? 6500 : 4000;
    launchY = shooter->vid == 5 ? 275 : 200;
    arrow->vars.arrow.hitRadius = 80;
    if (target == NULL) {
        aimY = 230;
    } else {
        if (target->vid > 0) {
            if (target->vid < 5) {
                aimY = 225;
                goto aimed;
            }
            if (target->vid == 5) {
                aimY = 165;
                goto aimed;
            }
        }
        if (target->type < 0x1E ? target->type >= 0x1C : FALSE) {
            aimY = 0;
            arrow->vars.arrow.hitRadius = 250;
        } else {
            aimY = 230;
        }
    }
aimed:
    arrow->vars.arrow.aimHeight = aimY;
    arrow->vars.arrow.stuck = 0;
    arrow->vars.arrow.target = target;
    arrow->vars.arrow.targetRotY = 0;
    arrow->vars.arrow.shooter = shooter;
    arrow->vars.arrow.fireFrame = gFrameCount;
    arrow->vars.arrow.trail = ParticleGen_Create(12, 0, 0, 81, 4, 0, arrow, NULL, 100, 10, -1000, (void *)8, 20);
    if (target == NULL) {
        tx = shooter->worldPos[0] + MulSin(500, shooter->rotY);
        ty = shooter->worldPos[1] + MulSin(500, shooter->rotX);
        tz = shooter->worldPos[2] + MulCos(500, shooter->rotY);
    } else {
        tx = target->worldPos[0];
        ty = target->worldPos[1];
        tz = target->worldPos[2];
    }
    dir[0] = tx - shooter->worldPos[0];
    dir[1] = (ty + aimY) - (shooter->worldPos[1] + launchY);
    dir[2] = tz - shooter->worldPos[2];
    unused = sqrtf(dir[0] * dir[0] + dir[2] * dir[2]);
    arrow->rotY = atan2s(dir[0], dir[2]);
    arrow->rotZ = 0;
    if (gCamera->unk_28 != 3) {
        switch (aim) {
            case -1:
                arrow->rotX = -0x2000;
                break;
            case -2:
                arrow->rotX = 0;
                break;
            case -3:
                arrow->rotX = 0x2000;
                break;
            default:
                arrow->rotX = -D_800C8170;
                break;
        }
    } else {
        arrow->rotX = D_800C8170;
    }
    arrow->vel[1] = -MulSin(speed, arrow->rotX);
    hspeed = MulCos(speed, arrow->rotX);
    arrow->vel[0] = MulSin(hspeed, arrow->rotY);
    arrow->vel[2] = MulCos(hspeed, arrow->rotY);
    arrow->accel[0] = 0.0f;
    arrow->accel[2] = 0.0f;
    arrow->accel[1] = -550.0f;
    arrow->worldPos[0] = shooter->worldPos[0];
    arrow->worldPos[1] = arrow->floorY = shooter->worldPos[1] + launchY;
    arrow->worldPos[2] = shooter->worldPos[2];
    return arrow;
}

/* Shoots an arrow from `shooter` (the archer) at `target`, or straight ahead when NULL, at
 * 4000 with the pitch towards the target; no trail effect. */
Object *Arrow_Create(Object *shooter, Object *target) {
    f32 dir[3];
    Object *arrow;
    s32 speed;
    s32 launchY;
    s32 aimY;
    s32 tx;
    s32 ty;
    s32 tz;
    f32 horiz;

    arrow = Obj_CreateModel(0x62);
    arrow->destroy = Arrow_Destroy;
    arrow->priority = 3;
    arrow->alpha = 0xFF;
    arrow->update = Arrow_Update;
    arrow->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    arrow->type = 0x4A;
    arrow->vars.arrow.unk_54 = 0;
    arrow->scale[0] += 64.0f;
    arrow->scale[1] += 64.0f;
    arrow->scale[2] += 64.0f;
    arrow->height = 75.0f;
    arrow->radius = 150.0f;
    launchY = shooter->vid == 5 ? 275 : 200;
    if (target != NULL) {
        aimY = target->vid == 5 ? 165 : 225;
    } else {
        aimY = 230;
    }
    arrow->vars.arrow.aimHeight = aimY;
    arrow->vars.arrow.stuck = 0;
    arrow->vars.arrow.target = target;
    arrow->vars.arrow.hitRadius = 80;
    arrow->vars.arrow.targetRotY = 0;
    arrow->vars.arrow.shooter = shooter;
    arrow->vars.arrow.trail = NULL;
    arrow->vars.arrow.fireFrame = gFrameCount;
    if (target == NULL) {
        tx = shooter->worldPos[0] + MulSin(500, shooter->rotY);
        ty = shooter->worldPos[1] + MulSin(500, shooter->rotX);
        tz = shooter->worldPos[2] + MulCos(500, shooter->rotY);
    } else {
        tx = target->worldPos[0];
        ty = target->worldPos[1];
        tz = target->worldPos[2];
    }
    dir[0] = tx - shooter->worldPos[0];
    dir[1] = (ty + aimY) - (shooter->worldPos[1] + launchY);
    dir[2] = tz - shooter->worldPos[2];
    horiz = sqrtf(dir[0] * dir[0] + dir[2] * dir[2]);
    arrow->rotY = atan2s(dir[0], dir[2]);
    arrow->rotX = -atan2s(dir[1], horiz);
    arrow->rotZ = 0;
    arrow->vel[1] = -MulSin(4000, arrow->rotX);
    speed = MulCos(4000, arrow->rotX);
    arrow->vel[0] = MulSin(speed, arrow->rotY);
    arrow->vel[2] = MulCos(speed, arrow->rotY);
    arrow->accel[0] = 0.0f;
    arrow->accel[2] = 0.0f;
    arrow->accel[1] = -550.0f;
    arrow->worldPos[0] = shooter->worldPos[0];
    arrow->worldPos[1] = arrow->floorY = shooter->worldPos[1] + launchY;
    arrow->worldPos[2] = shooter->worldPos[2];
    return arrow;
}

/* Arrow update: flies (gravity only while it has no target) towards its target, or homes on
 * the first object found by Obj_FindNearest; sticks where it lands or hits a wall (wall object
 * type 0x40 gets Spawner_Contact). Within 400 of the target and passing within hitRadius of its
 * aim point, it hits: sound and hit effect, sticks into the target (following its position
 * and turning with it) and calls the target type's collision handler with damage 50; the
 * player character takes the damage directly. Removed 60 frames after sticking in the
 * ground, 80 after firing or once the stuck-in target dies. */
#ifdef NON_MATCHING
/* Scheduling of the stores after a hit (velocity cleared before the position) and the D_800BDA34 store. */
void Arrow_Update(Object *arrow) {
    f32 step[3];
    f32 toTarget[3];
    Object *target;
    s32 landed;
    s32 dist;
    s32 health;
    f32 *pos;
    f32 *targetPos;
    f32 x;
    f32 y;
    f32 z;
    f32 vx;
    f32 vy;
    f32 vz;
    f32 targetLen;
    f32 stepLen;
    f32 along;
    s32 life;

    Obj_SavePos(arrow);
    if (arrow->vars.arrow.stuck == 0) {
        gFloorY = arrow->vars.arrow.floorY;
        landed = Obj_MoveAndLand(arrow, 0);
        arrow->vars.arrow.floorY = gFloorY;
    }
    if (landed || gWallObject != NULL) {
        if (arrow->vars.arrow.stuck == 0) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x2B, 0, 5000.0f, arrow->worldPos, 0);
        }
        arrow->vars.arrow.stuck = 1;
        arrow->vel[0] = arrow->vel[1] = arrow->vel[2] = 0.0f;
        if (gWallObject != NULL && gWallObject->type == 0x40) {
            Spawner_Contact(gWallObject, arrow, 50, 20, 1);
        }
        if (gFrameCount - arrow->vars.arrow.fireFrame > 60) {
            arrow->destroy(arrow);
        }
        return;
    }

    target = arrow->vars.arrow.target;
    if (target == NULL) {
        target = Obj_FindNearest(arrow, 14, 30, 1000, 1, 0);
        if (target == NULL || target == gBoss) {
            arrow->vars.arrow.aimHeight = 0;
            Obj_ApplyAccel(arrow);
            Obj_ApplyVelocity(arrow);
            if (gFrameCount - arrow->vars.arrow.fireFrame > 60) {
                arrow->destroy(arrow);
            }
            return;
        }
        switch (target->vid) {
            case 1 ... 4:
                arrow->vars.arrow.aimHeight = 225;
                break;
            case 5:
                arrow->vars.arrow.aimHeight = 165;
                break;
            default:
                if (target->type >= 0x1E) {
                    arrow->vars.arrow.aimHeight = 230;
                } else if (target->type < 0x1C) {
                    arrow->vars.arrow.aimHeight = 230;
                } else {
                    arrow->vars.arrow.aimHeight = 0;
                }
                break;
        }
    }
    if (target == gPlayer && gPlayerInvulnTimer != 0) {
        Obj_ApplyVelocity(arrow);
        return;
    }

    if (arrow->vars.arrow.stuck == 0) {
        Obj_ApplyVelocity(arrow);
        pos = arrow->worldPos;
        targetPos = target->worldPos;
        dist = Vec3_Distance(pos, targetPos);
        if (dist < 400) {
            x = arrow->worldPos[0];
            y = arrow->worldPos[1];
            z = arrow->worldPos[2];
            vx = arrow->vel[0];
            vy = arrow->vel[1];
            vz = arrow->vel[2];
            Obj_ApplyVelocity(arrow);
            if ((s32)Vec3_Distance(pos, targetPos) >= dist) {
                /* moving away: closest approach is within this step */
                step[0] = arrow->worldPos[0] - x;
                step[1] = arrow->worldPos[1] - y;
                step[2] = arrow->worldPos[2] - z;
                toTarget[0] = target->worldPos[0] - x;
                toTarget[1] = (target->worldPos[1] + arrow->vars.arrow.aimHeight) - y;
                toTarget[2] = target->worldPos[2] - z;
                targetLen = Vec3_Length(toTarget);
                stepLen = Vec3_Length(step);
                along = targetLen * (Vec3_Dot(step, toTarget) / (targetLen * stepLen));
                if (sqrtf(targetLen * targetLen - along * along) < arrow->vars.arrow.hitRadius) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x2B, 0, 9000.0f, targetPos, 0);
                    if (target->type < 0x1E ? target->type < 0x1C : TRUE) {
                        life = 15;
                        ParticleGen_Create(6, targetPos, 0, 22, 22, 0, (Object *)11,
                                      (Object *)arrow->vars.arrow.aimHeight, 300, 150, -1300, (void *)life, 1);
                    } else {
                        life = 10;
                        ParticleGen_Create(5, targetPos, 0, 100, 100, 0, (Object *)40,
                                      (Object *)arrow->vars.arrow.aimHeight, 700, 300, -1100, (void *)life, 3);
                    }
                    arrow->worldPos[0] = x + along * step[0] / stepLen;
                    arrow->worldPos[1] = y + along * step[1] / stepLen;
                    arrow->vel[0] = arrow->vel[1] = arrow->vel[2] = 0.0f;
                    arrow->vars.arrow.stuck = 1;
                    arrow->worldPos[2] = z + along * step[2] / stepLen;
                    arrow->vars.arrow.rotYAtHit = arrow->rotY;
                    arrow->vars.arrow.fireFrame = 0;
                    arrow->vars.arrow.targetRotY = target->rotY;
                    D_800BDA34 = 0.0f;
                    D_800C8170 = -0x2000;
                    target->alerted = 1;
                    switch (target->type) {
                        case 0x15:
                            Minotaur_Collide(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x16:
                            Cyclops_Collide(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x18:
                            Warrior_Collide(target, NULL, NULL, 0, 50, 20, 0, 0, 1, 1);
                            break;
                        case 0x19:
                            Thief_Contact(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x0F:
                            Quadruped_Contact(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x1E:
                            Dummy_Hit(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x1B:
                            Satyr_Collide(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x10:
                            Witch_Contact(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x11:
                            Harpy_Contact(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x0D:
                            health = target->health;
                            if (Obj_TakeDamage(arrow, target, 50)) {
                                arrow->unk_28 = 0;
                            } else {
                                switch (target->vid) {
                                    case 1:
                                    case 2:
                                        if (Hercules_TakeHit(arrow, target, health)) {
                                            arrow->destroy(arrow);
                                        }
                                        break;
                                    case 3:
                                    case 4:
                                        if (Iolaus_TakeHit(arrow, target, health)) {
                                            arrow->destroy(arrow);
                                        }
                                        break;
                                    case 5:
                                        if (Serena_TakeHit(arrow, target, health)) {
                                            arrow->destroy(arrow);
                                        }
                                        break;
                                }
                            }
                            break;
                        case 0x1C:
                        case 0x1D:
                            Obj_SubtractHealth(target, 50);
                            gEnemyHealthBar->vars.enemyHealthBar.target = target;
                            gEnemyHealthBar->vars.enemyHealthBar.health = target->health;
                            gEnemyHealthBar->vars.enemyHealthBar.maxHealth = target->maxHealth;
                            gEnemyHealthBar->vars.enemyHealthBar.timer = 160;
                            break;
                    }
                } else {
                    arrow->worldPos[0] = x;
                    arrow->worldPos[1] = y;
                    arrow->worldPos[2] = z;
                    arrow->vel[0] = vx;
                    arrow->vel[1] = vy;
                    arrow->vel[2] = vz;
                }
            } else {
                arrow->worldPos[0] = x;
                arrow->worldPos[1] = y;
                arrow->worldPos[2] = z;
                arrow->vel[0] = vx;
                arrow->vel[1] = vy;
                arrow->vel[2] = vz;
            }
        }
    } else {
        /* stuck in the target */
        switch (target->vid) {
            case 1:
            case 2:
                if (target->vars.hercules.knockedDown != 0) {
                    arrow->destroy(arrow);
                }
                break;
            case 3:
            case 4:
                if (target->vars.iolaus.knockedDown != 0) {
                    arrow->destroy(arrow);
                }
                break;
            case 5:
                if (target->vars.serena.knockedDown != 0) {
                    arrow->destroy(arrow);
                }
                break;
        }
        if (target->health <= 0) {
            arrow->destroy(arrow);
        } else {
            arrow->worldPos[0] = target->worldPos[0];
            arrow->worldPos[1] = target->worldPos[1] + arrow->vars.arrow.aimHeight;
            arrow->worldPos[2] = target->worldPos[2];
            arrow->rotY = arrow->vars.arrow.rotYAtHit + (target->rotY - arrow->vars.arrow.targetRotY);
        }
    }
    if (gFrameCount - arrow->vars.arrow.fireFrame > 80) {
        arrow->destroy(arrow);
    }
}
#else
INCLUDE_ASM("src/game/actors/satyr", Arrow_Update);
#endif

/* Footsteps: plays `sfx` (-1: gFootstepSfx; bank 1 for 0x8B) and `sfx + 1` at the two step
 * frames of the walk (0x130/0x134: 13 and 28) and run (0x131: 6 and 18) animations;
 * unk_D8 = step 2 played << 16 | step 1 played. */
void Satyr_Footsteps(Object *obj, s32 sfx) {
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
        case 0x134:
        case 0x130:
            step1 = 13.0f;
            step2 = 28.0f;
            break;
        case 0x131:
            step1 = 6.0f;
            step2 = D_80003EE8;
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

const f32 D_80003EE8 = 18.0f;
