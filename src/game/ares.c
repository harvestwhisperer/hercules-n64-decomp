#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/dialog.h"
#include "src/game/mojo.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_304C0.h"
#include "src/game/model.h"
#include "src/game/tu_66480.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"

/* Armed humanoid enemies (object type 0x18) built from one model slot `unk_10`: 0xE-0x12,
 * 0x14, 0x15, 0x16 (Ares, the boss) and 0x17-0x20 (town people that turn hostile through a
 * dialog). Each carries a weapon object (unk_5C) with a trail effect (weapon->unk_50).
 * unk_44 is the speed (130 = normal); unk_88 the animation base (0, or 0x28 for models
 * 0x17-0x1C); packed state words: unk_74 = state timer << 16 | state, unk_78 = walk timer
 * << 16 | turn timer, unk_7C low half = turn target, unk_98 = fight timer << 16 | fight move.
 * Ares (unk_9C: 0 normal, 1 summoning waves, 2 split, 3 last stand) splits into three:
 * itself and the two copies sAresCopy1 / sAresCopy2. */

extern s32 gAresWave;          /* Ares wave state */
extern Object *sAresCopy1;      /* Ares copies */
extern Object *sAresCopy2;
extern Object *D_800BCA38[];    /* object of each model slot */
extern Object *D_80145FA0[];
extern s32 D_800BDCE4;
extern s32 D_800BDD5C[];
extern s32 D_80150760[];   /* unk_48 of the town person the dialog turns hostile */
extern s32 gAresWaveKills;          /* enemies of the current wave defeated */

#if defined(VERSION_PAL)
#define SKA(id) ((id) - 30)
#else
#define SKA(id) (id)
#endif

/* Draws the actor, then its weapon (and the weapon's trail while alive); town people still
 * waiting for their dialog draw no weapon. */
void func_8004B750(Object *obj) {
    Object *weapon;

    ModelActor_Draw(obj);
    if (obj->unk_10 >= 0x17 && obj->unk_10 < 0x21 && obj->unk_170 == func_8004F9DC) {
        return;
    }
    weapon = (Object *)obj->unk_5C;
    if (weapon != NULL) {
        weapon->unk_18 = obj->unk_18;
        func_8003EF08(weapon);
        if (obj->unk_B4 > 0) {
            DrawTrailEffect((Object *)weapon->unk_50);
        }
    }
}

/* Draws the actor (func_8003F3F4) and its weapon. */
void func_8004B7D8(Object *obj) {
    Object *weapon = (Object *)obj->unk_5C;

    func_8003F3F4(obj);
    func_8003EF08(weapon);
}

/* Creates the actor with model `model` at (x, y, z), holding weapon model `weaponModel`
 * with a trail effect. */
#ifdef NON_MATCHING
/* The int-to-float conversions of x, y, z are scheduled differently. */
Object *func_8004B80C(s32 x, s32 y, s32 z, s32 weaponModel, s32 model) {
    f32 start[3] = { 0.0f, 0.0f, 1.0f };
    f32 end[3] = { 0.0f, 0.0f, 300.0f };
    u8 color[4] = { 0xFA, 0, 0, 0 };
    Object *obj = ModelActor_Create(model, x, y, z);
    Object *weapon;
    Object *trail;

    D_800BCA38[model] = obj;
    obj->priority = 2;
    obj->unk_FC[0] = x;
    obj->unk_18 = 0xFF;
    obj->unk_2C = 200;
    obj->unk_44 = 100;
    obj->unk_80 = -1;
    obj->unk_84 = -1;
    obj->unk_6C = x;
    obj->unk_FC[1] = y;
    obj->unk_3C = z;
    obj->unk_FC[2] = z;
    obj->unk_138 = y;
    obj->unk_34 = 0;
    obj->unk_74 = 0;
    obj->unk_4C.w = 0;
    obj->unk_60 = 0;
    obj->unk_78 = 0;
    obj->unk_7C = 0;
    obj->unk_88 = 0;
    obj->unk_90 = 0;
    obj->unk_98 = 0;
    obj->unk_9C = 0;
    obj->unk_70 = 0;
    if (model >= 0x17 && model < 0x21) {
        if (IN_RANGE(model, 0x17, 0x1D)) {
            obj->unk_88 = 0x28;
        }
        if (model != 0x1C) {
            obj->unk_170 = func_8004F9DC;
        } else {
            obj->unk_170 = func_8004DA10;
        }
    } else {
        obj->unk_170 = func_8004DA10;
    }
    obj->unk_28 = 0;
    if (model == 0x15 || model == 0x20 || model == 0xE || model == 0x19) {
        obj->unk_14 = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    } else {
        obj->unk_14 = RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0);
    }
    obj->unk_B4 = obj->unk_B8 = 1;
    obj->type = 0x18;
    obj->unk_AC = &D_800BDD40;
    obj->update = func_8004B750;
    obj->unk_8C = -1;
    obj->scale[0] = 16.0f;
    obj->scale[1] = 16.0f;
    obj->scale[2] = 16.0f;

    weapon = func_8000BB28(weaponModel);
    weapon->priority = obj->priority;
    weapon->unk_AC = &D_800BDCE4;
    obj->unk_5C = (s32)weapon;
    color[3] = 0x60;
    start[0] = 0.0f;
    start[1] = 0.0f;
    start[2] = -1.0f;
    end[0] = 0.0f;
    end[1] = 0.0f;
    end[2] = -150.0f;
    switch (model) {
        case 0xE:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->unk_64 = 2200;
            break;
        case 0xF:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->unk_64 = 2200;
            break;
        case 0x10:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->unk_64 = 1200;
            break;
        case 0x11:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->unk_64 = 2200;
            break;
        case 0x12:
            color[0] = 180;
            color[1] = 180;
            color[2] = 180;
            obj->unk_64 = 2200;
            break;
        case 0x17:
        case 0x18:
        case 0x19:
        case 0x1A:
        case 0x1B:
        case 0x1C:
        case 0x1D:
        case 0x1E:
        case 0x1F:
        case 0x20:
            color[0] = 140;
            color[1] = 230;
            color[2] = 140;
            obj->unk_64 = 2200;
            break;
        case 0x14:
            color[0] = 230;
            color[1] = 140;
            color[2] = 140;
            obj->unk_64 = 3000;
            break;
        case 0x15:
            color[0] = 150;
            color[1] = 150;
            color[2] = 210;
            obj->unk_64 = 2200;
            break;
        case 0x16:
            color[0] = 150;
            color[1] = 150;
            color[2] = 210;
            obj->unk_64 = 25000;
            break;
    }
    if (D_800BCC58 == 0x2D) {
        obj->unk_64 = 20000;
    }
    trail = TrailEffect_Create(&D_800BDCE4, start, end, color, 4);
    trail->unk_170 = func_8004BF44;
    trail->unk_2C = (s32)obj;
    trail->update = Obj_NoOp;
    weapon->unk_50 = (s32)trail;
    ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0xA0);
    obj->unk_128 = 200.0f;
    obj->unk_12C = 300.0f;
    obj->unk_130 = 125.0f;
    return obj;
}
#else
INCLUDE_RODATA("src/game/ares", D_80003280);

INCLUDE_RODATA("src/game/ares", D_8000328C);

INCLUDE_RODATA("src/game/ares", D_80003298);

INCLUDE_ASM("src/game/ares", func_8004B80C);
#endif

/* Defeated: fall animation (on the back or front when it lands that way, else 0xC3), then
 * fades out and frees itself and its weapon. Counts the kill (D_800BDD5C[unk_34], and in
 * area 0x2D the Ares wave counter); Ares makes its copies fade too and starts
 * "DLSTR06_ARES_DEFEATED" if the player is alive. */
void func_8004BC6C(Object *obj) {
    s32 isAres = FALSE;
    s32 done;
    Object *weapon;

    if (obj->unk_10 != 0x16 || obj->unk_9C == 3) {
        if (obj->unk_10 == 0x16) {
            if (sAresCopy1->unk_170 != Ares_CopyVanish) {
                sAresCopy1->unk_170 = Ares_CopyVanish;
                sAresCopy2->unk_170 = Ares_CopyVanish;
            }
            if (obj->unk_170 != func_8004BC6C) {
                obj->unk_170 = func_8004BC6C;
                Audio_PlaySfxAt(guRandom() % 2 + 0x35, 2, 6000.0f, obj->unk_FC, 0);
            }
        } else if (obj->unk_170 != func_8004BC6C) {
            obj->unk_170 = func_8004BC6C;
            if (obj->unk_10 == 0x15) {
                Audio_PlaySfxAt(0x54, 2, 5000.0f, obj->unk_FC, 0);
            }
        }
        if (obj->unk_10 != 0x16 && obj->unk_34 > 0) {
            D_800BDD5C[obj->unk_34]++;
            obj->unk_34 = 0;
        }
    }
    done = ModelActor_AnimOnce(obj);
    if (obj->unk_A4 != obj->unk_88 + 0xCC && obj->unk_A4 != obj->unk_88 + 0xCD
        && obj->unk_A4 != obj->unk_88 + 0xC3) {
        if (RandRange(-1, 7) != 0) {
            if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCC, 0x180);
            } else if (Obj_CanMoveForward(obj)) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCD, 0x180);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xC3, 0x80);
            }
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC3, 0x80);
        }
    }
    if (done == 1) {
        weapon = (Object *)obj->unk_5C;
        obj->priority = 8;
        obj->unk_18 -= 6;
        if (weapon != NULL) {
            weapon->priority = 8;
            weapon->unk_18 = obj->unk_18;
        }
    }
    if (obj->unk_18 <= 0) {
        if (obj->unk_10 == 0x16) {
            isAres = TRUE;
        } else if (D_800BCC58 == 0x2D) {
            gAresWaveKills++;
        }
        obj->unk_18 = 0;
        Obj_DropItem(obj);
        weapon = (Object *)obj->unk_5C;
        if (weapon != NULL) {
            weapon->destroy(weapon);
        }
        obj->destroy(obj);
        if (isAres) {
            if (sAresCopy1 != NULL && sAresCopy2 != NULL && sAresCopy1->unk_170 != Ares_CopyVanish) {
                sAresCopy1->unk_170 = Ares_CopyVanish;
                sAresCopy2->unk_170 = Ares_CopyVanish;
            }
            if (D_800BD2D0->unk_B4 > 0) {
                Dialog_LoadByName("DLSTR06_ARES_DEFEATED");
            }
        }
    }
}

