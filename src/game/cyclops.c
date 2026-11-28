#include "common.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/dialog.h"
#include "src/game/main.h"
#include "src/game/renderstate.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/cyclops.h"
#include "src/game/tu_66480.h"
#include "src/game/tu_7A8B0.h"

/* Cyclops boss (object type 0x16), laid out like src/game/minotaur. Packed state words:
 * unk_44 = walk timer << 16 | turn timer, unk_48 low half = angle from the player,
 * unk_74 = state timer << 16 | state. */

extern s32 D_800B5B10;
extern Object *D_800BCA6C[];
extern Object *D_80145F90[];
extern s32 D_800BDD44;
extern s32 D_8015075C;

/* Creates the Cyclops (model 0xD) at (x, y, z), with the DLCYKE_AWAKEN trigger. */
Object *Cyclops_Create(s32 x, s32 y, s32 z) {
    s32 start[3] = { 0, 0, 1 };
    s32 end[3] = { 0, 0, 300 };
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(0xD, x, y, z);

    D_800BCA6C[0] = obj;
    D_80145F90[0] = obj;
    obj->priority = 2;
    obj->unk_18 = 0xFF;
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_60 = x;
    obj->unk_70 = z;
    obj->unk_FC[2] = z;
    obj->unk_138 = y;
    obj->unk_2C = 8000;
    obj->unk_84 = -1;
    obj->unk_48 = 0;
    obj->unk_44 = 0;
    obj->unk_34 = 0;
    obj->unk_74 = 0;
    obj->unk_4C.w = 0;
    obj->unk_5C = 0;
    obj->unk_78 = 0;
    obj->unk_28 = 0;
    obj->unk_170 = Cyclops_Update;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->type = 0x16;
    obj->unk_AC = &D_800BDD40;
    obj->unk_B4 = obj->unk_B8 = 1;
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
    obj->unk_6C = Trigger_Add(obj, 1, 0, 0, 0, "DLCYKE_AWAKEN", NULL);
    obj->unk_128 = 175.0f;
    obj->unk_12C = 700.0f;
    obj->unk_130 = 400.0f;
    return obj;
}

/* Defeated: falls back (0xA9, sliding back during frames 17-35, a thud and a screen shake),
 * restores the area song; then, if D_800BDD44 is set and the player is within unk_54, 0xB6
 * and func_8000E3A4 on the player; after 0xB6 plays 0xB5; after 0xB5 starts DLCYKE_DEFEATED,
 * restores its health and returns to Cyclops_Update. */
