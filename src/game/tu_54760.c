#include "common.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/main.h"
#include "src/game/renderstate.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_54760.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"

/* Leaping enemy (model slot 0x23, 0x24 or 0x25, object type 0xF): wanders around its home,
 * runs at the player and attacks with a leap (0x119). Packed state words: unk_44 = walk timer
 * << 16 | turn timer, unk_48 low half = wander direction / direction to the player, unk_74 =
 * state timer << 16 | state. unk_58 is the number of extra knock-back animations to play. */

extern s32 D_800BDD5C[];

/* Creates the enemy with model `model` at (x, y, z). */
#ifdef NON_MATCHING
/* Scheduling of the first stores differs (as in Witch_Create). */
Object *func_80053B60(s32 x, s32 y, s32 z, s32 model) {
    Object *obj = ModelActor_Create(model, x, y, z);

    obj->priority = 2;
    obj->unk_FC[0] = x;
    obj->unk_18 = 0xFF;
    obj->unk_2C = 200;
    obj->unk_84 = -1;
    obj->unk_170 = func_80054D70;
    obj->unk_6C = x;
    obj->unk_FC[1] = y;
    obj->unk_70 = z;
    obj->unk_FC[2] = z;
    obj->unk_48 = 0;
    obj->unk_44 = 0;
    obj->unk_34 = 0;
    obj->unk_74 = 0;
    obj->unk_4C.w = 0;
    obj->unk_138 = y;
    obj->unk_58 = 0;
    obj->unk_90 = 0;
    obj->unk_28 = 0;
    if (model == 0x24) {
        obj->unk_14 = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    } else {
        obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    }
    obj->unk_B4 = obj->unk_B8 = 1;
    obj->type = 0xF;
    obj->update = ModelActor_Draw;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    ModelActor_SetAnim(obj, 0x118, 0x100);
    obj->unk_128 = 200.0f;
    obj->unk_12C = 150.0f;
    obj->unk_130 = 200.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/tu_54760", func_80053B60);
#endif

/* Defeated: death animation 0x11B and cry, thrown backwards (falling) between animation times
 * 7 and 21; when the animation ends counts it in D_800BDD5C[unk_34], then (after unk_58 more
 * runs) fades out and destroys itself. */
void func_80053CEC(Object *obj) {
    s32 done;

    if (obj->unk_170 != func_80053CEC) {
        func_8003FD98(obj, 0x11B, 0x100);
        obj->unk_170 = func_80053CEC;
        Audio_PlaySfxAt(0x76, 1, 4000.0f, obj->unk_FC, 0);
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->unk_58 != 0) {
        obj->unk_58--;
    }
    if (!(obj->unk_124 < 7.0f) && obj->unk_124 < 21.0f) {
        obj->vel[0] = func_8001C724(1200, (obj->unk_8 + 0x8000) & 0xFFFF);
        obj->vel[2] = func_8001C6E4(1200, (obj->unk_8 + 0x8000) & 0xFFFF);
        obj->unk_FC[0] += obj->vel[0] * D_800A9528 / 100.0f;
        obj->vel[1] -= gDeltaTime * 11500.0f;
        obj->unk_FC[1] += obj->vel[1] * gDeltaTime;
        obj->unk_FC[2] += obj->vel[2] * D_800A9528 / 100.0f;
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
        obj->unk_138 = gFloorY;
        Obj_BumpActors(obj, 100, 50, 100, 100, 0);
    }
    if (done == 1) {
        if (obj->unk_34 > 0) {
            D_800BDD5C[obj->unk_34]++;
            obj->unk_34 = 0;
        }
        if (obj->unk_58 == 0) {
            obj->priority = 8;
            obj->unk_18 -= 6;
        }
    }
    if (obj->unk_18 <= 0) {
        obj->unk_18 = 1;
        Obj_DropItem(obj);
        obj->destroy(obj);
    }
}

/* Wanders around (homeX, homeZ) within `radius` with random turns, using one of the three walk
 * animations (0x117, 0x120, 0x121); faces the player instead while within 2400 (1600 for model
 * 0x24) of them. */
void func_80053F14(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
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
    hi48 = (u32)obj->unk_48 >> 16;
    facing = obj->unk_48 & 0xFFFF;
    walkTimer = (u32)obj->unk_44 >> 16;
    turnTimer = obj->unk_44 & 0xFFFF;
    state = obj->unk_74 & 0xFFFF;
    range = 2400;
    if (obj->unk_10 == 0x24) {
        range = 1600;
    }

    if (obj->unk_B0 <= range && D_800BD2D0->unk_44 > 30) {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 4);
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
        obj->unk_48 = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (obj->unk_A4 == 0x117 || obj->unk_A4 == 0x121 || obj->unk_A4 == 0x120) {
            dx = obj->unk_FC[0] - homeX;
            dz = obj->unk_FC[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 15);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                facing = atan2s(dx, dz) & 0xFFFF;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 10);
            } else {
                turnTimer = RandRange(70, 190);
                facing = (obj->unk_8 + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 15);
            }
            obj->vel[0] = func_8001C724(180, obj->unk_8) * 2;
            obj->vel[2] = func_8001C6E4(180, obj->unk_8) * 2;
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
                Obj_TurnToward(obj, D_800BD2D0, 4);
                ModelActor_SetAnim(obj, 0x118, 0x100);
            }
        }
    } else if (state == 3) {
        if (obj->unk_A4 == 0x11A) {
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
            facing = (obj->unk_8 + 0x8000) & 0xFFFF;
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
    if (state == 3 && obj->unk_A4 == 0x118) {
        obj->unk_74 &= 0xFFFF0000;
    }
    obj->unk_48 = (hi48 << 16) | facing;
    obj->unk_44 = (walkTimer << 16) | turnTimer;
}

/* Fights the player at distance `dist`: beyond 500 runs at them (0x11A) when there is a free
 * path; within 500 leaps at them (0x119, upward speed 1900, cry) unless blocked. Faces them
 * while they are busy (unk_C4 >= 0xA80). */
#ifdef NON_MATCHING
/* anim = 0x11A lands in the delay slot of the Obj_TakeAttackSlot call instead of the branch after it,
 * and the 4000.0f argument of the leap cry is loaded earlier. */
void func_800544E0(Object *obj, s32 dist) {
    s32 hi48;
    s32 lo48;
    s32 walkTimer;
    s32 turnTimer;
    s32 speed = 0;
    s32 anim;
    s32 leap;
    s32 angle;

    hi48 = (u32)obj->unk_48 >> 16;
    lo48 = obj->unk_48 & 0xFFFF;
    walkTimer = (u32)obj->unk_44 >> 16;
    turnTimer = obj->unk_44 & 0xFFFF;

    if (dist > 500) {
        anim = 0x11A;
        if (Obj_TakeAttackSlot(obj)) {
            speed = 0x180;
            angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
            obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 3);
            obj->vel[0] = func_8001C724(1200, obj->unk_8);
            obj->vel[2] = func_8001C6E4(1200, obj->unk_8);
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
                Obj_TurnToward(obj, D_800BD2D0, 4);
                anim = 0x118;
                speed = 0x100;
            }
        } else {
            anim = 0x118;
            if (D_800BD2D0->unk_C4 >= 0xA80) {
                anim = 0x117;
                speed = 0x8C;
                angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
                obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 10);
            } else {
                speed = 0x100;
            }
        }
    } else if (D_800BD2D0->unk_C4 < 0xA80) {
        Obj_SavePos(obj);
        obj->vel[0] = func_8001C724(1200, obj->unk_8);
        obj->vel[2] = func_8001C6E4(1200, obj->unk_8);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            Obj_TurnToward(obj, D_800BD2D0, 4);
            anim = 0x118;
            speed = 0x100;
        } else {
            anim = 0x119;
            Audio_PlaySfxAt(guRandom() % 2 + 0x74, 1, 4000.0f, obj->unk_FC, 0);
            speed = 0x100;
            leap = TRUE;
            obj->vel[1] = 1900.0f;
        }
        func_8000B75C(obj);
    } else {
        anim = 0x117;
        speed = 0x8C;
        angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 10);
    }
    if (speed != 0) {
        if (leap) {
            func_8003FD98(obj, anim, speed);
        } else {
            ModelActor_SetAnim(obj, anim, speed);
        }
    }
    obj->unk_48 = (hi48 << 16) | lo48;
    obj->unk_44 = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/tu_54760", func_800544E0);
