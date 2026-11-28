#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/world/collision.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/gfx/model.h"
#include "src/game/actors/thief.h"
#include "src/game/gfx/effects.h"
#include "src/game/math/vecmath.h"

/* Thief (model slot 0x13, object type 0x19): wanders around its home, runs at the player and
 * either attacks or steals 5 dinars and runs off fading out. Fields in vars.thief (ThiefVars). */

extern s32 gAresWaveKills;

/* Creates a thief at (x, y, z). */
#ifdef NON_MATCHING
/* Scheduling of the first stores differs (as in Witch_Create). */
Object *Thief_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x13, x, y, z);

    obj->priority = 2;
    obj->alpha = 0xFF;
    obj->worldPos[0] = x;
    obj->worldPos[1] = y;
    obj->vars.thief.weight = 200;
    obj->vars.thief.homeX = x;
    obj->vars.thief.homeZ = z;
    obj->worldPos[2] = z;
    obj->vars.thief.wanderHeading = 0;
    obj->vars.thief.wanderTimers = 0;
    obj->vars.thief.spawnGroup = 0;
    obj->vars.thief.state = 0;
    obj->vars.thief.hold.w = 0;
    obj->vars.thief.cooldown.attack = 0;
    if (gCurrentArea == 0x2D) {
        obj->vars.thief.fadeDist = 20000;
    } else {
        obj->vars.thief.fadeDist = 2000;
    }
    obj->vars.thief.sector = -1;
    obj->vars.thief.dropItem = -1;
    obj->floorY = y;
    obj->unk_28 = 0;
    obj->vars.thief.attackSlots = 0;
    obj->update = Thief_Update;
    obj->renderState = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x19;
    obj->health = obj->maxHealth = 1;
    obj->attachMtx = &gHercGrabRootMtx;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->radius = 200.0f;
    obj->height = 300.0f;
    obj->shadowSize = 120.0f;
    ModelActor_RestartAnim(obj, 0x105, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/actors/thief", Thief_Create);
#endif

/* Defeated: once the animation ends counts it in gSpawnGroupKills[spawnGroup - 1] and fades
 * out; then destroys itself (and counts it in gAresWaveKills in area 0x2D). */
void Thief_Defeated(Object *obj) {
    if (ModelActor_AnimOnce(obj) == 1) {
        if (obj->vars.thief.spawnGroup > 0) {
            gSpawnGroupKills[obj->vars.thief.spawnGroup - 1]++;
            obj->vars.thief.spawnGroup = 0;
        }
        obj->priority = 8;
        obj->alpha -= 6;
    }
    if (obj->alpha <= 0) {
        obj->alpha = 0;
        Obj_DropItem(obj);
        obj->destroy(obj);
        if (gCurrentArea == 0x2D) {
            gAresWaveKills++;
        }
    }
}

/* Wanders around (homeX, homeZ) within `radius`, with random turns; turns back home when
 * it leaves its sector. Faces the player instead while within fadeDist of them. */
void Thief_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 facing;
    s32 state;
    f32 dx;
    f32 dz;
    s32 dist;

    Obj_ReleaseAttackSlot(obj);
    hi48 = (u32)obj->vars.thief.wanderHeading >> 16;
    facing = obj->vars.thief.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.thief.wanderTimers >> 16;
    turnTimer = obj->vars.thief.wanderTimers & 0xFFFF;
    state = obj->vars.thief.state & 0xFFFF;

    if (obj->dist <= obj->vars.thief.fadeDist && gPlayer->vars.player.stickSpeed > 30) {
        facing = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 8);
        ModelActor_SetAnim(obj, 0x112, 0x100);
        obj->vars.thief.wanderHeading = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (state == 4) {
            ModelActor_SetAnim(obj, 0x104, 0x11E);
        } else {
            ModelActor_SetAnim(obj, obj->anim, 0x100);
        }
        if (obj->anim == 0x104) {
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
            if (obj->vars.thief.sector >= 0) {
                obj->vel[0] = MulSin(110, obj->rotY) * 2;
                obj->vel[2] = MulCos(110, obj->rotY) * 2;
                Obj_ApplyVelocity(obj);
                if (ObjectisInSector(obj, obj->vars.thief.sector) ||
                    PointInCone(obj->worldPos[0], obj->worldPos[2], (facing + 0x8000) & 0xFFFF, homeX, homeZ, 0x4000)) {
                    goto moved;
                }
                turnTimer = RandRange(100, 210);
                facing = atan2s(dx, dz) & 0xFFFF;
                obj->rotY = AngleApproach((facing + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
                Obj_RestorePos(obj);
            }
            obj->vel[0] = MulSin(110, obj->rotY) * 2;
            obj->vel[2] = MulCos(110, obj->rotY) * 2;
            Obj_ApplyVelocity(obj);
        moved:
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                Obj_TurnToward(obj, gPlayer, 4);
                ModelActor_SetAnim(obj, 0x105, 0x100);
            }
        }
    } else if (state == 3) {
        if (obj->anim == 0x107) {
            ModelActor_SetAnim(obj, 0x104, 0x11E);
            facing = (obj->rotY + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_SetAnim(obj, 0x105, 0x100);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, 0x104, 0x11E);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, 0x104, 0x11E);
            } else {
                ModelActor_SetAnim(obj, 0x105, 0x100);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->anim == 0x105) {
        obj->vars.thief.state &= 0xFFFF0000;
    }
    obj->vars.thief.wanderHeading = (hi48 << 16) | facing;
    obj->vars.thief.wanderTimers = (walkTimer << 16) | turnTimer;
}

