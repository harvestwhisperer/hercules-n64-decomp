#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/core/main.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/math/vecmath.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/cyclops.h"
#include "src/game/world/trigger.h"
#include "src/game/gfx/effects.h"

/* Cyclops boss (object type 0x16), laid out like src/game/actors/minotaur. Fields in
 * vars.cyclops (CyclopsVars). */

extern s32 D_800B5B10;

/* Creates the Cyclops (model 0xD) at (x, y, z), with the DLCYKE_AWAKEN trigger. */
Object *Cyclops_Create(s32 x, s32 y, s32 z) {
    s32 start[3] = { 0, 0, 1 };
    s32 end[3] = { 0, 0, 300 };
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(0xD, x, y, z);

    gModelSlotObj[13] = obj;
    gDialogCamTargets[8] = obj;
    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->vars.cyclops.homeX = x;
    obj->vars.cyclops.homeZ = z;
    obj->worldPos[2] = z;
    obj->floorY = y;
    obj->vars.cyclops.weight = 8000;
    obj->vars.cyclops.dropItem = -1;
    obj->vars.cyclops.wanderHeading = 0;
    obj->vars.cyclops.wanderTimers = 0;
    obj->vars.cyclops.spawnGroup = 0;
    obj->vars.cyclops.state = 0;
    obj->vars.cyclops.hold.w = 0;
    obj->vars.cyclops.wakeState = 0;
    obj->vars.cyclops.attackDelay = 0;
    obj->unk_28 = 0;
    obj->update = Cyclops_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x16;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->health = obj->maxHealth = 1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    start[0] = 0;
    start[1] = 1;
    start[2] = 0;
    end[0] = 0;
    end[1] = 200;
    end[2] = 0;
    color[0] = 180;
    color[1] = 180;
    color[2] = 0;
    color[3] = 0x90;
    ModelActor_SetAnim(obj, 0xB1, 0x100);
    obj->vars.cyclops.dialogTrigger = Trigger_Add(obj, 1, 0, 0, 0, "DLCYKE_AWAKEN", NULL);
    obj->radius = 175.0f;
    obj->height = 700.0f;
    obj->shadowSize = 400.0f;
    return obj;
}

/* Defeated: falls back (0xA9, sliding back during frames 17-35, a thud and a screen shake),
 * restores the area song; then, if gAPressed is set and the player is within range, 0xB6
 * and Player_TakeControl on the player; after 0xB6 plays 0xB5; after 0xB5 starts DLCYKE_DEFEATED,
 * restores its health and returns to Cyclops_Update. */