/* Weapon trail (unk_2C = owner): freed with its owner; drawn (unk_50 = 0xFFFF) during the
 * owner's attack animations unless unk_50 is -40, which other animations turn into -60. */
void func_8004BF44(Object *trail) {
    Object *owner = (Object *)trail->unk_2C;

    if (owner == NULL || owner->unk_B4 <= 0) {
        trail->destroy(trail);
        return;
    }
    switch (owner->unk_A4) {
        case 0xC0:
        case 0xC1:
        case 0xD1:
        case 0xD2:
        case 0xD3:
        case 0xD4:
        case 0xDB:
        case 0xDC:
        case 0xE8:
        case 0xE9:
        case 0xF9:
        case 0xFA:
        case 0xFB:
        case 0xFC:
            if (trail->unk_50 == -40) {
                break;
            }
            trail->unk_50 = 0xFFFF;
            /* fallthrough */
        default:
            if (trail->unk_50 == -40) {
                trail->unk_50 = -60;
            }
            break;
    }
}

/* Wanders around (homeX, homeZ) within `radius` (and its sector unk_80, if any): walks with
 * random turns, heads back when outside; faces the player instead while within unk_64 and
 * the player's unk_44 > 30. */
#ifdef NON_MATCHING
/* Callee-saved register allocation differs (obj/radius and the two timers swap $s registers). */
void func_8004BFD8(Object *obj, s32 radius, s32 homeX, s32 homeZ) {
    f32 speed = obj->unk_44 / 130.0f;
    s32 walkTimer;
    s32 turnTimer;
    s32 hi7C;
    s32 facing;
    s32 state;
    s32 anim;
    s32 animSpeed;
    f32 dx;
    f32 dz;
    s32 dist;
    s32 fwd;

    Obj_ReleaseAttackSlot(obj);
    walkTimer = (u32)obj->unk_78 >> 16;
    turnTimer = obj->unk_78 & 0xFFFF;
    facing = obj->unk_7C & 0xFFFF;
    hi7C = (u32)obj->unk_7C >> 16;
    state = obj->unk_74 & 0xFFFF;
    animSpeed = 0;

    if (obj->unk_64 >= obj->unk_B0 && D_800BD2D0->unk_44 > 30) {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 15.0f);
        ModelActor_SetAnim(obj, obj->unk_88 + 0xBE, 0xA0);
        obj->unk_7C = (hi7C << 16) | facing;
        return;
    }
    if (walkTimer > 0) {
        anim = obj->unk_A4;
        walkTimer--;
        if (state == 4) {
            anim = obj->unk_88 + 0xB9;
            animSpeed = speed * 160.0f;
        }
        if (anim == obj->unk_88 + 0xB9) {
            dx = obj->unk_FC[0] - homeX;
            dz = obj->unk_FC[2] - homeZ;
            dist = sqrtf(dx * dx + dz * dz);
            if (turnTimer != 0) {
                turnTimer--;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 15.0f);
            } else if (dist > radius) {
                turnTimer = RandRange(190, 400);
                facing = atan2s(dx, dz) & 0xFFFF;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 10.0f);
            } else {
                turnTimer = RandRange(70, 190);
                facing = (obj->unk_8 + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 15.0f);
            }
            if (obj->unk_80 >= 0) {
                fwd = speed * 120.0f;
                obj->vel[0] = func_8001C724(fwd, obj->unk_8) * 2;
                obj->vel[2] = func_8001C6E4(fwd, obj->unk_8) * 2;
                Obj_ApplyVelocity(obj);
                if (!ObjectisInSector(obj, obj->unk_80)
                    && !PointInCone(obj->unk_FC[0], obj->unk_FC[2], (facing + 0x8000) & 0xFFFF, homeX, homeZ,
                                      0x4000)) {
                    turnTimer = RandRange(100, 210);
                    facing = atan2s(dx, dz) & 0xFFFF;
                    obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 10.0f);
                    Obj_RestorePos(obj);
                    obj->vel[0] = func_8001C724(fwd, obj->unk_8) * 2;
                    obj->vel[2] = func_8001C6E4(fwd, obj->unk_8) * 2;
                    Obj_ApplyVelocity(obj);
                }
            } else {
                fwd = speed * 120.0f;
                obj->vel[0] = func_8001C724(fwd, obj->unk_8) * 2;
                obj->vel[2] = func_8001C6E4(fwd, obj->unk_8) * 2;
                Obj_ApplyVelocity(obj);
            }
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
                Obj_TurnToward(obj, D_800BD2D0, 4);
                animSpeed = 0xA0;
                anim = obj->unk_88 + 0xBF;
            }
        }
        if (animSpeed != 0) {
            ModelActor_SetAnim(obj, anim, animSpeed);
        }
    } else if (state == 3) {
        if (obj->unk_A4 == obj->unk_88 + 0xC2) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xB9, speed * 160.0f);
            facing = (obj->unk_8 + 0x8000) & 0xFFFF;
            turnTimer = RandRange(130, 160);
            walkTimer = RandRange(30, 40);
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0xA0);
            walkTimer = RandRange(20, 50);
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xB9, speed * 160.0f);
        } else {
            if (state == 4) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xB9, speed * 160.0f);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0xA0);
            }
            turnTimer = 0;
        }
        walkTimer = RandRange(20, 110);
    }
    if (state == 3 && obj->unk_A4 == obj->unk_88 + 0xBF) {
        obj->unk_74 &= 0xFFFF0000;
    }
    obj->unk_7C = (hi7C << 16) | facing;
    obj->unk_78 = (walkTimer << 16) | turnTimer;
}
#else
INCLUDE_ASM("src/game/ares", func_8004BFD8);
#endif

/* Fights the player at distance `dist`: runs at them beyond 900; between 265 and 900
 * approaches, circles (moves 3/4/5: back, left, right) or lunges (0xD3/0xD4) while the
 * player's unk_C4 < 0xA80; closer, attacks (func_8004FE40) or turns towards the player. */
#ifdef NON_MATCHING
/* Register allocation and the sharing of the RandRange tails in move 0 differ. */
void func_8004C5A8(Object *obj, s32 dist) {
    s32 anim;
    s32 animSpeed = 0;
    s32 lunge = FALSE;
    s32 move = obj->unk_98 & 0xFFFF;
    s32 timer = (u32)obj->unk_98 >> 16;
    f32 speed = obj->unk_44 / 130.0f;
    s32 fwd;
    s32 angle;

    if (dist > 900) {
        anim = obj->unk_88 + 0xC2;
        animSpeed = speed * 256.0f;
        timer = 0;
        angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 3.0f);
        move = 0;
        fwd = speed * 1000.0f;
        obj->vel[0] = func_8001C724(fwd, obj->unk_8);
        obj->vel[2] = func_8001C6E4(fwd, obj->unk_8);
        Obj_ApplyVelocity(obj);
    } else if (dist > 265) {
        if (obj->unk_60 == 0) {
            obj->unk_60 = RandRange(10, 20);
        }
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                move = 0;
            }
        }
        switch (move) {
            case 0:
                if (Obj_TakeAttackSlot(obj)) {
                    move = 1;
                    if (RandRange(0, 3) != 0) {
                        timer = RandRange(5, 15);
                    } else if (dist > 500) {
                        Obj_SavePos(obj);
                        fwd = speed * 460.0f;
                        obj->vel[0] = func_8001C724(fwd, obj->unk_8);
                        obj->vel[2] = func_8001C6E4(fwd, obj->unk_8);
                        Obj_ApplyVelocity(obj);
                        move = 1;
                        if (Obj_InSectorKind(obj, 4)) {
                            timer = RandRange(5, 15);
                        } else {
                            move = 2;
                            timer = RandRange(5, 10);
                        }
                        func_8000B75C(obj);
                    } else {
                        timer = RandRange(5, 10);
                    }
                } else {
                    timer = RandRange(10, 20);
                    move = (guRandom() & 1) ? 4 : 5;
                }
                break;
            case 1:
                Obj_TurnToward(obj, D_800BD2D0, 4);
                anim = obj->unk_88 + 0xBA;
                animSpeed = speed * 256.0f;
                fwd = speed * 460.0f;
                obj->vel[0] = func_8001C724(fwd, obj->unk_8);
                obj->vel[2] = func_8001C6E4(fwd, obj->unk_8);
                Obj_ApplyVelocity(obj);
                break;
            case 2:
                if (D_800BD2D0->unk_C4 < 0xA80) {
                    animSpeed = 0x100;
                    if (guRandom() & 1) {
                        lunge = TRUE;
                        anim = obj->unk_88 + 0xD3;
                    } else {
                        lunge = TRUE;
                        anim = obj->unk_88 + 0xD4;
                    }
                    timer = 0;
                    move = 0;
                    if (obj->unk_10 == 0x16) {
                        Audio_PlaySfxAt(guRandom() % 4 + 0x30, 2, 6000.0f, obj->unk_FC, 0);
                    } else if (obj->unk_10 == 0x15) {
                        Audio_PlaySfxAt(guRandom() % 4 + 0x50, 2, 6000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 3 + 0x4B, 1, 4000.0f, obj->unk_FC, 0);
                    }
                } else {
                    angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
                    if (obj->unk_10 != 0x16) {
                        obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 15.0f);
                    } else {
                        obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 10.0f);
                    }
                    animSpeed = 0xA0;
                    anim = obj->unk_88 + 0xBE;
                }
                break;
            case 3:
                anim = obj->unk_88 + 0xBB;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, D_800BD2D0, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = func_8001C724(fwd, (obj->unk_8 + 0x8000) & 0xFFFF);
                obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 + 0x8000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
            case 4:
                anim = obj->unk_88 + 0xBC;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, D_800BD2D0, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = func_8001C724(fwd, (obj->unk_8 - 0x4000) & 0xFFFF);
                obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 - 0x4000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
            case 5:
                anim = obj->unk_88 + 0xBD;
                animSpeed = speed * 256.0f;
                Obj_TurnToward(obj, D_800BD2D0, 4);
                fwd = speed * 460.0f;
                obj->vel[0] = func_8001C724(fwd, (obj->unk_8 + 0x4000) & 0xFFFF);
                obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 + 0x4000) & 0xFFFF);
                Obj_ApplyVelocity(obj);
                break;
        }
    } else if (move == 4 || move == 5 || move == 3) {
        if (timer != 0) {
            timer--;
            if (timer == 0) {
                move = 0;
            }
        }
        Obj_TurnToward(obj, D_800BD2D0, 4);
        if (move == 5) {
            anim = obj->unk_88 + 0xBD;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = func_8001C724(fwd, (obj->unk_8 + 0x4000) & 0xFFFF);
            obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 + 0x4000) & 0xFFFF);
        } else if (move == 3) {
            anim = obj->unk_88 + 0xBB;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = func_8001C724(fwd, (obj->unk_8 + 0x8000) & 0xFFFF);
            obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 + 0x8000) & 0xFFFF);
        } else {
            anim = obj->unk_88 + 0xBC;
            animSpeed = speed * 256.0f;
            fwd = speed * 460.0f;
            obj->vel[0] = func_8001C724(fwd, (obj->unk_8 - 0x4000) & 0xFFFF);
            obj->vel[2] = func_8001C6E4(fwd, (obj->unk_8 - 0x4000) & 0xFFFF);
        }
        Obj_ApplyVelocity(obj);
    } else {
        timer = 0;
        move = 0;
        if (D_800BD2D0->unk_C4 < 0xA80) {
            if (func_8004FE40(obj, speed)) {
                timer = (u32)obj->unk_98 >> 16;
                move = obj->unk_98 & 0xFFFF;
            }
        } else {
            if (obj->unk_60 == 0) {
                obj->unk_60 = RandRange(8, 16);
            }
            angle = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
            if (obj->unk_10 != 0x16) {
                obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 10.0f);
            } else {
                obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed * 8.0f);
            }
            animSpeed = 0xA0;
            anim = obj->unk_88 + 0xBE;
        }
    }
    if (Obj_InSectorKind(obj, 4)) {
        func_8000B730(obj);
        Obj_TurnToward(obj, D_800BD2D0, 4);
        if (guRandom() % 100 != 0) {
            animSpeed = 0xA0;
            anim = obj->unk_88 + 0xBF;
        } else {
            if (guRandom() % 3 == 0) {
                anim = obj->unk_88 + 0xC5;
            } else {
                anim = obj->unk_88 + 0xC4;
            }
            animSpeed = 0x100;
        }
    }
    if (animSpeed != 0) {
        if (lunge) {
            ModelActor_RestartAnim(obj, anim, animSpeed);
        } else {
            ModelActor_SetAnim(obj, anim, animSpeed);
        }
    }
    obj->unk_98 = (timer << 16) | move;
}
#else
INCLUDE_ASM("src/game/ares", func_8004C5A8);
#endif