void Cyclops_Defeated(Object *obj) {
    if (obj->unk_170 != Cyclops_Defeated) {
        ModelActor_SetAnim(obj, 0xA9, 0x80);
        obj->unk_170 = Cyclops_Defeated;
        Audio_PlaySfxAt(5, 1, 6000.0f, obj->unk_FC, 0);
        Audio_PlaySfxAt(6, 1, 6000.0f, obj->unk_FC, 0);
        Audio_SetMusicFade(-(D_800BD464 / 23));
    }
    D_800B5B10 = ModelActor_AnimOnce(obj);
    if (obj->unk_A4 == 0xA9) {
        if (!(obj->unk_124 < 17.0) && obj->unk_124 < 35.0) {
            Obj_SetForwardSpeed(obj, -0x180);
            func_80025A6C(obj);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
        if (obj->unk_DC == 0 && !(obj->unk_124 < 37.0f) && obj->unk_124 < 42.0f) {
            Audio_PlaySfxAt(0x36, 0, 5000.0f, obj->unk_FC, 0);
            obj->unk_DC = 4;
        }
        if (!(obj->unk_124 < 38.0f) && obj->unk_124 < 47.0f) {
            ScreenShake(10);
        }
    }
    if (D_800B5B10 == 1) {
        if (obj->unk_88 != 0) {
            func_800243E0(D_800BCC58);
            obj->unk_88 = 0;
        }
        switch (obj->unk_A4) {
            case 0xA9:
                if (D_800BDD44 != 0 && obj->unk_54 >= func_8002F8C0(D_800BD2D0, obj, 0, 1)) {
                    ModelActor_SetAnim(obj, 0xB6, 0x100);
                    func_8000E3A4(D_800BD2D0);
                }
                break;
            case 0xB6:
                ModelActor_SetAnim(obj, 0xB5, 0x100);
                break;
            case 0xB5:
                if (D_800BD2D0->unk_B4 > 0) {
                    D_8015075C = 3;
                    Dialog_LoadByName("DLCYKE_DEFEATED");
                    obj->unk_170 = Cyclops_Update;
                    obj->unk_B4 = obj->unk_B8;
                }
                break;
        }
    }
}

/* Wanders around (homeX, homeZ): walks (0xA5) with random turns while within `radius`, heads
 * back home when outside it; faces the player instead (0xAD) while unk_B0 <= 5000 and the
 * player's unk_44 > 30. Not matching:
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

    walkTimer = (u32)obj->unk_44 >> 16;
    turnTimer = obj->unk_44 & 0xFFFF;
    hi48 = (u32)obj->unk_48 >> 16;
    facing = obj->unk_48 & 0xFFFF;
    state = obj->unk_74 & 0xFFFF;

    if (obj->unk_B0 <= 5000 && D_800BD2D0->unk_44 > 30) {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8, 10);
        ModelActor_SetAnim(obj, 0xAD, 0x100);
        obj->unk_48 = (hi48 << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        walkTimer--;
        if (state == 4) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
        } else {
            ModelActor_SetAnim(obj, obj->unk_A4, 0xA0);
        }
        if (obj->unk_A4 == 0xA5) {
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
                turnTimer = RandRange(90, 170);
                facing = (obj->unk_8 + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 15);
            }
            obj->vel[0] = func_8001C724(230, obj->unk_8) * 2;
            obj->vel[2] = func_8001C6E4(230, obj->unk_8) * 2;
            Obj_ApplyVelocity(obj);
        }
    } else if (state == 3) {
        if (obj->unk_A4 == 0xA8) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
            facing = (obj->unk_8 + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            func_8003FD98(obj, 0xA6, 0x80);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 3) {
            ModelActor_SetAnim(obj, 0xA5, 0xA0);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, 0xA5, 0xA0);
            } else {
                func_8003FD98(obj, 0xA6, 0x80);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->unk_A4 == 0xA6) {
        obj->unk_74 &= 0xFFFF0000;
    }
    obj->unk_48 = (hi48 << 16) | facing;
    obj->unk_44 = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/cyclops", Cyclops_Wander);
#endif

/* Fights the player at distance `dist`: runs at them (0xA8) beyond 550; otherwise, unless
 * recovering (unk_78 frames), attacks while the player's unk_C4 < 0x800 (0xA7) or < 0x3800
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

    facing = obj->unk_48 & 0xFFFF;
    hi48 = (u32)obj->unk_48 >> 16;
    walkTimer = (u32)obj->unk_44 >> 16;
    turnTimer = obj->unk_44 & 0xFFFF;

    if (dist > 550) {
        dx = obj->unk_FC[0] - D_800BD2D0->unk_FC[0];
        dz = obj->unk_FC[2] - D_800BD2D0->unk_FC[2];
        func_8003FD98(obj, 0xA8, 0x100);
        facing = atan2s(dx, dz) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 3);
        obj->vel[0] = func_8001C724(1000, obj->unk_8);
        obj->vel[2] = func_8001C6E4(1000, obj->unk_8);
        Obj_ApplyVelocity(obj);
        obj->unk_78 = 0;
    } else if (obj->unk_78 == 0 && D_800BD2D0->unk_C4 < 0x800) {
        func_8003FD98(obj, 0xA7, 0x180);
        obj->unk_78 = RandRange(26, 50);
    } else if (obj->unk_78 == 0 && D_800BD2D0->unk_C4 < 0x3800) {
        ModelActor_SetAnim(obj, 0xB7, 0x180);
        obj->unk_78 = RandRange(20, 38);
    } else {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 10);
        if (obj->unk_A4 != 0xAD && (guRandom() & 1)) {
            Audio_PlaySfxAt(0xA, 1, 5000.0f, obj->unk_FC, 0);
        }
        ModelActor_SetAnim(obj, 0xAD, 0x100);
        if (obj->unk_78 != 0) {
            obj->unk_78--;
        }
    }
    obj->unk_48 = (hi48 << 16) | facing;
    obj->unk_44 = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/cyclops", Cyclops_Fight);
#endif

/* Player out of reach: stands turning towards the player (0xAD; state 2 for 40 frames, then
 * 1); from other states goes back to wandering (state 4, Cyclops_Wander). */
void Cyclops_TurnToPlayer(Object *obj) {
    s32 facing = obj->unk_48 & 0xFFFF;
    s32 turnTimer = obj->unk_44 & 0xFFFF;
    s32 state = obj->unk_74 & 0xFFFF;
    s32 stateTimer = (u32)obj->unk_74 >> 16;
    s32 hi48 = (u32)obj->unk_48 >> 16;
    s32 hi44 = (u32)obj->unk_44 >> 16;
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
        obj->unk_74 = state = 4;
        Cyclops_Wander(obj, obj->unk_40, obj->unk_60, obj->unk_70);
        return;
    }
    obj->unk_74 = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->unk_8 & 0xFFFF;
        turnTimer--;
        if (facing + 0x2000 >= heading && heading >= facing - 0x2000) {
            turnTimer = 0;
        } else {
            obj->unk_8 = AngleApproach(facing, heading, 10);
            ModelActor_SetAnim(obj, 0xAD, 0x100);
        }
    } else {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 8);
        ModelActor_SetAnim(obj, 0xAD, 0x100);
    }
    obj->unk_48 = (hi48 << 16) | facing;
    obj->unk_44 = (hi44 << 16) | turnTimer;
}