void Cyclops_Defeated(Object *obj) {
    if (obj->update != Cyclops_Defeated) {
        ModelActor_SetAnim(obj, 0xA9, 0x80);
        obj->update = Cyclops_Defeated;
        Audio_PlaySfxAt(5, 1, 6000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(6, 1, 6000.0f, obj->worldPos, 0);
        Audio_SetMusicFade(-(gMusicVolume / 23));
    }
    D_800B5B10 = ModelActor_AnimOnce(obj);
    if (obj->anim == 0xA9) {
        if (!(obj->animTime < 17.0) && obj->animTime < 35.0) {
            Obj_SetForwardSpeed(obj, -0x180);
            Obj_ApplyVelocityDt(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (obj->cooldown == 0 && !(obj->animTime < 37.0f) && obj->animTime < 42.0f) {
            Audio_PlaySfxAt(0x36, 0, 5000.0f, obj->worldPos, 0);
            obj->cooldown = 4;
        }
        if (!(obj->animTime < 38.0f) && obj->animTime < 47.0f) {
            ScreenShake(10);
        }
    }
    if (D_800B5B10 == 1) {
        if (obj->vars.cyclops.battleSong != 0) {
            Audio_PlayAreaSong(gCurrentArea);
            obj->vars.cyclops.battleSong = 0;
        }
        switch (obj->anim) {
            case 0xA9:
                if (gAPressed != 0 && obj->vars.cyclops.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
                    ModelActor_SetAnim(obj, 0xB6, 0x100);
                    Player_TakeControl(gPlayer);
                }
                break;
            case 0xB6:
                ModelActor_SetAnim(obj, 0xB5, 0x100);
                break;
            case 0xB5:
                if (gPlayer->health > 0) {
                    gDialogVars.cyclopsState = 3;
                    Dialog_LoadByName("DLCYKE_DEFEATED");
                    obj->update = Cyclops_Update;
                    obj->health = obj->maxHealth;
                }
                break;
        }
    }
}

/* Wanders around (homeX, homeZ): walks (0xA5) with random turns while within `radius`, heads
 * back home when outside it; faces the player instead (0xAD) while dist <= 5000 and the
 * player's stickSpeed > 30. Not matching:
 * register allocation differs: walkTimer/facing and homeX/state swap $s registers. */
#ifdef NON_MATCHING
void Cyclops_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    s32 state;
    f32 dx;
    f32 dz;
    s32 dist;

    walkTimer = (u32)obj->vars.cyclops.wanderTimers >> 16;
    turnTimer = obj->vars.cyclops.wanderTimers & 0xFFFF;
    hi48 = (u32)obj->vars.cyclops.wanderHeading >> 16;
    facing = obj->vars.cyclops.wanderHeading & 0xFFFF;
    state = obj->vars.cyclops.state & 0xFFFF;

    if (obj->dist <= 5000 && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY, 10);
        ModelActor_SetAnim(obj, 0xAD, 0x100);
        obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (state == 4) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
        } else {
            ModelActor_SetAnim(obj, obj->anim, 0xA0);
        }
        if (obj->anim == 0xA5) {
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
                turnTimer = RandRange(90, 170);
                facing = (obj->rotY + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            }
            obj->vel[0] = MulSin(230, obj->rotY) * 2;
            obj->vel[2] = MulCos(230, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
        }
    } else if (state == 3) {
        if (obj->anim == 0xA8) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
            facing = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_StartAnim(obj, 0xA6, 0x80);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 3) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, 0xA5, 0xA0);
            } else {
                ModelActor_StartAnim(obj, 0xA6, 0x80);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == 0xA6) {
        obj->vars.cyclops.state &= 0xFFFF0000;
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/actors/cyclops", Cyclops_Wander);
#endif

/* Fights the player at distance `dist`: runs at them (0xA8) beyond 550; otherwise, unless
 * recovering (attackDelay frames), attacks while the player's viewAngle < 0x800 (0xA7) or < 0x3800
 * (0xB7); else turns towards them (0xAD). Not matching:
 * the run branch loads the positions into different float registers. */
#ifdef NON_MATCHING
void Cyclops_Fight(Object *obj, s32 dist) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    f32 dx;
    f32 dz;

    facing = obj->vars.cyclops.wanderHeading & 0xFFFF;
    hi48 = (u32)obj->vars.cyclops.wanderHeading >> 16;
    walkTimer = (u32)obj->vars.cyclops.wanderTimers >> 16;
    turnTimer = obj->vars.cyclops.wanderTimers & 0xFFFF;

    if (dist > 550) {
        dx = obj->worldPos[0] - gPlayer->worldPos[0];
        dz = obj->worldPos[2] - gPlayer->worldPos[2];
        ModelActor_StartAnim(obj, 0xA8, 0x100);
        facing = atan2s(dx, dz) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
        obj->vel[0] = MulSin(1000, obj->rotY);
        obj->vel[2] = MulCos(1000, obj->rotY);
        Obj_ApplyVelocity(obj);
        obj->vars.cyclops.attackDelay = 0;
    } else if (obj->vars.cyclops.attackDelay == 0 && gPlayer->viewAngle < 0x800) {
        ModelActor_StartAnim(obj, 0xA7, 0x180);
        obj->vars.cyclops.attackDelay = RandRange(26, 50);
    } else if (obj->vars.cyclops.attackDelay == 0 && gPlayer->viewAngle < 0x3800) {
        ModelActor_SetAnim(obj, 0xB7, 0x180);
        obj->vars.cyclops.attackDelay = RandRange(20, 38);
    } else {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
        if (obj->anim != 0xAD && (guRandom() & 1)) {
            Audio_PlaySfxAt(0xA, 1, 5000.0f, obj->worldPos, 0);
        }
        ModelActor_SetAnim(obj, 0xAD, 0x100);
        if (obj->vars.cyclops.attackDelay != 0) {
            obj->vars.cyclops.attackDelay--;
        }
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/actors/cyclops", Cyclops_Fight);
#endif

/* Player out of reach: stands turning towards the player (0xAD; state 2 for 40 frames, then
 * 1); from other states goes back to wandering (state 4, Cyclops_Wander). */
void Cyclops_TurnToPlayer(Object *obj) {
    s32 facing = obj->vars.cyclops.wanderHeading & 0xFFFF;
    s32 turnTimer = obj->vars.cyclops.wanderTimers & 0xFFFF;
    s32 state = obj->vars.cyclops.state & 0xFFFF;
    s32 stateTimer = (u32)obj->vars.cyclops.state >> 16;
    s32 hi48 = (u32)obj->vars.cyclops.wanderHeading >> 16;
    s32 hi44 = (u32)obj->vars.cyclops.wanderTimers >> 16;
    s32 heading;

    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else if (state == 2) {
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    } else {
        obj->vars.cyclops.state = state = 4;
        Cyclops_Wander(obj, obj->vars.cyclops.wanderRadius, obj->vars.cyclops.homeX, obj->vars.cyclops.homeZ);
        return;
    }
    obj->vars.cyclops.state = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->rotY & 0xFFFF;
        turnTimer--;
        if (facing + 0x2000 >= heading && heading >= facing - 0x2000) {
            turnTimer = 0;
        } else {
            obj->rotY = AngleApproach(facing, heading, 10);
            ModelActor_SetAnim(obj, 0xAD, 0x100);
        }
    } else {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 8);
        ModelActor_SetAnim(obj, 0xAD, 0x100);
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (hi44 << 16) | turnTimer;
}

/* Hit sounds: the player's cry (by player type) and, one time in three, the Cyclops' grunt. */
void Cyclops_PlayHitSounds(Object *obj) {
    s32 type = gPlayer->vid;

    if (type > 0) {
        if (type < 3) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
        } else if (type < 5) {
            Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 7000.0f, obj->worldPos, 0);
        }
    }
    if (guRandom() % 3 == 0) {
        Audio_PlaySfxAt(guRandom() % 3 + 7, 1, 5000.0f, obj->worldPos, 0);
    }
}