/* Hit sounds: the player's cry (by player type; fixed for models 0x14/0x15) and the
 * actor's own cry by model. */
void func_8004CF28(Object *obj) {
    s32 fx;
    s32 bank = 0;

    switch (obj->unk_10) {
        case 0x14:
            fx = 0x74;
            if (D_800BD2D0->unk_10 == 3 || D_800BD2D0->unk_10 == 4) {
                fx = 0x81;
            }
            break;
        case 0x15:
            fx = 0x66;
            break;
        default:
            if (D_800BD2D0->unk_10 == 3 || D_800BD2D0->unk_10 == 4) {
                fx = guRandom() % 4 + 0x7E;
                bank = 1;
            } else if (D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) {
                fx = guRandom() % 2 + 0x72;
            }
            break;
    }
    Audio_PlaySfxAt(fx, bank, 4000.0f, obj->unk_FC, 0);
    if (obj->unk_10 == 0x14) {
        Audio_PlaySfxAt(guRandom() % 3 + 0x71, 1, 4000.0f, obj->unk_FC, 0);
    } else if (obj->unk_10 == 0x16) {
        Audio_PlaySfxAt(guRandom() % 3 + 0x37, 2, 6000.0f, obj->unk_FC, 0);
    } else if (obj->unk_10 == 0x15) {
        Audio_PlaySfxAt(guRandom() % 3 + 0x57, 2, 4000.0f, obj->unk_FC, 0);
    } else {
        Audio_PlaySfxAt(guRandom() % 9 + 0x55, 1, 4000.0f, obj->unk_FC, 0);
    }
}

/* Hurt: hurt animation, hit sounds and a hit effect; when it ends goes back to
 * func_8004DA10. Ares at half health or less starts summoning (Ares_SummonWaves) instead. */
void func_8004D178(Object *obj) {
    f32 speed = obj->unk_44 / 130.0f;
    s32 done;
    s32 anim;

    Obj_SavePos(obj);
    if (obj->unk_170 != func_8004D178) {
        if (obj->unk_10 == 0x16 && obj->unk_9C == 0 && obj->unk_B8 / 2 >= obj->unk_B4) {
            Ares_SummonWaves(obj);
            return;
        }
        anim = guRandom() % 2 + 0xC7;
        ModelActor_SetAnim(obj, obj->unk_88 + anim, speed * 128.0f);
        func_8004CF28(obj);
        obj->unk_170 = func_8004D178;
        ParticleGen_Create(6, (s32)obj->unk_FC, 0, 16, 16, 0, (Object *)11, (Object *)(s32)(obj->unk_12C - 50.0f),
                      300, 150, -1300, (void *)15, 1);
    }
    done = ModelActor_AnimOnce(obj);
    obj->unk_68 = 0;
    if (done == 1) {
        obj->unk_7C = 0;
        obj->unk_78 = 0;
        obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
        if (obj->unk_10 == 0x16) {
            if (obj->unk_9C == done) {
                obj->unk_170 = Ares_SummonWaves;
            } else if (obj->unk_9C == 2) {
                obj->unk_170 = Ares_Split;
            } else {
                obj->unk_170 = func_8004DA10;
            }
        }
        /* Overrides Ares' choice above. */
        obj->unk_170 = func_8004DA10;
    }
}

/* Knocked down: slides along unk_50 (back or forward, unk_58 -1/-2) for unk_68 frames, falls
 * (0xCC/0xCD, unk_58 -3), gets up (0xCE/0xCF, -4); dies (func_8004BC6C) if out of health; then
 * stays dazed for 70 frames (0xCA, -5) unless unk_70 is set. Cries when falling far. */
void func_8004D368(Object *obj) {
    s32 extra = 0;
    f32 speed = obj->unk_44 / 130.0f;
    s32 slide;
    s32 done;

    if (obj->unk_170 != func_8004D368) {
        obj->unk_170 = func_8004D368;
        func_8004CF28(obj);
    }
    Obj_SavePos(obj);
    Obj_ReleaseAttackSlot(obj);
    if (obj->unk_10 == 0x16 && obj->unk_9C == 0 && obj->unk_B8 / 2 >= obj->unk_B4) {
        Ares_SummonWaves(obj);
        return;
    }
    obj->unk_98 = (RandRange(30, 50) << 16) | 3;
    if (obj->unk_58 == -1 || obj->unk_58 == -2) {
        if (D_800BD2D0->unk_A4 == 0x14F) {
            extra = 500;
        }
        obj->unk_68--;
        if (obj->unk_58 == -1) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC6, 0x100);
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xCB, 0x100);
        }
        slide = extra + 1200;
        ModelActor_AnimLoop(obj);
        obj->vel[0] = func_8001C724(slide, obj->unk_50);
        obj->vel[2] = func_8001C6E4(slide, obj->unk_50);
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            func_8000B730(obj);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
        Actor_FloorHazard(obj);
        if (obj->unk_68 <= 0) {
            if (obj->unk_58 == -1) {
                if (!Obj_CanMoveForward(obj)) {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xCC, 0x180);
                } else {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xCD, 0x180);
                }
            } else if (Obj_CanMoveBack(obj)) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCC, 0x180);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCD, 0x180);
            }
            obj->unk_58 = -3;
        }
    } else if (obj->unk_58 == -3) {
        if (ModelActor_AnimOnce(obj) == 1) {
            if (obj->unk_B4 <= 0) {
                func_8004BC6C(obj);
                return;
            }
            obj->unk_58 = -4;
            if (obj->unk_A4 == obj->unk_88 + 0xCD) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCF, speed * 256.0f);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xCE, speed * 256.0f);
            }
        }
    } else if (obj->unk_58 == -4) {
        done = ModelActor_AnimOnce(obj);
        if (done == 1) {
            if (obj->unk_70 != 0) {
                obj->unk_68 = 0;
                obj->unk_58 = 0;
                if (obj->unk_10 == 0x16 && obj->unk_9C == done) {
                    obj->unk_170 = Ares_SummonWaves;
                } else if (obj->unk_10 == 0x16 && obj->unk_9C == 2) {
                    obj->unk_170 = Ares_Split;
                } else {
                    obj->unk_170 = func_8004DA10;
                }
            } else {
                obj->unk_58 = -5;
                obj->unk_68 = 70;
                DazeFx_Spawn(obj);
            }
        }
    } else if (obj->unk_58 == -5) {
        obj->unk_68--;
        ModelActor_SetAnim(obj, obj->unk_88 + 0xCA, 0x100);
        ModelActor_AnimLoop(obj);
        if (obj->unk_68 == 0) {
            obj->unk_58 = 0;
        }
    } else {
        if (obj->unk_10 == 0x16 && obj->unk_9C == 1) {
            obj->unk_170 = Ares_SummonWaves;
        } else if (obj->unk_10 == 0x16 && obj->unk_9C == 2) {
            obj->unk_170 = Ares_Split;
        } else {
            obj->unk_170 = func_8004DA10;
        }
    }
    if (obj->unk_FC[1] - obj->unk_138 > 1300.0f) {
        if (obj->unk_10 == 0x15) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x55, 2, 6000.0f, obj->unk_FC, 0);
        } else if (guRandom() & 1) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x4E, 1, 5000.0f, obj->unk_FC, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + 0x6B, 1, 5000.0f, obj->unk_FC, 0);
        }
    }
}

/* Player out of reach: stands turning towards the player (state 2 for 40 frames, then 1);
 * from other states goes back to wandering (state 4, func_8004BFD8). */
