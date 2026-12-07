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

/* Cyclops boss (object type OBJ_TYPE_CYCLOPS), laid out like src/game/actors/minotaur. Fields in
 * vars.cyclops (CyclopsVars). */

static s32 sCyclopsDeathDone = 0;

/* Creates the Cyclops (model slot MSLOT_CYCLOPS) at (x, y, z), with the DLCYKE_AWAKEN trigger. */
Object *Cyclops_Create(s32 x, s32 y, s32 z) {
    s32 start[3] = { 0, 0, 1 };
    s32 end[3] = { 0, 0, 300 };
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(MSLOT_CYCLOPS, x, y, z);

    gModelSlotObj[MSLOT_CYCLOPS] = obj;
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
    obj->type = OBJ_TYPE_CYCLOPS;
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
    ModelActor_SetAnim(obj, ANIM_CYCLOPS_ASLEEP, 256);
    obj->vars.cyclops.dialogTrigger = Trigger_Add(obj, 1, 0, 0, 0, "DLCYKE_AWAKEN", NULL);
    obj->radius = 175.0f;
    obj->height = 700.0f;
    obj->shadowSize = 400.0f;
    return obj;
}

/* Defeated: falls back (ANIM_CYCLOPS_DEATH, sliding back during frames 17-35, a thud and a screen shake),
 * restores the area song; then, if gAPressed is set and the player is within range, ANIM_UNK_182
 * and Player_TakeControl on the player; after ANIM_UNK_182 plays ANIM_UNK_181; after ANIM_UNK_181
 * starts DLCYKE_DEFEATED, restores its health and returns to Cyclops_Update. */
