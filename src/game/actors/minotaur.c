#include "common.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 sMinotaurWanderDir;

#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/actors/minotaur.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/gfx/effects.h"

/* Minotaur (object type OBJ_TYPE_MINOTAUR). Fields in vars.minotaur (MinotaurVars). */

static s32 sMinotaurDeathDone = 0;
static s32 sMinotaurPlayerAngle = 0;

/* Creates the Minotaur with model `model` at (x, y, z). */
Object *Minotaur_Create(s32 x, s32 y, s32 z, s32 model) {
    f32 start[3];
    f32 end[3];
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *trail;

    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->vars.minotaur.homeX = x;
    obj->vars.minotaur.homeZ = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->vars.minotaur.weight = 2000;
    obj->vars.minotaur.dropItem = -1;
    obj->vars.minotaur.wanderHeading = 0;
    obj->vars.minotaur.wanderTimers = 0;
    obj->update = Minotaur_Update;
    obj->vars.minotaur.spawnGroup = 0;
    obj->vars.minotaur.state = 0;
    obj->vars.minotaur.hold.w = 0;
    obj->unk_28 = 0;
    obj->renderState = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    obj->type = OBJ_TYPE_MINOTAUR;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->health = obj->maxHealth = 2000;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    color[0] = 180;
    color[1] = 180;
    color[3] = 80;
    start[0] = 0.0f;
    start[1] = 7000.0f;
    start[2] = 0.0f;
    end[0] = 0.0f;
    end[1] = 10000.0f;
    end[2] = 0.0f;
    color[2] = 0;
    trail = TrailEffect_Create(&gMinotaurAxeMtx, start, end, color, 4);
    obj->vars.minotaur.trail = trail;
    trail->priority = 8;
    ModelActor_SetAnim(obj, ANIM_MINOTAUR_STAND, 160);
    obj->radius = 100.0f;
    obj->height = 500.0f;
    obj->shadowSize = 200.0f;
    return obj;
}

/* Defeated: death cry and animation, fades out once the animation ends; then switches back to
 * the area's song (if the battle song was started), frees the trail and itself and starts the
 * area's DLMINO_* dialog if the player is alive. */
void Minotaur_Defeated(Object *obj) {
    if (obj->update != Minotaur_Defeated) {
        Audio_PlaySfxAt(guRandom() % 3 + SFX1_MINOTAUR_DEATH, 1, 6000.0f, obj->worldPos, 0);
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_DEATH, 128);
        obj->update = Minotaur_Defeated;
        Audio_SetMusicFade(-(gMusicVolume / 23));
    }
    if ((sMinotaurDeathDone = ModelActor_AnimOnce(obj)) == 1) {
        obj->priority = 8;
        obj->alpha -= 6;
    }
    if (obj->alpha <= 0) {
        if (obj->vars.minotaur.battleSong != 0) {
            Audio_PlayAreaSong(gCurrentArea);
            obj->vars.minotaur.battleSong = 0;
        }
        obj->alpha = 1;
        Obj_DropItem(obj);
        obj->vars.minotaur.trail->destroy(obj->vars.minotaur.trail);
        obj->destroy(obj);
        if (gPlayer->health > 0) {
            switch (gCurrentArea) {
                case AREA_ASTRLAIR:
                    Dialog_LoadByName("DLMINO_ASTRLAIR");
                    break;
                case AREA_GIGALAIR:
                    Dialog_LoadByName("DLMINO_GIGALAIR");
                    break;
                case AREA_GRYPLAIR:
                    Dialog_LoadByName("DLMINO_LABRINTH");
                    break;
            }
        }
    }
}

/* Wanders around (homeX, homeZ): walks with random turns while within `radius`, heads back
 * home when outside it; faces the player instead while dist <= 5000 and the player's
 * stickSpeed > 30. */