/* Hit sounds: the player's cry (by player type) and, one time in three, the Cyclops' grunt. */
void Cyclops_PlayHitSounds(Object *obj) {
    s32 type = D_800BD2D0->unk_10;

    if (type > 0) {
        if (type < 3) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
        } else if (type < 5) {
            Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 7000.0f, obj->unk_FC, 0);
        }
    }
    if (guRandom() % 3 == 0) {
        Audio_PlaySfxAt(guRandom() % 3 + 7, 1, 5000.0f, obj->unk_FC, 0);
    }
}

/* Hurt: hurt animation (0xAB) and hit sounds; back to Cyclops_Update when it ends. */
void Cyclops_Hurt(Object *obj) {
    s32 done;

    if (obj->unk_170 != Cyclops_Hurt) {
        func_8003FD98(obj, 0xAB, 0x200);
        Cyclops_PlayHitSounds(obj);
        obj->unk_170 = Cyclops_Hurt;
    }
    done = ModelActor_AnimOnce(obj);
    obj->unk_68 = 0;
    if (done == 1) {
        obj->unk_170 = Cyclops_Update;
    }
}

/* Main state. Finishes attack sounds (0xA7, 0xB7); celebrates (0xAA) when the player dies
 * during an attack. Asleep (0xB1) until the player, close enough, wakes it (unk_5C 1: 0xB2,
 * 0xAF), then talks (unk_5C 2, sets its trigger's unk_C); afterwards acts by D_8015075C:
 * 0 stands, 1 func_80031F44(8), 2 fights (battle song 8; wanders beyond 5000, fights when
 * facing the player, else turns to them), 3 plays 0xB5. */
