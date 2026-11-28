#include "common.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/renderstate.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/witch.h"
#include "src/game/vecmath.h"

/* Witch enemy (model slot 0x21, object type 0x10). It rises out of the ground to its spawn
 * height unk_68 and sinks back down by up to unk_12C. unk_58 is the damage taken recently,
 * unk_60 the delay to the next attack, unk_74 the frames left to retreat after a hit, unk_7C
 * the hurt sub-state. */

extern Object *gWitch;
extern s32 D_800BDD5C[];

/* Creates a witch at (x, y, z), sunk below y. */
#ifdef NON_MATCHING
/* Scheduling of the first stores differs (as in Braxis_Create). */
Object *Witch_Create(s32 x, s32 y, s32 z) {
    Object *obj = ModelActor_Create(0x21, x, y, z);

    gWitch = obj;
    obj->priority = 2;
    obj->unk_12C = 350.0f;
    obj->unk_FC[0] = x;
    obj->unk_FC[2] = z;
    obj->unk_18 = 0xFF;
    obj->unk_170 = Witch_Update;
    obj->unk_130 = 0.0f;
    obj->unk_6C = x;
    obj->unk_68 = y;
    obj->unk_70 = z;
    obj->unk_138 = y;
    obj->unk_90 = 0;
    obj->unk_58 = 0;
    obj->unk_60 = 0;
    obj->unk_28 = 0;
    obj->unk_128 = 110.0f;
    obj->unk_FC[1] = y - obj->unk_12C;
    obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_B4 = obj->unk_B8 = 10000;
    obj->type = 0x10;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 16.0f;
    ModelActor_SetAnim(obj, 0x20, 0x100);
    return obj;
}
#else
INCLUDE_ASM("src/game/witch", Witch_Create);
#endif

/* Main state: rises and attacks when the player is close, sinks when far away, and drifts
 * forward while moving. */
void Witch_Update(Object *obj) {
    u8 color[3];
    s32 dist;
    s32 moving = FALSE;
    s32 done;

    if (obj->unk_B4 <= 0) {
        Obj_ReleaseAttackSlot(obj);
        obj->unk_170 = Witch_Defeated;
        Witch_Defeated(obj);
        return;
    }
    Obj_SavePos(obj);
    obj->unk_E0 = 0;
    if (obj->unk_58 > 0) {
        obj->unk_58 -= 2;
        if (obj->unk_58 < 0) {
            obj->unk_58 = 0;
        }
    }

    if (obj->unk_A4 == 0x21) {
        /* Attacking. */
        Obj_TurnToward(obj, D_800BD2D0, 4);
        done = ModelActor_AnimOnce(obj);
        if (obj->unk_DC == 0 && !(obj->unk_124 < 22.0f) && obj->unk_124 < 25.0f) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x76, 0, 4000.0f, obj->unk_FC, 0);
            obj->unk_DC = 3;
        }
        if (!(D_800BDE08 & 0xF) && guRandom() % 3 == 0) {
            Audio_PlaySfxAt(0x5D, 2, 4000.0f, obj->unk_FC, 0);
        }
        obj->vel[0] = func_8001C724(320, obj->unk_8);
        obj->vel[2] = func_8001C6E4(320, obj->unk_8);
        Obj_ApplyVelocity(obj);
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
        obj->unk_138 = gFloorY;
        if (D_800BDCE0 != NULL) {
            color[0] = D_800BDCE0->unk_48;
            color[1] = D_800BDCE0->unk_4C.w;
            color[2] = D_800BDCE0->unk_50;
            if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                color[2] = color[1] = color[0] = 0xFF;
            }
            if (!(D_800BDE08 & 1)) {
                func_8007DA5C(obj, color);
            }
        }
        Obj_BumpActors(obj, 100, 100, 100, 100, 0);
        if (obj->unk_FC[1] > obj->unk_68) {
            func_8000B75C(obj);
            obj->unk_FC[1] = obj->unk_68;
        } else if (obj->unk_FC[1] < obj->unk_68 - obj->unk_12C) {
            func_8000B75C(obj);
            obj->unk_FC[1] = obj->unk_68 - obj->unk_12C;
        }
        if (!done) {
            return;
        }
    } else {
        ModelActor_AnimLoop(obj);
    }

    /* A dead player counts as at least 3100 away. */
    if (D_800BD2D0->unk_B4 <= 0 && Obj_Distance(obj, D_800BD2D0, 1, 1) < 3100) {
        dist = 3100;
    } else {
        dist = Obj_Distance(obj, D_800BD2D0, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, 3000)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    Obj_TurnToward(obj, D_800BD2D0, 4);

    if (dist <= 320) {
        if (obj->unk_60 != 0) {
            obj->unk_60--;
        }
        Witch_Rise(obj, 24);
        if (obj->unk_60 == 0) {
            ModelActor_RestartAnim(obj, 0x21, 0x180);
            obj->unk_60 = RandRange(16, 36);
        } else {
            ModelActor_SetAnim(obj, 0x20, 0x100);
        }
    } else {
        if (dist <= 1400) {
            if (Obj_TakeAttackSlot(obj)) {
                moving = TRUE;
                Witch_Rise(obj, 16);
            }
        } else {
            moving = TRUE;
            Witch_Sink(obj, 24);
        }
        if (D_800BD2D0->unk_B4 <= 0) {
            moving = FALSE;
            Witch_Sink(obj, 8);
        }
        if (moving) {
            if (!(D_800BDE08 & 0xF) && guRandom() % 3 == 0) {
                Audio_PlaySfxAt(0x5D, 2, 4000.0f, obj->unk_FC, 0);
            }
            ModelActor_SetAnim(obj, 0x20, 0x100);
            obj->vel[0] = func_8001C724(600, obj->unk_8);
            obj->vel[2] = func_8001C6E4(600, obj->unk_8);
            Obj_ApplyVelocity(obj);
            gFloorY = obj->unk_138;
            Obj_MoveAndLand(obj, 0);
            obj->unk_138 = gFloorY;
            if (D_800BDCE0 != NULL) {
                color[0] = D_800BDCE0->unk_48;
                color[1] = D_800BDCE0->unk_4C.w;
                color[2] = D_800BDCE0->unk_50;
                if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                    color[2] = color[1] = color[0] = 0xFF;
                }
                if (!(D_800BDE08 & 1)) {
                    func_8007DA5C(obj, color);
                }
            }
        }
    }
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (obj->unk_FC[1] > obj->unk_68) {
        func_8000B75C(obj);
        obj->unk_FC[1] = obj->unk_68;
    } else if (obj->unk_FC[1] < obj->unk_68 - obj->unk_12C) {
        func_8000B75C(obj);
        obj->unk_FC[1] = obj->unk_68 - obj->unk_12C;
    }
}