void func_8004D82C(Object *obj) {
    f32 speed = obj->unk_44 / 130.0f;
    s32 facing;
    s32 turnTimer;
    s32 state;
    s32 stateTimer;
    s32 hi7C;
    s32 hi78;
    s32 heading;

    Obj_ReleaseAttackSlot(obj);
    facing = obj->unk_7C & 0xFFFF;
    turnTimer = obj->unk_78 & 0xFFFF;
    state = obj->unk_74 & 0xFFFF;
    stateTimer = (u32)obj->unk_74 >> 16;
    hi7C = (u32)obj->unk_7C >> 16;
    hi78 = (u32)obj->unk_78 >> 16;
    if (state == 3) {
        state = 2;
        stateTimer = 40;
        turnTimer = 0;
    } else if (state != 2) {
        obj->unk_74 = state = 4;
        func_8004BFD8(obj, obj->unk_40, obj->unk_6C, obj->unk_3C);
        return;
    } else {
        stateTimer--;
        if (stateTimer <= 0) {
            state = 1;
        }
    }
    obj->unk_74 = (stateTimer << 16) | state;
    if (turnTimer != 0) {
        heading = obj->unk_8 & 0xFFFF;
        turnTimer--;
        if (facing + 0x2000 >= heading && heading >= facing - 0x2000) {
            turnTimer = 0;
        } else {
            if (obj->unk_10 == 0x16) {
                obj->unk_8 = AngleApproach(facing, heading, speed * 8.0f);
            } else {
                obj->unk_8 = AngleApproach(facing, heading, speed * 10.0f);
            }
            ModelActor_SetAnim(obj, obj->unk_88 + 0xBE, 0xA0);
        }
    } else {
        facing = atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0], obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF;
        heading = obj->unk_8 & 0xFFFF;
        if (obj->unk_10 == 0x16) {
            obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, heading, speed * 8.0f);
        } else {
            obj->unk_8 = AngleApproach((facing + 0x8000) & 0xFFFF, heading, speed * 10.0f);
        }
        ModelActor_SetAnim(obj, obj->unk_88 + 0xBE, 0xA0);
    }
    obj->unk_7C = (hi7C << 16) | facing;
    obj->unk_78 = (hi78 << 16) | turnTimer;
}

/* Main state: finishes attack moves (moving during the lunges 0xD1-0xD4/0xDB with
 * footsteps, swing sounds), celebrates when the player is dead, otherwise wanders
 * (func_8004BFD8) beyond unk_64, fights (func_8004C5A8) when facing the player or alerted
 * (unk_D4), else turns to them (func_8004D82C). The first time it engages, a war cry by
 * model. Ares regenerates 5 health per frame while unk_34 < 0 and starts summoning
 * (Ares_SummonWaves) at half health. */
void func_8004DA10(Object *obj) {
    s32 done;
    s32 dist;

    if (obj->unk_B4 <= 0) {
        Obj_ReleaseAttackSlot(obj);
        func_8004BC6C(obj);
        return;
    }
    if (obj->unk_10 == 0x16) {
        if (obj->unk_9C == 0 && obj->unk_B8 / 2 >= obj->unk_B4) {
            Ares_SummonWaves(obj);
            return;
        }
        if (obj->unk_34 < 0) {
            obj->unk_B4 += 5;
            if (obj->unk_B4 >= obj->unk_B8) {
                obj->unk_B4 = obj->unk_B8;
            }
        }
    }
    Obj_SavePos(obj);
    obj->unk_68 = 0;
    obj->unk_E0 = 0;
    if (obj->unk_58 > 0) {
        obj->unk_58 -= 2;
        if (obj->unk_58 < 0) {
            obj->unk_58 = 0;
        }
    } else {
        obj->unk_58 = 0;
    }

    switch (obj->unk_A4) {
        case 0xC0:
        case 0xC1:
        case 0xC4:
        case 0xC5:
        case 0xD0:
        case 0xD1:
        case 0xD2:
        case 0xD3:
        case 0xD4:
        case 0xD9:
        case 0xDA:
        case 0xDB:
        case 0xDC:
        case 0xE8:
        case 0xE9:
        case 0xEC:
        case 0xED:
        case 0xF8:
        case 0xF9:
        case 0xFA:
        case 0xFB:
        case 0xFC:
            done = ModelActor_AnimOnce(obj);
            break;
        default:
            done = ModelActor_AnimLoop(obj);
            break;
    }
    func_80050528(obj);

    if (!done) {
        switch (obj->unk_A4) {
            case 0xD1:
            case 0xD2:
            case 0xF9:
            case 0xFA:
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 0);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->unk_10 == 0x14) {
                    func_80050A0C(obj, 0x49, 0);
                } else if (obj->unk_10 == 0x15) {
                    func_80050A0C(obj, 0x5A, 2);
                } else if (gFloorObject != NULL) {
                    func_80050A0C(obj, gFloorObject->unk_D8, 0);
                } else {
                    func_80050A0C(obj, D_800BCCCC, 0);
                }
                if (obj->unk_DC == 0
                    && ((obj->unk_124 >= 13.0f && obj->unk_124 <= 16.0f)
                        || (obj->unk_124 >= 25.0f && obj->unk_124 <= 28.0f))) {
                    if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                        Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                    }
                    obj->unk_DC = 3;
                }
                if (obj->unk_FC[1] - obj->unk_138 > 1300.0f) {
                    if (obj->unk_10 == 0x15) {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x55, 2, 6000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x4E, 1, 5000.0f, obj->unk_FC, 0);
                    }
                }
                return;
            case 0xDB:
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 0);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->unk_10 == 0x14) {
                    func_80050A0C(obj, 0x49, 0);
                } else if (obj->unk_10 == 0x15) {
                    func_80050A0C(obj, 0x5A, 2);
                } else if (gFloorObject != NULL) {
                    func_80050A0C(obj, gFloorObject->unk_D8, 0);
                } else {
                    func_80050A0C(obj, D_800BCCCC, 0);
                }
                if (obj->unk_DC == 0
                    && ((obj->unk_124 >= 7.0f && obj->unk_124 <= 11.0f)
                        || (obj->unk_124 >= 23.0f && obj->unk_124 <= 27.0f))) {
                    if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                        Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                    }
                    obj->unk_DC = 4;
                }
                if (obj->unk_FC[1] - obj->unk_138 > 1300.0f) {
                    if (obj->unk_10 == 0x15) {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x55, 2, 6000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x4E, 1, 5000.0f, obj->unk_FC, 0);
                    }
                }
                return;
            case 0xDC:
                if (obj->unk_DC == 0
                    && ((obj->unk_124 >= 11.0f && obj->unk_124 <= 14.0f)
                        || (obj->unk_124 >= 21.0f && obj->unk_124 <= 24.0f))) {
                    if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                        Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                    }
                    obj->unk_DC = 3;
                }
                return;
            case 0xD3:
            case 0xD4:
            case 0xFB:
            case 0xFC:
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 0);
                obj->unk_FC[1] = obj->unk_138 = gFloorY;
                Actor_FloorHazard(obj);
                Obj_BumpActors(obj, 150, 300, 150, 150, 0);
                if (obj->unk_10 == 0x14) {
                    func_80050A0C(obj, 0x49, 0);
                } else if (obj->unk_10 == 0x15) {
                    func_80050A0C(obj, 0x5A, 2);
                } else if (gFloorObject != NULL) {
                    func_80050A0C(obj, gFloorObject->unk_D8, 0);
                } else {
                    func_80050A0C(obj, D_800BCCCC, 0);
                }
                if (obj->unk_DC == 0) {
                    if (obj->unk_A4 == 0xD4 || obj->unk_A4 == 0xFC) {
                        if (obj->unk_124 >= 7.0f && obj->unk_124 <= 11.0f) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 3;
                        }
                    } else if (obj->unk_124 >= 3.0f && obj->unk_124 <= 7.0f) {
                        if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                            Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                        } else {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                        }
                        obj->unk_DC = 3;
                    }
                }
                if (obj->unk_FC[1] - obj->unk_138 > 1300.0f) {
                    if (obj->unk_10 == 0x15) {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x55, 2, 6000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x4E, 1, 5000.0f, obj->unk_FC, 0);
                    }
                }
                return;
            case 0xC0:
            case 0xE8:
                if (obj->unk_DC == 0 && obj->unk_124 >= 2.0f && obj->unk_124 <= 5.0f) {
                    if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                        Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                    }
                    obj->unk_DC = 3;
                }
                return;
            case 0xC1:
            case 0xE9:
                if (obj->unk_DC == 0 && obj->unk_124 >= 4.0f && obj->unk_124 <= 7.0f) {
                    if (((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                        Audio_PlaySfxAt(0x2F, 0, 4000.0f, obj->unk_FC, 0);
                    } else {
                        Audio_PlaySfxAt(guRandom() % 2 + 0x88, 0, 4000.0f, obj->unk_FC, 0);
                    }
                    obj->unk_DC = 3;
                }
                return;
            case 0xC4:
            case 0xC5:
            case 0xD0:
            case 0xD9:
            case 0xDA:
            case 0xEC:
            case 0xED:
            case 0xF8:
                return;
        }
    } else {
        switch (obj->unk_A4) {
            case 0xD1:
            case 0xDB:
                if (D_800BD2D0->unk_B4 <= 0) {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
                    return;
                }
                obj->unk_60 = RandRange(8, 20);
                obj->unk_8 = ((atan2s(obj->unk_FC[0] - D_800BD2D0->unk_FC[0],
                                      obj->unk_FC[2] - D_800BD2D0->unk_FC[2]) & 0xFFFF) + 0x8000) & 0xFFFF;
                break;
            case 0xC0:
            case 0xC1:
            case 0xD2:
            case 0xD3:
            case 0xD4:
            case 0xD9:
            case 0xDA:
            case 0xDC:
            case 0xE8:
            case 0xE9:
            case 0xF9:
            case 0xFA:
            case 0xFB:
            case 0xFC:
                if (D_800BD2D0->unk_B4 <= 0) {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
                    return;
                }
                obj->unk_60 = RandRange(8, 20);
                break;
        }
    }

    if (obj->unk_60 != 0) {
        obj->unk_60--;
    }
    if (D_800BD2D0->unk_B4 <= 0 && obj->unk_64 + 100 > Obj_Distance(obj, D_800BD2D0, 1, 1)) {
        dist = obj->unk_64 + 100;
    } else {
        dist = Obj_Distance(obj, D_800BD2D0, 1, 1);
    }
    if (Actor_OutOfRange(obj, dist, obj->unk_64)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    if (D_800BCCD0 != 0) {
        ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0xA0);
        return;
    }
    if (dist > obj->unk_64 && obj->unk_D4 == 0) {
        obj->unk_98 = 0;
        obj->unk_60 = 0;
        func_8004BFD8(obj, obj->unk_40, obj->unk_6C, obj->unk_3C);
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
    } else {
        if (obj->unk_D4 != 0 || Obj_InView(obj, D_800BD2D0, 0x5000, 1)) {
            if (obj->unk_10 != 0x16 && obj->unk_9C == 0) {
                obj->unk_9C = 1;
                if (!IN_RANGE(obj->unk_10, 0x17, 0x1D)) {
                    if (obj->unk_10 == 0x14) {
                        Audio_PlaySfxAt(guRandom() % 4 + 0x6D, 1, 4500.0f, obj->unk_FC, 0);
                    } else if (obj->unk_10 == 0x16) {
                        Audio_PlaySfxAt(0x3A, 2, 8000.0f, obj->unk_FC, 0);
                    } else if (obj->unk_10 != 0x15) {
                        Audio_PlaySfxAt(guRandom() % 5 + 0x50, 1, 4500.0f, obj->unk_FC, 0);
                    }
                }
            }
            obj->unk_7C = 0;
            obj->unk_78 = 0;
            obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
            func_8004C5A8(obj, dist);
        } else {
            obj->unk_98 = 0;
            obj->unk_60 = 0;
            func_8004D82C(obj);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
    }
    obj->unk_FC[1] = obj->unk_138 = gFloorY;
    if (gWallObject != 0) {
        obj->unk_78 &= 0xFFFF0000;
    }
    Actor_FloorHazard(obj);
    Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    if (obj->unk_10 == 0x14) {
        func_80050A0C(obj, 0x49, 0);
    } else if (obj->unk_10 == 0x15) {
        func_80050A0C(obj, 0x5A, 2);
    } else if (gFloorObject != NULL) {
        func_80050A0C(obj, gFloorObject->unk_D8, 0);
    } else {
        func_80050A0C(obj, D_800BCCCC, 0);
    }
    if (obj->unk_FC[1] - obj->unk_138 > 1300.0f) {
        if (obj->unk_10 == 0x15) {
            Audio_PlaySfxAt(guRandom() % 2 + 0x55, 2, 6000.0f, obj->unk_FC, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 2 + 0x4E, 1, 5000.0f, obj->unk_FC, 0);
        }
    }
}