void Minotaur_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    s32 state;
    f32 dx;
    f32 dz;
    s32 dist;

    walkTimer = (u32)obj->vars.minotaur.wanderTimers >> 16;
    turnTimer = obj->vars.minotaur.wanderTimers & 0xFFFF;
    hi48 = (u32)obj->vars.minotaur.wanderHeading >> 16;
    facing = obj->vars.minotaur.wanderHeading & 0xFFFF;
    state = obj->vars.minotaur.state & 0xFFFF;

    if (obj->dist <= 5000 && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 6);
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
        obj->vars.minotaur.wanderHeading = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (state == 4) {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
        } else {
            ModelActor_SetAnim(obj, obj->anim, 160);
        }
        if (obj->anim == ANIM_MINOTAUR_WALK) {
            dx = obj->worldPos[0] - homeX;
            dz = obj->worldPos[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->rotY = AngleApproach((sMinotaurWanderDir + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                sMinotaurWanderDir = atan2s(dx, dz) & 0xFFFF;
                obj->rotY = AngleApproach((sMinotaurWanderDir + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
            } else {
                turnTimer = RandRange(90, 170);
                sMinotaurWanderDir = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((sMinotaurWanderDir + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            }
            obj->vel[0] = MulSin(120, obj->rotY) * 2;
            obj->vel[2] = MulCos(120, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
            }
        }
    } else if (state == 3) {
        if (obj->anim == ANIM_MINOTAUR_RUN) {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
            sMinotaurWanderDir = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_STAND, 160);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 3) {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
            } else {
                ModelActor_SetAnim(obj, ANIM_MINOTAUR_STAND, 160);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == ANIM_MINOTAUR_STAND) {
        obj->vars.minotaur.state &= 0xFFFF0000;
    }
    if (guRandom() % 240 == 0) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_100, 1, 5000.0f, obj->worldPos, 0);
    }
    obj->vars.minotaur.wanderHeading = (hi48 << 16) | facing;
    obj->vars.minotaur.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Fights the player at distance `dist`: runs at them beyond 900; within 900, while the player's
 * viewAngle < 0x1000, lunges (ANIM_MINOTAUR_LUNGE, beyond 400) or swings (ANIM_MINOTAUR_SWING); otherwise turns
 * towards them. */
void Minotaur_Fight(Object *obj, s32 dist) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 lo48;
    f32 dx;
    f32 dz;
    s32 angle;

    hi48 = (u32)obj->vars.minotaur.wanderHeading >> 16;
    lo48 = obj->vars.minotaur.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.minotaur.wanderTimers >> 16;
    turnTimer = obj->vars.minotaur.wanderTimers & 0xFFFF;

    if (dist > 900) {
        dx = obj->worldPos[0] - gPlayer->worldPos[0];
        dz = obj->worldPos[2] - gPlayer->worldPos[2];
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_RUN, 256);
        angle = atan2s(dx, dz) & 0xFFFF;
        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
        obj->vel[0] = MulSin(800, obj->rotY);
        obj->vel[2] = MulCos(800, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
    } else if (dist > 400) {
        if (gPlayer->viewAngle < 0x1000) {
            obj->vel[0] = MulSin(800, obj->rotY);
            obj->vel[2] = MulCos(800, obj->rotY);
            Obj_ApplyVelocity(obj);
            ModelActor_StartAnim(obj, ANIM_MINOTAUR_LUNGE, 256);
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_102, 1, 5000.0f, obj->worldPos, 0);
            obj->vars.minotaur.trail->vars.trail.command = -40;
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
            }
        } else {
            dx = obj->worldPos[0] - gPlayer->worldPos[0];
            dz = obj->worldPos[2] - gPlayer->worldPos[2];
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
            angle = atan2s(dx, dz) & 0xFFFF;
            obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
            if (guRandom() % 160 == 0) {
                Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_100, 1, 5000.0f, obj->worldPos, 0);
            }
        }
    } else if (gPlayer->viewAngle < 0x1000) {
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_SWING, 384);
        if (guRandom() & 1) {
            Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_104, 1, 5000.0f, obj->worldPos, 0);
        }
        obj->vars.minotaur.trail->vars.trail.command = -40;
    } else {
        angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
        if (guRandom() % 160 == 0) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_100, 1, 5000.0f, obj->worldPos, 0);
        }
    }
    obj->vars.minotaur.wanderHeading = (hi48 << 16) | lo48;
    obj->vars.minotaur.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Hit sounds: the player's cry (by player type) and the Minotaur's grunt. */