void Cyclops_Update(Object *obj) {
    s32 dist;

    if (obj->unk_B4 <= 0) {
        Cyclops_Defeated(obj);
        return;
    }
    func_8000B6C8(obj);
    obj->unk_68 = 0;
    obj->unk_E0 = 0;
    if (obj->unk_A0 == 1) {
        obj->unk_A0 = 0;
        return;
    }
    if (!ModelActor_AnimLoop(obj)) {
        switch (obj->unk_A4) {
            case 0xA7:
                if (obj->unk_DC == 0) {
                    if (!(obj->unk_124 < 4.0f) && obj->unk_124 < 9.0f) {
                        Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->unk_FC, 0);
                        obj->unk_DC = 2;
                    } else if (!(obj->unk_124 < 9.0f) && obj->unk_124 < 15.0f) {
                        Audio_PlaySfxAt(0x36, 0, 4000.0f, obj->unk_FC, 0);
                        obj->unk_DC = 3;
                    }
                }
                return;
            case 0xB7:
                if (obj->unk_DC == 0 && !(obj->unk_124 < 22.0f) && obj->unk_124 < 25.0f) {
                    Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->unk_FC, 0);
                    obj->unk_DC = 2;
                }
                return;
            case 0xAA:
            case 0xAF:
            case 0xB2:
            case 0xB3:
            case 0xB8:
                return;
        }
    } else if (D_800BD2D0->unk_B4 <= 0) {
        switch (obj->unk_A4) {
            case 0xA7:
            case 0xB7:
            case 0xB8:
                Audio_PlaySfxAt(0x12, 1, 5000.0f, obj->unk_FC, 0);
                ModelActor_SetAnim(obj, 0xAA, 0x100);
                return;
        }
    }

    if (obj->unk_78 != 0) {
        obj->unk_78--;
    }
    if (D_800BD2D0->unk_B4 > 0) {
        dist = func_8002F8C0(D_800BD2D0, obj, 1, 1);
    } else if (func_8002F8C0(obj, D_800BD2D0, 1, 1) < 5100) {
        dist = 5100;
    } else {
        dist = func_8002F8C0(obj, D_800BD2D0, 1, 1);
    }
    if (func_80033D74(obj, dist, 5000)) {
        return;
    }

    if (obj->unk_5C == 1) {
        /* waking up */
        switch (obj->unk_A4) {
            case 0xB1:
                ModelActor_SetAnim(obj, 0xB2, 0x100);
                break;
            case 0xB2:
                ModelActor_SetAnim(obj, 0xAF, 0x100);
                break;
            case 0xAF:
                func_8003FD98(obj, 0xA6, 0x80);
                obj->unk_5C = 2;
                break;
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
    } else if (obj->unk_A4 == 0xB1) {
        /* asleep */
        if (D_800BDD44 != 0 && obj->unk_54 >= func_8002F8C0(D_800BD2D0, obj, 0, 1) &&
            func_800311B4(D_800BD2D0, obj, 0x5000)) {
            obj->unk_5C = 1;
            func_8000E3A4(D_800BD2D0);
            Audio_PlaySfxAt(4, 1, 6000.0f, obj->unk_FC, 0);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
    } else if (obj->unk_5C == 2) {
        func_80031F44(obj, D_800BD2D0, 1);
        obj->unk_A0 = 0;
        obj->unk_5C = 3;
        gTriggers[obj->unk_6C].unk_C = 1;
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
    } else {
        switch (D_8015075C) {
            case 0:
                ModelActor_SetAnim(obj, 0xA6, 0x80);
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 1);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                break;
            case 1:
                func_80031F44(obj, D_800BD2D0, 8);
                obj->unk_A0 = 0;
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 1);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                break;
            case 2:
                if (obj->unk_88 == 0) {
                    Audio_SendCmd(4, 0);
                    Audio_SendCmd(3, 8);
                    obj->unk_88 = 1;
                }
                if (dist > 5000 || D_800BD2D0->unk_B4 <= 0) {
                    Cyclops_Wander(obj, obj->unk_40, obj->unk_60, obj->unk_70);
                    obj->unk_78 = 0;
                } else if (func_80030F68(obj, D_800BD2D0, 0x5000, 1)) {
                    obj->unk_44 = obj->unk_48 = 0;
                    obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
                    Cyclops_Fight(obj, dist);
                } else {
                    Cyclops_TurnToPlayer(obj);
                    obj->unk_78 = 0;
                }
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 1);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                if (gWallObject != 0) {
                    obj->unk_44 &= 0xFFFF0000;
                }
                func_80031AB0(obj, 200, 500, 200, 200, 0);
                break;
            case 3:
                ModelActor_SetAnim(obj, 0xB5, 0x100);
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 1);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                break;
        }
    }
    if (gFloorObject != NULL) {
        Cyclops_Footsteps(obj, 0x3C);
    }
}