/* Collision with `other` (called from tu_304C0 and the player's attacks): during attack
 * animations hits `other` (sound by weapon model, hit effect, damage doubled for Ares,
 * knock-back); pushes the two apart within range; when `damage` is non-zero and `other` hits
 * it: may block (canBlock, func_8004FCC8), else takes the damage: dies (func_8004BC6C),
 * is knocked down (func_8004D368) once the damage taken reaches unk_38 or when `knockDown`
 * is set, else is hurt (func_8004D178). Returns bit 0 = took a hit, bit 1 = hit `other`. */
#ifdef NON_MATCHING
/* Block layout differs (the ROM sets the size limits on each exit path; 0x1074 vs 0x12B0). */
s32 func_8004E72C(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8, s32 canBlock) {
    s32 result = 0;
    s32 push = TRUE;
    s32 inHitFrames = FALSE;
    s32 shielded = FALSE;
    s32 canHurt = TRUE;
    s32 isAres = FALSE;
    Object *attacker;
    s32 sizeX;
    s32 sizeY;
    s32 sizeZ;
    s32 minDist;
    f32 d;
    s32 dist;
    s32 angle;

    if ((obj->unk_4C.w & 0xFFFF) > 0 || obj->unk_B4 <= 0 || obj->unk_170 == Ares_SummonWaves) {
        return 0;
    }
    if (obj->unk_10 == 0x16) {
        isAres = TRUE;
    }
    if (other != NULL) {
        if (other->unk_10 == 1 || other->unk_10 == 2) {
            if (other->unk_7C != 0 || D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        } else if (other->unk_10 == 3 || other->unk_10 == 4) {
            if (other->unk_50 != 0 || D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        } else if (other->unk_10 == 5) {
            if (D_800BCCD0 != 0) {
                shielded = TRUE;
            }
        }
        attacker = other;

        if (obj->unk_170 != func_80050934) {
            switch (obj->unk_A4) {
                case 0xC0:
                case 0xE8:
                    if (!(obj->unk_124 < 3.0) && obj->unk_124 < 11.0 && D_800C818C == 0
                        && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 25 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                        }
                    }
                    break;
                case 0xC1:
                case 0xE9:
                    if (!(obj->unk_124 < 5.0) && obj->unk_124 < 11.0 && D_800C818C == 0
                        && Obj_CanHit(obj, other, 0x3000, 265)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 4;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 35 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                        }
                    }
                    break;
                case 0xD1:
                case 0xD2:
                case 0xF9:
                case 0xFA:
                    if (D_800C818C == 0) {
                        if (obj->unk_A4 == obj->unk_88 + 0xD1) {
                            if ((!(obj->unk_124 < 15.0) && obj->unk_124 < 21.0)
                                || (!(obj->unk_124 < 22.0) && obj->unk_124 < 28.0)) {
                                inHitFrames = TRUE;
                            }
                        } else if (obj->unk_A4 == obj->unk_88 + 0xD2) {
                            if ((!(obj->unk_124 < 14.0) && obj->unk_124 < 19.0)
                                || (!(obj->unk_124 < 26.0) && obj->unk_124 < 33.0)) {
                                inHitFrames = TRUE;
                            }
                        }
                    }
                    if (inHitFrames == TRUE && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 25 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                        }
                    }
                    break;
                case 0xD9:
                case 0xDA:
                    if (!(obj->unk_124 < 13.0) && obj->unk_124 < 19.0 && D_800C818C == 0
                        && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 25 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                        }
                    }
                    break;
                case 0xDB:
                case 0xDC:
                    if (D_800C818C == 0) {
                        switch (obj->unk_A4) {
                            case 0xDB:
                                if ((!(obj->unk_124 < 8.0) && obj->unk_124 < 14.0)
                                    || (!(obj->unk_124 < 23.0) && obj->unk_124 < 28.0)) {
                                    inHitFrames = TRUE;
                                }
                                break;
                            case 0xDC:
                                if ((!(obj->unk_124 < 12.0) && obj->unk_124 < 17.0)
                                    || (!(obj->unk_124 < 19.0) && obj->unk_124 < 25.0)) {
                                    inHitFrames = TRUE;
                                }
                                break;
                        }
                    }
                    if (inHitFrames == TRUE && Obj_CanHit(obj, other, 0x6000, 265)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 25 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                        }
                    }
                    break;
                case 0xD3:
                case 0xFB:
                    if (!(obj->unk_124 < 8.0) && obj->unk_124 < 18.0 && D_800C818C == 0
                        && Obj_CanHit(obj, other, 0x3900, 530)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 38 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                            obj->unk_98 = 0;
                        }
                    }
                    break;
                case 0xD4:
                case 0xFC:
                    if (!(obj->unk_124 < 12.0) && obj->unk_124 < 19.0 && D_800C818C == 0
                        && Obj_CanHit(obj, other, 0x3900, 530)) {
                        other->unk_28 = 0xAA;
                        other->unk_30 = 40;
                        if ((obj->unk_DC == 0) & !shielded) {
                            if (((Object *)obj->unk_5C)->unk_10 == 0x5D || ((Object *)obj->unk_5C)->unk_10 == 0x5E) {
                                Audio_PlaySfxAt(guRandom() % 3 + 0x82, 1, 4000.0f, obj->unk_FC, 0);
                            } else {
                                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, obj->unk_FC, 0);
                            }
                            obj->unk_DC = 5;
                            ParticleGen_Create(6, (s32)other->unk_FC, 0, 16, 16, 0, (Object *)11,
                                          (Object *)(s32)(other->unk_12C - 50.0f), 300, 150, -1300, (void *)15, 1);
                        }
                        if (!Obj_TakeDamage(obj, other, 41 << isAres)) {
                            result |= 2;
                        } else {
                            other->unk_28 = 0;
                            obj->unk_74 = 0;
                            obj->unk_78 = 0;
                            obj->unk_7C = 0;
                            obj->unk_98 = 0;
                        }
                    }
                    break;
                case 0xC3:
                case 0xC6:
                case 0xCB:
                case 0xCC:
                case 0xCD:
                case 0xCE:
                case 0xCF:
                case 0xEB:
                case 0xEE:
                case 0xF3:
                case 0xF4:
                case 0xF5:
                case 0xF6:
                case 0xF7:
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
        if (obj->unk_170 != func_80050934 && obj->unk_A4 != 0xDD && obj->unk_A4 != 0x101) {
            obj->unk_78 = 0;
            obj->unk_7C = 0;
        }
        if (obj->unk_170 == Ares_Split) {
            pushOther = FALSE;
        }
        if (obj->unk_170 == Ares_CopyVanish) {
            pushOther = FALSE;
        }
        if (obj->unk_170 == func_8004F9DC) {
            pushOther = FALSE;
        }
        if (push) {
            if (pushOther) {
                Obj_PushOut(obj, other, minDist, dist);
            } else {
                Obj_PushOut(other, obj, minDist, dist);
            }
        }
    } else {
        attacker = D_800BD2D0;
    }

    if (obj->unk_170 == Ares_CopyVanish || obj->unk_170 == func_8004F9DC) {
        return result;
    }
    if (obj->unk_170 == func_8004D368 && obj->unk_58 != -5) {
        canHurt = FALSE;
    }
    if (damage != 0 && canHurt && func_8003382C(other, obj, arg8, 0xA000)) {
        if (canBlock && func_8004FCC8(obj)) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xD0, 0x100);
            return result;
        }
        /* Always true: town people's dialog triggers are marked done. */
        if (obj->unk_10 >= 0x17 || obj->unk_10 < 0x21) {
            if (obj->unk_8C != -1) {
                gTriggers[obj->unk_8C].done = 1;
            }
        }
        obj->unk_28 = 0xC4;
        obj->unk_30 = arg5;
        obj->unk_7C = 0;
        obj->unk_78 = 0;
        obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
        if (!knockDown) {
            if (Obj_TakeDamage(other, obj, damage)) {
                Obj_ReleaseAttackSlot(obj);
                obj->unk_28 = 0;
                func_8004CF28(obj);
                func_8004BC6C(obj);
                result |= 1;
                return result;
            }
        } else {
            Obj_TakeDamage(other, obj, damage);
        }
        if (obj->unk_58 >= obj->unk_38 || knockDown) {
            angle = WrapAngleS16(attacker->unk_8 - obj->unk_8);
            if (angle < 0) {
                angle = -angle;
            }
            angle = 0x4000 - angle;
            if (angle < 0) {
                angle = -angle;
            }
            obj->unk_68 = angle >> 11;
            if (Obj_InView(obj, attacker, 0x8000, 0)) {
                obj->unk_58 = -2;
                obj->unk_50 = (obj->unk_8 + 0x8000) & 0xFFFF;
            } else {
                obj->unk_58 = -1;
                obj->unk_50 = obj->unk_8;
            }
            obj->unk_70 = knockDown;
            func_8004D368(obj);
        } else if (obj->unk_58 == -5 || obj->unk_58 >= 0) {
            obj->unk_58 += damage;
            func_8004D178(obj);
        }
        result |= 1;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/ares", func_8004E72C);