void Minotaur_PlayHitSounds(Object *obj) {
    if (gPlayer->vid == MSLOT_IOLAUS_1 || gPlayer->vid == MSLOT_IOLAUS_2) {
        Audio_PlaySfxAt(guRandom() % 4 + SFX1_UNK_126, 1, 4000.0f, obj->worldPos, 0);
    } else if (gPlayer->vid == MSLOT_HERCULES_1 || gPlayer->vid == MSLOT_HERCULES_2) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
    }
    Audio_PlaySfxAt(guRandom() % 3 + SFX1_MINOTAUR_HURT, 1, 5000.0f, obj->worldPos, 0);
}

/* Hurt: hurt animation, hit sounds and a hit effect; back to Minotaur_Update when it ends. */
void Minotaur_Hurt(Object *obj) {
    s32 done;

    if (obj->update != Minotaur_Hurt) {
        ModelActor_SetAnim(obj, guRandom() % 2 + ANIM_MINOTAUR_HURT1, 256);
        Minotaur_PlayHitSounds(obj);
        obj->update = Minotaur_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(gPlayer->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    Obj_SavePos(obj);
    done = ModelActor_AnimOnce(obj);
    obj->vars.minotaur.downTimer = 0;
    if (done == 1) {
        obj->update = Minotaur_Update;
    }
}

/* Knocked down: recovers health (+5 per frame, up to a third of the maximum) for
 * downTimer frames, then returns to Minotaur_Update. */
void Minotaur_KnockedDown(Object *obj) {
    if (obj->update != Minotaur_KnockedDown) {
        obj->update = Minotaur_KnockedDown;
        Minotaur_PlayHitSounds(obj);
    }
    Obj_SavePos(obj);
    ModelActor_AnimLoop(obj);
    ModelActor_SetAnim(obj, ANIM_MINOTAUR_KNOCKED_DOWN, 400);
    obj->vars.minotaur.damageTaken = 0;
    obj->health += 5;
    if (obj->health > obj->maxHealth / 3) {
        obj->health = obj->maxHealth / 3;
    }
    if (obj->vars.minotaur.downTimer-- <= 0) {
        obj->update = Minotaur_Update;
    }
}

/* Player out of reach: stands turning towards the player (state 2 for 40 frames, then 1);
 * from other states goes back to wandering (state 4, Minotaur_Wander). */
void Minotaur_TurnToPlayer(Object *obj) {
    s32 turnTimer = obj->vars.minotaur.wanderTimers & 0xFFFF;
    s32 state = obj->vars.minotaur.state & 0xFFFF;
    s32 stateTimer = (u32)obj->vars.minotaur.state >> 16;
    s32 hi44 = (u32)obj->vars.minotaur.wanderTimers >> 16;
    s32 heading;

    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else {
        stateTimer--;
        if (state != 2) {
            obj->vars.minotaur.state = state = 4;
            Minotaur_Wander(obj, obj->vars.minotaur.wanderRadius, obj->vars.minotaur.homeX, obj->vars.minotaur.homeZ);
            return;
        }
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->vars.minotaur.state = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->rotY & 0xFFFF;
        turnTimer--;
        if (sMinotaurPlayerAngle + 0x2000 >= heading && heading >= sMinotaurPlayerAngle - 0x2000) {
            turnTimer = 0;
        } else {
            obj->rotY = AngleApproach(sMinotaurPlayerAngle & 0xFFFF, heading, 10);
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
        }
    } else {
        sMinotaurPlayerAngle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((sMinotaurPlayerAngle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 6);
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_WALK, 160);
    }
    if (guRandom() % 240 == 0) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_100, 1, 5000.0f, obj->worldPos, 0);
    }
    obj->vars.minotaur.wanderTimers = (hi44 << 16) | turnTimer;
}

/* Main state: finishes the current move (ANIM_MINOTAUR_SWING swing, ANIM_MINOTAUR_LUNGE lunge, ANIM_MINOTAUR_BLOCK block
 * -> ANIM_MINOTAUR_BLOCK_END -> ANIM_MINOTAUR_RUSH rush); otherwise wanders (Minotaur_Wander) beyond 5000, fights
 * (Minotaur_Fight) when facing the player, else turns to them (Minotaur_TurnToPlayer). Starts the
 * battle song (SONG_MINOTAUR) when it first faces the player. */