/* Approaches the player at distance `dist`: runs at them (0x107) when there is a free path,
 * now and then lunging (0x108); close by either attacks (0x106) or, outside area 0x2D, one
 * time in seven tries to steal (0x114). Faces them while they are busy (viewAngle >= 0xA80). */
#ifdef NON_MATCHING
/* anim = 0x107 lands in the delay slot of the Obj_TakeAttackSlot call instead of the branch after it. */
void Thief_Approach(Object *obj, s32 dist) {
    s32 walkTimer;
    s32 turnTimer;
    s32 hi48;
    s32 lo48;
    s32 speed = 0;
    s32 anim;
    s32 lunge;
    s32 angle;

    hi48 = (u32)obj->vars.thief.wanderHeading >> 16;
    lo48 = obj->vars.thief.wanderHeading & 0xFFFF;
    walkTimer = (u32)obj->vars.thief.wanderTimers >> 16;
    turnTimer = obj->vars.thief.wanderTimers & 0xFFFF;

    if (dist > 800) {
        anim = 0x107;
        if (Obj_TakeAttackSlot(obj)) {
            speed = 0x100;
            angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
            obj->vel[0] = MulSin(800, obj->rotY);
            obj->vel[2] = MulCos(800, obj->rotY);
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                Obj_RestorePosKeepY(obj);
                Obj_TurnToward(obj, gPlayer, 4);
                anim = 0x105;
            }
        } else {
            anim = 0x105;
            if (gPlayer->viewAngle >= 0xA80) {
                if (obj->vars.thief.cooldown.attack == 0) {
                    obj->vars.thief.cooldown.attack = RandRange(7, 15);
                }
                anim = 0x112;
                speed = 0x100;
                angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
                obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
            } else {
                speed = 0x100;
            }
        }
    } else if (dist > 230) {
        if (gPlayer->viewAngle < 0xA80) {
            if (Obj_TakeAttackSlot(obj)) {
                if (RandRange(0, 36) != 0) {
                    anim = 0x107;
                    speed = 0x100;
                    angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
                    obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 3);
                } else {
                    anim = 0x108;
                    speed = 0x100;
                    lunge = TRUE;
                }
                obj->vel[0] = MulSin(800, obj->rotY);
                obj->vel[2] = MulCos(800, obj->rotY);
                Obj_ApplyVelocity(obj);
                if (Obj_InSectorKind(obj, 4)) {
                    Obj_RestorePosKeepY(obj);
                    Obj_TurnToward(obj, gPlayer, 4);
                    anim = 0x105;
                    speed = 0x100;
                    lunge = FALSE;
                }
            } else {
                anim = 0x105;
                speed = 0x100;
            }
        } else {
            anim = 0x112;
            speed = 0x100;
            angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
            obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
        }
    } else if (gPlayer->viewAngle < 0xA80) {
        if (obj->vars.thief.cooldown.attack == 0) {
            if (gCurrentArea == 0x2D || RandRange(0, 6) != 0) {
                anim = 0x106;
                speed = 0x180;
            } else {
                anim = 0x114;
                speed = 0x180;
                Audio_PlaySfxAt(guRandom() % 4, 1, 4000.0f, obj->worldPos, 0);
            }
        }
    } else {
        if (obj->vars.thief.cooldown.attack == 0) {
            obj->vars.thief.cooldown.attack = RandRange(7, 15);
        }
        anim = 0x112;
        speed = 0x100;
        angle = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((angle + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 15);
    }
    if (speed != 0) {
        if (lunge) {
            ModelActor_StartAnim(obj, anim, speed);
        } else {
            ModelActor_SetAnim(obj, anim, speed);
        }
    }
    obj->vars.thief.wanderHeading = (hi48 << 16) | lo48;
    obj->vars.thief.wanderTimers = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/actors/thief", Thief_Approach);
#endif

/* Plays the player's hurt cry, by player character type (1-2 and 3-4). */
void Thief_PlayHitSounds(Object *obj) {
    switch (gPlayer->vid) {
        case 1:
        case 2:
            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
            break;
        case 3:
        case 4:
            Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->worldPos, 0);
            break;
    }
}