void Cyclops_Defeated(Object *obj) {
    if (obj->update != Cyclops_Defeated) {
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_DEATH, 128);
        obj->update = Cyclops_Defeated;
        Audio_PlaySfxAt(SFX1_UNK_5, 1, 6000.0f, obj->worldPos, 0);
        Audio_PlaySfxAt(SFX1_UNK_6, 1, 6000.0f, obj->worldPos, 0);
        Audio_SetMusicFade(-(gMusicVolume / 23));
    }
    sCyclopsDeathDone = ModelActor_AnimOnce(obj);
    if (obj->anim == ANIM_CYCLOPS_DEATH) {
        if (!(obj->animTime < 17.0) && obj->animTime < 35.0) {
            Obj_SetForwardSpeed(obj, -384);
            Obj_ApplyVelocityDt(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (obj->cooldown == 0 && !(obj->animTime < 37.0f) && obj->animTime < 42.0f) {
            Audio_PlaySfxAt(SFX0_UNK_54, 0, 5000.0f, obj->worldPos, 0);
            obj->cooldown = 4;
        }
        if (!(obj->animTime < 38.0f) && obj->animTime < 47.0f) {
            ScreenShake(10);
        }
    }
    if (sCyclopsDeathDone == 1) {
        if (obj->vars.cyclops.battleSong != 0) {
            Audio_PlayAreaSong(gCurrentArea);
            obj->vars.cyclops.battleSong = 0;
        }
        switch (obj->anim) {
            case ANIM_CYCLOPS_DEATH:
                if (gAPressed != 0 && obj->vars.cyclops.range >= Obj_Distance(gPlayer, obj, 0, 1)) {
                    ModelActor_SetAnim(obj, ANIM_UNK_182, 256);
                    Player_TakeControl(gPlayer);
                }
                break;
            case ANIM_UNK_182:
                ModelActor_SetAnim(obj, ANIM_UNK_181, 256);
                break;
            case ANIM_UNK_181:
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

/* Wanders around (homeX, homeZ): walks (ANIM_CYCLOPS_WALK) with random turns while within `radius`,
 * heads back home when outside it; faces the player instead (ANIM_CYCLOPS_TURN) while dist <= 5000 and
 * the player's stickSpeed > 30. */
void Cyclops_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    s32 state;
    f32 dx;
    f32 dz;
    s32 dist;
    f32 hx;
    f32 x;

    walkTimer = (u32)obj->vars.cyclops.wanderTimers >> 16;
    turnTimer = obj->vars.cyclops.wanderTimers & 0xFFFF;
    hi48 = (u32)obj->vars.cyclops.wanderHeading >> 16;
    facing = obj->vars.cyclops.wanderHeading & 0xFFFF;
    state = obj->vars.cyclops.state & 0xFFFF;

    if (obj->dist <= 5000 && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY, 10);
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_TURN, 256);
        obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        do {
            walkTimer--;
        } while (0);
        if (state == 4) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_WALK, 160);
        } else {
            ModelActor_SetAnim(obj, obj->anim, 160);
        }
        if (obj->anim == ANIM_CYCLOPS_WALK) {
            do {
                x = obj->worldPos[0];
                hx = homeX;
            } while (0);
            dx = x - hx;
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
        if (obj->anim == ANIM_CYCLOPS_RUN) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_WALK, 160);
            facing = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_StartAnim(obj, ANIM_CYCLOPS_STAND, 128);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 3) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_WALK, 160);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, ANIM_CYCLOPS_WALK, 160);
            } else {
                ModelActor_StartAnim(obj, ANIM_CYCLOPS_STAND, 128);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == ANIM_CYCLOPS_STAND) {
        obj->vars.cyclops.state &= 0xFFFF0000;
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Fights the player at distance `dist`: runs at them (ANIM_CYCLOPS_RUN) beyond 550; otherwise, unless
 * recovering (attackDelay frames), attacks while the player's viewAngle < 0x800 (ANIM_CYCLOPS_ATTACK1) or <
 * 0x3800 (ANIM_CYCLOPS_ATTACK2); else turns towards them (ANIM_CYCLOPS_TURN). */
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
        ModelActor_StartAnim(obj, ANIM_CYCLOPS_RUN, 256);
        facing = atan2s(dx, dz) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
        obj->vel[0] = MulSin(1000, obj->rotY);
        obj->vel[2] = MulCos(1000, obj->rotY);
        Obj_ApplyVelocity(obj);
        obj->vars.cyclops.attackDelay = 0;
    } else if (obj->vars.cyclops.attackDelay == 0 && gPlayer->viewAngle < 0x800) {
        ModelActor_StartAnim(obj, ANIM_CYCLOPS_ATTACK1, 384);
        obj->vars.cyclops.attackDelay = RandRange(26, 50);
    } else if (obj->vars.cyclops.attackDelay == 0 && gPlayer->viewAngle < 0x3800) {
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_ATTACK2, 384);
        obj->vars.cyclops.attackDelay = RandRange(20, 38);
    } else {
        dx = obj->worldPos[0] - gPlayer->worldPos[0];
        dz = obj->worldPos[2] - gPlayer->worldPos[2];
        facing = atan2s(dx, dz) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 10);
        if (obj->anim != ANIM_CYCLOPS_TURN && (guRandom() & 1)) {
            Audio_PlaySfxAt(SFX1_UNK_10, 1, 5000.0f, obj->worldPos, 0);
        }
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_TURN, 256);
        if (obj->vars.cyclops.attackDelay != 0) {
            obj->vars.cyclops.attackDelay--;
        }
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Player out of reach: stands turning towards the player (ANIM_CYCLOPS_TURN; state 2 for 40 frames, then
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
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_TURN, 256);
        }
    } else {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 8);
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_TURN, 256);
    }
    obj->vars.cyclops.wanderHeading = (hi48 << 16) | facing;
    obj->vars.cyclops.wanderTimers = (hi44 << 16) | turnTimer;
}

/* Hit sounds: the player's cry (by player type) and, one time in three, the Cyclops' grunt. */
void Cyclops_PlayHitSounds(Object *obj) {
    s32 type = gPlayer->vid;

    if (type > 0) {
        if (type < 3) {
            Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_114, 0, 4000.0f, obj->worldPos, 0);
        } else if (type < 5) {
            Audio_PlaySfxAt(guRandom() % 4 + SFX1_UNK_126, 1, 7000.0f, obj->worldPos, 0);
        }
    }
    if (guRandom() % 3 == 0) {
        Audio_PlaySfxAt(guRandom() % 3 + SFX1_CYCLOPS_HURT, 1, 5000.0f, obj->worldPos, 0);
    }
}