#endif

/* Town person waiting for its dialog: adds its dialog trigger (name D_800C7FA8[unk_48])
 * once, stands (0xDD, 0x101 for models 0x17-0x1C) or walks around home (Actor_Wander)
 * unless the player came within 400; registers itself as dialog object when within unk_54.
 * Turns hostile (func_8004DA10, loading its animations) when the dialog sets D_80150760 to
 * its unk_48. */
void func_8004F9DC(Object *obj) {
    s32 dist;
    s32 anim;

    if (obj->unk_8C == -1) {
        obj->unk_8C = Trigger_Add(obj, 6, 1, 400, 1, D_800C7FA8[obj->unk_48], NULL);
    }
    dist = Obj_Distance(obj, D_800BD2D0, 1, 1);
    if (Actor_OutOfRange(obj, dist, obj->unk_64)) {
        Obj_ReleaseAttackSlot(obj);
        return;
    }
    Obj_SavePos(obj);
    if (dist < 400) {
        obj->unk_70 = 1;
    }
    gTriggers[obj->unk_8C].range = obj->unk_54;
    if (obj->unk_80 == -1) {
        Obj_TurnToward(obj, D_800BD2D0, 6);
    }
    if (obj->unk_54 >= dist) {
        D_800BCA38[obj->unk_10] = obj;
        D_80145FA0[0] = obj;
    }
    if (obj->unk_A0 == 1) {
        obj->unk_A0 = 0;
        return;
    }
    if (D_80150760[0] == obj->unk_48) {
        obj->unk_170 = func_8004DA10;
        D_80150760[0] = -1;
        gTriggers[obj->unk_8C].done = 1;
        if (obj->unk_10 >= 0x17) {
            if (obj->unk_10 < 0x1D) {
                func_8005154C();
            } else if (obj->unk_10 < 0x21) {
                func_8005175C();
            }
        }
    } else {
        ModelActor_AnimLoop(obj);
        anim = 0xDD;
        if (IN_RANGE(obj->unk_10, 0x17, 0x1D)) {
            anim = 0x101;
        }
        if (obj->unk_80 != -1 && D_800BCCD0 == 0 && obj->unk_70 == 0) {
            Actor_Wander(obj, obj->unk_88 + 0xB9, anim, obj->unk_6C, obj->unk_3C);
            if (obj->unk_10 == 0x14) {
                func_80050A0C(obj, 0x49, 0);
            } else if (obj->unk_10 == 0x15) {
                func_80050A0C(obj, 0x5A, 2);
            } else if (gFloorObject != NULL) {
                func_80050A0C(obj, gFloorObject->unk_D8, 0);
            } else {
                func_80050A0C(obj, D_800BCCCC, 0);
            }
        } else {
            ModelActor_RestartAnim(obj, anim, 0xA0);
            if (obj->unk_70 != 0) {
                Obj_TurnToward(obj, D_800BD2D0, 6);
            }
            obj->unk_70 = 0;
        }
    }
}

/* Called when hit: returns 1 when the hit is blocked. Already blocking (0xD0) or splitting
 * always blocks; dazed, held (func_80050934), unk_30 == -1, unk_E0 or hurt never; otherwise
 * one time in three (models 0x14, Ares) or four blocks, with a spark and a clang. */
#ifdef NON_MATCHING
/* obj and the result swap $s0/$s1. */
s32 func_8004FCC8(Object *obj) {
    s32 blocked;

    if (obj->unk_A4 == obj->unk_88 + 0xD0) {
        return 1;
    }
    if (obj->unk_170 == Ares_Split) {
        return 1;
    }
    if (obj->unk_58 != -5 && obj->unk_30 != -1 && obj->unk_170 != func_80050934 && obj->unk_E0 == 0
        && (obj->unk_A4 < obj->unk_88 + 0xC7 || obj->unk_A4 >= obj->unk_88 + 0xCA)) {
        if (obj->unk_10 == 0x14 || obj->unk_10 == 0x16) {
            blocked = guRandom() % 3 == 0;
        } else {
            blocked = (guRandom() & 3) == 0;
        }
        if (!blocked) {
            return blocked;
        }
        func_8007D724(obj->unk_FC[0], obj->unk_FC[1] + obj->unk_12C - 50.0f, obj->unk_FC[2]);
        Audio_PlaySfxAt(guRandom() % 2 + 0x86, 0, 4000.0f, obj->unk_FC, 0);
        return blocked;
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/ares", func_8004FCC8);
#endif

/* Picks an attack when close to the player. Models 0xE-0x12/0x17-0x20: lunge 0xD1, swings
 * 0xC0/0xC1 or the special moves 0xD9/0xDA, with a shout; while recovering (unk_60) one time
 * in seven starts circling (returns 1, unk_98 set), else stands (rarely taunts 0xC4/0xC5).
 * Others: chain 0xD1/0xDB into their follow-up, lunge (0xD1/0xDB) or swing, with a shout by
 * model. */
#ifdef NON_MATCHING
/* Block layout and tail merging of the animation/shout calls differ. */
s32 func_8004FE40(Object *obj, f32 speed) {
    s32 circling = FALSE;
    s32 timer;
    s32 move;

    if (obj->unk_10 >= 0xE && (obj->unk_10 < 0x13 || (obj->unk_10 < 0x21 ? obj->unk_10 >= 0x17 : FALSE))) {
        if (obj->unk_60 == 0) {
            if (!(guRandom() & 3)) {
                func_8003FD98(obj, obj->unk_88 + 0xD1, speed * 196.0f);
                return 0;
            }
            switch (guRandom() % 5) {
                case 0:
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xC1, speed * 196.0f);
                    break;
                case 2:
                    if (!IN_RANGE(obj->unk_10, 0x17, 0x1D)) {
                        ModelActor_SetAnim(obj, 0xDA, speed * 300.0f);
                    } else {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xC0, speed * 196.0f);
                    }
                    break;
                case 3:
                    if (IN_RANGE(obj->unk_10, 0x17, 0x1D)) {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xC1, speed * 196.0f);
                    } else {
                        ModelActor_SetAnim(obj, 0xD9, speed * 256.0f);
                    }
                    break;
                default:
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xC0, speed * 196.0f);
                    break;
            }
            Audio_PlaySfxAt(guRandom() % 3 + 0x4B, 1, 4000.0f, obj->unk_FC, 0);
            return 0;
        }
        if (guRandom() % 7 == 0) {
            timer = RandRange(10, 20);
            move = (guRandom() & 1) ? 4 : 5;
            circling = TRUE;
            obj->unk_98 = (timer << 16) | move;
            obj->unk_60 = 1;
        } else if (guRandom() % 100 == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xC4, 0x100);
            }
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0x100);
        }
        return circling;
    }
    if (obj->unk_A4 == 0xD1 || obj->unk_A4 == 0xDB) {
        if (guRandom() % 5 >= 3) {
            ModelActor_SetAnim(obj, obj->unk_A4 + 1, speed * 196.0f);
            return 0;
        }
        if (obj->unk_60 == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, 0xC1, speed * 196.0f);
            } else {
                ModelActor_SetAnim(obj, 0xC0, speed * 196.0f);
            }
            if (obj->unk_10 == 0x16) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x30, 2, 6000.0f, obj->unk_FC, 0);
            } else if (obj->unk_10 == 0x15) {
                Audio_PlaySfxAt(guRandom() % 4 + 0x50, 2, 6000.0f, obj->unk_FC, 0);
            } else {
                Audio_PlaySfxAt(guRandom() % 3 + 0x4B, 1, 4000.0f, obj->unk_FC, 0);
            }
            return 0;
        }
        if (guRandom() % 100 == 0) {
            if (guRandom() % 3 == 0) {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
            } else {
                ModelActor_SetAnim(obj, obj->unk_88 + 0xC4, 0x100);
            }
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0x100);
        }
        return circling;
    }
    if (obj->unk_60 == 0) {
        if (guRandom() % 3 == 0) {
            if (guRandom() & 1) {
                func_8003FD98(obj, 0xDB, speed * 196.0f);
            } else {
                func_8003FD98(obj, 0xD1, speed * 196.0f);
            }
            return 0;
        }
        if (guRandom() % 3 == 0) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC1, speed * 196.0f);
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC0, speed * 196.0f);
        }
        if (obj->unk_10 == 0x16) {
            Audio_PlaySfxAt(guRandom() % 4 + 0x30, 2, 6000.0f, obj->unk_FC, 0);
        } else if (obj->unk_10 == 0x15) {
            Audio_PlaySfxAt(guRandom() % 4 + 0x50, 2, 6000.0f, obj->unk_FC, 0);
        } else {
            Audio_PlaySfxAt(guRandom() % 3 + 0x4B, 1, 4000.0f, obj->unk_FC, 0);
        }
        return 0;
    }
    if (guRandom() % 100 == 0) {
        if (guRandom() % 3 == 0) {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
        } else {
            ModelActor_SetAnim(obj, obj->unk_88 + 0xC4, 0x100);
        }
    } else {
        ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0x100);
    }
    return circling;
}
#else
INCLUDE_ASM("src/game/ares", func_8004FE40);
#endif

/* Moves forward during the attack animations (lunges 0xD1/0xDB early, 0xD2 late, the dashes
 * 0xD3/0xD4 at speed 2500 in their first 9 frames, stopping at walls). */