/* Hurt: hurt animation 0x10B, cry and hit effect; back to Thief_Update when it ends. */
void Thief_Hurt(Object *obj) {
    s32 done;

    if (obj->update != Thief_Hurt) {
        ModelActor_SetAnim(obj, 0x10B, 0x100);
        Thief_PlayHitSounds(obj);
        obj->update = Thief_Hurt;
        ParticleGen_Create(6, obj->worldPos, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(gPlayer->height - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    obj->vars.thief.downTimer = 0;
    if (done == 1) {
        obj->vars.thief.wanderTimers = obj->vars.thief.wanderHeading = 0;
        obj->vars.thief.state = (obj->vars.thief.state & 0xFFFF0000) | 3;
        ModelActor_RestartAnim(obj, 0x105, 0x100);
        obj->update = Thief_Update;
    }
}

/* Knocked down (damageTaken: -1 backwards, -2 forwards): slides along throwHeading for
 * downTimer frames, falls (-3), gets up (-4) or dies, then lies dazed for 70 frames (-5) unless
 * skipDaze is set. */
void Thief_KnockedDown(Object *obj) {
    s32 extra = 0;

    if (obj->update != Thief_KnockedDown) {
        obj->update = Thief_KnockedDown;
        Thief_PlayHitSounds(obj);
    }
    Obj_SavePos(obj);
    Obj_ReleaseAttackSlot(obj);
    if (obj->vars.thief.damageTaken == -1 || obj->vars.thief.damageTaken == -2) {
        if (gPlayer->anim == 0x14F) {
            extra = 500;
        }
        obj->vars.thief.downTimer--;
        if (obj->vars.thief.damageTaken == -2) {
            ModelActor_SetAnim(obj, 0x10D, 0x100);
        } else {
            ModelActor_SetAnim(obj, 0x10A, 0x100);
        }
        ModelActor_AnimLoop(obj);
        obj->vel[0] = MulSin(extra + 1200, obj->vars.thief.throwHeading);
        obj->vel[2] = MulCos(extra + 1200, obj->vars.thief.throwHeading);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
        gFloorY = obj->floorY;
        Obj_MoveAndLand(obj, 0);
        obj->worldPos[1] = obj->floorY = gFloorY;
        Actor_FloorHazard(obj);
        if (obj->vars.thief.downTimer <= 0) {
            if (obj->vars.thief.damageTaken == -2 ? !Obj_CanMoveBack(obj) : Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, 0x10F, 0x180);
            } else {
                ModelActor_SetAnim(obj, 0x10E, 0x180);
            }
            obj->vars.thief.damageTaken = -3;
            obj->shadowSize = 0.0f;
        }
    } else if (obj->vars.thief.damageTaken == -3) {
        if (ModelActor_AnimOnce(obj) == 1) {
            if (obj->health <= 0) {
                obj->update = Thief_Defeated;
                Thief_Defeated(obj);
                return;
            }
            obj->vars.thief.damageTaken = -4;
            if (obj->anim == 0x10E) {
                ModelActor_SetAnim(obj, 0x110, 0x100);
            } else {
                ModelActor_SetAnim(obj, 0x111, 0x100);
            }
        }
    } else if (obj->vars.thief.damageTaken == -4) {
        if (ModelActor_AnimOnce(obj) == 1) {
            obj->shadowSize = 120.0f;
            if (obj->vars.thief.skipDaze != 0) {
                obj->vars.thief.downTimer = 0;
                obj->vars.thief.damageTaken = 0;
                ModelActor_RestartAnim(obj, 0x105, 0x100);
                obj->update = Thief_Update;
            } else {
                obj->vars.thief.damageTaken = -5;
                obj->vars.thief.downTimer = 70;
                DazeFx_Spawn(obj);
            }
        }
    } else if (obj->vars.thief.damageTaken == -5) {
        obj->vars.thief.downTimer--;
        ModelActor_SetAnim(obj, 0x10C, 0x100);
        ModelActor_AnimLoop(obj);
        if (obj->vars.thief.downTimer == 0) {
            obj->vars.thief.damageTaken = 0;
        }
    } else {
        ModelActor_RestartAnim(obj, 0x105, 0x100);
        obj->update = Thief_Update;
    }
}

/* Player out of reach: turns towards the player (state 2 for 40 frames, then 1); from other
 * states goes back to wandering (state 4, Thief_Wander). */
void Thief_TurnToPlayer(Object *obj) {
    s32 toPlayer;
    s32 turnTimer;
    s32 state;
    s32 stateTimer;
    s32 hi7C;
    s32 hi44;
    s32 heading;

    Obj_ReleaseAttackSlot(obj);
    toPlayer = obj->vars.thief.toPlayer & 0xFFFF;
    turnTimer = obj->vars.thief.wanderTimers & 0xFFFF;
    state = obj->vars.thief.state & 0xFFFF;
    stateTimer = (u32)obj->vars.thief.state >> 16;
    hi7C = (u32)obj->vars.thief.toPlayer >> 16;
    hi44 = (u32)obj->vars.thief.wanderTimers >> 16;
    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else {
        if (state != 2) {
            obj->vars.thief.state = state = 4;
            Thief_Wander(obj, obj->vars.thief.wanderRadius, obj->vars.thief.homeX, obj->vars.thief.homeZ);
            return;
        }
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->vars.thief.state = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->rotY & 0xFFFF;
        turnTimer--;
        if (toPlayer + 0x2000 >= heading && heading >= toPlayer - 0x2000) {
            turnTimer = 0;
        } else {
            obj->rotY = AngleApproach(toPlayer, heading, 15);
            ModelActor_SetAnim(obj, 0x112, 0x100);
        }
    } else {
        toPlayer = atan2s(obj->worldPos[0] - gPlayer->worldPos[0], obj->worldPos[2] - gPlayer->worldPos[2]) & 0xFFFF;
        obj->rotY = AngleApproach((toPlayer + 0x8000) & 0xFFFF, obj->rotY & 0xFFFF, 8);
        ModelActor_SetAnim(obj, 0x112, 0x100);
    }
    obj->vars.thief.toPlayer = (hi7C << 16) | toPlayer;
    obj->vars.thief.wanderTimers = (hi44 << 16) | turnTimer;
}

/* Main state: falls when killed (Thief_Defeated); finishes the lunge (0x108), attack (0x106,
 * swing sound) and steal (0x114) animations; a steal that reaches an unprotected player takes
 * 5 dinars and shows "5 Dinars stolen!", then the thief runs off (0x113) fading out and
 * destroys itself. Otherwise wanders beyond fadeDist, approaches the player when facing them
 * (Thief_Approach) or turns to them (Thief_TurnToPlayer). */
void Thief_Update(Object *obj) {
    s32 dist;

    if (obj->health <= 0) {
        Obj_ReleaseAttackSlot(obj);
        if (Obj_InView(obj, gPlayer, 0x8000, 0) ? !Obj_CanMoveBack(obj) : Obj_CanMoveForward(obj)) {
            ModelActor_SetAnim(obj, 0x10F, 0x180);
        } else {
            ModelActor_SetAnim(obj, 0x10E, 0x180);
        }
        obj->shadowSize = 0.0f;
        obj->update = Thief_Defeated;
        Thief_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->vars.thief.downTimer = 0;
    obj->spellHit = 0;
    if (obj->vars.thief.damageTaken <= 0 || (obj->vars.thief.damageTaken -= 2) < 0) {
        obj->vars.thief.damageTaken = 0;
    }
    if (!ModelActor_AnimLoop(obj)) {
        switch (obj->anim) {
            case 0x108:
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
                return;
            case 0x106:
                if (obj->cooldown == 0 && obj->animTime > 18.0f && obj->animTime <= 21.0f) {
                    Audio_PlaySfxAt(0x33, 0, 4000.0f, obj->worldPos, 0);
                    obj->cooldown = 2;
                }
                return;
            case 0x109:
            case 0x114:
                return;
        }
    } else {
        switch (obj->anim) {
            case 0x108:
            case 0x106:
                if (gPlayer->health <= 0) {
                    ModelActor_SetAnim(obj, 0x109, 0xA0);
                    return;
                }
                obj->vars.thief.cooldown.attack = 15;
                ModelActor_SetAnim(obj, 0x105, 0x100);
                break;
            case 0x114:
                if (!Obj_CanHit(obj, gPlayer, 0x2000, 230)) {
                    break;
                }
                /* Steals unless the player is protected (knockedDown: Hercules', else Iolaus' word, which is Serena's too). */
                if (gPlayer->vid == 1 || gPlayer->vid == 2) {
                    if (gPlayer->vars.hercules.knockedDown == 0) {
                        goto steal;
                    }
                } else if (gPlayer->vars.iolaus.knockedDown == 0) {
                steal:
                    Obj_ReleaseAttackSlot(obj);
                    obj->rotY &= 0x8000;
                    ModelActor_SetAnim(obj, 0x113, 0x100);
                    obj->vars.thief.cooldown.fade = 0x80;
                    gItems[1].count -= 5;
                    gDinarEffect->vars.dinar.sfx = 0x85;
                    gDinarEffect->vars.dinar.coinsLeft += 5;
                    gDinarEffect->worldPos[0] = gPlayer->worldPos[0];
                    gDinarEffect->worldPos[1] = gPlayer->worldPos[1];
                    gMessageTimer = 45;
                    gDinarEffect->worldPos[2] = gPlayer->worldPos[2];
                    __builtin_memcpy(gMessageText, "5 Dinars stolen!", 17);
                    gMessageColor[0] = 0xFF;
                    gMessageColor[1] = 0x30;
                    gMessageColor[2] = 0x30;
                    if (gItems[1].count < 0) {
                        gItems[1].count = 0;
                    }
                }
                break;
        }
    }

    if (obj->vars.thief.cooldown.attack != 0) {
        obj->vars.thief.cooldown.attack--;
    }
    if (gPlayer->health <= 0 && obj->vars.thief.fadeDist + 100 > Obj_Distance(obj, gPlayer, 1, 1)) {
        dist = obj->vars.thief.fadeDist + 100;
    } else {
        dist = Obj_Distance(obj, gPlayer, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, obj->vars.thief.fadeDist)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    if (obj->anim == 0x113) {
        if (--obj->vars.thief.cooldown.fade < 0) {
            obj->vars.thief.cooldown.fade = 0;
        }
        obj->alpha = obj->vars.thief.cooldown.fade;
        obj->vel[0] = MulSin(800, obj->rotY);
        obj->vel[2] = MulCos(800, obj->rotY);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_RestorePosKeepY(obj);
        }
        if (obj->alpha == 0) {
            if (obj->vars.thief.spawnGroup > 0) {
                gSpawnGroupKills[obj->vars.thief.spawnGroup - 1]++;
                obj->vars.thief.spawnGroup = 0;
            }
            obj->destroy(obj);
            return;
        }
    } else {
        if (dist > obj->vars.thief.fadeDist && obj->alerted == 0) {
            obj->vars.thief.cooldown.attack = 0;
            Thief_Wander(obj, obj->vars.thief.wanderRadius, obj->vars.thief.homeX, obj->vars.thief.homeZ);
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 1);
        } else {
            if (obj->alerted != 0 || Obj_InView(obj, gPlayer, 0x5000, 1)) {
                if (obj->vars.thief.engaged == 0) {
                    obj->vars.thief.engaged = 1;
                    Audio_PlaySfxAt(guRandom() % 4, 1, 4000.0f, obj->worldPos, 0);
                }
                obj->vars.thief.wanderTimers = obj->vars.thief.wanderHeading = 0;
                obj->vars.thief.state = (obj->vars.thief.state & 0xFFFF0000) | 3;
                Thief_Approach(obj, dist);
            } else {
                obj->vars.thief.cooldown.attack = 0;
                Thief_TurnToPlayer(obj);
            }
            gFloorY = obj->floorY;
            Obj_MoveAndLand(obj, 0);
        }
        obj->worldPos[1] = obj->floorY = gFloorY;
        if (gWallObject != NULL) {
            obj->vars.thief.wanderTimers &= 0xFFFF0000;
        }
        Actor_FloorHazard(obj);
    }
    Obj_BumpActors(obj, 150, 300, 150, 150, 0);
    if (gFloorObject != NULL) {
        Thief_Footsteps(obj, gFloorObject->unk_D8);
    } else {
        Thief_Footsteps(obj, gFootstepSfx);
    }
}

/* Collision with `other` (NULL: the player): during the lunge (0x108) and attack (0x106) hits
 * `other`; pushes the two apart when within range (not while knocked down); when `damage` is
 * non-zero and `other` hits it: dies (Thief_Defeated), is knocked down (Thief_KnockedDown) once the
 * damage taken reaches knockdownDamage, or is hurt (Thief_Hurt). Returns bit 0 = took a hit,
 * bit 1 = hit `other`. */
#ifdef NON_MATCHING
/* Register allocation differs (the ROM keeps canHit and pushOther on the stack), as in
 * Witch_Contact. */
s32 Thief_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7, s32 arg8) {
    s32 canHit = TRUE;
    s32 push = TRUE;
    s32 result = 0;
    s32 shielded = FALSE;
    s32 blocked = FALSE;
    Object *target;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    f32 d;
    s32 dist;
    s32 angle;

    if ((obj->vars.thief.hold.w & 0xFFFF) > 0 || obj->health <= 0) {
        return 0;
    }
    if (other != NULL) {
        switch (other->vid) {
            case 1:
            case 2:
                if (other->vars.hercules.guarding != 0 || gDialogActive != 0) {
                    shielded = TRUE;
                }
                break;
            case 3:
            case 4:
                if (other->vars.player.busy != 0 || gDialogActive != 0) {
                    shielded = TRUE;
                }
                break;
            case 5:
                if (gDialogActive != 0) {
                    shielded = TRUE;
                }
                break;
        }
        target = other;
        if (obj->update != Actor_SpellHitUpdate) {
            switch (obj->anim) {
                case 0x108:
                    if (!(obj->animTime < 17.0) && obj->animTime < 23.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x3900, 460)) {
                        if ((obj->cooldown == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 4;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                          (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if (!Obj_TakeDamage(obj, other, 30)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->vars.thief.state = 0;
                            obj->vars.thief.wanderTimers = 0;
                            obj->vars.thief.wanderHeading = 0;
                        }
                    }
                    break;
                case 0x106:
                    if (!(obj->animTime < 23.0) && obj->animTime < 32.0 && gPlayerInvulnTimer == 0 &&
                        Obj_CanHit(obj, other, 0x7000, 230)) {
                        if ((obj->cooldown == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->worldPos, 0);
                            obj->cooldown = 4;
                            ParticleGen_Create(6, other->worldPos, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->height - 50.0f), 300, 150, -1300,
                                          (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->vars.actor.flashStep = 40;
                        if (!Obj_TakeDamage(obj, other, 20)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->vars.thief.state = 0;
                            obj->vars.thief.wanderTimers = 0;
                            obj->vars.thief.wanderHeading = 0;
                        }
                    }
                    break;
                case 0x10A:
                case 0x10D:
                case 0x10E:
                case 0x10F:
                case 0x110:
                case 0x111:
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
    } else {
        target = gPlayer;
    }

    if (obj->update == Thief_KnockedDown && obj->vars.thief.damageTaken != -5) {
        canHit = FALSE;
    }
    if (damage != 0 && canHit && Obj_InHitArc(other, obj, arg8, 0x8000)) {
        obj->unk_28 = 0xC4;
        obj->vars.thief.flashStep = arg5;
        obj->vars.thief.wanderTimers = obj->vars.thief.wanderHeading = 0;
        obj->vars.thief.state = (obj->vars.thief.state & 0xFFFF0000) | 3;
        if (!blocked) {
            if (Obj_TakeDamage(other, obj, damage)) {
                Obj_ReleaseAttackSlot(obj);
                obj->unk_28 = 0;
                obj->update = Thief_Defeated;
                if (Obj_InView(obj, target, 0x8000, 0) ? !Obj_CanMoveBack(obj) : Obj_CanMoveForward(obj)) {
                    ModelActor_SetAnim(obj, 0x10F, 0x180);
                } else {
                    ModelActor_SetAnim(obj, 0x10E, 0x180);
                }
                obj->shadowSize = 0.0f;
                Thief_PlayHitSounds(obj);
                Thief_Defeated(obj);
                result |= 1;
                return result;
            }
        } else {
            Obj_TakeDamage(other, obj, damage);
        }
        if (obj->vars.thief.damageTaken >= obj->vars.thief.knockdownDamage || blocked) {
            angle = WrapAngleS16(target->rotY - obj->rotY);
            angle = ABS(angle);
            angle = 0x4000 - angle;
            obj->vars.thief.downTimer = ABS(angle) >> 11;
            if (Obj_InView(obj, target, 0x8000, 0)) {
                obj->vars.thief.damageTaken = -2;
                obj->vars.thief.throwHeading = (obj->rotY + 0x8000) & 0xFFFF;
            } else {
                obj->vars.thief.damageTaken = -1;
                obj->vars.thief.throwHeading = obj->rotY;
            }
            obj->vars.thief.skipDaze = 0;
            Thief_KnockedDown(obj);
        } else if (obj->vars.thief.damageTaken == -5 || obj->vars.thief.damageTaken >= 0) {
            obj->vars.thief.damageTaken += damage;
            Thief_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/actors/thief", Thief_Contact);
#endif

/* Footsteps: plays `sfx` (-1: gFootstepSfx) and `sfx + 1` at the two step frames of the walk
 * (0x104), run (0x107, 0x113) and turn (0x112) animations; unk_D8 = step 2 played << 16 |
 * step 1 played. */
void Thief_Footsteps(Object *obj, s32 sfx) {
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
        case 0x104:
            step1 = 12.0f;
            step2 = 27.0f;
            break;
        case 0x107:
        case 0x113:
            step1 = 1.0f;
            step2 = 13.0f;
            break;
        case 0x112:
            step1 = 2.0f;
            step2 = 14.0f;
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