/* Hurt: hurt animation (ANIM_CYCLOPS_HURT) and hit sounds; back to Cyclops_Update when it ends. */
void Cyclops_Hurt(Object *obj) {
    s32 done;

    if (obj->update != Cyclops_Hurt) {
        ModelActor_StartAnim(obj, ANIM_CYCLOPS_HURT, 512);
        Cyclops_PlayHitSounds(obj);
        obj->update = Cyclops_Hurt;
    }
    done = ModelActor_AnimOnce(obj);
    obj->vars.cyclops.downTimer = 0;
    if (done == 1) {
        obj->update = Cyclops_Update;
    }
}

/* Main state. Finishes attack sounds (ANIM_CYCLOPS_ATTACK1, ANIM_CYCLOPS_ATTACK2); celebrates (ANIM_CYCLOPS_VICTORY) when
 * the player dies during an attack. Asleep (ANIM_CYCLOPS_ASLEEP) until the player, close enough, wakes it
 * (wakeState 1: ANIM_CYCLOPS_WAKE_UP1, ANIM_CYCLOPS_WAKE_UP2), then talks (wakeState 2, sets its trigger's
 * activated); afterwards acts by gDialogVars.cyclopsState: 0 stands, 1 Obj_TurnToward(8), 2 fights
 * (battle song SONG_UNK_8; wanders beyond 5000, fights when facing the player, else turns to them),
 * 3 plays ANIM_UNK_181. */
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
            case ANIM_CYCLOPS_ATTACK1:
                if (obj->cooldown == 0) {
                    if (!(obj->animTime < 4.0f) && obj->animTime < 9.0f) {
                        Audio_PlaySfxAt(SFX0_UNK_55, 0, 4000.0f, obj->worldPos, 0);
                        obj->cooldown = 2;
                    } else if (!(obj->animTime < 9.0f) && obj->animTime < 15.0f) {
                        Audio_PlaySfxAt(SFX0_UNK_54, 0, 4000.0f, obj->worldPos, 0);
                        obj->cooldown = 3;
                    }
                }
                return;
            case ANIM_CYCLOPS_ATTACK2:
                if (obj->cooldown == 0 && !(obj->animTime < 22.0f) && obj->animTime < 25.0f) {
                    Audio_PlaySfxAt(SFX0_UNK_55, 0, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 2;
                }
                return;
            case ANIM_CYCLOPS_VICTORY:
            case ANIM_CYCLOPS_WAKE_UP2:
            case ANIM_CYCLOPS_WAKE_UP1:
            case ANIM_CYCLOPS_GET_UP:
            case ANIM_CYCLOPS_BLOCK:
                return;
        }
    } else if (gPlayer->health <= 0) {
        switch (obj->anim) {
            case ANIM_CYCLOPS_ATTACK1:
            case ANIM_CYCLOPS_ATTACK2:
            case ANIM_CYCLOPS_BLOCK:
                Audio_PlaySfxAt(SFX1_UNK_18, 1, 5000.0f, obj->worldPos, 0);
                ModelActor_SetAnim(obj, ANIM_CYCLOPS_VICTORY, 256);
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
            case ANIM_CYCLOPS_ASLEEP:
                ModelActor_SetAnim(obj, ANIM_CYCLOPS_WAKE_UP1, 256);
                break;
            case ANIM_CYCLOPS_WAKE_UP1:
                ModelActor_SetAnim(obj, ANIM_CYCLOPS_WAKE_UP2, 256);
                break;
            case ANIM_CYCLOPS_WAKE_UP2:
                ModelActor_StartAnim(obj, ANIM_CYCLOPS_STAND, 128);
                obj->vars.cyclops.wakeState = 2;
                break;
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 1);
        obj->worldPos[1] = obj->floorY = gFloorY;
    } else if (obj->anim == ANIM_CYCLOPS_ASLEEP) {
        /* asleep */
        if (gAPressed != 0 && obj->vars.cyclops.range >= Obj_Distance(gPlayer, obj, 0, 1) &&
            Obj_FacingEachOther(gPlayer, obj, 0x5000)) {
            obj->vars.cyclops.wakeState = 1;
            Player_TakeControl(gPlayer);
            Audio_PlaySfxAt(SFX1_UNK_4, 1, 6000.0f, obj->worldPos, 0);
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
                ModelActor_SetAnim(obj, ANIM_CYCLOPS_STAND, 128);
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
                    Audio_SendCmd(AUDIO_CMD_STOP_SONG, 0);
                    Audio_SendCmd(AUDIO_CMD_PLAY_SONG, SONG_UNK_8);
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
                ModelActor_SetAnim(obj, ANIM_UNK_181, 256);
                gFloorY = obj->floorY;
                Obj_MoveAndLand(obj, 1);
                obj->worldPos[1] = obj->floorY = gFloorY;
                break;
        }
    }
    if (gFloorObject != NULL) {
        Cyclops_Footsteps(obj, SFX0_UNK_60);
    }
}

