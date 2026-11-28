#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/cyclops.h"
#include "src/game/harpy.h"
#include "src/game/main.h"
#include "src/game/minotaur.h"
#include "src/game/npc.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/thief.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_54760.h"
#include "src/game/tu_56610.h"
#include "src/game/iolaus.h"
#include "src/game/hercules.h"
#include "src/game/serena.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"
#include "src/game/witch.h"

/* Archer enemy (object type 0x1B, model slot 0x26) and the arrow object (type 0x4A) that it
 * and the player shoot. The archer runs a state machine: each state function (state in
 * unk_3C) returns the next state. unk_6C = heading to turn to and unk_7C = state after the
 * turn (state 8); unk_58 = damage taken, or -1..-5 while knocked down; unk_68 = frames left. */

extern s32 D_80146580;
extern s32 D_80146584;
extern s32 D_80146588;
extern s32 D_8014658C;
extern s32 D_80146590;
extern s32 D_800BDD58;
extern Object *D_800BCAD0;
extern Object *D_80145F98;
extern s32 D_800BDA94[];
extern s32 D_800BDD5C[];
extern s32 D_800C8170; /* aiming pitch (16-bit angle) */
extern f32 D_80003EE8; /* 18.0f; its .rodata stub also holds the npc strings after it */

/* Sets the distance limits of the AI's distance classes (on level load; `area` unused). */
void func_80055A10(s32 area) {
    D_8014658C = 1000;
    D_80146590 = 1700;
    D_80146580 = 5000;
    D_80146588 = 6000;
    D_80146584 = 6000;
}

/* Distance class of `dist` (to the player): 4 shoot (< 1000 or 1700..5000), 5 too close
 * (1000..1700), 3 approach (5000..6000), 2 face (< D_80146584), 1 wander. */
s32 func_80055A50(s32 dist) {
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
s32 func_80055AC8(Object *obj) {
    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    return 0;
}

/* State 1: walks along its heading; on leaving its sector steps back and turns away by
 * 90..180 degrees (state 8, then state 1), or state 11 when still outside. */
s32 func_80055B04(Object *obj) {
    s32 next;

    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    next = func_80055A50(Obj_Distance(obj, D_800BD2D0, 1, 1));
    if (next == 1) {
        obj->vel[0] = func_8001C724(350, obj->unk_8);
        obj->vel[2] = func_8001C6E4(350, obj->unk_8);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->unk_80)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->unk_80)) {
                next = 11;
            } else {
                if (guRandom() & 1) {
                    obj->unk_6C = obj->unk_8 + (guRandom() % 0x4000 + 0x4000);
                } else {
                    obj->unk_6C = obj->unk_8 - (guRandom() % 0x4000 + 0x4000);
                }
                obj->unk_7C = 1;
                next = 8;
            }
        }
    }
    return next;
}

/* State 2: stands facing the player. */
s32 func_80055C60(Object *obj) {
    s32 next;

    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    next = func_80055A50(Obj_Distance(obj, D_800BD2D0, 1, 1));
    if (next == 2) {
        obj->unk_8 = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                            D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
    }
    return next;
}

/* State 3: runs towards the player; on leaving its sector steps back (state 6), or state 11
 * when still outside. */
#ifdef NON_MATCHING
/* Register allocation: the class and the heading swap $s1/$s2. */
s32 func_80055CFC(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x131, 0x100);
    ModelActor_AnimLoop(obj);
    next = func_80055A50(Obj_Distance(obj, D_800BD2D0, 1, 1));
    if (next == 3) {
        angle = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                       D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
        obj->unk_8 = angle;
        obj->vel[0] = func_8001C724(500, angle);
        obj->vel[2] = func_8001C6E4(500, obj->unk_8);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->unk_80)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->unk_80)) {
                next = 11;
            } else {
                obj->unk_8 = angle;
                next = 6;
            }
        }
    }
    return next;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80055CFC);
#endif

/* State 4: shoots at the player: draws (0x126, random speed; creak in frames 20..24), then
 * releases (0x127) an arrow (Arrow_Create). */