#endif

/* Hurt cry (0x76) and the player's impact sound, by player character type (3-4 and 1-2). */
void func_800547BC(Object *obj) {
    s32 type;

    Audio_PlaySfxAt(0x76, 1, 4000.0f, obj->unk_FC, 0);
    type = D_800BD2D0->unk_10;
    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->unk_FC, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
    }
}

/* Hurt: cry and hit effect; while knocked back (0x11D) is thrown backwards between animation
 * times 7 and 21 and lands (Actor_PlayFootstep) at 19..24; then recovers (0x11E) and returns to
 * func_80054D70. */
void func_80054890(Object *obj) {
    s32 done;

    Obj_SavePos(obj);
    Obj_ReleaseAttackSlot(obj);
    if (obj->unk_170 != func_80054890) {
        func_800547BC(obj);
        obj->unk_170 = func_80054890;
        ParticleGen_Create(6, (s32)obj->unk_FC, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->unk_A4 == 0x11D) {
        if (!(obj->unk_124 < 7.0f) && obj->unk_124 < 21.0f) {
            obj->vel[0] = func_8001C724(1600, (obj->unk_8 + 0x8000) & 0xFFFF);
            obj->vel[2] = func_8001C6E4(1600, (obj->unk_8 + 0x8000) & 0xFFFF);
            obj->unk_FC[0] += obj->vel[0] * D_800A9528 / 100.0f;
            obj->vel[1] -= gDeltaTime * 11500.0f;
            obj->unk_FC[1] += obj->vel[1] * gDeltaTime;
            obj->unk_FC[2] += obj->vel[2] * D_800A9528 / 100.0f;
            gFloorY = obj->unk_138;
            Obj_MoveAndLand(obj, 0);
            obj->unk_138 = gFloorY;
            Actor_FloorHazard(obj);
            Obj_BumpActors(obj, 100, 50, 100, 100, 0);
        }
        if (obj->unk_DC == 0 && !(obj->unk_124 < 19.0f) && obj->unk_124 < 24.0f) {
            Actor_PlayFootstep(obj, -1);
            obj->unk_DC = 5;
        }
    }
    if (done == 1) {
        if (obj->unk_58 != 0) {
            obj->unk_58--;
        } else if (obj->unk_A4 == 0x11D) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x79, 1, 4000.0f, obj->unk_FC, 0);
            func_8003FD98(obj, 0x11E, 0x100);
        } else {
            obj->unk_170 = func_80054D70;
            ModelActor_SetAnim(obj, 0x118, 0x100);
        }
    }
}