/* Knocked back (damageTaken -2/-1): slides along throwHeading (faster while the player plays
 * ANIM_HERCULES_CHARGE_ATTACK) for downTimer frames, then falls (ANIM_CYCLOPS_FALL, -3) and gets up
 * (ANIM_CYCLOPS_GET_UP, -4) with thuds; back to Cyclops_Update afterwards. */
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
        if (gPlayer->anim == ANIM_HERCULES_CHARGE_ATTACK) {
            extra = 500;
        }
        obj->vars.cyclops.downTimer--;
        ModelActor_SetAnim(obj, ANIM_CYCLOPS_KNOCKED_BACK, 256);
        ModelActor_AnimLoop(obj);
        obj->vel[0] = MulSin(extra + 1200, obj->vars.cyclops.throwHeading);
        obj->vel[2] = MulCos(extra + 1200, obj->vars.cyclops.throwHeading);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (obj->vars.cyclops.downTimer <= 0) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_FALL, 256);
            obj->vars.cyclops.damageTaken = -3;
        }
    } else if (obj->vars.cyclops.damageTaken == -3) {
        /* falling */
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0) {
            if (!(obj->animTime < 19.0f) && obj->animTime < 23.0f) {
                Audio_PlaySfxAt(SFX1_UNK_11, 1, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 2;
            }
            if (obj->cooldown == 0 && !(obj->animTime < 23.0f) && obj->animTime < 27.0f) {
                Audio_PlaySfxAt(SFX0_UNK_54, 0, 5000.0f, obj->worldPos, 0);
                obj->cooldown = 3;
            }
        }
        if (done == 1) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_GET_UP, 384);
            Audio_PlaySfxAt(SFX1_UNK_18, 1, 5000.0f, obj->worldPos, 0);
            obj->vars.cyclops.damageTaken = -4;
        }
    } else if (obj->vars.cyclops.damageTaken == -4) {
        /* getting up */
        done = ModelActor_AnimOnce(obj);
        if (obj->cooldown == 0) {
            if (!(obj->animTime < 26.0f) && obj->animTime < 30.0f) {
                Audio_PlaySfxAt(SFX0_UNK_55, 0, 4000.0f, obj->worldPos, 0);
                obj->cooldown = 2;
            } else if (!(obj->animTime < 31.0f) && obj->animTime < 38.0f) {
                Object *fx = CyclopsShockwave_Create(MSLOT_UNK_108);

                fx->worldPos[0] = obj->worldPos[0];
                fx->worldPos[1] = obj->worldPos[1];
                fx->worldPos[2] = obj->worldPos[2];
                Audio_PlaySfxAt(SFX0_UNK_54, 0, 4000.0f, obj->worldPos, 0);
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

/* Called when hit: ignores the hit during ANIM_CYCLOPS_BLOCK; unless hurt (Cyclops_Hurt), in
 * Actor_SpellHitUpdate or with spellHit set, blocks it (effect and sound) while the player's
 * viewAngle < 0xB00. Returns 1 when the hit is ignored (blocked). */
s32 Cyclops_TryBlock(Object *obj) {
    if (obj->vars.cyclops.flashStep == -1) {
        return 0;
    }
    if (obj->anim == ANIM_CYCLOPS_BLOCK) {
        return 1;
    }
    if (obj->update == Cyclops_Hurt || obj->update == Actor_SpellHitUpdate || obj->spellHit != 0) {
        return 0;
    }
    if (gPlayer->viewAngle < 0xB00) {
        obj->unk_28 = 0;
        obj->vars.cyclops.flashStep = 0;
        Spark_Create(obj->worldPos[0], gPlayer->height - 50.0f, obj->worldPos[2]);
        Audio_PlaySfxAt(guRandom() % 2 + SFX0_UNK_134, 0, 4000.0f, obj->worldPos, 0);
        return 1;
    }
    return 0;
}

/* Hits `other` when the attack frames of the current animation reach it. */
#define HIT_OTHER(dmg)                          \
    other->unk_28 = 0xAA;                       \
    other->vars.actor.flashStep = 40;           \
    if (Obj_TakeDamage(obj, other, dmg)) {      \
        other->unk_28 = 0;                      \
        obj->vars.cyclops.state = 0;            \
        obj->vars.cyclops.wanderTimers = 0;     \
        obj->vars.cyclops.wanderHeading = 0;    \
    } else {                                    \
        result |= 2;                            \
    }

/* Collision with `other` (called from tu_304C0 and other actor TUs): during attack animations hits
 * `other` (ANIM_CYCLOPS_DEATH fall 50, ANIM_CYCLOPS_ATTACK1 100, ANIM_CYCLOPS_ATTACK2 50, ANIM_CYCLOPS_GET_UP stomp 50 with a
 * screen shake, ANIM_CYCLOPS_BLOCK 45); pushes the two apart within the animation's box; while fighting
 * (gDialogVars.cyclopsState 2) and when `other` hits it with `damage`, blocks (Cyclops_TryBlock,
 * ANIM_CYCLOPS_BLOCK), dies (Cyclops_Defeated), is knocked back (Cyclops_KnockedDown, when its
 * damageTaken reaches knockdownDamage or with `knockDown`) or is hurt (Cyclops_Hurt). Returns bit 0
 * = took a hit, bit 1 = hit `other`. */
s32 Cyclops_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushArg, s32 knockDown, s32 arg8) {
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
    s32 pushOther = pushArg;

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
                case ANIM_CYCLOPS_DEATH:
                    if (!(obj->animTime < 26.0) && obj->animTime < 51.0 && gPlayerInvulnTimer == 0 &&
                        !Obj_InView(obj, other, 0x8000, 0) && Obj_Distance(other, obj, 0, 0) < 951) {
                        HIT_OTHER(50);
                    }
                    sizeX = 525;
                    sizeY = 300;
                    sizeZ = 525;
                    minDist = 525;
                    pushOther = FALSE;
                    break;
                case ANIM_CYCLOPS_ATTACK1:
                    if (!(obj->animTime < 5.0) && obj->animTime < 16.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x1000, 550)) {
                        HIT_OTHER(100);
                    }
                    sizeX = 300;
                    sizeY = 700;
                    sizeZ = 300;
                    minDist = 300;
                    pushOther = FALSE;
                    break;
                case ANIM_CYCLOPS_ATTACK2:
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
                case ANIM_CYCLOPS_ASLEEP:
                    sizeX = 450;
                    sizeY = 600;
                    sizeZ = 450;
                    minDist = 450;
                    break;
                case ANIM_CYCLOPS_GET_UP:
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
                case ANIM_CYCLOPS_BLOCK:
                    if (!(obj->animTime < 36.0) && obj->animTime < 44.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x8000, 550)) {
                        HIT_OTHER(45);
                    }
                    sizeX = 500;
                    sizeY = 700;
                    sizeZ = 500;
                    minDist = 500;
                    pushOther = FALSE;
                    break;
                case ANIM_CYCLOPS_HURT:
                case ANIM_CYCLOPS_FALL:
                case ANIM_CYCLOPS_WAKE_UP2:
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
        if (fabsf(dx) > sizeX) {
            if (damage == 0) {
                return result;
            }
            if (fabsf(dx) > range[0]) {
                return result;
            }
            push = FALSE;
        }
        dz = other->worldPos[2] - obj->worldPos[2];
        if (fabsf(dz) > sizeZ) {
            if (damage == 0) {
                return result;
            }
            if (fabsf(dz) > range[2]) {
                return result;
            }
            push = FALSE;
        }
        dy = other->worldPos[1] - obj->worldPos[1];
        if (fabsf(dy) > sizeY) {
            if (damage == 0) {
                return result;
            }
            if (fabsf(dy) > range[1]) {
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
    if (damage != 0 && hittable && gDialogVars.cyclopsState == 2 &&
        Obj_InHitArc(other, obj, arg8, 0x8000)) {
        if (Cyclops_TryBlock(obj)) {
            ModelActor_SetAnim(obj, ANIM_CYCLOPS_BLOCK, 256);
            obj->update = Cyclops_Update;
        } else {
            obj->unk_28 = 0xC4;
            obj->vars.cyclops.flashStep = arg5;
            obj->vars.cyclops.wanderTimers = obj->vars.cyclops.wanderHeading = 0;
            obj->vars.cyclops.state = (obj->vars.cyclops.state & 0xFFFF0000) | 3;
            if (!knockDown && Obj_TakeDamage(other, obj, damage)) {
                obj->unk_28 = 0;
                Cyclops_PlayHitSounds(obj);
                Cyclops_Defeated(obj);
                result |= 1;
            } else if (knockDown && Obj_TakeDamage(other, obj, damage)) {
                obj->unk_28 = 0;
                Cyclops_PlayHitSounds(obj);
                Cyclops_Defeated(obj);
                return result | 1;
            } else {
                if (obj->vars.cyclops.damageTaken >= obj->vars.cyclops.knockdownDamage || knockDown) {
                    /* knocked back along its heading, longer the closer the hit is to head-on or from behind */
                    if (other != NULL) {
                        angle = WrapAngleS16(other->rotY - obj->rotY);
                        d = 0x4000 - ABS(angle);
                        if (d < 0) {
                            d = -d;
                        }
                        d >>= 13;
                        obj->vars.cyclops.downTimer = d;
                    } else {
                        angle = WrapAngleS16(gPlayer->rotY - obj->rotY);
                        d = 0x4000 - ABS(angle);
                        if (d < 0) {
                            d = -d;
                        }
                        d >>= 13;
                        obj->vars.cyclops.downTimer = d;
                    }
                    obj->vars.cyclops.damageTaken = -1;
                    obj->vars.cyclops.throwHeading = obj->rotY;
                    Cyclops_KnockedDown(obj);
                } else if (obj->vars.cyclops.damageTaken >= 0) {
                    obj->vars.cyclops.damageTaken += damage;
                    Cyclops_Hurt(obj);
                }
                result |= 1;
            }
        }
    }
    return result;
}

/* Footsteps: plays `sfx` (-1: gFootstepSfx) at the two step frames of ANIM_CYCLOPS_RUN and ANIM_CYCLOPS_TURN
 * (SFX1_UNK_16 and SFX1_UNK_16 + 1 in bank 1 for ANIM_CYCLOPS_ASLEEP); ANIM_CYCLOPS_WALK sets no first step, so
 * it is silent. unk_D8 = step 2 played << 16 | step 1 played. */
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
        case ANIM_CYCLOPS_WALK:
            step2 = 15.0f;
            break;
        case ANIM_CYCLOPS_RUN:
            step1 = 11.0f;
            step2 = 26.0f;
            break;
        case ANIM_CYCLOPS_TURN:
            step1 = 14.0f;
            step2 = 29.0f;
            break;
        case ANIM_CYCLOPS_ASLEEP:
            bank = 1;
            fx = SFX1_UNK_16;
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
            do {
                first = 0;
                second = 1;
                Audio_PlaySfxAt(fx + (fx == SFX1_UNK_16), bank, 5000.0f, obj->worldPos, 0);
            } while (0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}