void Minotaur_Update(Object *obj) {
    Object *trail;
    s32 done;
    s32 dist;
    s32 angle;

    if (obj->health <= 0) {
        Minotaur_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->vars.minotaur.downTimer = 0;
    obj->spellHit = 0;
    if (obj->vars.minotaur.damageTaken != 0) {
        obj->vars.minotaur.damageTaken -= 2;
        if (obj->vars.minotaur.damageTaken < 0) {
            obj->vars.minotaur.damageTaken = 0;
        }
    }

    trail = obj->vars.minotaur.trail;
    switch (obj->anim) {
        case ANIM_MINOTAUR_LUNGE:
            if (!(obj->animTime < 12.0f) && obj->animTime < 21.0f) {
                if (trail->vars.trail.command != -40) {
                    trail->vars.trail.command = 0xFFFF;
                }
            } else if (trail->vars.trail.command == -40) {
                trail->vars.trail.command = -60;
            }
            if (!(obj->animTime < 14.0f) && obj->animTime < 17.0f) {
                Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        case ANIM_MINOTAUR_SWING:
            if (!(obj->animTime < 20.0f) && obj->animTime < 41.0f) {
                if (trail->vars.trail.command != -40) {
                    trail->vars.trail.command = 0xFFFF;
                }
            } else if (trail->vars.trail.command == -40) {
                trail->vars.trail.command = -60;
            }
            if (!(obj->animTime < 21.0f) && obj->animTime < 24.0f) {
                Audio_PlaySfxAt(SFX0_UNK_47, 0, 4000.0f, obj->worldPos, 0);
            }
            break;
        default:
            if (trail->vars.trail.command == -40) {
                trail->vars.trail.command = -60;
            }
            break;
    }

    if (obj->anim == ANIM_MINOTAUR_BLOCK || obj->anim == ANIM_MINOTAUR_BLOCK_END) {
        done = ModelActor_AnimOnce(obj);
    } else {
        done = ModelActor_AnimLoop(obj);
    }

    if (!done) {
        switch (obj->anim) {
            case ANIM_MINOTAUR_SWING:
            case ANIM_MINOTAUR_VICTORY:
                return;
            case ANIM_MINOTAUR_LUNGE:
                obj->vel[0] = MulSin(700, obj->rotY);
                obj->vel[2] = MulCos(700, obj->rotY);
                Obj_ApplyVelocity(obj);
                if (Obj_InSectorKind(obj, 4)) {
                    Obj_RestorePosKeepY(obj);
                }
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 0);
                obj->worldPos[1] = obj->floorY = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->animTime >= 17.0f && obj->animTime < 20.0f) {
                    if (gSurfaceObject != 0) {
                        Actor_PlayFootstep(obj, SFX0_UNK_77);
                    } else if (gFloorObject != NULL) {
                        Actor_PlayFootstep(obj, gFloorObject->unk_D8);
                    } else {
                        Actor_PlayFootstep(obj, gFootstepSfx);
                    }
                }
                return;
            case ANIM_MINOTAUR_BLOCK_END:
            case ANIM_MINOTAUR_BLOCK:
                angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
                obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 6);
                return;
        }
    } else if (obj->anim == ANIM_MINOTAUR_BLOCK) {
        if (obj->vars.minotaur.actionTimer != 0) {
            obj->vars.minotaur.actionTimer--;
            angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 6);
        } else {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_BLOCK_END, 384);
        }
        return;
    } else if (obj->anim == ANIM_MINOTAUR_BLOCK_END) {
        Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_102, 1, 5000.0f, obj->worldPos, 0);
        ModelActor_SetAnim(obj, ANIM_MINOTAUR_RUSH, 256);
        obj->vars.minotaur.actionTimer = RandRange(25, 90);
        return;
    } else if (gPlayer->health <= 0) {
        switch (obj->anim) {
            case ANIM_MINOTAUR_SWING:
            case ANIM_MINOTAUR_LUNGE:
            case ANIM_MINOTAUR_RUSH:
                ModelActor_SetAnim(obj, ANIM_MINOTAUR_VICTORY, 256);
                Audio_PlaySfxAt(guRandom() % 2 + SFX1_UNK_102, 1, 5000.0f, obj->worldPos, 0);
                return;
        }
    }

    if (obj->anim == ANIM_MINOTAUR_RUSH) {
        obj->vel[0] = MulSin(800, obj->rotY);
        obj->vel[2] = MulCos(800, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        Actor_FloorHazard(obj);
        Obj_BumpActors(obj, 200, 500, 200, 200, 0);
        if (gFloorObject != NULL) {
            Minotaur_Footsteps(obj, gFloorObject->unk_D8);
        } else {
            Minotaur_Footsteps(obj, gFootstepSfx);
        }
        if (obj->vars.minotaur.actionTimer != 0) {
            obj->vars.minotaur.actionTimer--;
        } else {
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_STAND, 160);
        }
        return;
    }

    if (gPlayer->health <= 0 && Obj_Distance(obj, gPlayer, 1, 1) < 5100) {
        dist = 5100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 5000)) {
        return;
    }
    if (dist > 5000) {
        Minotaur_Wander(obj, obj->vars.minotaur.wanderRadius, obj->vars.minotaur.homeX, obj->vars.minotaur.homeZ);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
    } else {
        if (Obj_InView(obj, gPlayer, 0x5000, 1)) {
            if (obj->vars.minotaur.battleSong == 0) {
                obj->vars.minotaur.battleSong = 1;
                Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
                Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_MINOTAUR);
            }
            obj->vars.minotaur.wanderTimers = obj->vars.minotaur.wanderHeading = 0;
            obj->vars.minotaur.state = (obj->vars.minotaur.state & 0xFFFF0000) | 3;
            Minotaur_Fight(obj, dist);
        } else {
            Minotaur_TurnToPlayer(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
    }
    obj->worldPos[1] = obj->floorY = gFloorY;
    Actor_FloorHazard(obj);
    if (gWallObject != NULL) {
        obj->vars.minotaur.wanderTimers &= 0xFFFF0000;
    }
    Obj_BumpActors(obj, 150, 300, 150, 150, 0);
    if (gFloorObject != NULL) {
        Minotaur_Footsteps(obj, gFloorObject->unk_D8);
        if (gFloorObject->vars.actor.floorKind == -999) {
            obj->vars.minotaur.wanderHeading = 0;
            if (gPlayer->health > 0) {
                Obj_TakeDamage(NULL, obj, 99999);
            }
        }
    } else {
        Minotaur_Footsteps(obj, gFootstepSfx);
    }
}