/* Player out of reach: turns towards the player (state 2 for 40 frames, then 1) with a random
 * walk animation; from other states goes back to wandering (state 4, func_80053F14). */
void func_80054B8C(Object *obj) {
    s32 toPlayer;
    s32 turnTimer;
    s32 state;
    s32 stateTimer;
    s32 hi48;
    s32 hi44;
    s32 heading;

    Obj_ReleaseAttackSlot(obj);
    toPlayer = obj->unk_48 & 0xFFFF;
    turnTimer = obj->unk_44 & 0xFFFF;
    state = obj->unk_74 & 0xFFFF;
    stateTimer = (u32)obj->unk_74 >> 16;
    hi48 = (u32)obj->unk_48 >> 16;
    hi44 = (u32)obj->unk_44 >> 16;
    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else {
        if (state != 2) {
            obj->unk_74 = state = 4;
            func_80053F14(obj, obj->unk_40, obj->unk_6C, obj->unk_70);
            return;
        }
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->unk_74 = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->unk_8 & 0xFFFF;
        turnTimer--;
        if (toPlayer + 0x2000 >= heading && heading >= toPlayer - 0x2000) {
            turnTimer = 0;
        } else {
            obj->unk_8 = AngleApproach(toPlayer, heading, 10);
        }
    } else {
        toPlayer = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((toPlayer + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 4);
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
    obj->unk_48 = (hi48 << 16) | toPlayer;
    obj->unk_44 = (hi44 << 16) | turnTimer;
}

/* Main state: dies when killed (func_80053CEC); finishes the leap (0x119: flies forward with
 * gravity between animation times 6 and 25, lands at 24..29) and the cheer after killing the
 * player (0x11C); otherwise wanders beyond its range (2400, 1600 for model 0x24), fights the
 * player when facing them (func_800544E0) or turns to them (func_80054B8C), with random
 * growls. */
void func_80054D70(Object *obj) {
    s32 range;
    s32 dist;

    if (obj->unk_B4 <= 0) {
        Obj_ReleaseAttackSlot(obj);
        func_80053CEC(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->unk_E0 = 0;
    if (!ModelActor_AnimLoop(obj)) {
        switch (obj->unk_A4) {
            case 0x119:
                if (!(obj->unk_124 < 6.0f) && obj->unk_124 < 25.0f) {
                    obj->vel[0] = func_8001C724(1200, obj->unk_8);
                    obj->vel[2] = func_8001C6E4(1200, obj->unk_8);
                    obj->unk_FC[0] += obj->vel[0] * D_800A9528 / 100.0f;
                    obj->vel[1] += gDeltaTime * 3800.0f;
                    obj->vel[1] -= gDeltaTime * 11500.0f;
                    obj->unk_FC[1] += obj->vel[1] * gDeltaTime;
                    obj->unk_FC[2] += obj->vel[2] * D_800A9528 / 100.0f;
                    if (Obj_InSectorKind(obj, 4)) {
                        func_8000B730(obj);
                    }
                    gFloorY = obj->unk_138;
                    Obj_MoveAndLand(obj, 0);
                    obj->unk_138 = gFloorY;
                    Actor_FloorHazard(obj);
                    Obj_BumpActors(obj, 100, 50, 100, 100, 0);
                }
                if (obj->unk_DC == 0 && !(obj->unk_124 < 24.0f) && obj->unk_124 < 29.0f) {
                    Actor_PlayFootstep(obj, -1);
                    obj->unk_DC = 5;
                }
                return;
            case 0x11C:
                if (obj->unk_DC == 0) {
                    Audio_PlaySfxAt(0x23, 0, 4000.0f, obj->unk_FC, 0);
                    obj->unk_DC = 30;
                }
                return;
        }
    } else if (D_800BD2D0->unk_B4 <= 0 && obj->unk_A4 == 0x119) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x77, 1, 6000.0f, obj->unk_FC, 0);
        func_8003FD98(obj, 0x11C, 0x100);
        return;
    }

    range = 2400;
    if (obj->unk_10 == 0x24) {
        range = 1600;
    }
    if (D_800BD2D0->unk_B4 <= 0 && range + 100 > Obj_Distance(obj, D_800BD2D0, 1, 1)) {
        dist = range + 100;
    } else {
        dist = Obj_Distance(obj, D_800BD2D0, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, range)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    if (D_800BCCD0 != 0) {
        ModelActor_SetAnim(obj, 0x118, 0x100);
        return;
    }
    if (obj->unk_D4 == 0 && dist > range) {
        if (!(guRandom() & 0xFF)) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x77, 1, 6000.0f, obj->unk_FC, 0);
        }
        func_80053F14(obj, obj->unk_40, obj->unk_6C, obj->unk_70);
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
    } else {
        if (obj->unk_D4 != 0 || Obj_InView(obj, D_800BD2D0, 0x5000, 1)) {
            if (!(guRandom() & 0xFF)) {
                Audio_PlaySfxAt(guRandom() % 3 + 0x7B, 1, 4000.0f, obj->unk_FC, 0);
            }
            obj->unk_44 = obj->unk_48 = 0;
            obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
            func_800544E0(obj, dist);
        } else {
            if (!(guRandom() & 0xFF)) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x79, 1, 4000.0f, obj->unk_FC, 0);
            }
            func_80054B8C(obj);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
    }
    obj->unk_FC[1] = obj->unk_138 = gFloorY;
    Actor_FloorHazard(obj);
    if (gWallObject != 0) {
        obj->unk_44 &= 0xFFFF0000;
    }
    Obj_BumpActors(obj, 100, 50, 100, 100, 0);
    if (gFloorObject != NULL) {
        func_80055848(obj, gFloorObject->unk_D8);
    } else {
        func_80055848(obj, D_800BCCCC);
    }
}