void func_80050528(Object *obj) {
    f32 speed = obj->unk_44 / 130.0f;

    switch (obj->unk_A4) {
        case 0xD1:
        case 0xF9:
            if (obj->unk_124 < 12.0) {
                Obj_SetForwardSpeed(obj, speed * 196.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
            }
            break;
        case 0xD2:
        case 0xFA:
            if (obj->unk_124 > 38.0) {
                Obj_SetForwardSpeed(obj, speed * 190.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
            }
            break;
        case 0xD3:
        case 0xD4:
        case 0xFB:
        case 0xFC:
            if (obj->unk_124 < 9.0) {
                Obj_SetForwardSpeed(obj, speed * 2500.0f);
                Obj_ApplyVelocity(obj);
                if (Obj_InSectorKind(obj, 4)) {
                    func_8000B730(obj);
                    Obj_TurnToward(obj, D_800BD2D0, 4);
                    if (guRandom() % 100 == 0) {
                        if (guRandom() % 3 == 0) {
                            ModelActor_SetAnim(obj, obj->unk_88 + 0xC5, 0x100);
                        } else {
                            ModelActor_SetAnim(obj, obj->unk_88 + 0xC4, 0x100);
                        }
                    } else {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, 0xA0);
                    }
                }
            }
            break;
        case 0xDB:
            if (obj->unk_124 < 22.0) {
                Obj_SetForwardSpeed(obj, speed * 196.0f);
            }
            Obj_ApplyVelocity(obj);
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
            }
            break;
    }
}

/* Grabbed by the player (tu_6BA50): held in func_80050934 (damage `damage`, 1 for Ares)
 * until unk_78 is cleared, facing away from or towards the player; `arg3` != -1 plays a
 * struggle animation (0xD7/0xD8). */
#ifdef NON_MATCHING
/* One extra register move in the angle computation. */
void func_8005075C(Object *obj, s32 damage, s32 arg2, s32 arg3) {
    s32 angle;
    s32 diff;

    Obj_ReleaseAttackSlot(obj);
    if (obj->unk_B4 > 0 && obj->unk_170 != Ares_Split && obj->unk_170 != Ares_SummonWaves
        && obj->unk_170 != Ares_CopyVanish) {
        /* Always true: town people's dialog triggers are marked done. */
        if (obj->unk_10 >= 0x17 || obj->unk_10 < 0x21) {
            if (obj->unk_8C != -1) {
                gTriggers[obj->unk_8C].done = 1;
            }
        }
        obj->unk_170 = func_80050934;
        obj->unk_74 = (obj->unk_74 & 0xFFFF0000) | 3;
        if (obj->unk_10 == 0x16) {
            obj->unk_7C = 1;
        } else {
            obj->unk_7C = damage;
        }
        obj->unk_78 = arg2;
        obj->unk_30 = arg3;
        angle = WrapAngleS16(D_800BD2D0->unk_8 - obj->unk_8);
        if (angle < 0) {
            angle = -angle;
        }
        diff = 0x4000 - angle;
        if (diff < 0) {
            diff = -diff;
        }
        obj->unk_68 = diff >> 11;
        if (Obj_InView(obj, D_800BD2D0, 0x8000, 0)) {
            obj->unk_58 = -2;
            obj->unk_50 = (obj->unk_8 + 0x8000) & 0xFFFF;
        } else {
            obj->unk_58 = -1;
            obj->unk_50 = obj->unk_8;
        }
        if (arg3 != -1) {
            ModelActor_SetAnim(obj, guRandom() % 2 + 0xD7 + obj->unk_88, 0x100);
        }
        func_80050934(obj);
    }
}
#else
INCLUDE_ASM("src/game/ares", func_8005075C);
#endif

/* Held: flashes (unk_28) and animates while unk_30 != -1; once released (unk_78 == 0) takes
 * the damage in unk_7C: dies (func_8004BC6C) or is knocked down (func_8004D368). */
void func_80050934(Object *obj) {
    if (obj->unk_30 != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
        ModelActor_AnimLoop(obj);
    }
    if (obj->unk_78 == 0) {
        obj->unk_28 = 0;
        obj->unk_30 = 0;
        if (Obj_TakeDamage(D_800BD2D0, obj, obj->unk_7C)) {
            Obj_ReleaseAttackSlot(obj);
            obj->unk_28 = 0;
            func_8004BC6C(obj);
            return;
        }
        obj->unk_7C = 0;
        obj->unk_78 = 0;
        obj->unk_70 = 1;
        func_8004D368(obj);
    }
}

/* Footsteps: plays `sfx` (-1: D_800BCCCC; bank 1 for 0x8B) and `sfx + 1` at the two step
 * frames of the walk/run/strafe and lunge animations; unk_D8 = step 2 played << 16 | step 1
 * played. */
void func_80050A0C(Object *obj, s32 sfx, s32 bank) {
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
        case 0xB9:
        case 0xBE:
            step1 = 9.0f;
            step2 = 25.0f;
            break;
        case 0xBA:
        case 0xE2:
            step1 = 9.0f;
            step2 = 22.0f;
            break;
        case 0xBB:
        case 0xE3:
            step1 = 16.0f;
            step2 = 29.0f;
            break;
        case 0xBC:
        case 0xBD:
        case 0xE4:
        case 0xE5:
            step1 = 16.0f;
            step2 = 27.0f;
            break;
        case 0xC2:
            step1 = 15.0f;
            step2 = 31.0f;
            break;
        case 0xD1:
            step1 = 10.0f;
            step2 = 20.0f;
            break;
        case 0xD2:
            step1 = 30.0f;
            step2 = 40.0f;
            break;
        case 0xDB:
            step1 = 10.0f;
            step2 = 30.0f;
            break;
    }
    if (fx == 0x8B) {
        bank = 1;
    }
    if (step1 > 0.0f) {
        if (obj->unk_124 >= step1 && (obj->unk_124 < step2) & (first == 0)) {
            first = 1;
            second = 0;
            Audio_PlaySfxAt(fx, bank, 4000.0f, obj->unk_FC, 0);
        }
        if ((obj->unk_124 >= step2 || obj->unk_124 < step1) && second == 0) {
            first = 0;
            second = 1;
            Audio_PlaySfxAt(fx + 1, bank, 4000.0f, obj->unk_FC, 0);
        }
        obj->unk_D8 = (second << 16) | first;
    }
}

/* Ares at half health: fades out and summons waves of four (thieves, then actors 0x20,
 * 0x21, 0x22, 0x32), each once the previous one is defeated (gAresWaveKills == 4); after the
 * last, fades back in and splits (Ares_Split). */
void Ares_SummonWaves(Object *obj) {
    Object *weapon;
    Object *point;
    Object *minion;
    s32 i;

    if (obj->unk_170 != Ares_SummonWaves) {
        obj->unk_9C = 1;
        obj->unk_30 = 0;
        obj->unk_28 = 0;
        obj->unk_170 = Ares_SummonWaves;
        gAresWave = 0;
        obj->priority = 8;
        Audio_PlaySfxAt(0x3B, 2, 8000.0f, obj->unk_FC, 0);
        Audio_PlaySfxAt(0x64, 0, 6000.0f, obj->unk_FC, 0);
    }
    switch (gAresWave) {
        case 0:
            obj->unk_18 -= 6;
            if (obj->unk_18 < 0) {
                obj->unk_18 = 0;
                gAresWave = 1;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&D_80151F08)[i];
                    minion = actor_spawn(8, point->unk_FC[0], point->unk_FC[1], point->unk_FC[2]);
                    Actor_SetParams(minion, NULL, 8);
                    minion->unk_C0 = 0;
                    minion->unk_84 = 0x55;
                    minion->unk_80 = -1;
                    Obj_TurnToward(minion, D_800BD2D0, 1);
                }
                Audio_PlaySfxAt(0x3A, 2, 8000.0f, minion->unk_FC, 0);
            }
            weapon = (Object *)obj->unk_5C;
            if (weapon != NULL) {
                weapon->priority = 8;
                weapon->unk_18 = obj->unk_18;
            }
            break;
        case 1:
            if (gAresWaveKills == 4) {
                gAresWave = 2;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&D_80151F08)[i];
                    minion = actor_spawn(0x20, point->unk_FC[0], point->unk_FC[1], point->unk_FC[2]);
                    Actor_SetParams(minion, NULL, 0x20);
                    minion->unk_C0 = 0;
                    minion->unk_84 = 0x55;
                    minion->unk_80 = -1;
                    Obj_TurnToward(minion, D_800BD2D0, 1);
                }
                Audio_PlaySfxAt(0x3A, 2, 8000.0f, minion->unk_FC, 0);
            }
            break;
        case 2:
            if (gAresWaveKills == 4) {
                gAresWave = 3;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&D_80151F08)[i];
                    minion = actor_spawn(0x21, point->unk_FC[0], point->unk_FC[1], point->unk_FC[2]);
                    Actor_SetParams(minion, NULL, 0x21);
                    minion->unk_C0 = 0;
                    minion->unk_84 = 0x55;
                    minion->unk_80 = -1;
                    Obj_TurnToward(minion, D_800BD2D0, 1);
                }
                Audio_PlaySfxAt(0x3A, 2, 8000.0f, minion->unk_FC, 0);
            }
            break;
        case 3:
            if (gAresWaveKills == 4) {
                gAresWave = 4;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&D_80151F08)[i];
                    minion = actor_spawn(0x22, point->unk_FC[0], point->unk_FC[1], point->unk_FC[2]);
                    Actor_SetParams(minion, NULL, 0x22);
                    minion->unk_C0 = 0;
                    minion->unk_84 = 0x55;
                    minion->unk_80 = -1;
                    Obj_TurnToward(minion, D_800BD2D0, 1);
                }
                Audio_PlaySfxAt(0x3A, 2, 8000.0f, minion->unk_FC, 0);
            }
            break;
        case 4:
            if (gAresWaveKills == 4) {
                gAresWave = 5;
                gAresWaveKills = 0;
                for (i = 0; i < 4; i++) {
                    point = ((Object **)&D_80151F08)[i];
                    minion = actor_spawn(0x32, point->unk_FC[0], point->unk_FC[1], point->unk_FC[2]);
                    Actor_SetParams(minion, NULL, 0x32);
                    minion->unk_C0 = 0;
                    minion->unk_84 = 0x55;
                    minion->unk_80 = -1;
                    Obj_TurnToward(minion, D_800BD2D0, 1);
                }
                Audio_PlaySfxAt(0x3A, 2, 8000.0f, minion->unk_FC, 0);
            }
            break;
        case 5:
            if (gAresWaveKills == 4) {
                gAresWaveKills = 0;
                gAresWave = 6;
                obj->unk_30 = 0;
                obj->unk_28 = 0;
                Audio_PlaySfxAt(0x3B, 2, 8000.0f, obj->unk_FC, 0);
                Audio_PlaySfxAt(0x64, 0, 6000.0f, obj->unk_FC, 0);
                ModelActor_SetAnim(obj, 0xBF, 0xA0);
            }
            break;
        case 6:
            ModelActor_AnimLoop(obj);
            weapon = (Object *)obj->unk_5C;
            obj->unk_18 += 6;
            if (obj->unk_18 >= 0x100) {
                if (weapon != NULL) {
                    weapon->priority = 2;
                }
                obj->priority = 2;
                obj->unk_18 = 0xFF;
                Ares_Split(obj);
            }
            if (weapon != NULL) {
                weapon->unk_18 = obj->unk_18;
            }
            break;
    }
}