/* Hurt: hurt animation (0xAB) and hit sounds; back to Cyclops_Update when it ends. */
void Cyclops_Hurt(Object *obj) {
    s32 done;

    if (obj->update != Cyclops_Hurt) {
        ModelActor_StartAnim(obj, 0xAB, 0x200);
        Cyclops_PlayHitSounds(obj);
        obj->update = Cyclops_Hurt;
    }
    done = ModelActor_AnimOnce(obj);
    obj->vars.cyclops.downTimer = 0;
    if (done == 1) {
        obj->update = Cyclops_Update;
    }
}

/* Main state. Finishes attack sounds (0xA7, 0xB7); celebrates (0xAA) when the player dies
 * during an attack. Asleep (0xB1) until the player, close enough, wakes it (wakeState 1: 0xB2,
 * 0xAF), then talks (wakeState 2, sets its trigger's activated); afterwards acts by
 * gDialogVars.cyclopsState:
 * 0 stands, 1 Obj_TurnToward(8), 2 fights (battle song 8; wanders beyond 5000, fights when
 * facing the player, else turns to them), 3 plays 0xB5. */
void Cyclops_Update(Object *obj) {
    s32 dist;

    if (obj->health <= 0) {
        Cyclops_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->vars.cyclops.downTimer = 0;
    obj->spellHit = 0;
    if (obj->dialogAnim == 1) {
        obj->dialogAnim = 0;
        return;
    }
    if (!ModelActor_AnimLoop(obj)) {
        switch (obj->anim) {
            case 0xA7:
                if (obj->cooldown == 0) {
                    if (!(obj->animTime < 4.0f) && obj->animTime < 9.0f) {
                        Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->worldPos, 0);
                        obj->cooldown = 2;
                    } else if (!(obj->animTime < 9.0f) && obj->animTime < 15.0f) {
                        Audio_PlaySfxAt(0x36, 0, 4000.0f, obj->worldPos, 0);
                        obj->cooldown = 3;
                    }
                }
                return;
            case 0xB7:
                if (obj->cooldown == 0 && !(obj->animTime < 22.0f) && obj->animTime < 25.0f) {
                    Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 2;
                }
                return;
            case 0xAA:
            case 0xAF:
            case 0xB2:
            case 0xB3:
            case 0xB8:
                return;
        }
    } else if (gPlayer->health <= 0) {
        switch (obj->anim) {
            case 0xA7:
            case 0xB7:
            case 0xB8:
                Audio_PlaySfxAt(0x12, 1, 5000.0f, obj->worldPos, 0);
                ModelActor_SetAnim(obj, 0xAA, 0x100);
                return;
        }
    }

    if (obj->vars.cyclops.attackDelay != 0) {
        obj->vars.cyclops.attackDelay--;
    }
    if (gPlayer->health > 0) {
        dist = Obj_Distance(gPlayer, obj, 1, 1);
    } else if (Obj_Distance(obj, gPlayer, 1, 1) < 5100) {
        dist = 5100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 5000)) {
        return;
    }

    if (obj->vars.cyclops.wakeState == 1) {
        /* waking up */
        switch (obj->anim) {
            case 0xB1:
                ModelActor_SetAnim(obj, 0xB2, 0x100);
                break;
            case 0xB2:
                ModelActor_SetAnim(obj, 0xAF, 0x100);
                break;
            case 0xAF:
                ModelActor_StartAnim(obj, 0xA6, 0x80);
                obj->vars.cyclops.wakeState = 2;
                break;
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
    } else if (obj->anim == 0xB1) {
        /* asleep */
        if (gAPressed != 0 && obj->vars.cyclops.range >= Obj_Distance(gPlayer, obj, 0, 1) &&
            Obj_FacingEachOther(gPlayer, obj, 0x5000)) {
            obj->vars.cyclops.wakeState = 1;
            Player_TakeControl(gPlayer);
            Audio_PlaySfxAt(4, 1, 6000.0f, obj->worldPos, 0);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
    } else if (obj->vars.cyclops.wakeState == 2) {
        Obj_TurnToward(obj, gPlayer, 1);
        obj->dialogAnim = 0;
        obj->vars.cyclops.wakeState = 3;
        gTriggers[obj->vars.cyclops.dialogTrigger].activated = 1;
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
    } else {
        switch (gDialogVars.cyclopsState) {
            case 0:
                ModelActor_SetAnim(obj, 0xA6, 0x80);
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 1);
                obj->worldPos[1] = obj->floorY = gFloorY;
                break;
            case 1:
                Obj_TurnToward(obj, gPlayer, 8);
                obj->dialogAnim = 0;
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 1);
                obj->worldPos[1] = obj->floorY = gFloorY;
                break;
            case 2:
                if (obj->vars.cyclops.battleSong == 0) {
                    Audio_SendCmd(4, 0);
                    Audio_SendCmd(3, 8);
                    obj->vars.cyclops.battleSong = 1;
                }
                if (dist > 5000 || gPlayer->health <= 0) {
                    Cyclops_Wander(obj, obj->vars.cyclops.wanderRadius, obj->vars.cyclops.homeX, obj->vars.cyclops.homeZ);
                    obj->vars.cyclops.attackDelay = 0;
                } else if (Obj_InView(obj, gPlayer, 0x5000, 1)) {
                    obj->vars.cyclops.wanderTimers = obj->vars.cyclops.wanderHeading = 0;
                    obj->vars.cyclops.state = (obj->vars.cyclops.state & 0xFFFF0000) | 3;
                    Cyclops_Fight(obj, dist);
                } else {
                    Cyclops_TurnToPlayer(obj);
                    obj->vars.cyclops.attackDelay = 0;
                }
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 1);
                obj->worldPos[1] = obj->floorY = gFloorY;
                if (gWallObject != NULL) {
                    obj->vars.cyclops.wanderTimers &= 0xFFFF0000;
                }
                Obj_BumpActors(obj, 200, 500, 200, 200, 0);
                break;
            case 3:
                ModelActor_SetAnim(obj, 0xB5, 0x100);
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 1);
                obj->worldPos[1] = obj->floorY = gFloorY;
                break;
        }
    }
    if (gFloorObject != NULL) {
        Cyclops_Footsteps(obj, 0x3C);
    }
}