/* Collision with `other` (NULL: the player): the leap (0x119, animation times 8..19) hits
 * `other`; pushes the two apart when within range (`other` is not pushed during 0x11B/0x11E);
 * when `damage` is non-zero and `other` hits it: dies (func_80053CEC) or is hurt
 * (func_80054890): knocked back (0x11D, from frame 11) during a leap, else 0x122/0x123 by
 * whether the player is in front. Returns bit 0 = took a hit, bit 1 = hit `other`. */
#ifdef NON_MATCHING
/* Register allocation differs, as in Witch_Contact. */
s32 func_80055308(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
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

    if ((obj->unk_4C.w & 0xFFFF) > 0 || obj->unk_B4 <= 0) {
        return 0;
    }
    if (other != NULL) {
        type = other->unk_10;
        if (type == 1 || type == 2) {
            if (other->unk_7C != 0 || D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        } else if (type == 3 || type == 4) {
            if (other->unk_50 != 0 || D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        } else if (type == 5) {
            if (D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        }

        if (obj->unk_170 != func_80034F4C) {
            switch (obj->unk_A4) {
                case 0x119:
                    if (!(obj->unk_124 < 8.0) && obj->unk_124 < 19.0 && D_800C818C == 0 &&
                        Obj_CanHit(obj, other, 0x6000, 500)) {
                        if ((obj->unk_DC == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            obj->unk_DC = 8;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300,
                                          (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if (!Obj_TakeDamage(obj, other, 14)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_44 = 0;
                            obj->unk_48 = 0;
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
        d = other->unk_FC[0] - obj->unk_FC[0];
        if (fabsf(d) > sizeX) {
            if (damage == 0 || fabsf(d) > range[0]) {
                return result;
            }
            push = FALSE;
        }
        d = other->unk_FC[2] - obj->unk_FC[2];
        if (fabsf(d) > sizeZ) {
            if (damage == 0 || fabsf(d) > range[2]) {
                return result;
            }
            push = FALSE;
        }
        d = other->unk_FC[1] - obj->unk_FC[1];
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

    if (damage != 0 && func_8003382C(other, obj, arg7, 0x8000)) {
        obj->unk_28 = 0x80;
        obj->unk_30 = arg5;
        obj->unk_44 = obj->unk_48 = 0;
        obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
        if (Obj_TakeDamage(other, obj, damage)) {
            Obj_ReleaseAttackSlot(obj);
            obj->unk_28 = 0;
            func_800547BC(obj);
            func_80053CEC(obj);
        } else {
            if (obj->unk_A4 == 0x119) {
                func_800400D8(obj, 0x11D, 0x100, 11.0f, 0);
            } else if (Obj_InView(obj, D_800BD2D0, 0x5000, 0)) {
                func_8003FD98(obj, 0x123, 0x100);
            } else {
                func_8003FD98(obj, 0x122, 0x100);
            }
            func_80054890(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/tu_54760", func_80055308);
#endif

/* Footsteps: plays `sfx` (-1: D_800BCCCC) and `sfx + 1` at the two step frames of the walk
 * (0x117, 0x120, 0x121) and run (0x11A) animations; unk_D8 = step 2 played << 16 | step 1
 * played. */
void func_80055848(Object *obj, s32 sfx) {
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
        fx = D_800BCCCC;
    }
    step1 = 0.0f;
    switch (obj->unk_A4) {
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
        if (obj->unk_124 >= step1 && (obj->unk_124 < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 3000.0f, obj->unk_FC, 0);
        }
        if ((obj->unk_124 >= step2 || obj->unk_124 < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + 1, bank, 3000.0f, obj->unk_FC, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}