/* Ares splits: on entry restores its health and creates two copies (sAresCopy1 unk_9C -1,
 * sAresCopy2 -2) that walk off sideways for 40 frames; then all fight (the original goes to
 * its last stand, unk_9C 3). */
#ifdef NON_MATCHING
/* Callee-saved registers of the constants and the copy store order differ. */
void Ares_Split(Object *obj) {
    Object *copy;

    if (obj->unk_170 != Ares_Split) {
        obj->unk_9C = 2;
        obj->unk_98 = 40;
        obj->unk_170 = Ares_Split;
        obj->unk_B4 = obj->unk_B8;

        copy = func_8004B80C(obj->unk_FC[0], obj->unk_FC[1], obj->unk_FC[2], 0x5D, 0x16);
        copy->unk_170 = Ares_Split;
        copy->unk_8 = obj->unk_8;
        copy->unk_B4 = obj->unk_B4;
        copy->unk_B8 = obj->unk_B8;
        copy->unk_9C = -1;
        copy->unk_2C = obj->unk_2C;
        copy->unk_38 = obj->unk_38;
        copy->unk_40 = obj->unk_40;
        copy->unk_44 = obj->unk_44;
        copy->unk_84 = -1;
        copy->unk_98 = 40;
        copy->unk_54 = obj->unk_54;
        sAresCopy1 = copy;

        copy = func_8004B80C(obj->unk_FC[0], obj->unk_FC[1], obj->unk_FC[2], 0x5D, 0x16);
        copy->unk_170 = Ares_Split;
        copy->unk_8 = obj->unk_8;
        copy->unk_B4 = obj->unk_B4;
        copy->unk_B8 = obj->unk_B8;
        copy->unk_9C = -2;
        copy->unk_2C = obj->unk_2C;
        copy->unk_38 = obj->unk_38;
        copy->unk_40 = obj->unk_40;
        copy->unk_44 = obj->unk_44;
        sAresCopy2 = copy;
        copy->unk_84 = -1;
        copy->unk_98 = 40;
        copy->unk_54 = obj->unk_54;

        Audio_PlaySfxAt(0x3B, 2, 8000.0f, obj->unk_FC, 0);
        Audio_PlaySfxAt(0x64, 0, 6000.0f, obj->unk_FC, 0);
        return;
    }
    if (obj->unk_98 != 0) {
        obj->unk_98--;
    } else {
        if (obj->unk_9C > 0) {
            obj->unk_9C = 3;
        }
        obj->unk_170 = func_8004DA10;
    }
    ModelActor_SetAnim(obj, 0xBF, 0xA0);
    ModelActor_AnimLoop(obj);
    if (obj->unk_9C < 0) {
        Obj_SavePos(obj);
        if (obj->unk_9C == -1) {
            obj->vel[0] = func_8001C724(196, WrapAngleS16(obj->unk_8 - 0x4000));
            obj->vel[2] = func_8001C6E4(196, WrapAngleS16(obj->unk_8 - 0x4000));
        } else {
            obj->vel[0] = func_8001C724(196, WrapAngleS16(obj->unk_8 + 0x4000));
            obj->vel[2] = func_8001C6E4(196, WrapAngleS16(obj->unk_8 + 0x4000));
        }
        Obj_ApplyVelocity(obj);
        if (Obj_InSectorKind(obj, 4)) {
            func_8000B730(obj);
        }
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 0);
        obj->unk_FC[1] = obj->unk_138 = gFloorY;
    }
}
#else
INCLUDE_ASM("src/game/ares", Ares_Split);
#endif

/* Ares copy (or all three after Ares is defeated) vanishing: fades out with its weapon,
 * then frees both. */
void Ares_CopyVanish(Object *obj) {
    Object *weapon = (Object *)obj->unk_5C;

    obj->unk_B4 = 0;
    obj->priority = 8;
    obj->unk_18 -= 6;
    if (weapon != NULL) {
        weapon->priority = 8;
        weapon->unk_18 = obj->unk_18;
    }
    if (obj->unk_18 <= 0) {
        obj->unk_18 = 0;
        weapon = (Object *)obj->unk_5C;
        if (weapon != NULL) {
            weapon->destroy(weapon);
        }
        obj->destroy(obj);
    }
}

/* Loads animation set 2 (slots 0xE2-0x100, for models 0x17-0x1C) once. */
void func_8005154C(void) {
    if (D_800BDD18 == 0) {
        Resource_LoadSka(0xE2, SKA(0x403), 0);
        Resource_LoadSka(0xE3, SKA(0x402), 0);
        Resource_LoadSka(0xE4, SKA(0x404), 0);
        Resource_LoadSka(0xE5, SKA(0x405), 0);
        Resource_LoadSka(0xE6, SKA(0x3F4), 0);
        Resource_LoadSka(0xE8, SKA(0x3FA), 0);
        Resource_LoadSka(0xE9, SKA(0x3F9), 0);
        Resource_LoadSka(0xEA, SKA(0x3F5), 0);
        Resource_LoadSka(0xEB, SKA(0x3E1), 0);
        Resource_LoadSka(0xED, SKA(0x400), 0);
        Resource_LoadSka(0xEE, SKA(0x3E5), 0);
        Resource_LoadSka(0xEF, SKA(0x3E6), 0);
        Resource_LoadSka(0xF0, SKA(0x3E7), 0);
        Resource_LoadSka(0xF1, SKA(0x3E8), 0);
        Resource_LoadSka(0xF2, SKA(0x3FB), 0);
        Resource_LoadSka(0xF3, SKA(0x3FF), 0);
        Resource_LoadSka(0xF4, SKA(0x3E3), 0);
        Resource_LoadSka(0xF5, SKA(0x3E4), 0);
        Resource_LoadSka(0xF6, SKA(0x3E9), 0);
        Resource_LoadSka(0xF7, SKA(0x3EA), 0);
        Resource_LoadSka(0xF9, SKA(0x3DF), 0);
        Resource_LoadSka(0xFA, SKA(0x3E0), 0);
        Resource_LoadSka(0xFB, SKA(0x3F2), 0);
        Resource_LoadSka(0xFC, SKA(0x3F3), 0);
        Resource_LoadSka(0xF8, SKA(0x3DE), 0);
        Resource_LoadSka(0xFD, SKA(0x3EB), 0);
        Resource_LoadSka(0xFE, SKA(0x3EE), 0);
        Resource_LoadSka(0xFF, SKA(0x3EC), 0);
        Resource_LoadSka(0x100, SKA(0x3ED), 0);
        Resource_LoadSka(0xEC, SKA(0x3FE), 0);
        D_800BDD18 = 1;
    }
}

/* Loads animation set 1 (slots 0xBA-0xDC) once. */
void func_8005175C(void) {
    if (D_800BD2D8 == 0) {
        Resource_LoadSka(0xBA, SKA(0x461), 0);
        Resource_LoadSka(0xBB, SKA(0x460), 0);
        Resource_LoadSka(0xBC, SKA(0x462), 0);
        Resource_LoadSka(0xBD, SKA(0x463), 0);
        Resource_LoadSka(0xBE, SKA(0x437), 0);
        Resource_LoadSka(0xC0, SKA(0x40B), 0);
        Resource_LoadSka(0xC1, SKA(0x40C), 0);
        Resource_LoadSka(0xC2, SKA(0x43E), 0);
        Resource_LoadSka(0xC3, SKA(0x412), 0);
        Resource_LoadSka(0xC5, SKA(0x45E), 0);
        Resource_LoadSka(0xC6, SKA(0x419), 0);
        Resource_LoadSka(0xC7, SKA(0x41A), 0);
        Resource_LoadSka(0xC8, SKA(0x41B), 0);
        Resource_LoadSka(0xC9, SKA(0x41C), 0);
        Resource_LoadSka(0xCA, SKA(0x457), 0);
        Resource_LoadSka(0xCB, SKA(0x45D), 0);
        Resource_LoadSka(0xCC, SKA(0x417), 0);
        Resource_LoadSka(0xCD, SKA(0x418), 0);
        Resource_LoadSka(0xCE, SKA(0x41D), 0);
        Resource_LoadSka(0xCF, SKA(0x41E), 0);
        Resource_LoadSka(0xD1, SKA(0x40E), 0);
        Resource_LoadSka(0xD2, SKA(0x40F), 0);
        Resource_LoadSka(0xD3, SKA(0x439), 0);
        Resource_LoadSka(0xD4, SKA(0x43A), 0);
        Resource_LoadSka(0xD0, SKA(0x40D), 0);
        Resource_LoadSka(0xD5, SKA(0x41F), 0);
        Resource_LoadSka(0xD6, SKA(0x42A), 0);
        Resource_LoadSka(0xD7, SKA(0x420), 0);
        Resource_LoadSka(0xD8, SKA(0x421), 0);
        Resource_LoadSka(0xD9, SKA(0x438), 0);
        Resource_LoadSka(0xDA, SKA(0x429), 0);
        Resource_LoadSka(0xDB, SKA(0x410), 0);
        Resource_LoadSka(0xDC, SKA(0x411), 0);
        Resource_LoadSka(0xC4, SKA(0x45C), 0);
        D_800BD2D8 = 1;
    }
}