/* Knocked back (damageTaken -2/-1): slides along throwHeading (faster while the player plays
 * 0x14F) for downTimer frames, then falls (0xAE, -3) and gets up (0xB3, -4) with thuds; back to
 * Cyclops_Update afterwards. */
void Cyclops_KnockedDown(Object *obj) {
    s32 extra = 0;
    s32 done;

    if (obj->update != Cyclops_KnockedDown) {
        obj->update = Cyclops_KnockedDown;
        Cyclops_PlayHitSounds(obj);
    }
    Obj_SavePos(obj);
    if (obj->vars.cyclops.damageTaken >= -2 && obj->vars.cyclops.damageTaken < 0) {
        /* sliding */
        if (gPlayer->anim == 0x14F) {
            extra = 500;
        }
        obj->vars.cyclops.downTimer--;
        ModelActor_SetAnim(obj, 0xAC, 0x100);
        ModelActor_AnimLoop(obj);
        obj->vel[0] = MulSin(extra + 1200, obj->vars.cyclops.throwHeading);
        obj->vel[2] = MulCos(extra + 1200, obj->vars.cyclops.throwHeading);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (obj->vars.cyclops.downTimer <= 0) {
            ModelActor_SetAnim(obj, 0xAE, 0x100);
            obj->vars.cyclops.damageTaken = -3;
        }
    } else if (obj->vars.cyclops.damageTaken == -3) {
        /* falling */
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0) {
            if (!(obj->animTime < 19.0f) && obj->animTime < 23.0f) {
                Audio_PlaySfxAt(0xB, 1, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 2;
            }
            if (obj->cooldown == 0 && !(obj->animTime < 23.0f) && obj->animTime < 27.0f) {
                Audio_PlaySfxAt(0x36, 0, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 3;
            }
        }
        if (done == 1) {
            ModelActor_SetAnim(obj, 0xB3, 0x180);
            Audio_PlaySfxAt(0x12, 1, 5000.0f, obj->worldPos, 0);
            obj->vars.cyclops.damageTaken = -4;
        }
    } else if (obj->vars.cyclops.damageTaken == -4) {
        /* getting up */
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0) {
            if (!(obj->animTime < 26.0f) && obj->animTime < 30.0f) {
                Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 2;
            } else if (!(obj->animTime < 31.0f) && obj->animTime < 38.0f) {
                Object *fx = CyclopsShockwave_Create(0x6C);

                fx->worldPos[0] = obj->worldPos[0];
                fx->worldPos[1] = obj->worldPos[1];
                fx->worldPos[2] = obj->worldPos[2];
                Audio_PlaySfxAt(0x36, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 6;
            }
        }
        if (done == 1) {
            obj->vars.cyclops.downTimer = 0;
            obj->vars.cyclops.damageTaken = 0;
            obj->update = Cyclops_Update;
        }
    } else {
        obj->update = Cyclops_Update;
    }
}

/* Called when hit: ignores the hit during 0xB8; unless hurt (Cyclops_Hurt), in Actor_SpellHitUpdate
 * or with spellHit set, blocks it (effect and sound) while the player's viewAngle < 0xB00. Returns 1
 * when the hit is ignored (blocked). */
s32 Cyclops_TryBlock(Object *obj) {
    if (obj->vars.cyclops.flashStep == -1) {
        return 0;
    }
    if (obj->anim == 0xB8) {
        return 1;
    }
    if (obj->update == Cyclops_Hurt || obj->update == Actor_SpellHitUpdate || obj->spellHit != 0) {
        return 0;
    }
    if (gPlayer->viewAngle < 0xB00) {
        obj->unk_28 = 0;
        obj->vars.cyclops.flashStep = 0;
        Spark_Create(obj->worldPos[0], gPlayer->height - 50.0f, obj->worldPos[2]);
        Audio_PlaySfxAt(guRandom() % 2 + 0x86, 0, 4000.0f, obj->worldPos, 0);
        return 1;
    }
    return 0;
}

/* Hits `other` when the attack frames of the current animation reach it. */
#define HIT_OTHER(dmg)                          \
    other->unk_28 = 0xAA;                       \
    other->vars.actor.flashStep = 40;                         \
    if (!Obj_TakeDamage(obj, other, dmg)) {      \
        result |= 2;                            \
    } else {                                    \
        other->unk_28 = 0;                      \
        obj->vars.cyclops.state = 0;                        \
        obj->vars.cyclops.wanderTimers = 0;                        \
        obj->vars.cyclops.wanderHeading = 0;                        \
    }

/* Collision with `other` (called from tu_304C0 and other actor TUs): during attack
 * animations hits `other` (0xA9 fall 50, 0xA7 100, 0xB7 50, 0xB3 stomp 50 with a screen
 * shake, 0xB8 45); pushes the two apart within the animation's box; while fighting
 * (gDialogVars.cyclopsState 2) and when `other` hits it with `damage`, blocks (Cyclops_TryBlock, 0xB8), dies
 * (Cyclops_Defeated), is knocked back (Cyclops_KnockedDown, when its damageTaken reaches
 * knockdownDamage or with `knockDown`) or is hurt (Cyclops_Hurt). Returns bit 0 = took a hit,
 * bit 1 = hit `other`. NON_MATCHING: layout only; ours merges the five attack-hit tails into
 * shared Obj_TakeDamage calls, the ROM sets each case's sizes after its hit block and repeats
 * the TakeDamage/PlayHitSounds/Defeated sequence for each knockDown branch. */
#ifdef NON_MATCHING
s32 Cyclops_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8) {
    s32 push = TRUE;
    s32 hittable = TRUE;
    s32 result = 0;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    s32 dist;
    s32 angle;
    s32 d;
    f32 dx;
    f32 dy;
    f32 dz;

    if ((obj->vars.cyclops.hold.w & 0xFFFF) > 0) {
        return 0;
    }
    if (obj->spellHit != 0) {
        obj->unk_28 = 0;
        obj->vars.cyclops.flashStep = 0;
    }
    if (other != NULL) {
        if (obj->update == Actor_SpellHitUpdate) {
            sizeX = 300;
            sizeY = 700;
            sizeZ = 300;
            minDist = 300;
        } else {
            switch (obj->anim) {
                case 0xA9:
                    sizeX = 525;
                    sizeY = 300;
                    sizeZ = 525;
                    minDist = 525;
                    if (!(obj->animTime < 26.0) && obj->animTime < 51.0 && gPlayerInvulnTimer == 0 &&
                        !Obj_InView(obj, other, 0x8000, 0) && Obj_Distance(other, obj, 0, 0) < 951) {
                        HIT_OTHER(50);
                    }
                    pushOther = FALSE;
                    break;
                case 0xA7:
                    sizeX = 300;
                    sizeY = 700;
                    sizeZ = 300;
                    minDist = 300;
                    if (!(obj->animTime < 5.0) && obj->animTime < 16.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x1000, 550)) {
                        HIT_OTHER(100);
                    }
                    pushOther = FALSE;
                    break;
                case 0xB7:
                    sizeX = 300;
                    sizeY = 700;
                    sizeZ = 300;
                    minDist = 300;
                    if (!(obj->animTime < 21.0) && obj->animTime < 31.0 && gPlayerInvulnTimer == 0) {
                        sizeX = 500;
                        sizeZ = 500;
                        minDist = 500;
                        if (Obj_CanHit(obj, other, 0x7000, 550)) {
                            HIT_OTHER(50);
                        }
                    }
                    pushOther = FALSE;
                    break;
                case 0xB1:
                    sizeX = 450;
                    sizeY = 600;
                    sizeZ = 450;
                    minDist = 450;
                    break;
                case 0xB3:
                    sizeX = 300;
                    sizeY = 600;
                    sizeZ = 300;
                    minDist = 300;
                    if (!(obj->animTime < 31.0) && obj->animTime < 70.0 && gPlayerInvulnTimer == 0) {
                        sizeX = 500;
                        sizeY = 500;
                        sizeZ = 500;
                        ScreenShake(10);
                        minDist = 500;
                        if (other->vars.player.groundState != 1 && Obj_Distance(obj, other, 0, 0) < 1300) {
                            HIT_OTHER(50);
                        }
                    }
                    pushOther = FALSE;
                    break;
                case 0xB8:
                    sizeX = 500;
                    sizeY = 700;
                    sizeZ = 500;
                    minDist = 500;
                    if (!(obj->animTime < 36.0) && obj->animTime < 44.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x8000, 550)) {
                        HIT_OTHER(45);
                    }
                    pushOther = FALSE;
                    break;
                case 0xAB:
                case 0xAE:
                case 0xAF:
                    pushOther = FALSE;
                    /* fallthrough */
                default:
                    sizeX = 350;
                    sizeY = 700;
                    sizeZ = 350;
                    minDist = 350;
                    break;
            }
        }

        dx = other->worldPos[0] - obj->worldPos[0];
        if (sizeX < fabsf(dx)) {
            if (damage == 0 || range[0] < fabsf(dx)) {
                return result;
            }
            push = FALSE;
        }
        dz = other->worldPos[2] - obj->worldPos[2];
        if (sizeZ < fabsf(dz)) {
            if (damage == 0 || range[2] < fabsf(dz)) {
                return result;
            }
            push = FALSE;
        }
        dy = other->worldPos[1] - obj->worldPos[1];
        if (sizeY < fabsf(dy)) {
            if (damage == 0 || range[1] < fabsf(dy)) {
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
            if (pushOther && gDialogVars.cyclopsState == 2) {
                Obj_PushOut(obj, other, minDist, dist);
            } else {
                Obj_PushOut(other, obj, minDist, dist);
            }
        }
    }

    if (obj->health <= 0) {
        return result;
    }
    if (obj->update == Cyclops_KnockedDown) {
        hittable = FALSE;
    }
    if (damage == 0 || !hittable || gDialogVars.cyclopsState != 2) {
        return result;
    }
    if (!Obj_InHitArc(other, obj, arg8, 0x8000)) {
        return result;
    }
    if (Cyclops_TryBlock(obj)) {
        ModelActor_SetAnim(obj, 0xB8, 0x100);
        obj->update = Cyclops_Update;
        return result;
    }
    obj->unk_28 = 0xC4;
    obj->vars.cyclops.flashStep = arg5;
    obj->vars.cyclops.wanderTimers = obj->vars.cyclops.wanderHeading = 0;
    obj->vars.cyclops.state = (obj->vars.cyclops.state & 0xFFFF0000) | 3;
    if (Obj_TakeDamage(other, obj, damage)) {
        obj->unk_28 = 0;
        Cyclops_PlayHitSounds(obj);
        Cyclops_Defeated(obj);
        return result | 1;
    }
    if (obj->vars.cyclops.damageTaken >= obj->vars.cyclops.knockdownDamage || knockDown) {
        /* knocked back along its heading, for longer the more side-on the hit */
        angle = WrapAngleS16((other != NULL ? other->rotY : gPlayer->rotY) - obj->rotY);
        angle = ABS(angle);
        d = 0x4000 - angle;
        d = ABS(d);
        obj->vars.cyclops.downTimer = d >> 13;
        obj->vars.cyclops.damageTaken = -1;
        obj->vars.cyclops.throwHeading = obj->rotY;
        Cyclops_KnockedDown(obj);
    } else if (obj->vars.cyclops.damageTaken >= 0) {
        obj->vars.cyclops.damageTaken += damage;
        Cyclops_Hurt(obj);
    }
    return result | 1;
}
#else
INCLUDE_ASM("src/game/actors/cyclops", Cyclops_Collide);
#endif

/* Footsteps: plays `sfx` (-1: gFootstepSfx) at the two step frames of 0xA8 and 0xAD (0x10 and
 * 0x11 in bank 1 for 0xB1); 0xA5 sets no first step, so it is silent. unk_D8 = step 2 played
 * << 16 | step 1 played. Not matching:
 * obj and fx swap $s0/$s1. */
#ifdef NON_MATCHING
void Cyclops_Footsteps(Object *obj, s32 sfx) {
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
        case 0xA5:
            step2 = 15.0f;
            break;
        case 0xA8:
            step1 = 11.0f;
            step2 = 26.0f;
            break;
        case 0xAD:
            step1 = 14.0f;
            step2 = 29.0f;
            break;
        case 0xB1:
            bank = 1;
            fx = 0x10;
            step1 = 4.0f;
            step2 = 34.0f;
            break;
    }
    if (step1 > 0.0f) {
        if (obj->animTime >= step1 && (obj->animTime < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 5000.0f, obj->worldPos, 0);
        }
        if ((obj->animTime >= step2 || obj->animTime < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + (fx == 0x10), bank, 5000.0f, obj->worldPos, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}
#else
INCLUDE_ASM("src/game/actors/cyclops", Cyclops_Footsteps);
#endif