#ifdef NON_MATCHING
/* Register allocation: the class and the animation-done flag swap $s1/$s2. */
s32 func_80055E18(Object *obj) {
    s32 next;
    s32 dist;

    dist = D_800BD2D0->unk_B4 > 0 ? Obj_Distance(obj, D_800BD2D0, 1, 1) : 99999;
    next = func_80055A50(dist);
    if (next == 4 || next == D_8014658C) {
        if (obj->unk_A4 == 0x126 || obj->unk_A4 != 0x127) {
            s32 done;

            if (obj->unk_A4 != 0x126) {
                ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
            }
            done = ModelActor_AnimOnce(obj);
            if (obj->unk_DC == 0 && !(obj->unk_124 < 20.0f) && obj->unk_124 < 24.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 4;
            }
            if (done == 1) {
                ModelActor_RestartAnim(obj, 0x127, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->unk_FC, 0);
                Arrow_Create(obj, D_800BD2D0);
            }
        } else if (obj->unk_A4 == 0x127 && ModelActor_AnimOnce(obj) == 1) {
            ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        obj->unk_8 = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                            D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
    }
    return next;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80055E18);
#endif

/* State 5: runs away along the player's heading; on leaving its sector turns around and
 * shoots (state 10), or state 11 when still outside. */
s32 func_80056038(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x131, 0x100);
    ModelActor_AnimLoop(obj);
    next = func_80055A50(Obj_Distance(obj, D_800BD2D0, 1, 1));
    if (next == 5) {
        obj->unk_8 = angle = D_800BD2D0->unk_8;
        obj->vel[0] = func_8001C724(500, angle);
        obj->vel[2] = func_8001C6E4(500, obj->unk_8);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->unk_80)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->unk_80)) {
                next = 11;
            } else {
                next = 10;
                obj->unk_8 += 0x8000;
            }
        }
    }
    return next;
}

/* State 10: shoots at the player (as state 4) while too close (class 5). */
#ifdef NON_MATCHING
/* Register allocation: the class and the animation-done flag swap $s1/$s2. */
s32 func_80056138(Object *obj) {
    s32 next;
    s32 done;
    s32 dist;

    dist = D_800BD2D0->unk_B4 > 0 ? Obj_Distance(obj, D_800BD2D0, 1, 1) : 99999;
    next = func_80055A50(dist);
    if (next == 5) {
        next = 10;
        if (obj->unk_A4 == 0x126 || obj->unk_A4 != 0x127) {
            if (obj->unk_A4 != 0x126) {
                ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
            }
            done = ModelActor_AnimOnce(obj);
            if (obj->unk_DC == 0 && !(obj->unk_124 < 20.0f) && obj->unk_124 < 24.0f) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 4;
            }
            if (done == 1) {
                ModelActor_RestartAnim(obj, 0x127, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->unk_FC, 0);
                Arrow_Create(obj, D_800BD2D0);
            }
        } else if (obj->unk_A4 == 0x127 && ModelActor_AnimOnce(obj) == 1) {
            ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        obj->unk_8 = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                            D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
    }
    return next;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80056138);
#endif

/* State 6: as state 3 with the standing animation. */
#ifdef NON_MATCHING
/* Register allocation: the class and the heading swap $s1/$s2. */
s32 func_80056348(Object *obj) {
    s32 next;
    s32 angle;

    ModelActor_SetAnim(obj, 0x12B, 0x100);
    ModelActor_AnimLoop(obj);
    next = func_80055A50(Obj_Distance(obj, D_800BD2D0, 1, 1));
    if (next == 3) {
        angle = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                       D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
        obj->unk_8 = angle;
        obj->vel[0] = func_8001C724(500, angle);
        obj->vel[2] = func_8001C6E4(500, obj->unk_8);
        Obj_ApplyVelocity(obj);
        if (!ObjectisInSector(obj, obj->unk_80)) {
            Obj_RestorePos(obj);
            if (!ObjectisInSector(obj, obj->unk_80)) {
                next = 11;
            } else {
                obj->unk_8 = angle;
                next = 6;
            }
        }
    }
    return next;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80056348);
#endif

/* State 11 (left its sector): shoots at the player (as state 4) while within D_80146588,
 * else stands; always faces the player and stays in state 11. */
#ifdef NON_MATCHING
/* One float register differs in the atan2s arguments. */
s32 func_80056464(Object *obj) {
    s32 dist;
    s32 done;

    dist = D_800BD2D0->unk_B4 > 0 ? Obj_Distance(obj, D_800BD2D0, 1, 1) : 99999;
    if (dist > D_80146588) {
        ModelActor_SetAnim(obj, 0x12B, 0x100);
        ModelActor_AnimLoop(obj);
        Obj_Distance(obj, D_800BD2D0, 1, 1);
    } else if (obj->unk_A4 == 0x126 || obj->unk_A4 != 0x127) {
        if (obj->unk_A4 != 0x126) {
            ModelActor_SetAnim(obj, 0x126, RandRange(0x80, 0xC0));
        }
        done = ModelActor_AnimOnce(obj);
        if (obj->unk_DC == 0 && !(obj->unk_124 < 20.0f) && obj->unk_124 < 24.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x2D, 0, 5000.0f, obj->unk_FC, 0);
            obj->unk_DC = 4;
        }
        if (done == 1) {
            ModelActor_RestartAnim(obj, 0x127, 0x100);
            Audio_PlaySfxAt(guRandom() % 2 + 0x28, 0, 5000.0f, obj->unk_FC, 0);
            Arrow_Create(obj, D_800BD2D0);
        }
    } else if (obj->unk_A4 == 0x127 && ModelActor_AnimOnce(obj) == 1) {
        ModelActor_RestartAnim(obj, 0x126, RandRange(0x80, 0xC0));
    }
    obj->unk_8 = atan2s(D_800BD2D0->unk_FC[0] - obj->unk_FC[0],
                        D_800BD2D0->unk_FC[2] - obj->unk_FC[2]);
    return 11;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80056464);