/* Plays an impact sound that depends on the player character (types 1-2 and 3-4). */
void func_800845C8(Object *obj) {
    s32 type = D_800BD2D0->unk_10;

    if (type == 3 || type == 4) {
        Audio_PlaySfxAt(guRandom() % 4 + 0x7E, 1, 4000.0f, obj->unk_FC, 0);
    } else if (type == 1 || type == 2) {
        Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
    }
}

/* Hurt: hurt animation and hit effect, then retreats backwards while sinking for unk_74
 * frames before returning to Witch_Update. */
void Witch_Hurt(Object *obj) {
    u8 color[3];
    s32 done;

    if (obj->unk_170 != Witch_Hurt) {
        func_8003FD98(obj, 0x22, 0x100);
        func_800845C8(obj);
        obj->unk_170 = Witch_Hurt;
        obj->unk_7C = 0;
        ParticleGen_Create(6, (s32)obj->unk_FC, 0, 16, 16, 0, (Object *)11,
                      (Object *)(s32)(obj->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
    }

    switch (obj->unk_7C) {
        case 0:
            done = ModelActor_AnimOnce(obj);
            if (done == 1) {
                ModelActor_SetAnim(obj, 0x20, 0x100);
                obj->unk_7C = done;
            }
            break;

        case 1:
            ModelActor_AnimLoop(obj);
            if (obj->unk_74 != 0) {
                Obj_SavePos(obj);
                Witch_Sink(obj, 32);
                obj->unk_74--;
                Obj_TurnToward(obj, D_800BD2D0, 4);
                if (!(D_800BDE08 & 0xF) && guRandom() % 3 == 0) {
                    Audio_PlaySfxAt(0x5D, 2, 4000.0f, obj->unk_FC, 0);
                }
                obj->vel[0] = func_8001C724(700, (obj->unk_8 + 0x8000) & 0xFFFF);
                obj->vel[2] = func_8001C6E4(700, (obj->unk_8 + 0x8000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 0);
                obj->unk_138 = gFloorY;
                if (D_800BDCE0 != NULL) {
                    color[0] = D_800BDCE0->unk_48;
                    color[1] = D_800BDCE0->unk_4C.w;
                    color[2] = D_800BDCE0->unk_50;
                    if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                        color[2] = color[1] = color[0] = 0xFF;
                    }
                    if (!(D_800BDE08 & 1)) {
                        func_8007DA5C(obj, color);
                    }
                }
                Obj_BumpActors(obj, 100, 100, 100, 100, 0);
                if (obj->unk_FC[1] > obj->unk_68) {
                    func_8000B75C(obj);
                    obj->unk_FC[1] = obj->unk_68;
                } else if (obj->unk_FC[1] < obj->unk_68 - obj->unk_12C) {
                    func_8000B75C(obj);
                    obj->unk_FC[1] = obj->unk_68 - obj->unk_12C;
                }
            } else {
                obj->unk_170 = Witch_Update;
            }
            break;
    }
}

/* Rises by step, up to the spawn height. */
void Witch_Rise(Object *obj, s32 step) {
    if (obj->unk_FC[1] < obj->unk_68) {
        obj->unk_FC[1] += step;
        if (obj->unk_FC[1] > obj->unk_68) {
            obj->unk_FC[1] = obj->unk_68;
        }
        obj->unk_138 = obj->unk_FC[1];
    }
}

/* Sinks by step, down to unk_12C below the spawn height. */
void Witch_Sink(Object *obj, s32 step) {
    if (obj->unk_FC[1] > obj->unk_68 - obj->unk_12C) {
        obj->unk_FC[1] -= step;
        if (obj->unk_FC[1] < obj->unk_68 - obj->unk_12C) {
            obj->unk_FC[1] = obj->unk_68 - obj->unk_12C;
        }
        obj->unk_138 = obj->unk_FC[1];
    }
}

/* Defeated: counts the kill, plays the hurt animation, then sinks into the ground and
 * destroys itself. */
void Witch_Defeated(Object *obj) {
    if (obj->unk_34 > 0) {
        D_800BDD5C[obj->unk_34]++;
        obj->unk_34 = 0;
    }
    ModelActor_SetAnim(obj, 0x22, 0x100);
    if (ModelActor_AnimOnce(obj) == 1) {
        Witch_Sink(obj, 16);
        if (obj->unk_FC[1] == obj->unk_68 - obj->unk_12C) {
            obj->destroy(obj);
        }
    }
}

/* Contact between the witch and `other` (a player character, or NULL). During its attack
 * animation the witch's attack hits `other` (Obj_TakeDamage with 95). Within 200 (x, z),
 * 600 (y) and distance 200 the pair goes to Obj_PushOut, in the order chosen by `push`;
 * `range` (x, y, z) and `maxDist` extend those limits when `damage` is given. When risen and
 * not retreating the witch then takes `damage` from `other`: defeated, or hurt.
 * Returns bit 0 when the witch was hit, bit 1 when its attack hit `other`. */
#ifdef NON_MATCHING
/* Register allocation differs: the ROM keeps the four range limits in separate saved
 * registers and spills arguments instead. */
s32 Witch_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 push, s32 arg7) {
    s32 canHit = TRUE;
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

    if (obj->unk_B4 <= 0) {
        return 0;
    }
    if (other != NULL) {
        type = other->unk_10;
        if (type == 1 || type == 2) {
            if (other->unk_7C != 0 || D_800BCCD0 != 0) {
                busy = TRUE;
            }
        } else if (type == 3 || type == 4) {
            if (other->unk_50 != 0 || D_800BCCD0 != 0) {
                busy = TRUE;
            }
        } else if (type == 5) {
            if (D_800BCCD0 != 0) {
                busy = TRUE;
            }
        }

        if (obj->unk_170 != func_80034F4C) {
            switch (obj->unk_A4) {
                case 0x21:
                    /* The attack lands between animation times 25 and 33. */
                    if (!(obj->unk_124 < 25.0) && obj->unk_124 < 33.0 && D_800C818C == 0 &&
                        Obj_CanHit(obj, other, 0x6000, 320)) {
                        if (obj->unk_DC == 0 && !busy) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            obj->unk_DC = 4;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150,
                                          -1300, (void *)15, 1);
                        }
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if (Obj_TakeDamage(obj, other, 95) == 0) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                        }
                    }
                    break;

                case 0x20:
                    if (obj->unk_B4 <= 0) {
                        push = FALSE;
                    }
                    break;
            }
        }

        rangeX = 200;
        rangeY = 600;
        rangeZ = 200;
        rangeDist = 200;
        d = other->unk_FC[0] - obj->unk_FC[0];
        if (fabsf(d) > rangeX) {
            if (damage == 0 || fabsf(d) > range[0]) {
                return result;
            }
            inRange = FALSE;
        }
        d = other->unk_FC[2] - obj->unk_FC[2];
        if (fabsf(d) > rangeZ) {
            if (damage == 0 || fabsf(d) > range[2]) {
                return result;
            }
            inRange = FALSE;
        }
        d = other->unk_FC[1] - obj->unk_FC[1];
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

    if (obj->unk_FC[1] < obj->unk_68) {
        canHit = FALSE;
    }
    if (obj->unk_74 > 0) {
        canHit = FALSE;
    }
    if (damage != 0 && canHit && func_8003382C(other, obj, arg7, 0xA000)) {
        obj->unk_28 = 0xC4;
        obj->unk_30 = arg5;
        Obj_ReleaseAttackSlot(obj);
        if (Obj_TakeDamage(other, obj, damage)) {
            obj->unk_28 = 0;
            obj->unk_170 = Witch_Defeated;
            func_800845C8(obj);
            Witch_Defeated(obj);
        } else {
            obj->unk_58 += damage;
            if (obj->unk_58 < 60) {
                obj->unk_74 = 0;
            } else {
                obj->unk_74 = RandRange(30, 90);
            }
            Witch_Hurt(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/witch", Witch_Contact);
#endif