/* Knocked back (unk_58 -2/-1): slides along unk_50 (faster while the player plays 0x14F) for
 * unk_68 frames, then falls (0xAE, -3) and gets up (0xB3, -4) with thuds; back to
 * Cyclops_Update afterwards. */
void Cyclops_KnockedDown(Object *obj) {
    s32 extra = 0;
    s32 done;

    if (obj->unk_170 != Cyclops_KnockedDown) {
        obj->unk_170 = Cyclops_KnockedDown;
        Cyclops_PlayHitSounds(obj);
    }
    func_8000B6C8(obj);
    if (obj->unk_58 >= -2 && obj->unk_58 < 0) {
        /* sliding */
        if (D_800BD2D0->unk_A4 == 0x14F) {
            extra = 500;
        }
        obj->unk_68--;
        ModelActor_SetAnim(obj, 0xAC, 0x100);
        ModelActor_AnimLoop(obj);
        obj->vel[0] = func_8001C724(extra + 1200, obj->unk_50);
        obj->vel[2] = func_8001C6E4(extra + 1200, obj->unk_50);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
        if (obj->unk_68 <= 0) {
            ModelActor_SetAnim(obj, 0xAE, 0x100);
            obj->unk_58 = -3;
        }
    } else if (obj->unk_58 == -3) {
        /* falling */
        done = ModelActor_AnimOnce(obj);
        if (obj->unk_DC == 0) {
            if (!(obj->unk_124 < 19.0f) && obj->unk_124 < 23.0f) {
                Audio_PlaySfxAt(0xB, 1, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 2;
            }
            if (obj->unk_DC == 0 && !(obj->unk_124 < 23.0f) && obj->unk_124 < 27.0f) {
                Audio_PlaySfxAt(0x36, 0, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 3;
            }
        }
        if (done == 1) {
            ModelActor_SetAnim(obj, 0xB3, 0x180);
            Audio_PlaySfxAt(0x12, 1, 5000.0f, obj->unk_FC, 0);
            obj->unk_58 = -4;
        }
    } else if (obj->unk_58 == -4) {
        /* getting up */
        done = ModelActor_AnimOnce(obj);
        if (obj->unk_DC == 0) {
            if (!(obj->unk_124 < 26.0f) && obj->unk_124 < 30.0f) {
                Audio_PlaySfxAt(0x37, 0, 4000.0f, obj->unk_FC, 0);
                obj->unk_DC = 2;
            } else if (!(obj->unk_124 < 31.0f) && obj->unk_124 < 38.0f) {
                Object *fx = func_80083C58(0x6C);

                fx->unk_FC[0] = obj->unk_FC[0];
                fx->unk_FC[1] = obj->unk_FC[1];
                fx->unk_FC[2] = obj->unk_FC[2];
                Audio_PlaySfxAt(0x36, 0, 4000.0f, obj->unk_FC, 0);
                obj->unk_DC = 6;
            }
        }
        if (done == 1) {
            obj->unk_68 = 0;
            obj->unk_58 = 0;
            obj->unk_170 = Cyclops_Update;
        }
    } else {
        obj->unk_170 = Cyclops_Update;
    }
}

/* Called when hit: ignores the hit during 0xB8; unless hurt (Cyclops_Hurt), in func_80034F4C
 * or with unk_E0 set, blocks it (effect and sound) while the player's unk_C4 < 0xB00. Returns 1
 * when the hit is ignored (blocked). */
s32 Cyclops_TryBlock(Object *obj) {
    if (obj->unk_30 == -1) {
        return 0;
    }
    if (obj->unk_A4 == 0xB8) {
        return 1;
    }
    if (obj->unk_170 == Cyclops_Hurt || obj->unk_170 == func_80034F4C || obj->unk_E0 != 0) {
        return 0;
    }
    if (D_800BD2D0->unk_C4 < 0xB00) {
        obj->unk_28 = 0;
        obj->unk_30 = 0;
        func_8007D724(obj->unk_FC[0], D_800BD2D0->unk_12C - 50.0f, obj->unk_FC[2]);
        Audio_PlaySfxAt(guRandom() % 2 + 0x86, 0, 4000.0f, obj->unk_FC, 0);
        return 1;
    }
    return 0;
}

/* Hits `other` when the attack frames of the current animation reach it. */
#define HIT_OTHER(dmg)                          \
    other->unk_28 = 0xAA;                       \
    other->unk_30 = 40;                         \
    if (!func_80031770(obj, other, dmg)) {      \
        result |= 2;                            \
    } else {                                    \
        other->unk_28 = 0;                      \
        obj->unk_74 = 0;                        \
        obj->unk_44 = 0;                        \
        obj->unk_48 = 0;                        \
    }

/* Collision with `other` (called from tu_304C0 and other actor TUs): during attack
 * animations hits `other` (0xA9 fall 50, 0xA7 100, 0xB7 50, 0xB3 stomp 50 with a screen
 * shake, 0xB8 45); pushes the two apart within the animation's box; while fighting
 * (D_8015075C 2) and when `other` hits it with `damage`, blocks (Cyclops_TryBlock, 0xB8), dies
 * (Cyclops_Defeated), is knocked back (Cyclops_KnockedDown, when its damage taken unk_58 reaches
 * unk_38 or with `knockDown`) or is hurt (Cyclops_Hurt). Returns bit 0 = took a hit, bit 1 =
 * hit `other`. Not matching: written after the ROM's logic, not its code layout. */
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

    if ((obj->unk_4C.w & 0xFFFF) > 0) {
        return 0;
    }
    if (obj->unk_E0 != 0) {
        obj->unk_28 = 0;
        obj->unk_30 = 0;
    }
    if (other != NULL) {
        if (obj->unk_170 == func_80034F4C) {
            sizeX = 300;
            sizeY = 700;
            sizeZ = 300;
            minDist = 300;
        } else {
            switch (obj->unk_A4) {
                case 0xA9:
                    sizeX = 525;
                    sizeY = 300;
                    sizeZ = 525;
                    minDist = 525;
                    if (!(obj->unk_124 < 26.0) && obj->unk_124 < 51.0 && D_800C818C == 0 &&
                        !func_80030F68(obj, other, 0x8000, 0) && func_8002F8C0(other, obj, 0, 0) < 951) {
                        HIT_OTHER(50);
                    }
                    pushOther = FALSE;
                    break;
                case 0xA7:
                    sizeX = 300;
                    sizeY = 700;
                    sizeZ = 300;
                    minDist = 300;
                    if (!(obj->unk_124 < 5.0) && obj->unk_124 < 16.0 && D_800C818C == 0 &&
                        func_800310FC(obj, other, 0x1000, 550)) {
                        HIT_OTHER(100);
                    }
                    pushOther = FALSE;
                    break;
                case 0xB7:
                    sizeX = 300;
                    sizeY = 700;
                    sizeZ = 300;
                    minDist = 300;
                    if (!(obj->unk_124 < 21.0) && obj->unk_124 < 31.0 && D_800C818C == 0) {
                        sizeX = 500;
                        sizeZ = 500;
                        minDist = 500;
                        if (func_800310FC(obj, other, 0x7000, 550)) {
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
                    if (!(obj->unk_124 < 31.0) && obj->unk_124 < 70.0 && D_800C818C == 0) {
                        sizeX = 500;
                        sizeY = 500;
                        sizeZ = 500;
                        ScreenShake(10);
                        minDist = 500;
                        if (other->unk_48 != 1 && func_8002F8C0(obj, other, 0, 0) < 1300) {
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
                    if (!(obj->unk_124 < 36.0) && obj->unk_124 < 44.0 && D_800C818C == 0 &&
                        func_800310FC(obj, other, 0x8000, 550)) {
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

        dx = other->unk_FC[0] - obj->unk_FC[0];
        if (sizeX < fabsf(dx)) {
            if (damage == 0 || range[0] < fabsf(dx)) {
                return result;
            }
            push = FALSE;
        }
        dz = other->unk_FC[2] - obj->unk_FC[2];
        if (sizeZ < fabsf(dz)) {
            if (damage == 0 || range[2] < fabsf(dz)) {
                return result;
            }
            push = FALSE;
        }
        dy = other->unk_FC[1] - obj->unk_FC[1];
        if (sizeY < fabsf(dy)) {
            if (damage == 0 || range[1] < fabsf(dy)) {
                return result;
            }
            push = FALSE;
        }
        dist = func_8002F8C0(other, obj, 0, 0);
        if (dist > minDist) {
            if (damage == 0 || dist > maxDist) {
                return result;
            }
            push = FALSE;
        }
        if (push) {
            if (pushOther && D_8015075C == 2) {
                func_8002FAD4(obj, other, minDist, dist);
            } else {
                func_8002FAD4(other, obj, minDist, dist);
            }
        }
    }

    if (obj->unk_B4 <= 0) {
        return result;
    }
    if (obj->unk_170 == Cyclops_KnockedDown) {
        hittable = FALSE;
    }
    if (damage == 0 || !hittable || D_8015075C != 2) {
        return result;
    }
    if (!func_8003382C(other, obj, arg8, 0x8000)) {
        return result;
    }
    if (Cyclops_TryBlock(obj)) {
        ModelActor_SetAnim(obj, 0xB8, 0x100);
        obj->unk_170 = Cyclops_Update;
        return result;
    }
    obj->unk_28 = 0xC4;
    obj->unk_30 = arg5;
    obj->unk_44 = obj->unk_48 = 0;
    obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
    if (func_80031770(other, obj, damage)) {
        obj->unk_28 = 0;
        Cyclops_PlayHitSounds(obj);
        Cyclops_Defeated(obj);
        return result | 1;
    }
    if (obj->unk_58 >= obj->unk_38 || knockDown) {
        /* knocked back along its heading, for longer the more side-on the hit */
        angle = WrapAngleS16((other != NULL ? other->unk_8 : D_800BD2D0->unk_8) - obj->unk_8);
        angle = ABS(angle);
        d = 0x4000 - angle;
        d = ABS(d);
        obj->unk_68 = d >> 13;
        obj->unk_58 = -1;
        obj->unk_50 = obj->unk_8;
        Cyclops_KnockedDown(obj);
    } else if (obj->unk_58 >= 0) {
        obj->unk_58 += damage;
        Cyclops_Hurt(obj);
    }
    return result | 1;
}
#else
INCLUDE_ASM("src/game/cyclops", Cyclops_Collide);
#endif

/* Footsteps: plays `sfx` (-1: D_800BCCCC) at the two step frames of 0xA8 and 0xAD (0x10 and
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
        fx = D_800BCCCC;
    }
    step1 = 0.0f;
    switch (obj->unk_A4) {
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
        if (obj->unk_124 >= step1 && (obj->unk_124 < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 5000.0f, obj->unk_FC, 0);
        }
        if ((obj->unk_124 >= step2 || obj->unk_124 < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + (fx == 0x10), bank, 5000.0f, obj->unk_FC, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}
#else
INCLUDE_ASM("src/game/cyclops", Cyclops_Footsteps);
#endif