#endif

/* State 7: walks on the spot. */
s32 func_80056698(Object *obj) {
    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    return 7;
}

/* State 8: turns towards unk_6C; once within 0x400 of it switches to state unk_7C. */
s32 func_800566D4(Object *obj) {
    s32 angle;
    s32 next;
    s32 diff;

    ModelActor_SetAnim(obj, 0x134, 0x100);
    ModelActor_AnimLoop(obj);
    next = 8;
    angle = AngleApproach(obj->unk_6C, obj->unk_8, 5);
    diff = WrapAngleS16(angle - obj->unk_6C);
    if (diff < 0) {
        diff = -diff;
    }
    if (diff < 0x400) {
        angle = obj->unk_6C;
        next = obj->unk_7C;
    }
    obj->unk_8 = angle;
    return next;
}

/* State 9: does nothing. */
s32 func_80056764(Object *obj) {
    return 9;
}

/* Creates the archer at (x, y, z) (model slot 0x26, one hit point, state 1). */
#ifdef NON_MATCHING
/* Scheduling of the int to float conversions among the field stores (as the other creators). */
Object *func_8005676C(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x26, x, y, z);

    if (D_800BDD58 > 0) {
        D_800BCAD0 = obj;
        D_80145F98 = obj;
    }
    obj->unk_18 = 0xFF;
    obj->priority = 1;
    obj->unk_170 = func_800568DC;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_FC[0] = x;
    obj->type = 0x1B;
    obj->unk_2C = 200;
    obj->unk_40 = 500;
    obj->unk_84 = -1;
    obj->unk_B4 = obj->unk_B8 = 1;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->unk_30 = 0;
    obj->unk_34 = 0;
    obj->unk_3C = 1;
    obj->unk_138 = y;
    obj->unk_AC = &D_800BDD40;
    obj->unk_4C.w = 0;
    obj->unk_28 = 0;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;
    obj->unk_128 = 200.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_8005676C);
#endif

/* Main update: runs the current AI state (unk_3C) unless a dialog is active or the player is
 * out of range (Actor_OutOfRange), then ground snap, collision and footsteps; defeated at 0
 * health. */
void func_800568DC(Object *obj) {
    s32 state;
    s32 next;
    s32 dist;

    if (D_800BCCD0 != 0 || obj->unk_A0 == 1) {
        obj->unk_A0 = 0;
        return;
    }
    if (obj->unk_B4 <= 0) {
        func_80056B28(obj);
        return;
    }
    state = obj->unk_3C;
    Obj_SavePos(obj);
    obj->unk_E0 = 0;
    /* a dead player counts as at least 6600 away */
    if (D_800BD2D0->unk_B4 > 0) {
        dist = Obj_Distance(obj, D_800BD2D0, 1, 1);
    } else {
        dist = Obj_Distance(obj, D_800BD2D0, 1, 1) < 6600 ? 6600 : Obj_Distance(obj, D_800BD2D0, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 6500)) {
        return;
    }
    switch (state) {
        case 0:
            next = func_80055AC8(obj);
            break;
        case 1:
            next = func_80055B04(obj);
            break;
        case 2:
            next = func_80055C60(obj);
            break;
        case 3:
            next = func_80055CFC(obj);
            break;
        case 4:
            next = func_80055E18(obj);
            break;
        case 5:
            next = func_80056038(obj);
            break;
        case 6:
            next = func_80056348(obj);
            break;
        case 7:
            next = func_80056698(obj);
            break;
        case 8:
            next = func_800566D4(obj);
            break;
        case 9:
            next = func_80056764(obj);
            break;
        case 10:
            next = func_80056138(obj);
            break;
        case 11:
            next = func_80056464(obj);
            break;
        default:
            fatal_error("Unknown AI state:%d\n", state);
            break;
    }
    obj->unk_3C = next;
    gFloorY = obj->unk_138;
    Obj_MoveAndLand(obj, 1);
    obj->unk_FC[1] = obj->unk_138 = gFloorY;
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (gFloorObject != NULL) {
        func_80058634(obj, gFloorObject->unk_D8);
    } else {
        func_80058634(obj, D_800BCCCC);
    }
}