/* Collision with `other` (called from tu_304C0): during attack animations hits `other` (sound, hit
 * effect, damage, knock-back); pushes the two apart when within range; when `damage` is non-zero
 * and `other` hits it, takes the damage (Minotaur_Hurt), or is knocked down (Minotaur_KnockedDown)
 * when it would die. Returns bit 0 = took a hit, bit 1 = hit `other`. */
s32 Minotaur_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOtherArg, s32 arg7) {
    s32 arg11;
    s32 push = TRUE;
    s32 result = 0;
    s32 shielded = FALSE;
    s32 pushOther = pushOtherArg;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    s32 d;
    s32 dist;

    if ((obj->vars.minotaur.hold.w & 0xFFFF) > 0 || obj->health <= 0) {
        return 0;
    }
    if (other != NULL) {
        if (other->vid == MSLOT_HERCULES_1 || other->vid == MSLOT_HERCULES_2) {
            if (other->vars.hercules.guarding != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (other->vid == MSLOT_IOLAUS_1 || other->vid == MSLOT_IOLAUS_2) {
            if (other->vars.player.busy != 0 || gDialogActive != 0) {
                shielded = TRUE;
            }
        } else if (other->vid == MSLOT_SERENA) {
            if (gDialogActive != 0) {
                shielded = TRUE;
            }
        }

        if (obj->update != Actor_SpellHitUpdate) {
            switch (obj->anim) {
                case ANIM_MINOTAUR_LUNGE:
                    if (!(obj->animTime < 15.0f) && obj->animTime < 20.0f && gPlayerInvulnTimer == 0) {
                        if (Obj_CanHit(obj, other, 0x3900, 900)) {
                            if ((obj->cooldown == 0) & !shielded) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                                obj->cooldown = 4;
                                arg11 = 15;
                                ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                              (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                              (void *)arg11, 1);
                            }
                            other->unk_28 = 0xAA;
                            other->vars.actor.flashStep = 40;
                            if (Obj_TakeDamage(obj, other, 85)) {
                                other->unk_28 = 0;
                                obj->vars.minotaur.state = 0;
                                obj->vars.minotaur.wanderTimers = 0;
                                obj->vars.minotaur.wanderHeading = 0;
                            } else {
                                result |= 2;
                            }
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_MINOTAUR_SWING:
                    if (((!(obj->animTime < 21.0f) && obj->animTime < 33.0f)
                         || (!(obj->animTime < 36.0f) && obj->animTime < 41.0f))
                        && gPlayerInvulnTimer == 0) {
                        if (Obj_CanHit(obj, other, 0x7000, 400)) {
                            if ((obj->cooldown == 0) & !shielded) {
                                Audio_PlaySfxAt(guRandom() % 3 + SFX1_UNK_130, 1, 4000.0f, obj->worldPos, 0);
                                obj->cooldown = 9;
                                arg11 = 15;
                                ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                              (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                              (void *)arg11, 1);
                            }
                            other->unk_28 = 0xAA;
                            other->vars.actor.flashStep = 40;
                            if (Obj_TakeDamage(obj, other, 40)) {
                                other->unk_28 = 0;
                                obj->vars.minotaur.state = 0;
                                obj->vars.minotaur.wanderTimers = 0;
                                obj->vars.minotaur.wanderHeading = 0;
                            } else {
                                result |= 2;
                            }
                        }
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_MINOTAUR_RUSH:
                    if (gPlayerInvulnTimer == 0) {
                        if (Obj_CanHit(obj, other, 0x8000, 300)) {
                            if ((obj->cooldown == 0) & !shielded) {
                                Audio_PlaySfxAt(SFX0_UNK_60, 0, 4000.0f, obj->worldPos, 0);
                                obj->cooldown = 8;
                                arg11 = 15;
                                ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                              (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                              (void *)arg11, 1);
                            }
                            other->unk_28 = 0xAA;
                            other->vars.actor.flashStep = 40;
                            if (Obj_TakeDamage(obj, other, 95)) {
                                other->unk_28 = 0;
                                obj->vars.minotaur.state = 0;
                                obj->vars.minotaur.wanderTimers = 0;
                                obj->vars.minotaur.wanderHeading = 0;
                            } else {
                                result |= 2;
                            }
                        }
                        pushOther = FALSE;
                    } else {
                        pushOther = FALSE;
                    }
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
                case ANIM_MINOTAUR_DEATH:
                case ANIM_UNK_155:
                case ANIM_UNK_159:
                case ANIM_UNK_160:
                case ANIM_MINOTAUR_BLOCK_END:
                case ANIM_UNK_163:
                case ANIM_MINOTAUR_BLOCK:
                    pushOther = FALSE;
                    /* fallthrough */
                default:
                    sizeX = 200;
                    sizeY = 500;
                    sizeZ = 200;
                    minDist = 200;
                    break;
            }
        } else {
            sizeX = 200;
            sizeY = 500;
            sizeZ = 200;
            minDist = 200;
        }

        d = ABS((s32)(other->worldPos[0] - obj->worldPos[0]));
        if (d > sizeX) {
            if (damage == 0 || d > range[0]) {
                return result;
            }
            push = FALSE;
        }
        d = ABS((s32)(other->worldPos[2] - obj->worldPos[2]));
        if (d > sizeZ) {
            if (damage == 0 || d > range[2]) {
                return result;
            }
            push = FALSE;
        }
        d = ABS((s32)(other->worldPos[1] - obj->worldPos[1]));
        if (d > sizeY) {
            if (damage == 0 || d > range[1]) {
                return result;
            }
            push = FALSE;
        }
        dist = Obj_Distance(other, obj, 0, 0);
        if (dist > minDist) {
            if (damage != 0) {
                if (dist > maxDist) {
                    return result;
                }
                push = FALSE;
            } else {
                return result;
            }
        }
        if (push) {
            if (pushOther) {
                Obj_PushOut(obj, other, minDist, dist);
            } else {
                Obj_PushOut(other, obj, minDist, dist);
            }
        }
    }

    if (damage != 0 && Obj_InHitArc(other, obj, arg7, 0x8000) && !Minotaur_TryBlock(obj)) {
        obj->unk_28 = 0xC4;
        obj->vars.minotaur.flashStep = arg5;
        obj->vars.minotaur.wanderTimers = obj->vars.minotaur.wanderHeading = 0;
        obj->vars.minotaur.state = (obj->vars.minotaur.state & 0xFFFF0000) | 3;
        if (Obj_TakeDamage(other, obj, damage)) {
            obj->health = 1;
            if (obj->vars.minotaur.downTimer <= 0) {
                DazeFx_Spawn(obj);
                obj->vars.minotaur.downTimer = 260;
                Minotaur_KnockedDown(obj);
            }
        } else if (obj->vars.minotaur.downTimer <= 0) {
            obj->vars.minotaur.damageTaken += damage;
            Minotaur_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}

/* Footsteps: plays `sfx` (-1: gFootstepSfx) and `sfx + 1` at the two step frames of the walk
 * (ANIM_MINOTAUR_WALK), run (ANIM_MINOTAUR_RUN) and rush (ANIM_MINOTAUR_RUSH) animations; unk_D8 = step 2 played <<
 * 16 | step 1 played. */
void Minotaur_Footsteps(Object *obj, s32 sfx) {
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
        case ANIM_MINOTAUR_WALK:
            step1 = 7.0f;
            step2 = 23.0f;
            break;
        case ANIM_MINOTAUR_RUN:
            step1 = 13.0f;
            step2 = 29.0f;
            break;
        case ANIM_MINOTAUR_RUSH:
            step1 = 12.0f;
            step2 = 28.0f;
            break;
    }
    if (fx == SFX0_UNK_139) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && (obj->animTime < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 6000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + 1, bank, 6000.0f, obj->worldPos, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}

/* Called when hit: unless spellHit is set or it is hurt (ANIM_MINOTAUR_HURT1/ANIM_MINOTAUR_HURT2), ignores the
 * hit during ANIM_MINOTAUR_BLOCK and ANIM_MINOTAUR_RUSH/ANIM_MINOTAUR_BLOCK_END (effect and sound in ANIM_MINOTAUR_BLOCK_END),
 * otherwise one time in four starts ANIM_MINOTAUR_BLOCK (with the effect and sound); returns 1 when the
 * hit is ignored (blocked). */
s32 Minotaur_TryBlock(Object *obj) {
    s32 anim;

    if (obj->spellHit == 0) {
        anim = obj->anim;
        if (anim == ANIM_MINOTAUR_BLOCK) {
            return 1;
        }
        if (anim == ANIM_MINOTAUR_HURT1 || anim == ANIM_MINOTAUR_HURT2) {
            return 0;
        }
        if (anim != ANIM_MINOTAUR_RUSH && anim != ANIM_MINOTAUR_BLOCK_END) {
            if (guRandom() & 3) {
                return 0;
            }
            ModelActor_SetAnim(obj, ANIM_MINOTAUR_BLOCK, 384);
            obj->vars.minotaur.actionTimer = guRandom() % 8;
            Spark_Create(obj->worldPos[0], gPlayer->worldPos[1] + gPlayer->height - 50.0f, obj->worldPos[2]);
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_134, 0, 4000.0f, obj->worldPos, 0);
            return 1;
        }
        if (anim == ANIM_MINOTAUR_BLOCK_END && obj->cooldown == 0) {
            Spark_Create(obj->worldPos[0], gPlayer->worldPos[1] + gPlayer->height - 50.0f, obj->worldPos[2]);
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_134, 0, 4000.0f, obj->worldPos, 0);
            obj->cooldown = 3;
        }
        return 1;
    }
    return 0;
}