/* Defeated: death animation (0x12D or 0x12E by Obj_CanMoveBack/Obj_CanMoveForward with 7 in 8
 * chance, else 0x124) unless already falling; thud in frames 18..23; marks D_800BDA94[unk_C8]
 * 1; fades out once the animation ends, then counts it in D_800BDD5C[unk_34], marks
 * D_800BDA94[unk_C8] 2 and destroys itself. */
void func_80056B28(Object *obj) {
    s32 done;

    if (obj->unk_170 != func_80056B28) {
        obj->unk_170 = func_80056B28;
        if (!(obj->unk_A4 == 0x12D || obj->unk_A4 == 0x12E) && obj->unk_A4 != 0x124) {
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
    if (obj->unk_DC == 0 && !(obj->unk_124 < 18.0f) && obj->unk_124 < 23.0f) {
        Actor_PlayFootstep(obj, D_800BCCCC);
        obj->unk_DC = 5;
    }
    if (obj->unk_C8 > 0) {
        D_800BDA94[obj->unk_C8] = 1;
    }
    if (done == 1) {
        obj->priority = 8;
        if ((obj->unk_18 -= 6) <= 0) {
            obj->unk_18 = 0;
            if (obj->unk_34 > 0) {
                D_800BDD5C[obj->unk_34]++;
                obj->unk_34 = 0;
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
void func_80056CDC(Object *obj) {
    if (D_800BD2D0->unk_10 == 3 || D_800BD2D0->unk_10 == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->unk_FC, 0);
    } else if (D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
    }
}

/* Hurt: animation 0x128, hit sounds and hit effect; back to the main update when it ends. */
void func_80056D8C(Object *obj) {
    s32 done;

    if (obj->unk_170 != func_80056D8C) {
        ModelActor_SetAnim(obj, 0x128, 0x180);
        func_80056CDC(obj);
        obj->unk_170 = func_80056D8C;
        ParticleGen_Create(6, (s32)obj->unk_FC, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    obj->unk_68 = 0;
    if (done == 1) {
        obj->unk_170 = func_800568DC;
    }
}

/* Knocked down, by unk_58: -1/-2 slides along unk_50 (faster while the player plays 0x14F)
 * for unk_68 frames, -3 falls (0x12D/0x12E; dies here at 0 health), -4 gets up (0x129/0x12A),
 * -5 stays down for 70 frames unless knocked down by a blow (unk_70). */
#ifdef NON_MATCHING
/* Register allocation: obj and the speed/done locals swap $s0/$s1. */
void func_80056E68(Object *obj) {
    s32 speed = 0;
    s32 done;

    if (obj->unk_170 != func_80056E68) {
        obj->unk_170 = func_80056E68;
        func_80056CDC(obj);
    }
    Obj_SavePos(obj);
    if (obj->unk_58 == -1 || obj->unk_58 == -2) {
        if (D_800BD2D0->unk_A4 == 0x14F) {
            speed = 500;
        }
        obj->unk_68--;
        if (obj->unk_58 == -1) {
            ModelActor_SetAnim(obj, 0x12F, 0x12C);
        } else {
            ModelActor_SetAnim(obj, 0x132, 0x12C);
        }
        ModelActor_AnimLoop(obj);
        speed += 1200;
        if (obj->unk_68 >= 0) {
            obj->vel[0] = func_8001C724(speed, obj->unk_50);
            obj->vel[2] = func_8001C6E4(speed, obj->unk_50);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->unk_138;
            Obj_MoveAndLand(obj, 0);
            obj->unk_138 = gFloorY;
            if (obj->unk_68 > 0) {
                return;
            }
        }
        if (obj->unk_58 == -1) {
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
        obj->unk_58 = -3;
    } else if (obj->unk_58 == -3) {
        done = ModelActor_AnimOnce(obj);
        if (obj->unk_DC == 0 && !(obj->unk_124 < 17.0f) && obj->unk_124 < 22.0f) {
            Actor_PlayFootstep(obj, D_800BCCCC);
            obj->unk_DC = 5;
        }
        if (done == 1) {
            if (obj->unk_B4 <= 0) {
                func_80056B28(obj);
            } else {
                obj->unk_58 = -4;
                if (obj->unk_A4 == 0x12D) {
                    ModelActor_SetAnim(obj, 0x12A, 0x12C);
                } else {
                    ModelActor_SetAnim(obj, 0x129, 0x12C);
                }
            }
        }
    } else if (obj->unk_58 == -4) {
        if (ModelActor_AnimOnce(obj) == 1) {
            if (obj->unk_70 != 0) {
                obj->unk_68 = 0;
                obj->unk_58 = 0;
                obj->unk_170 = func_800568DC;
            } else {
                obj->unk_58 = -5;
                obj->unk_68 = 70;
                DazeFx_Spawn(obj);
            }
        }
    } else if (obj->unk_58 == -5) {
        obj->unk_68--;
        ModelActor_SetAnim(obj, 0x125, 0x100);
        ModelActor_AnimLoop(obj);
        if (obj->unk_68 == 0) {
            obj->unk_58 = 0;
        }
    } else {
        obj->unk_170 = func_800568DC;
    }
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80056E68);
#endif

/* Collision with `other` (NULL for an arrow hit): pushes the two apart within 200; when
 * `damage` hits it (func_8003382C; while knocked down only in phase -5): dies at 0 health
 * unless `knockDown`, is knocked down once its damage taken unk_58 reaches unk_38 or with
 * `knockDown` (sliding away from or along the hitter's facing), else is hurt. Returns 1 when
 * hit. */
#ifdef NON_MATCHING
/* Register allocation: the ROM keeps the size limits and flags in separate saved registers and stack slots (as Cyclops_Collide). */
s32 func_80057144(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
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

    if ((obj->unk_4C.w & 0xFFFF) > 0 || obj->unk_B4 <= 0) {
        return 0;
    }
    if (other != NULL) {
        hitter = other;
        sizeY = 500;
        sizeX = 200;
        sizeZ = 200;
        minDist = 200;
        d = other->unk_FC[0] - obj->unk_FC[0];
        if (sizeX < fabsf(d)) {
            if (damage == 0 || range[0] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        d = other->unk_FC[2] - obj->unk_FC[2];
        if (sizeZ < fabsf(d)) {
            if (damage == 0 || range[2] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        d = other->unk_FC[1] - obj->unk_FC[1];
        if (sizeY < fabsf(d)) {
            if (damage == 0 || range[1] < fabsf(d)) {
                return result;
            }
            push = FALSE;
        }
        dist = Vec3_Distance(other->unk_FC, obj->unk_FC);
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
        hitter = D_800BD2D0;
    }

    if (obj->unk_170 == func_80056E68) {
        hittable &= -(obj->unk_58 == -5);
    }
    if (damage != 0 && hittable && func_8003382C(other, obj, arg8, 0x8000)) {
        obj->unk_28 = 0xC4;
        obj->unk_30 = arg5;
        if (!knockDown && Obj_TakeDamage(other, obj, damage)) {
            obj->unk_28 = 0;
            func_80056CDC(obj);
            func_80056B28(obj);
        } else {
            if (knockDown) {
                Obj_TakeDamage(other, obj, damage);
            }
            if (obj->unk_58 >= obj->unk_38 || knockDown) {
                obj->unk_68 = 0;
                if (Obj_InView(obj, hitter, 0x8000, 0)) {
                    obj->unk_58 = -2;
                    obj->unk_50 = (obj->unk_8 + 0x8000) & 0xFFFF;
                } else {
                    obj->unk_58 = -1;
                    obj->unk_50 = obj->unk_8;
                }
                obj->unk_70 = knockDown;
                func_80056E68(obj);
            } else if (obj->unk_58 == -5 || obj->unk_58 >= 0) {
                obj->unk_58 += damage;
                func_80056D8C(obj);
            }
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/tu_56610", func_80057144);
#endif

/* Destroy callback of the arrow: flags its trail effect (unk_78) to end, then frees the
 * slot as Obj_Free does. */
void Arrow_Destroy(Object *obj) {
    if (obj->type != 0) {
        if (obj->unk_78 != 0) {
            ((Object *)obj->unk_78)->unk_54 = 1;
        }
        obj->update = Obj_NoOp;
        obj->unk_170 = Obj_NoOp;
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

    arrow = func_80026748(0x62);
    arrow->destroy = Arrow_Destroy;
    arrow->unk_C0 = -1;
    arrow->priority = 3;
    arrow->unk_18 = 0xFF;
    arrow->unk_170 = Arrow_Update;
    arrow->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    arrow->type = 0x4A;
    arrow->unk_54 = 0;
    arrow->scale[0] += 64.0f;
    arrow->scale[1] += 64.0f;
    arrow->scale[2] += 64.0f;
    arrow->unk_12C = 75.0f;
    arrow->unk_128 = 150.0f;
    if (gCamera->unk_28 == 2) {
        Audio_PlaySfxAt(0x28, 0, 5000.0f, shooter->unk_FC, 0);
    } else {
        Audio_PlaySfxAt(0x29, 0, 5000.0f, shooter->unk_FC, 0);
    }
    speed = gCameraFov == 27.0f ? 6500 : 4000;
    launchY = shooter->unk_10 == 5 ? 275 : 200;
    arrow->unk_68 = 80;
    if (target == NULL) {
        aimY = 230;
    } else {
        if (target->unk_10 > 0) {
            if (target->unk_10 < 5) {
                aimY = 225;
                goto aimed;
            }
            if (target->unk_10 == 5) {
                aimY = 165;
                goto aimed;
            }
        }
        if (target->type < 0x1E ? target->type >= 0x1C : FALSE) {
            aimY = 0;
            arrow->unk_68 = 250;
        } else {
            aimY = 230;
        }
    }
aimed:
    arrow->unk_58 = aimY;
    arrow->unk_5C = 0;
    arrow->unk_64 = (s32)target;
    arrow->unk_6C = 0;
    arrow->unk_74 = (s32)shooter;
    arrow->unk_60 = D_800BDE08;
    arrow->unk_78 = (s32)ParticleGen_Create(12, 0, 0, 81, 4, 0, arrow, NULL, 100, 10, -1000, (void *)8, 20);
    if (target == NULL) {
        tx = shooter->unk_FC[0] + func_8001C724(500, shooter->unk_8);
        ty = shooter->unk_FC[1] + func_8001C724(500, shooter->unk_4);
        tz = shooter->unk_FC[2] + func_8001C6E4(500, shooter->unk_8);
    } else {
        tx = target->unk_FC[0];
        ty = target->unk_FC[1];
        tz = target->unk_FC[2];
    }
    dir[0] = tx - shooter->unk_FC[0];
    dir[1] = (ty + aimY) - (shooter->unk_FC[1] + launchY);
    dir[2] = tz - shooter->unk_FC[2];
    unused = sqrtf(dir[0] * dir[0] + dir[2] * dir[2]);
    arrow->unk_8 = atan2s(dir[0], dir[2]);
    arrow->unk_C = 0;
    if (gCamera->unk_28 != 3) {
        switch (aim) {
            case -1:
                arrow->unk_4 = -0x2000;
                break;
            case -2:
                arrow->unk_4 = 0;
                break;
            case -3:
                arrow->unk_4 = 0x2000;
                break;
            default:
                arrow->unk_4 = -D_800C8170;
                break;
        }
    } else {
        arrow->unk_4 = D_800C8170;
    }
    arrow->vel[1] = -func_8001C724(speed, arrow->unk_4);
    hspeed = func_8001C6E4(speed, arrow->unk_4);
    arrow->vel[0] = func_8001C724(hspeed, arrow->unk_8);
    arrow->vel[2] = func_8001C6E4(hspeed, arrow->unk_8);
    arrow->accel[0] = 0.0f;
    arrow->accel[2] = 0.0f;
    arrow->accel[1] = -550.0f;
    arrow->unk_FC[0] = shooter->unk_FC[0];
    arrow->unk_FC[1] = arrow->unk_138 = shooter->unk_FC[1] + launchY;
    arrow->unk_FC[2] = shooter->unk_FC[2];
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

    arrow = func_80026748(0x62);
    arrow->destroy = Arrow_Destroy;
    arrow->priority = 3;
    arrow->unk_18 = 0xFF;
    arrow->unk_170 = Arrow_Update;
    arrow->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    arrow->type = 0x4A;
    arrow->unk_54 = 0;
    arrow->scale[0] += 64.0f;
    arrow->scale[1] += 64.0f;
    arrow->scale[2] += 64.0f;
    arrow->unk_12C = 75.0f;
    arrow->unk_128 = 150.0f;
    launchY = shooter->unk_10 == 5 ? 275 : 200;
    if (target != NULL) {
        aimY = target->unk_10 == 5 ? 165 : 225;
    } else {
        aimY = 230;
    }
    arrow->unk_58 = aimY;
    arrow->unk_5C = 0;
    arrow->unk_64 = (s32)target;
    arrow->unk_68 = 80;
    arrow->unk_6C = 0;
    arrow->unk_74 = (s32)shooter;
    arrow->unk_78 = 0;
    arrow->unk_60 = D_800BDE08;
    if (target == NULL) {
        tx = shooter->unk_FC[0] + func_8001C724(500, shooter->unk_8);
        ty = shooter->unk_FC[1] + func_8001C724(500, shooter->unk_4);
        tz = shooter->unk_FC[2] + func_8001C6E4(500, shooter->unk_8);
    } else {
        tx = target->unk_FC[0];
        ty = target->unk_FC[1];
        tz = target->unk_FC[2];
    }
    dir[0] = tx - shooter->unk_FC[0];
    dir[1] = (ty + aimY) - (shooter->unk_FC[1] + launchY);
    dir[2] = tz - shooter->unk_FC[2];
    horiz = sqrtf(dir[0] * dir[0] + dir[2] * dir[2]);
    arrow->unk_8 = atan2s(dir[0], dir[2]);
    arrow->unk_4 = -atan2s(dir[1], horiz);
    arrow->unk_C = 0;
    arrow->vel[1] = -func_8001C724(4000, arrow->unk_4);
    speed = func_8001C6E4(4000, arrow->unk_4);
    arrow->vel[0] = func_8001C724(speed, arrow->unk_8);
    arrow->vel[2] = func_8001C6E4(speed, arrow->unk_8);
    arrow->accel[0] = 0.0f;
    arrow->accel[2] = 0.0f;
    arrow->accel[1] = -550.0f;
    arrow->unk_FC[0] = shooter->unk_FC[0];
    arrow->unk_FC[1] = arrow->unk_138 = shooter->unk_FC[1] + launchY;
    arrow->unk_FC[2] = shooter->unk_FC[2];
    return arrow;
}

/* Arrow update: flies (gravity only while it has no target) towards `unk_64`, or homes on
 * the first object found by Obj_FindNearest; sticks where it lands or hits a wall (wall object
 * type 0x40 gets Spawner_Contact). Within 400 of the target and passing within unk_68 of its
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
    if (arrow->unk_5C == 0) {
        gFloorY = arrow->unk_8C;
        landed = Obj_MoveAndLand(arrow, 0);
        arrow->unk_8C = gFloorY;
    }
    if (landed || gWallObject != 0) {
        if (arrow->unk_5C == 0) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x2B, 0, 5000.0f, arrow->unk_FC, 0);
        }
        arrow->unk_5C = 1;
        arrow->vel[0] = arrow->vel[1] = arrow->vel[2] = 0.0f;
        if (gWallObject != 0 && ((Object *)gWallObject)->type == 0x40) {
            Spawner_Contact((Object *)gWallObject, arrow, 50, 20, 1);
        }
        if (D_800BDE08 - arrow->unk_60 > 60) {
            arrow->destroy(arrow);
        }
        return;
    }

    target = (Object *)arrow->unk_64;
    if (target == NULL) {
        target = Obj_FindNearest(arrow, 14, 30, 1000, 1, 0);
        if (target == NULL || target == gBoss) {
            arrow->unk_58 = 0;
            Obj_ApplyAccel(arrow);
            Obj_ApplyVelocity(arrow);
            if (D_800BDE08 - arrow->unk_60 > 60) {
                arrow->destroy(arrow);
            }
            return;
        }
        switch (target->unk_10) {
            case 1 ... 4:
                arrow->unk_58 = 225;
                break;
            case 5:
                arrow->unk_58 = 165;
                break;
            default:
                if (target->type >= 0x1E) {
                    arrow->unk_58 = 230;
                } else if (target->type < 0x1C) {
                    arrow->unk_58 = 230;
                } else {
                    arrow->unk_58 = 0;
                }
                break;
        }
    }
    if (target == D_800BD2D0 && D_800C818C != 0) {
        Obj_ApplyVelocity(arrow);
        return;
    }

    if (arrow->unk_5C == 0) {
        Obj_ApplyVelocity(arrow);
        pos = arrow->unk_FC;
        targetPos = target->unk_FC;
        dist = Vec3_Distance(pos, targetPos);
        if (dist < 400) {
            x = arrow->unk_FC[0];
            y = arrow->unk_FC[1];
            z = arrow->unk_FC[2];
            vx = arrow->vel[0];
            vy = arrow->vel[1];
            vz = arrow->vel[2];
            Obj_ApplyVelocity(arrow);
            if ((s32)Vec3_Distance(pos, targetPos) >= dist) {
                /* moving away: closest approach is within this step */
                step[0] = arrow->unk_FC[0] - x;
                step[1] = arrow->unk_FC[1] - y;
                step[2] = arrow->unk_FC[2] - z;
                toTarget[0] = target->unk_FC[0] - x;
                toTarget[1] = (target->unk_FC[1] + arrow->unk_58) - y;
                toTarget[2] = target->unk_FC[2] - z;
                targetLen = Vec3_Length(toTarget);
                stepLen = Vec3_Length(step);
                along = targetLen * (Vec3_Dot(step, toTarget) / (targetLen * stepLen));
                if (sqrtf(targetLen * targetLen - along * along) < arrow->unk_68) {
                    Audio_PlaySfxAt(guRandom() % 2 + 0x2B, 0, 9000.0f, targetPos, 0);
                    if (target->type < 0x1E ? target->type < 0x1C : TRUE) {
                        life = 15;
                        ParticleGen_Create(6, (s32)targetPos, 0, 22, 22, 0, (Object *)11,
                                      (Object *)arrow->unk_58, 300, 150, -1300, (void *)life, 1);
                    } else {
                        life = 10;
                        ParticleGen_Create(5, (s32)targetPos, 0, 100, 100, 0, (Object *)40,
                                      (Object *)arrow->unk_58, 700, 300, -1100, (void *)life, 3);
                    }
                    arrow->unk_FC[0] = x + along * step[0] / stepLen;
                    arrow->unk_FC[1] = y + along * step[1] / stepLen;
                    arrow->vel[0] = arrow->vel[1] = arrow->vel[2] = 0.0f;
                    arrow->unk_5C = 1;
                    arrow->unk_FC[2] = z + along * step[2] / stepLen;
                    arrow->unk_70 = arrow->unk_8;
                    arrow->unk_60 = 0;
                    arrow->unk_6C = target->unk_8;
                    D_800BDA34 = 0.0f;
                    D_800C8170 = -0x2000;
                    target->unk_D4 = 1;
                    switch (target->type) {
                        case 0x15:
                            Minotaur_Collide(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x16:
                            Cyclops_Collide(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x18:
                            func_8004E72C(target, NULL, NULL, 0, 50, 20, 0, 0, 1, 1);
                            break;
                        case 0x19:
                            Thief_Contact(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x0F:
                            func_80055308(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x1E:
                            Townsperson_Hit(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x1B:
                            func_80057144(target, NULL, NULL, 0, 50, 20, 0, 0, 1);
                            break;
                        case 0x10:
                            Witch_Contact(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x11:
                            Harpy_Contact(target, NULL, NULL, 0, 50, 20, 0, 1);
                            break;
                        case 0x0D:
                            health = target->unk_B4;
                            if (Obj_TakeDamage(arrow, target, 50)) {
                                arrow->unk_28 = 0;
                            } else {
                                switch (target->unk_10) {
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
                            func_8000FF98(target, 50);
                            D_800BD348->unk_58 = (s32)target;
                            D_800BD348->unk_5C = target->unk_B4;
                            D_800BD348->unk_60 = target->unk_B8;
                            D_800BD348->unk_64 = 160;
                            break;
                    }
                } else {
                    arrow->unk_FC[0] = x;
                    arrow->unk_FC[1] = y;
                    arrow->unk_FC[2] = z;
                    arrow->vel[0] = vx;
                    arrow->vel[1] = vy;
                    arrow->vel[2] = vz;
                }
            } else {
                arrow->unk_FC[0] = x;
                arrow->unk_FC[1] = y;
                arrow->unk_FC[2] = z;
                arrow->vel[0] = vx;
                arrow->vel[1] = vy;
                arrow->vel[2] = vz;
            }
        }
    } else {
        /* stuck in the target */
        switch (target->unk_10) {
            case 1:
            case 2:
                if (target->unk_84 != 0) {
                    arrow->destroy(arrow);
                }
                break;
            case 3:
            case 4:
                if (target->unk_70 != 0) {
                    arrow->destroy(arrow);
                }
                break;
            case 5:
                if (target->unk_70 != 0) {
                    arrow->destroy(arrow);
                }
                break;
        }
        if (target->unk_B4 <= 0) {
            arrow->destroy(arrow);
        } else {
            arrow->unk_FC[0] = target->unk_FC[0];
            arrow->unk_FC[1] = target->unk_FC[1] + arrow->unk_58;
            arrow->unk_FC[2] = target->unk_FC[2];
            arrow->unk_8 = arrow->unk_70 + (target->unk_8 - arrow->unk_6C);
        }
    }
    if (D_800BDE08 - arrow->unk_60 > 80) {
        arrow->destroy(arrow);
    }
}
#else
INCLUDE_ASM("src/game/tu_56610", Arrow_Update);
#endif

/* Footsteps: plays `sfx` (-1: D_800BCCCC; bank 1 for 0x8B) and `sfx + 1` at the two step
 * frames of the walk (0x130/0x134: 13 and 28) and run (0x131: 6 and 18) animations;
 * unk_D8 = step 2 played << 16 | step 1 played. */
void func_80058634(Object *obj, s32 sfx) {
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

INCLUDE_RODATA("src/game/tu_56610", D_80003EE8);
