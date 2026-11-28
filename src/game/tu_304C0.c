#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/collision.h"
#include "src/game/cyclops.h"
#include "src/game/dialog.h"
#include "src/game/harpy.h"
#include "src/game/main.h"
#include "src/game/minotaur.h"
#include "src/game/model.h"
#include "src/game/mojo.h"
#include "src/game/npc.h"
#include "src/game/object.h"
#include "src/game/renderstate.h"
#include "src/game/rumble.h"
#include "src/game/level.h"
#include "src/game/thief.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/tu_54760.h"
#include "src/game/tu_56610.h"
#include "src/game/tu_63160.h"
#include "src/game/tu_66480.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"
#include "src/game/witch.h"

extern s16 sLockOnIndex;
extern Mtx D_800BC9E8;
extern s32 D_800BDD5C[];
extern f32 sThrowStrength;
extern f32 sThrowSpeed;

/* Distance between two objects' positions, horizontal only unless `with3d`; stored in both
 * objects' unk_B0 when `store`. NON_MATCHING: the ROM has a hazard nop after the first `mul.s`
 * of each branch. */
#ifdef NON_MATCHING
s32 Obj_Distance(Object *a, Object *b, s32 with3d, s32 store) {
    f32 dx = a->unk_FC[0] - b->unk_FC[0];
    f32 dz = a->unk_FC[2] - b->unk_FC[2];
    f32 dist;

    if (!with3d) {
        dist = sqrtf(dx * dx + dz * dz);
    } else {
        f32 dy = a->unk_FC[1] - b->unk_FC[1];
        dist = sqrtf(dx * dx + dz * dz + dy * dy);
    }
    if (store) {
        b->unk_B0 = a->unk_B0 = dist;
    }
    return dist;
}
#else
INCLUDE_ASM("src/game/tu_304C0", Obj_Distance);
#endif

/* Horizontal distance from the object to (x, z). */
s32 Obj_DistanceXZ(Object *obj, f32 x, f32 z) {
    f32 dx = obj->unk_FC[0] - x;
    f32 dz = obj->unk_FC[2] - z;

    return sqrtf(dx * dx + dz * dz);
}

/* Distance from the object to (x, y, z). */
s32 Obj_DistanceTo(Object *obj, f32 x, f32 y, f32 z) {
    f32 dx = obj->unk_FC[0] - x;
    f32 dy = obj->unk_FC[1] - y;
    f32 dz = obj->unk_FC[2] - z;

    return sqrtf(dx * dx + dy * dy + dz * dz);
}

f32 Vec3_Distance(f32 *a, f32 *b) {
    f32 dx = a[0] - b[0];
    f32 dy = a[1] - b[1];
    f32 dz = a[2] - b[2];

    return sqrtf(dx * dx + dy * dy + dz * dz);
}

/* Puts `a` at `num / den` of its horizontal offset from `b` (pushes it out of `b`), lands it,
 * and snaps it to the floor unless it is type 0x10. */
void Obj_PushOut(Object *a, Object *b, s32 num, s32 den) {
    if (den > 0) {
        Obj_SavePos(a);
        a->unk_FC[0] = b->unk_FC[0] + (f32)num * (a->unk_FC[0] - b->unk_FC[0]) / (f32)den;
        a->unk_FC[2] = b->unk_FC[2] + (f32)num * (a->unk_FC[2] - b->unk_FC[2]) / (f32)den;
        gFloorY = a->unk_138;
        Obj_MoveAndLand(a, 0);
        a->unk_138 = gFloorY;
        if (a->type != 0x10) {
            if (a->type == 0x18 || a->type == 0x19 || a->type == 0xF || a->type == 0x15) {
                Actor_FloorHazard(a);
            }
            a->unk_FC[1] = gFloorY;
        }
    }
}

void PushBlock_Init(Object *obj) {
    obj->type = 0x23;
    obj->unk_170 = PushBlock_Update;
    obj->unk_B4 = obj->unk_B8 = 100;
    obj->unk_50 = 0;
    obj->unk_4C.w = 0;
    obj->unk_AC = NULL;
    obj->unk_C0 = 1;
    obj->unk_128 = 175.0f;
    obj->unk_12C = 300.0f;
}

/* Sets up an object as type 0x20 updated by func_80035330. */
void Throwable_Init(Object *obj) {
    obj->unk_C0 = 1;
    obj->type = 0x20;
    obj->unk_AC = &D_800BDD40;
    obj->unk_84 = -1;
    obj->unk_50 = 0;
    obj->unk_4C.w = 0;
    obj->unk_170 = func_80035330;
    obj->unk_138 = 1.0f;
    obj->unk_128 = 150.0f;
    obj->unk_12C = 300.0f;
}

/* Flight of a thrown object, by obj->unk_4C: 0 idle (returns 0), 1 held (returns 1), 2 launch
 * (speed from the weight unk_2C, strength from the player), 3 in the air at heading unk_50
 * (-999999: straight down) until it lands, then 5 frames of sliding; returns 2 while moving.
 * On landing a type 0x20 object of kind unk_30 0..2 or 7 breaks into the piece model
 * D_800BDA58[kind] (D_800BDA54 for kind 7), and a splash or dust effect is spawned. */
s32 Throwable_Fly(Object *obj) {
    s32 state = obj->unk_4C.w;
    u8 color[3];
    s32 landed;

    if (state == 0) {
        return 0;
    }
    if (state == 1) {
        return 1;
    }
    Obj_SavePos(obj);
    if (sThrowSpeed == -1.0) {
        s32 weight = obj->unk_2C;

        if (weight < 200) {
            weight = 200;
        }
        weight -= 200;
        weight = weight / 9800.0f * 300.0f + 200.0f;
        sThrowSpeed = 125.0f / weight;
    }
    if (state == 2) {
        s32 vy;

        vy = sThrowSpeed * 3800.0f;
        obj->unk_138 = obj->unk_FC[1] = obj->unk_FC[1] + 1.0f;
        if (vy < 0) {
            vy = 0;
        }
        obj->vel[1] = vy;
        if (D_800BD2D0->unk_10 == 1 || D_800BD2D0->unk_10 == 2) {
            state = 3;
            sThrowStrength = D_800BD2D0->unk_88 / 82.0f;
        } else {
            state = 3;
            sThrowStrength = 1.0f;
        }
        obj->unk_4C.w = state;
    } else if (state == 3) {
        if (obj->unk_50 != -999999) {
            obj->vel[0] = func_8001C724((sThrowStrength * 3000.0f + 1500.0f) * sThrowSpeed, obj->unk_50);
            obj->vel[2] = func_8001C6E4((sThrowStrength * 3000.0f + 1500.0f) * sThrowSpeed, obj->unk_50);
            obj->unk_FC[0] += obj->vel[0] * D_800A9528 / 100.0f;
            obj->unk_FC[2] += obj->vel[2] * D_800A9528 / 100.0f;
        }
        obj->vel[1] -= gDeltaTime * 11500.0f;
        obj->unk_FC[1] += obj->vel[1] * gDeltaTime;
        gFloorY = obj->unk_138;
        landed = Obj_MoveAndLand(obj, 0);
        obj->unk_138 = gFloorY;
        if (gWallObject != 0) {
            obj->unk_50 = -999999;
        }
        if (obj->type == 0x18 || obj->type == 0x19 || obj->type == 0xF || obj->type == 0x15) {
            Actor_FloorHazard(obj);
        }
        if (landed) {
            obj->vel[1] = 0.0f;
            state = (obj->unk_50 != -999999) ? 5 : 0;
            obj->unk_FC[1] = gFloorY;
            if (obj->type == 0x20 && (obj->unk_30 < 3 || obj->unk_30 == 7)) {
                Object *piece;

                obj->update = Obj_NoOp;
                if (obj->unk_30 == 0 || obj->unk_30 == 7) {
                    Audio_PlaySfxAt(0x7B, 0, 6000.0f, obj->unk_FC, 0);
                } else {
                    Audio_PlaySfxAt(0x7A, 0, 6000.0f, obj->unk_FC, 0);
                }
                obj->unk_C0 = 0;
                if (obj->unk_30 < 3) {
                    piece = D_800BDA58[obj->unk_30];
                    ModelActor_RestartAnim(piece, obj->unk_30 + 3, 0x100);
                } else {
                    piece = D_800BDA54;
                    ModelActor_RestartAnim(piece, 6, 0x180);
                }
                piece->update = ModelActor_Draw;
                piece->unk_18 = 0xFF;
                piece->unk_170 = func_8000E438;
                piece->unk_2C = (s32)obj;
                piece->unk_FC[0] = obj->unk_FC[0];
                piece->unk_FC[1] = obj->unk_FC[1];
                piece->unk_FC[2] = obj->unk_FC[2];
                piece->unk_8 = obj->unk_8;
                piece->unk_C = obj->unk_C;
                piece->unk_4 = obj->unk_4;
            }
            if ((gFloorObject != NULL && gFloorObject->unk_8C == -998) || D_800BDCE0 != NULL) {
                color[1] = 0xFF;
                color[2] = 0xFF;
                color[0] = 0xFF;
                if (D_800BDCE0 != NULL) {
                    color[0] = D_800BDCE0->unk_48;
                    color[1] = D_800BDCE0->unk_4C.w;
                    color[2] = D_800BDCE0->unk_50;
                }
                if (color[0] == 0 && color[1] == 0 && color[2] == 0) {
                    color[0] = 0xFF;
                    color[1] = 0xFF;
                    color[2] = 0xFF;
                }
                func_8007DA5C(obj, color);
                Audio_PlaySfxAt(0x80, 0, 6000.0f, obj->unk_FC, 0);
                func_8007DF00(obj, color, 1);
            } else {
                if (obj->type != 0x20 || obj->unk_30 >= 3) {
                    Audio_PlaySfxAt(0x43, 0, 10000.0f, obj->unk_FC, 0);
                }
                ParticleGen_Create(3, (s32)obj->unk_FC, (s32)&obj->unk_8, 4, 0, 0, (Object *)6,
                              (Object *)obj->unk_2C, 0, 0xA0, 0, NULL, 0);
            }
        }
        obj->unk_4C.w = state;
    } else if (state >= 4) {
        state--;
        if (obj->unk_50 != -999999) {
            obj->vel[0] = func_8001C724((sThrowStrength * 3000.0f + 1800.0f) * sThrowSpeed, obj->unk_50);
            obj->vel[2] = func_8001C6E4((sThrowStrength * 3000.0f + 1800.0f) * sThrowSpeed, obj->unk_50);
            obj->unk_FC[0] += obj->vel[0] * D_800A9528 / 100.0f;
            obj->unk_FC[2] += obj->vel[2] * D_800A9528 / 100.0f;
            gFloorY = obj->unk_138;
            Obj_MoveAndLand(obj, 0);
            obj->unk_138 = gFloorY;
            if (gWallObject != 0) {
                obj->unk_50 = -999999;
                state = 0;
            }
            if (obj->type == 0x18 || obj->type == 0x19 || obj->type == 0xF || obj->type == 0x15) {
                Actor_FloorHazard(obj);
            }
        } else {
            state = 0;
        }
        if (state == 3) {
            state = 0;
        }
        obj->unk_4C.w = state;
    } else {
        obj->unk_4C.w = state;
    }
    return 2;
}

/* `obj` is picked up by `carrier`: holding state 1, carried by Carried_Update, drawn by the
 * model's own draw function. */
void Obj_PickUp(Object *obj, Object *carrier) {
    obj->unk_28 = 0;
    if (obj->unk_2C == 0) {
        obj->unk_2C = 200;
    }
    if (obj->unk_30 < 0) {
        obj->unk_30 = 0;
    }
    obj->unk_4C.w = 1;
    obj->unk_170 = Carried_Update;
    obj->unk_C0 = 0;
    carrier->unk_4C.w = (s32)obj;
    sThrowSpeed = -1.0f;
    switch (obj->type) {
        case 0x1E:
        case 0x20:
            obj->unk_A4 = -1;
            obj->update = func_8003EF08;
            break;
        case 0x18:
            obj->unk_68 = 0;
            obj->update = func_8004B7D8;
            break;
        case 0x19:
        case 0x1B:
            obj->unk_68 = 0;
            obj->update = func_8003F3F4;
            break;
        default:
            obj->update = func_8003F3F4;
            break;
    }
}

/* Releases the object `carrier` holds: it gets its own update function back by type. */
void Obj_Release(Object *carrier) {
    Object *held = (Object *)carrier->unk_4C.w;

    if (held == NULL) {
        carrier->unk_4C.w = 0;
    } else {
        held->unk_C0 = 0;
        held->unk_4C.w = 0;
        carrier->unk_4C.w = 0;
        held->update = ModelActor_Draw;
        switch (held->type) {
            case 0x15:
                held->unk_170 = Minotaur_Update;
                break;
            case 0x16:
                held->unk_170 = Cyclops_Update;
                break;
            case 0x18:
                if (held->unk_10 == 0x16 && held->unk_9C == 1) {
                    held->unk_170 = Ares_SummonWaves;
                } else if (held->unk_10 == 0x16 && held->unk_9C == 2) {
                    held->unk_170 = Ares_Split;
                } else {
                    held->unk_170 = func_8004DA10;
                }
                held->update = func_8004B750;
                break;
            case 0x19:
                held->unk_170 = Thief_Update;
                break;
            case 0x1B:
                held->unk_170 = func_800568DC;
                break;
            case 0x1E:
            case 0x20:
                held->unk_170 = func_80034908;
                held->update = (void (*)(Object *))func_80014044;
                break;
            default:
                held->unk_170 = Obj_NoOp;
                held->update = (void (*)(Object *))func_80014044;
                break;
        }
    }
}

/* Puts down what `carrier` holds (Obj_Release); `throwIt` throws it (func_800347F4). In area 0,
 * an object with unk_3C == -99 marks the current trigger when gDialogVars.unk_4 is 1. */
void Obj_PutDown(Object *carrier, s32 throwIt) {
    Object *held = (Object *)carrier->unk_4C.w;

    if (held == NULL) {
        carrier->unk_4C.w = 0;
        return;
    }
    if (D_800BCC58 == 0 && held->unk_3C == -99) {
        if (gTriggers[D_80151ECC].unk_C == 0 && gDialogVars.unk_4 == 1) {
            gTriggers[D_80151ECC].unk_C = gDialogVars.unk_4;
        }
    }
    Obj_Release(carrier);
    if (held->type == 0x20 && held->unk_30 == 2) {
        Audio_PlaySfxAt(0x7A, 0, 6000.0f, carrier->unk_FC, 0);
    }
    if (throwIt) {
        func_800347F4(carrier, held);
    }
}

/* Throws the object `carrier` holds: it starts its flight (state 2 of Throwable_Fly) from the
 * carrier's hand (or from the carrier's position raised by its unk_12C, for type 0x20), heading
 * the carrier's way, and becomes gThrownObject. Carried actors take damage from the throw. */
void Obj_Throw(Object *carrier) {
    s32 heldW = carrier->unk_4C.w;
    s32 height = 0;

    if (heldW != 0) {
        Object *held = (Object *)heldW;

        held->unk_4C.w = 2;
        held->update = ModelActor_Draw;
        switch (held->type) {
            case 0x20:
                held->update = (void (*)(Object *))func_80014044;
                height = carrier->unk_12C;
                break;
            case 0x1E:
                held->update = (void (*)(Object *))func_80014044;
                held->unk_130 = 0.0f;
                break;
            case 0x15:
            case 0x19:
            case 0x1B:
                Obj_TakeDamage(carrier, held, 200);
                break;
            case 0x18:
                switch (held->unk_10) {
                    case 0xE:
                    case 0xF:
                    case 0x10:
                    case 0x11:
                    case 0x12:
                    case 0x16:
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
                        Obj_TakeDamage(carrier, held, 300);
                        break;
                    case 0x14:
                        Obj_TakeDamage(carrier, held, 400);
                        break;
                    case 0x15:
                        Obj_TakeDamage(carrier, held, 500);
                        break;
                }
                held->update = func_8004B750;
                break;
        }
        if (height == -1) {
            Obj_GetMtxWorldPos(carrier, held->unk_FC, &D_800BC9E8, 0);
        } else {
            held->unk_FC[0] = carrier->unk_FC[0];
            held->unk_FC[1] = carrier->unk_FC[1] + height;
            held->unk_FC[2] = carrier->unk_FC[2];
        }
        held->unk_50 = carrier->unk_8;
        gThrownObject = held;
        held->unk_8 = (carrier->unk_8 - 0x8000) & 0xFFFF;
        carrier->unk_4C.w = 0;
    }
}

/* Per-frame update of a carried or thrown object (unk_170 while carried). While it flies
 * (Throwable_Fly) carried actors play their held/thrown animations and hit what they meet
 * (Obj_BumpActors); the Minotaur regains health and breaks free when unk_68 runs out. Once it
 * stops, each actor type gets up and returns to its own update. */
void Carried_Update(Object *obj) {
    s32 result;
    s32 damage;

    if ((obj->unk_4C.w & 0xFFFF) > 0) {
        result = Throwable_Fly(obj);
        switch (obj->type) {
            case 0x15:
                obj->unk_B4 += 5;
                if (obj->unk_B4 > obj->unk_B8) {
                    obj->unk_B4 = obj->unk_B8;
                }
                if (obj->unk_68 != 0) {
                    obj->unk_68--;
                    ModelActor_AnimLoop(obj);
                    if (result == 2) {
                        ModelActor_SetAnim(obj, 0x9F, 0x190);
                        Obj_BumpActors(obj, 200, 200, 200, 200, 1000);
                    } else if (obj->unk_68 < 40) {
                        ModelActor_SetAnim(obj, 0x9B, 0x190);
                    } else {
                        ModelActor_SetAnim(obj, 0xA3, 0x100);
                    }
                } else {
                    Obj_PutDown(D_800BD2D0, 1);
                }
                break;
            case 0x18:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xCB, 0x190);
                    switch (obj->unk_10) {
                        case 0xE:
                        case 0xF:
                        case 0x10:
                        case 0x11:
                        case 0x12:
                        case 0x16:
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
                            damage = 500;
                            break;
                        case 0x14:
                        case 0x15:
                            damage = 800;
                            break;
                    }
                    Obj_BumpActors(obj, 100, 100, 100, 100, damage);
                } else {
                    ModelActor_SetAnim(obj, obj->unk_88 + 0xC6, 0x190);
                }
                break;
            case 0x19:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, 0x10D, 0x100);
                    Obj_BumpActors(obj, 100, 100, 100, 100, 400);
                } else {
                    ModelActor_SetAnim(obj, 0x10A, 0x100);
                }
                break;
            case 0x1B:
                ModelActor_AnimLoop(obj);
                if (result == 2) {
                    ModelActor_SetAnim(obj, 0x132, 0x100);
                    Obj_BumpActors(obj, 100, 100, 100, 100, 600);
                } else {
                    ModelActor_SetAnim(obj, 0x12F, 0x100);
                }
                break;
            default:
                if (result == 2) {
                    Obj_BumpActors(obj, 150, 150, 150, 150, obj->unk_2C * 2);
                }
                break;
        }
    } else {
        obj->unk_C0 = 0;
        switch (obj->type) {
            case 0x1B:
                if (obj->unk_B4 <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, 0x12D, 300);
                    } else {
                        ModelActor_SetAnim(obj, 0x12E, 300);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, 0x129, 300);
                    } else {
                        ModelActor_SetAnim(obj, 0x12A, 300);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->unk_170 = func_800568DC;
                }
                break;
            case 0x15:
                gFloorY = obj->unk_138;
                Obj_MoveAndLand(obj, 0);
                obj->unk_138 = gFloorY;
                ModelActor_SetAnim(obj, 0xA0, 0x100);
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->unk_170 = Minotaur_Update;
                    Actor_FloorHazard(obj);
                }
                break;
            case 0x18:
                if (obj->unk_B4 <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xCC, 0x180);
                    } else {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xCD, 0x180);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xCE, 0x100);
                    } else {
                        ModelActor_SetAnim(obj, obj->unk_88 + 0xCF, 0x100);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    if (obj->unk_10 == 0x16) {
                        if (obj->unk_9C == 1) {
                            obj->unk_170 = Ares_SummonWaves;
                        } else if (obj->unk_9C == 2) {
                            obj->unk_170 = Ares_Split;
                        } else {
                            obj->unk_170 = func_8004DA10;
                        }
                    } else {
                        obj->unk_170 = func_8004DA10;
                    }
                }
                break;
            case 0x19:
                if (obj->unk_B4 <= 0) {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, 0x10E, 0x180);
                    } else {
                        ModelActor_SetAnim(obj, 0x10F, 0x180);
                    }
                } else {
                    if (Obj_CanMoveBack(obj)) {
                        ModelActor_SetAnim(obj, 0x110, 0x100);
                    } else {
                        ModelActor_SetAnim(obj, 0x111, 0x100);
                    }
                }
                if (ModelActor_AnimOnce(obj) == 1) {
                    obj->unk_170 = Thief_Update;
                }
                break;
            case 0x20:
                if (D_800BCC58 == 0 && obj->unk_3C == -1 &&
                    (gDialogVars.unk_4 == 1 || gDialogVars.unk_4 == 2)) {
                    if (++gDialogVars.unk_7C >= 8) {
                        gTriggers[D_80151EC4].unk_C = 1;
                    }
                    if (gTriggers[D_801517C4].unk_C == 0 && gDialogVars.unk_4 == 1) {
                        gTriggers[D_801517C4].unk_C = gDialogVars.unk_4;
                    }
                }
                obj->unk_170 = Obj_NoOp;
                break;
            case 0x1E: {
                s32 diff;
                s32 offset;

                obj->unk_170 = Obj_NoOp;
                obj->unk_B4 = 0;
                diff = WrapAngleS16(obj->unk_50 - obj->unk_8);
                offset = 0x4000 - ABS(diff);
                obj->unk_68 = ABS(offset) >> 11;
                if (Obj_InView(obj, D_800BD2D0, 0x8000, 0) ? !Obj_CanMoveBack(obj)
                                                               : Obj_CanMoveForward(obj)) {
                    obj->unk_60 = -1;
                    obj->unk_50 = obj->unk_8;
                } else {
                    obj->unk_60 = -2;
                    obj->unk_50 = (obj->unk_8 + 0x8000) & 0xFFFF;
                }
                Townsperson_KnockOver(obj);
                obj->unk_170 = Townsperson_KnockOver;
                break;
            }
            default:
                obj->unk_170 = Obj_NoOp;
                break;
        }
        obj->vel[1] = 0.0f;
    }
}

/* Stores in other->unk_C4 the angle of `other` seen from `obj`, relative to obj's heading;
 * returns whether it is on the positive side (0 when `other` has no health left). */
s32 func_80030EF0(Object *obj, Object *other) {
    s32 angle;

    if (other->unk_B4 > 0) {
        angle = WrapAngleS16(atan2s(other->unk_FC[0] - obj->unk_FC[0], other->unk_FC[2] - obj->unk_FC[2]) -
                             obj->unk_8);
        other->unk_C4 = angle;
        return angle >= 0;
    }
    return 0;
}

/* Whether `target` lies within the cone `fov` wide around obj's heading (the absolute angle is
 * stored in target->unk_C4) and, if `checkSight`, nothing blocks the line between their heads
 * (positions raised by unk_12C). A target with max health but none left only counts as type
 * 0x16. */
/* The absolute angle is kept in another register; the cone test branches the other way. */
#ifdef NON_MATCHING
s32 Obj_InView(Object *obj, Object *target, s32 fov, s32 checkSight) {
    s32 angle;

    if (target->unk_B8 <= 0 || target->type == 0x16 || target->unk_B4 > 0) {
        angle = WrapAngleS16(atan2s(target->unk_FC[0] - obj->unk_FC[0], target->unk_FC[2] - obj->unk_FC[2]) -
                             obj->unk_8);
        angle = ABS(angle);
        target->unk_C4 = angle;
        if (fov >> 1 < angle) {
            return 0;
        }
        if (checkSight) {
            obj->unk_FC[1] += obj->unk_12C;
            target->unk_FC[1] += target->unk_12C;
            if (Collision_SegmentBlocked((Vec3f *)obj->unk_FC, (Vec3f *)target->unk_FC)) {
                obj->unk_FC[1] -= obj->unk_12C;
                target->unk_FC[1] -= target->unk_12C;
                return 0;
            }
            obj->unk_FC[1] -= obj->unk_12C;
            target->unk_FC[1] -= target->unk_12C;
        }
        return 1;
    }
    return 0;
}
#else
INCLUDE_ASM("src/game/tu_304C0", Obj_InView);
#endif

/* $s0/$s1 allocation of angle and range differs. */
#ifdef NON_MATCHING
/* Whether (targetX, targetZ) lies within the cone of width `range` (16-bit angle) around
 * `angle` as seen from (x, z). */
s32 PointInCone(f32 x, f32 z, s32 angle, f32 targetX, f32 targetZ, s32 range) {
    angle = WrapAngleS16(atan2s(targetX - x, targetZ - z) - angle);
    if (angle < 0) {
        angle = -angle;
    }
    return (range >> 1) >= angle;
}
#else
INCLUDE_ASM("src/game/tu_304C0", PointInCone);
#endif

/* Whether `target` is alive, within `dist` (3D) of `obj` and inside the cone of width `angle`
 * around obj's heading. */
s32 Obj_CanHit(Object *obj, Object *target, s32 angle, s32 dist) {
    s32 diff;

    if (target->unk_B4 <= 0 || dist < Obj_Distance(target, obj, 1, 0)) {
        return FALSE;
    }
    diff = WrapAngleS16(atan2s(target->unk_FC[0] - obj->unk_FC[0], target->unk_FC[2] - obj->unk_FC[2]) - obj->unk_8);
    return ABS(diff) <= (angle >> 1);
}

/* Whether `obj` and `target` face each other (each within the other's cone of width `angle`). */
s32 Obj_FacingEachOther(Object *obj, Object *target, s32 angle) {
    if (target == NULL || obj == NULL) {
        return FALSE;
    }
    if (!Obj_InView(obj, target, angle, 0) || !Obj_InView(target, obj, angle, 0)) {
        return FALSE;
    }
    return TRUE;
}

/* Saved-register allocation differs (obj, best, bestBehindDist). */
#ifdef NON_MATCHING
/* Nearest object of type lo..hi within `range` (horizontal) inside obj's cone of width `angle`;
 * when there is none and `orBehind`, the nearest one within `range` outside the cone. */
Object *func_80031238(Object *obj, s32 lo, s32 hi, s32 range, s32 angle, s32 orBehind) {
    Object *best = NULL;
    Object *cur = NULL;
    Object *bestBehind = NULL;
    s32 bestBehindDist = range + 1;
    s32 bestDist = bestBehindDist;
    s32 dist;

    while ((cur = Obj_FindTypeRange(lo, hi, cur, 0)) != NULL) {
        if (Obj_InView(obj, cur, angle, 0)) {
            dist = Obj_Distance(cur, obj, 0, 0);
            if (dist < range && dist < bestDist) {
                best = cur;
                bestDist = dist;
            }
        } else if (best == NULL) {
            dist = Obj_Distance(cur, obj, 0, 0);
            if (dist < range && dist < bestBehindDist) {
                bestBehind = cur;
                bestBehindDist = dist;
            }
        }
    }
    if (orBehind) {
        if (best == NULL) {
            return bestBehind;
        }
    }
    return best;
}
#else
INCLUDE_ASM("src/game/tu_304C0", func_80031238);
#endif

/* Nearest object of type lo..hi within `range` (horizontal) of `obj`; Obj_FindTypeRange's
 * flag is `arg4`; with `checkLine`, only objects not hidden behind a wall. */
Object *Obj_FindNearest(Object *obj, s32 lo, s32 hi, s32 range, s32 arg4, s32 checkLine) {
    Object *best = NULL;
    Object *cur = NULL;
    s32 bestDist = range + 1;
    s32 dist;

    while ((cur = Obj_FindTypeRange(lo, hi, cur, arg4)) != NULL) {
        if (checkLine && Collision_SegmentBlocked((Vec3f *)obj->unk_FC, (Vec3f *)cur->unk_FC)) {
            continue;
        }
        dist = Obj_Distance(cur, obj, 0, 0);
        if (dist < range && dist < bestDist) {
            best = cur;
            bestDist = dist;
        }
    }
    return best;
}

/* Lock-on cycling: collects the objects of type lo..hi within `range` of `obj` into
 * gLockOnList sorted by distance, then returns the next one after the previous choice (the
 * nearest when the nearest changed or the list wrapped). */
Object *LockOn_Next(Object *obj, Object *current, s32 lo, s32 hi, s32 range, s32 arg5) {
    Object *prevNearest;
    Object *cur = NULL;
    s32 count = 0;
    s32 i;
    s32 dist;

    prevNearest = gLockOnList[0].obj;
    for (i = 0; i < 10; i++) {
        gLockOnList[i].obj = NULL;
        gLockOnList[i].dist = range + 1;
    }
    Obj_Distance(current, obj, 0, 0);
    while ((cur = Obj_FindTypeRange(lo, hi, cur, arg5)) != NULL) {
        dist = Obj_Distance(cur, obj, 0, 0);
        if (dist < range) {
            gLockOnList[count].obj = cur;
            gLockOnList[count].dist = dist;
            count++;
        }
    }
    if (count >= 2) {
        LockOn_Sort(gLockOnList, 0, count);
        if (gLockOnList[0].obj != prevNearest || ++sLockOnIndex >= count) {
            sLockOnIndex = 0;
        }
        return gLockOnList[sLockOnIndex].obj;
    }
    return gLockOnList[0].obj;
}

/* Quicksort of list[left..right] by distance (K&R qsort). */
void LockOn_Sort(Unk_80146078 *list, s32 left, s32 right) {
    s32 i;
    s32 last;

    if (left < right) {
        LockOn_Swap(list, left, (left + right) >> 1);
        last = left;
        for (i = left + 1; i <= right; i++) {
            if (list[i].dist < list[left].dist) {
                LockOn_Swap(list, ++last, i);
            }
        }
        LockOn_Swap(list, left, last);
        LockOn_Sort(list, left, last - 1);
        LockOn_Sort(list, last + 1, right);
    }
}

/* Swaps list[i] and list[j]. */
void LockOn_Swap(Unk_80146078 *list, s32 i, s32 j) {
    Unk_80146078 tmp;

    tmp.obj = list[i].obj;
    tmp.dist = list[i].dist;
    list[i].obj = list[j].obj;
    list[i].dist = list[j].dist;
    list[j].obj = tmp.obj;
    list[j].dist = tmp.dist;
}

/* `attacker` hits `target` for `damage`: unless the target is the player and is invulnerable
 * (D_800C818C, or shielded per character), rumbles for the player, lowers health (unk_B4, not
 * below 0) and shows the enemy health bar (not for type 0xD). Returns TRUE when the hit kills. */
s32 Obj_TakeDamage(Object *attacker, Object *target, s32 damage) {
    D_801460E8 = 0;
    if (target->unk_B4 > 0) {
        if (target == D_800BD2D0) {
            if (D_800C818C != 0) {
                return FALSE;
            }
            switch (target->unk_10) {
                case 1:
                case 2:
                    if (target->unk_7C != 0) {
                        return FALSE;
                    }
                    break;
                case 3:
                case 4:
                    if (target->unk_50 != 0) {
                        return FALSE;
                    }
                    break;
                case 5:
                default:
                    break;
            }
            Rumble_SendCmd(3, 0);
            Rumble_SendCmd(2, 3);
            Rumble_SendCmd(4, 0);
        }
        target->unk_B4 -= damage;
        if (target->unk_B4 < 0) {
            target->unk_B4 = 0;
        }
        if (target->type != 0xD) {
            D_800BD348->unk_58 = (s32)target;
            D_800BD348->unk_5C = target->unk_B4;
            D_800BD348->unk_60 = target->unk_B8;
            D_800BD348->unk_64 = 160;
        }
        if (target->unk_B4 == 0) {
            target->unk_18 = 0xFF;
            return TRUE;
        }
        if (target->unk_BC != 0) {
            target->unk_CC--;
        } else {
            target->unk_CC = 0;
        }
        target->unk_BC -= damage;
    }
    return FALSE;
}

/* The type == 0x1E test branches the other way. */
#ifdef NON_MATCHING
/* Spawns the spinning daze effect (slot 0x52, type 0x45) above `obj`; its height depends on
 * obj's type. */
void DazeFx_Spawn(Object *obj) {
    Object *fx = func_80026748(0x52);

    fx->unk_170 = DazeFx_Update;
    fx->unk_14 = RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0);
    fx->type = 0x45;
    fx->unk_54 = (s32)obj;
    fx->unk_18 = 0xFF;
    fx->scale[0] += 128.0f;
    fx->scale[1] += 128.0f;
    fx->scale[2] += 128.0f;
    fx->unk_8 = RandRange(0, 0xFFFF);
    if (obj->type < 0x15) {
        fx->unk_50 = 330;
    } else if (obj->type < 0x17) {
        fx->unk_50 = 450;
    } else if (obj->type == 0x1E) {
        fx->unk_50 = 380;
    } else {
        fx->unk_50 = 330;
    }
}
#else
INCLUDE_ASM("src/game/tu_304C0", DazeFx_Spawn);
#endif

/* Daze effect update: spins above its owner (unk_54) and destroys itself once the owner is
 * dead, gone, locked on by the player, or no longer dazed. */
void DazeFx_Update(Object *obj) {
    Object *owner = (Object *)obj->unk_54;
    s32 done = FALSE;

    if (owner != NULL) {
        if (owner->unk_B4 <= 0 || D_800BD2D0->unk_4C.w == (s32)owner || owner->unk_170 == func_80034248 ||
            owner->unk_18 == 0 || owner->update == Obj_NoOp) {
            done = TRUE;
        }
    }
    if (obj->unk_54 == 0) {
        done = TRUE;
    } else {
        obj->unk_8 = (obj->unk_8 + 0x1100) & 0xFFFF;
        obj->unk_FC[0] = owner->unk_FC[0];
        obj->unk_FC[1] = owner->unk_FC[1] + (f32)obj->unk_50;
        obj->unk_FC[2] = owner->unk_FC[2];
        if (owner->type == 0x1E) {
            if (owner->unk_60 >= 0) {
                done = TRUE;
            }
        } else if (owner->unk_68 <= 0) {
            done = TRUE;
        }
    }
    if (done) {
        obj->destroy(obj);
    }
}

/* Register allocation differs: the ROM walks &other->unk_FC[1] and keeps TRUE in $t0. */
#ifdef NON_MATCHING
/* Every other frame, finds the first actor (types 0xF..0x1E, 0x26..0x37, 0x3E) other than `obj`
 * whose position is within obj's box (half sizes `rangeX`, `rangeY`, `rangeZ`) and horizontal
 * distance `dist`, each widened by the actor's size; pushes it out of obj and applies the
 * actor's contact handler with `damage` (type 0x3E instead hurts obj). Returns that actor. */
Object *Obj_BumpActors(Object *obj, s32 rangeX, s32 rangeY, s32 rangeZ, s32 dist, s32 damage) {
    Object *other;
    Object *end;
    s32 boxX;
    s32 boxY;
    s32 boxZ;
    s32 radius;
    s32 d;

    if (D_800BDE08 & 1) {
        return NULL;
    }
    other = Obj_First(0);
    end = Obj_End(0);
    for (; other <= end; other++) {
        if (other == obj) {
            continue;
        }
        switch (other->type) {
            case 0x16:
                boxX = rangeX + 250;
                boxY = rangeY + 250;
                boxZ = rangeZ + 250;
                radius = dist + 250;
                break;
            case 0x15:
            case 0x19:
                boxX = rangeX + 150;
                boxY = rangeY + 150;
                boxZ = rangeZ + 150;
                radius = dist + 150;
                break;
            case 0xF:
                boxX = rangeX + 100;
                boxY = rangeY + 50;
                boxZ = rangeZ + 100;
                radius = dist + 100;
                break;
            case 0x10:
            case 0x11:
            case 0x18:
            case 0x1B:
            case 0x1E:
                boxX = rangeX + 100;
                boxY = rangeY + 100;
                boxZ = rangeZ + 100;
                radius = dist + 100;
                break;
            case 0x3E:
                boxX = rangeX;
                boxY = rangeY;
                radius = dist;
                boxZ = rangeZ;
                break;
            default:
                if (!IN_RANGE(other->type, 0x26, 0x38)) {
                    continue;
                }
                boxX = rangeX + 200;
                boxY = rangeY + 200;
                boxZ = rangeZ + 200;
                radius = dist + 200;
                break;
        }
        if ((f32)boxX < fabsf(obj->unk_FC[0] - other->unk_FC[0])) {
            continue;
        }
        if ((f32)boxZ < fabsf(obj->unk_FC[2] - other->unk_FC[2])) {
            continue;
        }
        if ((f32)boxY < fabsf(obj->unk_FC[1] - other->unk_FC[1])) {
            continue;
        }
        d = Obj_Distance(obj, other, 0, 0);
        if (radius < d) {
            continue;
        }
        Obj_PushOut(other, obj, radius, d);
        switch (other->type) {
            case 0x15:
                Minotaur_Collide(other, NULL, NULL, 0, damage, 0x23, 0, TRUE);
                break;
            case 0x16:
                Cyclops_Collide(other, NULL, NULL, 0, damage, 0x23, 0, TRUE, TRUE);
                break;
            case 0x18:
                func_8004E72C(other, NULL, NULL, 0, damage, 0x23, 0, TRUE, TRUE, 0);
                break;
            case 0x19:
                Thief_Contact(other, NULL, NULL, 0, damage, 0x23, 0, TRUE, TRUE);
                break;
            case 0xF:
                func_80055308(other, NULL, NULL, 0, damage, 0x23, 0, TRUE);
                break;
            case 0x1E:
                Townsperson_Hit(other, NULL, NULL, 0, damage, 0x23, 0, TRUE);
                break;
            case 0x1B:
                func_80057144(other, NULL, NULL, 0, damage, 0x23, 0, TRUE, TRUE);
                break;
            case 0x10:
                Witch_Contact(other, NULL, NULL, 0, damage, 0x23, 0, TRUE);
                break;
            case 0x11:
                Harpy_Contact(other, NULL, NULL, 0, damage, 0x23, 0, TRUE);
                break;
            case 0x3E:
                if (Obj_TakeDamage(other, obj, 25)) {
                    obj->unk_28 = 0;
                }
                break;
        }
        return other;
    }
    return NULL;
}
#else
INCLUDE_ASM("src/game/tu_304C0", Obj_BumpActors);
#endif

/* Turns obj's heading toward `target` by AngleApproach steps of `speed`. */
void Obj_TurnToward(Object *obj, Object *target, s32 speed) {
    s32 angle = atan2s(obj->unk_FC[0] - target->unk_FC[0], obj->unk_FC[2] - target->unk_FC[2]) & 0xFFFF;

    obj->unk_8 = AngleApproach((angle + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, speed);
}

/* Actor spawner (FOTENT*, type 0x40): state unk_9C 0 waits until spawn group unk_34 has a kill
 * to replace (D_800BDD5C[unk_34]), 1 waits 105 frames, 2 spawns actor type unk_50 at
 * (unk_44, y, unk_4C) with the spawner's overrides and turns it to the player; unk_3C is the
 * number of spawns left (state 3 = done). */
void Spawner_Update(Object *obj) {
    Object *actor;

    switch (obj->unk_9C) {
        case 0:
            if (D_800BDD5C[obj->unk_34] >= 0) {
                D_800BDD5C[obj->unk_34]--;
                obj->unk_98 = 105;
                obj->unk_9C = 1;
                obj->unk_3C--;
            }
            break;
        case 1:
            if (obj->unk_98 != 0) {
                obj->unk_98--;
            } else {
                obj->unk_9C = 2;
            }
            break;
        case 2:
            actor = actor_spawn(obj->unk_50, obj->unk_44, obj->unk_FC[1], obj->unk_4C.w);
            if (actor != NULL) {
                actor->unk_C0 = 0;
                Actor_SetParams(actor, NULL, obj->unk_50);
                if (obj->unk_2C != 0) {
                    actor->unk_2C = obj->unk_2C;
                }
                if (obj->unk_30 != 0) {
                    actor->unk_B4 = obj->unk_30;
                    actor->unk_B8 = obj->unk_30;
                }
                actor->unk_34 = obj->unk_34;
                if (obj->unk_38 != 0) {
                    actor->unk_38 = obj->unk_38;
                }
                if (obj->unk_54 != 0) {
                    actor->unk_54 = obj->unk_54;
                }
                actor->unk_84 = 0x53;
                switch (obj->unk_50) {
                    case 2:
                    case 0x32:
                        actor->unk_94 = 10;
                        break;
                    case 0x22:
                        actor->unk_94 = 20;
                        break;
                    default:
                        actor->unk_94 = 5;
                        break;
                }
                actor->unk_80 = -1;
                Obj_UpdateSector(actor, obj->unk_44, obj->unk_4C.w);
                Obj_TurnToward(actor, D_800BD2D0, 1);
            }
            if (obj->unk_3C <= 0) {
                obj->unk_9C = 3;
            } else {
                obj->unk_9C = 0;
            }
            break;
    }
}

/* Creates the model actor in slot 0x3F at `src`'s position (type 0x45, update func_800322A4),
 * with src's unk_4/unk_C and health, heading from src's unk_48 in degrees, animation 12. */
Object *func_80032184(Object *src) {
    Object *obj = ModelActor_Create(0x3F, src->unk_FC[0], src->unk_FC[1], src->unk_FC[2]);

    obj->unk_14 = RenderState_Pack(0, 1, 2, 3, 0, 0, 1, 0);
    obj->unk_C = src->unk_C;
    obj->unk_4 = src->unk_4;
    obj->unk_8 = src->unk_48 * -0xFFFF / 360;
    obj->unk_C0 = 0;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->priority = 2;
    obj->type = 0x45;
    obj->unk_170 = func_800322A4;
    obj->unk_B4 = src->unk_B4;
    obj->unk_B8 = src->unk_B8;
    ModelActor_SetAnim(obj, 12, 0x100);
    return obj;
}

/* Wrecked spawner model: plays the damage animation once per hit (0xC..0xE by remaining
 * health, 0xF and a crash sound at 0), then fades out and is destroyed after the collapse. */
void func_800322A4(Object *obj) {
    if (obj->unk_64 == 0) {
        obj->unk_64 = ModelActor_AnimOnce(obj);
    } else if (obj->unk_60 != 0) {
        obj->unk_60 = 0;
        obj->unk_64 = 0;
        if (obj->unk_B4 == 0) {
            ModelActor_SetAnim(obj, 0xF, 0x100);
            Audio_PlaySfxAt(0x40, 2, 5000.0f, obj->unk_FC, 0);
        } else {
            f32 max = obj->unk_B8;

            if ((s32)(max / 3.0f) >= obj->unk_B4) {
                ModelActor_SetAnim(obj, 0xE, 0x100);
            } else if ((s32)(max * 0.66f) >= obj->unk_B4) {
                ModelActor_SetAnim(obj, 0xD, 0x100);
            } else {
                ModelActor_RestartAnim(obj, 0xC, 0x100);
            }
        }
    }
    if (obj->unk_64 == 1 && obj->unk_A4 == 0xF) {
        obj->priority = 7;
        obj->unk_18 -= 6;
        if (obj->unk_18 <= 0) {
            obj->unk_18 = 0;
            obj->destroy(obj);
        }
    }
}

/* Destroyed spawner: kinds 1..3 (unk_44) leave debris model 0x3C..0x3E; otherwise fades out,
 * drops its item and is destroyed. */
void func_800323E4(Object *obj) {
    obj->unk_C0 = 0;
    if (obj->unk_44 == 1) {
        func_80033B34(obj, 0x3C, 9);
        obj->destroy(obj);
    } else if (obj->unk_44 == 2) {
        func_80033B34(obj, 0x3D, 10);
        obj->destroy(obj);
    } else if (obj->unk_44 == 3) {
        func_80033B34(obj, 0x3E, 11);
        obj->destroy(obj);
    } else {
        obj->priority = 8;
        obj->unk_18 -= 6;
        if (obj->unk_18 < 0) {
            obj->unk_18 = 0;
            Obj_DropItem(obj);
            obj->destroy(obj);
        }
    }
}

/* Hit handler of the spawner (Spawner_Update): creates its damage model on the first hit, takes
 * `damage` from `other`; destroyed → func_800323E4, else the model plays its hurt animation. */
/* NON_MATCHING: the ROM loads unk_8C into $v0 and copies it to $v1 in the first branch. */
#ifdef NON_MATCHING
s32 Spawner_Contact(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4) {
    s32 result = 0;

    if (damage != 0 && (other == NULL || gWallObject == (s32)obj)) {
        obj->unk_28 = 0xC4;
        obj->unk_88 = arg3;
        if (obj->unk_170 == Spawner_Update && obj->unk_8C == 0) {
            obj->update = Obj_NoOp;
            obj->unk_8C = (s32)func_80032184(obj);
        }
        if (Obj_TakeDamage(other, obj, damage)) {
            Object *model;

            if (obj->unk_DC == 0) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x80, 1, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 5;
            }
            if ((model = (Object *)obj->unk_8C) != NULL) {
                model->unk_28 = 0;
                model->unk_30 = arg3;
                model->unk_60 = 1;
                model->unk_B4 = 0;
            }
            obj->unk_28 = 0;
            obj->unk_170 = func_800323E4;
            func_800323E4(obj);
        } else if (obj->unk_8C != 0) {
            Object *model;

            if (obj->unk_DC == 0) {
                Audio_PlaySfxAt(guRandom() % 2 + 0x80, 1, 5000.0f, obj->unk_FC, 0);
                obj->unk_DC = 5;
            }
            model = (Object *)obj->unk_8C;
            model->unk_28 = 0x94;
            model->unk_30 = arg3;
            model->unk_60 = 1;
            model->unk_B4 = obj->unk_B4;
        }
        result |= 1;
        return result;
    }
}
#else
INCLUDE_ASM("src/game/tu_304C0", Spawner_Contact);
#endif

/* Hit handler of the level objects held in D_80151ED0..D_80151ED8 (only flinch, set
 * D_80151EA0's unk_88 to 600) and D_80151828..D_80151838 (take damage; when destroyed call
 * func_800381EC(unk_74) and func_800323E4). Needs `other` to face `obj` (func_8003382C). */
s32 func_8003266C(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4) {
    s32 result = 0;
    s32 killed;

    if (damage != 0 && gWallObject == (s32)obj) {
        if (func_8003382C(other, obj, arg4, 0xA000)) {
            if (obj == (Object *)D_80151ED0 || obj == (Object *)D_80151ED4 || obj == (Object *)D_80151ED8) {
                obj->unk_28 = 0xC4;
                obj->unk_88 = arg3;
                if (obj->unk_DC == 0) {
                    Audio_PlaySfxAt(0x16, 2, 6000.0f, other->unk_FC, 0);
                    obj->unk_DC = 9;
                }
                result |= 1;
                ((Object *)D_80151EA0)->unk_88 = 600;
            } else if (obj == (Object *)D_80151828 || obj == (Object *)D_80151830 || obj == (Object *)D_80151834 ||
                       obj == (Object *)D_80151838) {
                obj->unk_28 = 0xC4;
                obj->unk_88 = arg3;
                killed = Obj_TakeDamage(other, obj, damage);
                result |= 1;
                if (killed) {
                    func_800381EC((Object *)obj->unk_74);
                    obj->unk_28 = 0;
                    obj->unk_170 = func_800323E4;
                    func_800323E4(obj);
                }
            }
        }
        return result;
    }
}

/* Whether the object's (x, z) lies inside sector number `sector` (even-odd test against the
 * sector's polygon). */
s32 ObjectisInSector(Object *obj, s32 sector) {
    s32 pt[2];
    Unk_800BD6C8 *found;
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 ok = FALSE;
    s32 i;
    s32 inside = 0;
    s32 above;
    s32 curAbove;

    for (i = 0; i < gSectorMax; i++) {
        if (i == sector) {
            ok = TRUE;
            found = &gSectors[i];
            break;
        }
    }
    if (!ok) {
        fatal_error("ObjectisInSector(): Couldn't find sector id:%d\n");
    }
    pt[0] = obj->unk_FC[0];
    pt[1] = obj->unk_FC[2];
    prev = found->points;
    above = pt[1] >= prev[0][1];
    for (i = 1; i < found->count; i++) {
        cur = &found->points[i];
        curAbove = pt[1] >= cur[0][1];
        if (above != curAbove) {
            if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                inside = !inside;
            }
        }
        prev = cur;
        above = curAbove;
    }
    return inside;
}

/* Whether the object's (x, z) lies inside any sector whose unk_08 is `kind`. */
s32 Obj_InSectorKind(Object *obj, s32 kind) {
    s32 pt[2];
    Unk_800BD6C8 *s;
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 i;
    s32 j;
    s32 inside = 0;
    s32 above;
    s32 curAbove;

    for (i = 0; i < gSectorMax; i++) {
        if (gSectors[i].unk_08 == kind) {
            s = &gSectors[i];
            pt[0] = obj->unk_FC[0];
            pt[1] = obj->unk_FC[2];
            prev = s->points;
            above = pt[1] >= prev[0][1];
            for (j = 1; j < s->count; j++) {
                cur = &s->points[j];
                curAbove = pt[1] >= cur[0][1];
                if (above != curAbove) {
                    if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                        inside = !inside;
                    }
                }
                prev = cur;
                above = curAbove;
            }
            if (inside) {
                return inside;
            }
        }
    }
    return inside;
}

/* Whether (x, z) lies inside sector `sector`. */
s32 PointInSector(s32 x, s32 z, s32 sector) {
    s32 pt[2];
    Unk_800BD6C8 *s = &gSectors[sector];
    s32 (*prev)[2];
    s32 (*cur)[2];
    s32 j;
    s32 inside;
    s32 above;
    s32 curAbove;

    pt[0] = x;
    pt[1] = z;
    prev = s->points;
    inside = 0;
    above = pt[1] >= prev[0][1];
    for (j = 1; j < s->count; j++) {
        cur = &s->points[j];
        curAbove = pt[1] >= cur[0][1];
        if (above != curAbove) {
            if (((cur[0][1] - pt[1]) * (prev[0][0] - cur[0][0]) >= (cur[0][0] - pt[0]) * (prev[0][1] - cur[0][1])) == curAbove) {
                inside = !inside;
            }
        }
        prev = cur;
        above = curAbove;
    }
    return inside;
}

/* Stores in obj->unk_80 the first sector containing (x, z): sectors of kind 4 are skipped, the
 * player also skips kind 2 (and gets -1 when outside the first candidate), other objects only
 * consider kind 0. */
void Obj_UpdateSector(Object *obj, s32 x, s32 z) {
    s32 i;

    for (i = 0; i < gSectorMax; i++) {
        if (gSectors[i].unk_08 != 4) {
            if (obj == D_800BD2D0) {
                if (gSectors[i].unk_08 != 2) {
                    if (PointInSector(x, z, i)) {
                        obj->unk_80 = i;
                        return;
                    }
                    obj->unk_80 = -1;
                }
            } else if (gSectors[i].unk_08 == 0 && PointInSector(x, z, i)) {
                obj->unk_80 = i;
                return;
            }
        }
    }
}

/* Moves a bouncing pickup: gravity plus `bounce` / 4 upward, horizontal velocity, landing; on
 * landing it bounces again at 3/4 of `bounce`. Returns the new bounce speed. */
/* NON_MATCHING: the ROM stores vel[1] and reloads it, and allocates obj/bounce to $s1/$s0. */
#ifdef NON_MATCHING
s32 func_80032CA4(Object *obj, s32 bounce) {
    f32 ticks;
    f32 dx;
    f32 dz;
    s32 landed;

    Obj_SavePos(obj);
    ticks = D_800A9528;
    dx = obj->vel[0] * ticks / 100.0f;
    dz = obj->vel[2] * ticks / 100.0f;
    obj->vel[1] = obj->vel[1] + (f32)(bounce >> 2) * gDeltaTime - gDeltaTime * 11500.0f;
    obj->unk_FC[1] += obj->vel[1] * gDeltaTime;
    obj->unk_FC[0] += dx;
    obj->unk_FC[2] += dz;
    gFloorY = obj->unk_138;
    landed = Obj_MoveAndLand(obj, 0);
    obj->unk_138 = gFloorY;
    if (landed) {
        obj->unk_FC[1] = gFloorY + 1.0f;
        bounce = bounce * 0.75;
        obj->vel[1] = bounce;
    }
    return bounce;
}
#else
INCLUDE_ASM("src/game/tu_304C0", func_80032CA4);
#endif

/* Pickup update: spins; counts down its lifetime (unk_54 > 0) and fades out at 0; a pickup with
 * lifetime 0 is taken (func_8000D5E0); bounces while unk_40 > 100. */
void Pickup_Update(Object *obj) {
    obj->unk_8 = (obj->unk_8 + 0x300) & 0xFFFF;
    if (obj->unk_54 > 0) {
        obj->unk_54--;
        if (obj->unk_54 == 0) {
            func_8000D5E0(obj, 0, 0x20);
            return;
        }
    } else if (obj->unk_54 == 0) {
        obj->update = Obj_NoOp;
        func_8000D5E0(obj, 0, 0x100);
        return;
    }
    if ((s32)obj->unk_40 > 100) {
        obj->unk_40 = func_80032CA4(obj, obj->unk_40);
    }
}

/* Drops the object's item (object slot unk_84, amount unk_94) at its position as a bouncing
 * pickup (type 0x46); dinars (0x53) or an amount of 0 vanish after 200 frames. */
void Obj_DropItem(Object *obj) {
    Object *item;

    if (obj != NULL && obj->unk_84 != -1) {
        item = func_80026748(obj->unk_84);
        item->unk_14 = RenderState_Pack(0, 1, 2, 3, 0, 0, 1, 0);
        item->type = 0x46;
        item->unk_170 = Pickup_Update;
        item->unk_FC[0] = obj->unk_FC[0];
        item->unk_FC[1] = obj->unk_FC[1];
        item->unk_FC[2] = obj->unk_FC[2];
        item->unk_130 = 100.0f;
        item->unk_B4 = 100;
        item->unk_40 = 0xB22;
        item->unk_B0 = 1;
        item->vel[1] = 2850.0f;
        item->unk_18 = 0xFF;
        item->unk_138 = item->unk_FC[1];
        if (obj->unk_94 != 0) {
            item->unk_58 = obj->unk_94;
            if (obj->unk_84 != 0x53) {
                item->unk_54 = -1;
            } else {
                item->unk_54 = 200;
            }
        } else {
            item->unk_54 = 200;
        }
        Audio_PlaySfxAt(guRandom() % 2 + 0x91, 1, 6000.0f, item->unk_FC, 0);
    }
}

/* Pickup touched by `other` (the player) within 100: applies item unk_10 (0x53 dinars, 0x54..0x57
 * health, 0x58 silver key, 0x59..0x5C potions) with its on-screen message and sound. */
s32 Pickup_Contact(Object *obj, Object *other) {
    s32 range;
    s32 dist;
    s32 *count;

    if (obj->unk_54 == 0) {
        return 0;
    }
    range = 100;
    if (fabsf(other->unk_FC[0] - obj->unk_FC[0]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[2] - obj->unk_FC[2]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[1] - obj->unk_FC[1]) > range) {
        return 0;
    }
    dist = Obj_Distance(other, obj, FALSE, FALSE);
    obj->unk_B0 = 1;
    if (dist > range) {
        return 0;
    }
    switch (obj->unk_10) {
        case 0x53:
            gItems[1][0] += obj->unk_58;
            D_800BCCE8->unk_80 = 0x5B;
            D_800BCCE8->unk_7C += 5;
            D_800BCCE8->unk_FC[0] = other->unk_FC[0];
            D_800BCCE8->unk_FC[1] = other->unk_FC[1];
            D_800BCCE8->unk_FC[2] = other->unk_FC[2];
            gMessageTimer = 45;
            sprintf(gMessageText, "%d Dinars", obj->unk_58);
            gMessageColor[0] = 0xFF;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0xFF;
            obj->unk_54 = 0;
            break;
        case 0x55:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            D_800BD2D0->unk_B4 += 100;
            if (D_800BD2D0->unk_B4 >= D_800BD2D0->unk_B8) {
                D_800BD2D0->unk_B4 = D_800BD2D0->unk_B8;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+100 Health");
            }
            obj->unk_54 = 0;
            Audio_PlaySfxAt(0x5D, 0, 4000.0f, other->unk_FC, 0);
            break;
        case 0x57:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            D_800BD2D0->unk_B4 += 200;
            if (D_800BD2D0->unk_B4 >= D_800BD2D0->unk_B8) {
                D_800BD2D0->unk_B4 = D_800BD2D0->unk_B8;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+200 Health");
            }
            obj->unk_54 = 0;
            Audio_PlaySfxAt(0x5C, 0, 4000.0f, other->unk_FC, 0);
            break;
        case 0x56:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            D_800BD2D0->unk_B4 += 300;
            if (D_800BD2D0->unk_B4 >= D_800BD2D0->unk_B8) {
                D_800BD2D0->unk_B4 = D_800BD2D0->unk_B8;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+300 Health");
            }
            obj->unk_54 = 0;
            Audio_PlaySfxAt(guRandom() % 2 + 0x88, 1, 4000.0f, other->unk_FC, 0);
            break;
        case 0x54:
            gMessageColor[0] = 0x30;
            gMessageColor[1] = 0xFF;
            gMessageColor[2] = 0x30;
            gMessageTimer = 45;
            D_800BD2D0->unk_B4 += 450;
            if (D_800BD2D0->unk_B4 >= D_800BD2D0->unk_B8) {
                D_800BD2D0->unk_B4 = D_800BD2D0->unk_B8;
                __builtin_strcpy(gMessageText, "Full Health");
            } else {
                __builtin_strcpy(gMessageText, "+450 Health");
            }
            obj->unk_54 = 0;
            Audio_PlaySfxAt(0x8A, 1, 4000.0f, other->unk_FC, 0);
            break;
        case 0x58:
            __builtin_strcpy(gMessageText, "Silver Key");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            gMessageTimer = 45;
            obj->unk_54 = 0;
            gItems[obj->unk_58][0] = -1;
            Audio_PlaySfxAt(0x5E, 0, 4000.0f, other->unk_FC, 0);
            Dialog_LoadByName("DLKEY");
            return 0;
        case 0x59:
            __builtin_strcpy(gMessageText, "Earth Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->unk_54 = 0;
            gMessageTimer = 45;
            gItems[59][0]++;
            Audio_PlaySfxAt(0x5E, 0, 4000.0f, other->unk_FC, 0);
            break;
        case 0x5A:
            __builtin_strcpy(gMessageText, "Fire Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->unk_54 = 0;
            gMessageTimer = 45;
            gItems[60][0]++;
            Audio_PlaySfxAt(0x5E, 0, 4000.0f, other->unk_FC, 0);
            break;
        case 0x5B:
            __builtin_strcpy(gMessageText, "Lightning Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->unk_54 = 0;
            gMessageTimer = 45;
            gItems[61][0]++;
            Audio_PlaySfxAt(0x5E, 0, 4000.0f, other->unk_FC, 0);
            break;
        case 0x5C:
            __builtin_strcpy(gMessageText, "Ice Potion");
            gMessageColor[0] = 0x80;
            gMessageColor[1] = 0x80;
            gMessageColor[2] = 0xC4;
            obj->unk_54 = 0;
            gMessageTimer = 45;
            gItems[62][0]++;
            Audio_PlaySfxAt(0x5E, 0, 4000.0f, other->unk_FC, 0);
            break;
    }
    return 0;
}

/* Whether attacker `a` can hit `b`: arc test Obj_InView with half of `angle` while
 * D_801460C8 is 0; `dir` 0 = in front, 1 = always, else from behind. A NULL attacker always hits. */
s32 func_8003382C(Object *a, Object *b, s32 dir, s32 angle) {
    s32 heading;
    s32 result;

    if (a != NULL) {
        if (D_801460C8 == 0) {
            angle >>= 1;
        }
        if (dir == 0) {
            return Obj_InView(a, b, angle, 0);
        }
        if (dir != 1) {
            heading = a->unk_8;
            a->unk_8 = (heading + 0x8000) & 0xFFFF;
            result = Obj_InView(a, b, angle, 0);
            a->unk_8 = heading;
            return result;
        }
        /* dir 1 returns nothing; callers get the 1 left in $v0 */
    } else {
        return TRUE;
    }
}

/* Takes one of the player's attacker slots (player->unk_90) unless the object holds one already
 * or has unk_D4 set; returns whether the object may attack. */
s32 Obj_TakeAttackSlot(Object *obj) {
    if (obj->unk_D4 != 0) {
        return TRUE;
    }
    if (obj->unk_90 > 0) {
        return TRUE;
    }
    if (D_800BD2D0->unk_90 > 0) {
        obj->unk_90 = 1;
        D_800BD2D0->unk_90--;
        return TRUE;
    }
    return FALSE;
}

/* Gives the object's attacker slot back to the player. */
void Obj_ReleaseAttackSlot(Object *obj) {
    if (obj->unk_90 != 0) {
        D_800BD2D0->unk_90++;
        obj->unk_90 = 0;
    }
}

/* Solid cylinder of radius 150: pushes `other` out of `obj`. */
s32 func_80033938(Object *obj, Object *other) {
    s32 range = 150;
    s32 dist;

    if (fabsf(other->unk_FC[0] - obj->unk_FC[0]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[2] - obj->unk_FC[2]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[1] - obj->unk_FC[1]) > range) {
        return 0;
    }
    dist = Obj_Distance(other, obj, FALSE, FALSE);
    if (dist <= range) {
        Obj_PushOut(other, obj, range, dist);
    }
    return 0;
}

/* Damaging zone: when `other` is within unk_7C horizontally and unk_80 vertically (and
 * D_800C818C is clear), deals 25 damage; on a hit it disarms itself (unk_74/78/7C = 0).
 * Returns 2 when in range. */
s32 func_80033A1C(Object *obj, Object *other) {
    s32 range;
    s32 height;

    if (D_800C818C != 0) {
        return 0;
    }
    range = obj->unk_7C;
    height = obj->unk_80;
    if (fabsf(other->unk_FC[0] - obj->unk_FC[0]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[2] - obj->unk_FC[2]) > range) {
        return 0;
    }
    if (fabsf(other->unk_FC[1] - obj->unk_FC[1]) > height) {
        return 0;
    }
    if (Obj_Distance(other, obj, FALSE, FALSE) > range) {
        return 0;
    }
    if (Obj_TakeDamage(obj, other, 25)) {
        other->unk_28 = 0;
        obj->unk_74 = 0;
        obj->unk_78 = 0;
        obj->unk_7C = 0;
    }
    return 2;
}

/* Spawns model `model` at `src`'s position with `src`'s unk_4/unk_C, facing `src->unk_48`
 * degrees (clockwise), plays animation `anim` once and fades out (func_80033C78). */
void func_80033B34(Object *src, s32 model, s32 anim) {
    Object *obj = ModelActor_Create(model, src->unk_FC[0], src->unk_FC[1], src->unk_FC[2]);

    obj->unk_14 = RenderState_Pack(0, 1, 0, 3, 0, 0, 1, 0);
    obj->unk_C = src->unk_C;
    obj->unk_4 = src->unk_4;
    obj->unk_8 = src->unk_48 * -0xFFFF / 360;
    obj->unk_C0 = 0;
    obj->priority = 2;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->unk_60 = 0;
    obj->unk_64 = 1;
    obj->type = 0x45;
    obj->unk_170 = func_80033C78;
    ModelActor_SetAnim(obj, anim, 0x100);
    Audio_PlaySfxAt(0x7A, 0, 9000.0f, obj->unk_FC, 0);
}

/* Once the animation has ended: fades out by 6 per frame, then destroys the object. */
void func_80033C78(Object *obj) {
    if (ModelActor_AnimOnce(obj) == 1) {
        obj->priority = 7;
        obj->unk_18 -= 6;
        if (obj->unk_18 <= 0) {
            obj->unk_18 = 0;
            obj->destroy(obj);
        }
    }
}

/* Sets and returns unk_D0: the object is within 16000 (unk_B0), on screen, and the segment
 * from the camera to its top (unk_FC + unk_12C up) is not blocked. */
s32 Obj_UpdateVisible(Object *obj) {
    s32 screen[2];
    s32 unused[2];
    f32 top[3];
    s32 visible;

    if (obj->unk_B0 > 16000) {
        visible = FALSE;
    } else {
        WorldToScreen(obj->unk_FC, screen);
        if (IN_RANGE(screen[0], 0, 320) && IN_RANGE(screen[1], 0, 240)) {
            top[0] = obj->unk_FC[0];
            top[1] = obj->unk_FC[1] + obj->unk_12C;
            top[2] = obj->unk_FC[2];
            visible = !Collision_SegmentBlocked((Vec3f *)gCamera->unk_FC, (Vec3f *)top);
        } else {
            visible = FALSE;
        }
    }
    return obj->unk_D0 = visible;
}

/* Out of range: returns 1 when `dist` exceeds `range + 1300` and the object is not visible
 * (always in camera modes other than 4, clearing unk_D0); 0 while unk_D4 is set. */
s32 Actor_OutOfRange(Object *obj, s32 dist, s32 range) {
    if (obj->unk_D4 != 0) {
        return 0;
    }
    if (dist > range + 1300) {
        if (gCamera->unk_28 == 4) {
            return 1 - Obj_UpdateVisible(obj);
        }
        obj->unk_D0 = 0;
        return 1;
    }
    obj->unk_D0 = 1;
    return 0;
}

/* Idle wander around (homeX, homeZ): unk_78 = timer << 16 | turn countdown, unk_7C = wander
 * heading. While the timer runs and `walkAnim` plays, steers towards the heading (a new random
 * one every 50..100 frames) at speed 240, heads back home when it leaves sector unk_80 facing
 * away from home, and stops (`standAnim`) on Obj_InSectorKind(obj, 4). When the timer expires,
 * picks walk (1/2, 10..90 frames) or stand (10..80 frames). Walking lands on the floor and
 * resolves contacts. */
void Actor_Wander(Object *obj, s32 walkAnim, s32 standAnim, s32 homeX, s32 homeZ) {
    s32 heading = obj->unk_7C & 0xFFFF;
    s32 timer = (u32)obj->unk_78 >> 16;
    s32 turn = obj->unk_78 & 0xFFFF;
    f32 hz;
    f32 hx;
    s32 dx;
    s32 dz;

    if (timer > 0) {
        timer--;
        if (obj->unk_A4 == walkAnim) {
            if (turn != 0) {
                turn--;
                obj->unk_8 = AngleApproach((heading + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 15);
            } else {
                turn = RandRange(50, 100);
                heading = (obj->unk_8 + RandRange(0, 0xFFFF)) & 0xFFFF;
                obj->unk_8 = AngleApproach((heading + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 15);
            }
            obj->vel[0] = func_8001C724(120, obj->unk_8) * 2;
            obj->vel[2] = func_8001C6E4(120, obj->unk_8) * 2;
            Obj_ApplyVelocity(obj);
            if (!ObjectisInSector(obj, obj->unk_80)) {
                hz = homeZ;
                hx = homeX;
                if (!PointInCone(obj->unk_FC[0], obj->unk_FC[2], (heading + 0x8000) & 0xFFFF, hx, hz,
                                   0x4000)) {
                    dx = obj->unk_FC[0] - hx;
                    dz = obj->unk_FC[2] - hz;
                    turn = RandRange(100, 210);
                    heading = atan2s(dx, dz) & 0xFFFF;
                    obj->unk_8 = AngleApproach((heading + 0x8000) & 0xFFFF, obj->unk_8 & 0xFFFF, 10);
                    Obj_RestorePos(obj);
                    obj->vel[0] = func_8001C724(120, obj->unk_8) * 2;
                    obj->vel[2] = func_8001C6E4(120, obj->unk_8) * 2;
                    Obj_ApplyVelocity(obj);
                }
            }
            if (Obj_InSectorKind(obj, 4)) {
                func_8000B730(obj);
                ModelActor_SetAnim(obj, standAnim, 0xA0);
            }
        }
    } else {
        if (RandRange(1, 6) >= 4) {
            ModelActor_SetAnim(obj, walkAnim, 0xA0);
            timer = RandRange(10, 90);
        } else {
            ModelActor_SetAnim(obj, standAnim, 0xA0);
            turn = 0;
            timer = RandRange(10, 80);
        }
    }
    obj->unk_7C = heading;
    obj->unk_78 = (timer << 16) | turn;
    if (obj->unk_A4 == walkAnim) {
        gFloorY = obj->unk_138;
        Obj_MoveAndLand(obj, 1);
        obj->unk_138 = gFloorY;
        obj->unk_FC[1] = gFloorY;
        if (gWallObject != 0) {
            obj->unk_78 &= 0xFFFF0000;
        }
        if (obj->type == 0x18 || obj->type == 0x19 || obj->type == 0xF || obj->type == 0x15) {
            Actor_FloorHazard(obj);
        }
        Obj_BumpActors(obj, 100, 100, 100, 100, 0);
    }
}

/* Grabbed by `holder` (holder->unk_38 = obj): clears unk_28, makes the object
 * idle with func_80034248 as unk_170, and per type sets the update and animation. */
void Actor_Grabbed(Object *obj, Object *holder) {
    obj->unk_28 = 0;
    if (obj->unk_30 < 0) {
        obj->unk_30 = 0;
    }
    Obj_ReleaseAttackSlot(obj);
    obj->unk_4C.w = 1;
    obj->unk_170 = func_80034248;
    obj->unk_C0 = 0;
    holder->unk_38 = (s32)obj;
    switch (obj->type) {
        case 0x18:
            obj->update = func_8004B7D8;
            ModelActor_SetAnim(obj, obj->unk_88 + 0xD5, 0x180);
            return;
        case 0x19:
            ModelActor_SetAnim(obj, 0x115, 0x180);
            break;
        case 0x1B:
            ModelActor_SetAnim(obj, 0x12F, 0x100);
            break;
    }
    obj->update = func_8003F3F4;
}

/* Held object's unk_170: when its animation ends (or unk_B4 has run out) acts on the hold
 * state unk_4C (5 thrown/let go after the last hit, 6 dropped, 7 knocked down): puts it back
 * in front of the player and restores its per-type update. */
void func_80034248(Object *obj) {

    if (ModelActor_AnimOnce(obj) == 1 || obj->unk_B4 <= 0) {
        if (obj->unk_4C.w == 5) {
            obj->update = ModelActor_Draw;
            obj->unk_C0 = 0;
            obj->unk_4C.w = 0;
            switch (obj->type) {
                case 0x15:
                    func_800347F4(D_800BD2D0, obj);
                    obj->unk_170 = Minotaur_Update;
                    break;
                case 0x18:
                    obj->update = func_8004B750;
                    /* fallthrough */
                case 0x19:
                    obj->unk_4C.w = 7;
                    break;
                case 0x1E: {
                    s32 diff;
                    s32 side;

                    func_800347F4(D_800BD2D0, obj);
                    obj->update = (void *)func_80014044;
                    obj->unk_C0 = 1;
                    obj->unk_170 = Obj_NoOp;
                    obj->unk_B4 = 0;
                    diff = WrapAngleS16(obj->unk_50 - obj->unk_8);
                    side = 0x4000 - ABS(diff);
                    obj->unk_68 = ABS(side) >> 11;
                    if (Obj_InView(obj, D_800BD2D0, 0x8000, 0) ? !Obj_CanMoveBack(obj)
                                                                  : Obj_CanMoveForward(obj)) {
                        obj->unk_60 = -1;
                        obj->unk_50 = obj->unk_8;
                    } else {
                        obj->unk_60 = -2;
                        obj->unk_50 = (obj->unk_8 + 0x8000) & 0xFFFF;
                    }
                    Townsperson_KnockOver(obj);
                    obj->unk_170 = Townsperson_KnockOver;
                    break;
                }
                default:
                    func_800347F4(D_800BD2D0, obj);
                    obj->unk_170 = Obj_NoOp;
                    break;
            }
        } else if (obj->unk_4C.w == 6) {
            obj->unk_C0 = 0;
            obj->update = ModelActor_Draw;
            obj->unk_4C.w = 0;
            func_800347F4(D_800BD2D0, obj);
            switch (obj->type) {
                case 0x15:
                    obj->unk_170 = Minotaur_Update;
                    break;
                case 0x18:
                    obj->update = func_8004B750;
                    if (obj->unk_10 == 0x16) {
                        if (obj->unk_9C == 1) {
                            obj->unk_170 = Ares_SummonWaves;
                        } else if (obj->unk_9C == 2) {
                            obj->unk_170 = Ares_Split;
                        } else {
                            obj->unk_170 = func_8004DA10;
                        }
                    } else {
                        obj->unk_170 = func_8004DA10;
                    }
                    break;
                case 0x19:
                    obj->unk_170 = Thief_Update;
                    break;
                case 0x1E:
                    obj->update = (void *)func_80014044;
                    obj->unk_C0 = 1;
                    obj->unk_170 = Obj_NoOp;
                    break;
                default:
                    obj->unk_170 = Obj_NoOp;
                    break;
            }
        } else if (obj->unk_4C.w == 7) {
            obj->unk_4C.w = 0;
            func_800347F4(D_800BD2D0, obj);
            switch (obj->type) {
                case 0x18:
                    obj->unk_68 = 1;
                    obj->unk_58 = -2;
                    obj->unk_50 = D_800BD2D0->unk_8;
                    obj->unk_70 = 1;
                    func_8004D368(obj);
                    break;
                case 0x19:
                    obj->unk_68 = 1;
                    obj->unk_58 = -2;
                    obj->unk_50 = D_800BD2D0->unk_8;
                    obj->unk_70 = 1;
                    Thief_KnockedDown(obj);
                    obj->unk_170 = Thief_KnockedDown;
                    break;
            }
        }
    }
}

/* A hit on the object `holder` holds (holder->unk_38): counts it in the held object's unk_4C
 * (the fifth releases it, Actor_Release), plays its hurt animation and sound, and spawns the
 * hit effect 150 in front of the holder. */
void Actor_HeldHit(Object *holder) {
    Object *held = (Object *)holder->unk_38;
    s32 released = FALSE;
    f32 pos[3];

    if (++held->unk_4C.w == 5) {
        released = TRUE;
        Actor_Release(holder);
    }
    switch (held->type) {
        case 0x15:
            ModelActor_RestartAnim(held, 0x9C, 0x100);
            break;
        case 0x18:
            if (!released) {
                ModelActor_RestartAnim(held, held->unk_88 + 0xD6, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, held->unk_FC, 0);
            }
            break;
        case 0x19:
            if (!released) {
                ModelActor_RestartAnim(held, 0x116, 0x100);
                Audio_PlaySfxAt(guRandom() % 2 + 0x72, 0, 4000.0f, held->unk_FC, 0);
            }
            break;
        default:
            held->unk_170 = Obj_NoOp;
            break;
    }
    pos[0] = holder->unk_FC[0] + func_8001C724(150, holder->unk_8);
    pos[1] = held->unk_FC[1];
    pos[2] = holder->unk_FC[2] + func_8001C6E4(150, holder->unk_8);
    ParticleGen_Create(6, (s32)pos, 0, 16, 16, 0, (Object *)11, (Object *)(s32)(held->unk_12C / 2.0f), 300,
                  150, -1300, (void *)15, 1);
}

/* Lets go of the held object (holder->unk_38): hold state 6 (dropped) unless it is being
 * thrown (5). */
void Actor_Release(Object *holder) {
    Object *held = (Object *)holder->unk_38;

    if (held->unk_4C.w != 5) {
        held->unk_4C.w = 6;
    }
    holder->unk_38 = 0;
}

/* Puts `held` on the floor in front of `holder` (200 + held->unk_2C / 32 away), facing it,
 * stopped. */
void func_800347F4(Object *holder, Object *held) {
    Obj_SavePos(held);
    held->unk_FC[0] = holder->unk_FC[0] + func_8001C724((held->unk_2C >> 5) + 200, holder->unk_8);
    held->unk_FC[1] = holder->unk_FC[1];
    held->unk_FC[2] = holder->unk_FC[2] + func_8001C6E4((held->unk_2C >> 5) + 200, holder->unk_8);
    gFloorY = held->unk_138;
    held->unk_8 = (holder->unk_8 - 0x8000) & 0xFFFF;
    held->unk_C0 = 0;
    held->vel[0] = held->vel[1] = held->vel[2] = 0.0f;
    Obj_MoveAndLand(held, 0);
    held->unk_138 = gFloorY;
    held->unk_FC[1] = gFloorY;
    if (held->type == 0x18 || held->type == 0x19 || held->type == 0xF || held->type == 0x15) {
        Actor_FloorHazard(held);
    }
}

/* Falls at 300 until it lands on the floor or an object, then stops (Obj_NoOp, unk_C0 = 1). */
void func_80034908(Object *obj) {
    s32 landed;

    Obj_SavePos(obj);
    obj->vel[0] = obj->vel[2] = 0.0f;
    obj->vel[1] = -300.0f;
    Obj_ApplyVelocity(obj);
    gFloorY = obj->unk_138;
    landed = Obj_MoveAndLand(obj, 1);
    obj->unk_138 = gFloorY;
    obj->unk_FC[1] = gFloorY;
    if (landed || gFloorObject != NULL) {
        obj->unk_170 = Obj_NoOp;
        obj->unk_C0 = 1;
    }
}

/* Contact between `other` and this solid object: per size class unk_30, `other` is pushed out
 * when within the class's x/z/y extents and distance; with `damage` (unk_30 7 only) it is also
 * hit (Obj_TakeDamage) when facing the object. Outside the extents but within `range` (x, y,
 * z) and `maxDist` it is not pushed. Returns 1 when a hit was dealt; bails out (no value)
 * while the object is inactive (update Obj_NoOp). */
/* Register allocation differs: the y extent and the distance limit swap $s2/$s3. */
#ifdef NON_MATCHING
s32 func_800349A0(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage) {
    s32 result = 0;
    s32 push = TRUE;
    s32 sizeX;
    s32 size;
    s32 sizeZ;
    s32 sizeY;
    f32 d;
    s32 dist;

    if (obj->unk_4C.w != 0) {
        return 0;
    }
    if (obj->update == Obj_NoOp) {
        return;
    }
    switch (obj->unk_30) {
        case 0:
            sizeX = 100;
            sizeY = 70;
            sizeZ = 100;
            size = 100;
            break;
        case 1:
            sizeX = 250;
            sizeY = 250;
            sizeZ = 250;
            size = 250;
            break;
        case 2:
            sizeX = 400;
            sizeY = 400;
            sizeZ = 400;
            size = 400;
            break;
        case 3:
            sizeX = 75;
            sizeY = 200;
            sizeZ = 75;
            size = 75;
            break;
        case 4:
            sizeX = 100;
            sizeY = 300;
            sizeZ = 100;
            size = 100;
            break;
        case 5:
            sizeX = 150;
            sizeY = 700;
            sizeZ = 150;
            size = 150;
            break;
        case 6:
            sizeX = 110;
            sizeY = 150;
            sizeZ = 110;
            size = 110;
            break;
        case 7:
            sizeX = 50;
            sizeY = 200;
            sizeZ = 50;
            size = 50;
            break;
        default:
            sizeX = 100;
            sizeY = 50;
            sizeZ = 100;
            size = 100;
            break;
    }
    d = other->unk_FC[0] - obj->unk_FC[0];
    if (fabsf(d) > sizeX) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[0]) {
            return result;
        }
        push = FALSE;
    }
    d = other->unk_FC[2] - obj->unk_FC[2];
    if (fabsf(d) > sizeZ) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[2]) {
            return result;
        }
        push = FALSE;
    }
    d = other->unk_FC[1] - obj->unk_FC[1];
    if (fabsf(d) > sizeY) {
        if (!damage) {
            return result;
        }
        if (fabsf(d) > range[1]) {
            return result;
        }
        push = FALSE;
    }
    dist = Obj_Distance(other, obj, 1, 0);
    if (dist > size) {
        if (!damage) {
            return result;
        }
        if (dist > maxDist) {
            return result;
        }
        push = FALSE;
    }
    if (push) {
        Obj_PushOut(other, obj, size, dist);
    }
    if (damage) {
        if (obj->unk_30 != 7) {
            return result;
        }
        if (func_8003382C(other, obj, 0, 0xA000)) {
            Obj_TakeDamage(other, obj, damage);
            result |= 1;
            if (gWallObject != (s32)obj) {
                func_80081BA8(other, obj);
            }
        }
    }
    return result;
}
#else
INCLUDE_ASM("src/game/tu_304C0", func_800349A0);
#endif

/* Plays the sound of a hit with weapon/effect kind `kind` at the object (default 0x43). */
void Actor_PlayFootstep(Object *obj, s32 kind) {
    s32 sfx = 0x43;

    switch (kind) {
        case 0x3D:
            break;
        case 0x4D:
            sfx = 0x80;
            break;
        case 0x41:
        case 0x47:
            sfx = 0x44;
            break;
        case 0x4B:
            sfx = 0x45;
            break;
        case 0x8B:
            sfx = 0x46;
            break;
    }
    Audio_PlaySfxAt(sfx, 0, 5000.0f, obj->unk_FC, 0);
}

/* Moves towards (x, y, z) at `speed` (turning by `turn` steps per frame and pitching when
 * `turn` is non-zero) while farther than `minDist`; returns 1 once within it. */
s32 Obj_MoveTowards(Object *obj, f32 x, f32 y, f32 z, s32 minDist, s32 speed, s32 turn) {
    f32 dx;
    f32 dz;
    f32 dy;
    f32 horiz;
    s32 yaw;
    s32 pitch;

    if (Obj_DistanceTo(obj, x, y, z) <= minDist) {
        return 1;
    }
    dx = obj->unk_FC[0] - x;
    dz = obj->unk_FC[2] - z;
    dy = obj->unk_FC[1] - y;
    horiz = sqrtf(dx * dx + dz * dz);
    yaw = (atan2s(dx, dz) + 0x8000) & 0xFFFF;
    if (turn) {
        yaw = AngleApproach(yaw, obj->unk_8, turn);
        obj->unk_8 = yaw;
    }
    pitch = (atan2s(dy, horiz) + 0x8000) & 0xFFFF;
    if (turn) {
        obj->unk_4 = (pitch + 0x8000) & 0xFFFF;
    }
    obj->vel[0] = func_8001C724(speed, yaw);
    obj->vel[1] = func_8001C724(speed, pitch);
    obj->vel[2] = func_8001C6E4(speed, yaw);
    Obj_ApplyVelocity(obj);
    return 0;
}

/* Stuns the actor: unk_170 = func_80034F4C with `damage` pending in unk_98 (unk_78 = 1). */
void func_80034EFC(Object *obj, s32 damage) {
    obj->unk_170 = func_80034F4C;
    obj->unk_78 = 1;
    obj->unk_98 = damage;
    Obj_ReleaseAttackSlot(obj);
}

/* Like func_80034EFC for an object handled by func_80035278. */
void func_80034F30(Object *obj, s32 damage) {
    obj->unk_170 = func_80035278;
    obj->unk_78 = 1;
    obj->unk_98 = damage;
}

/* Stunned enemy: shakes (unk_28 random 130..190 one frame in three) until unk_78 is cleared,
 * then takes the pending damage unk_98 through the type's contact function and goes back to
 * its update. */
void func_80034F4C(Object *obj) {
    if (obj->unk_30 != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
    }
    if (obj->unk_78 == 0) {
        switch (obj->type) {
            case 0x15:
                Minotaur_Collide(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = Minotaur_Update;
                }
                break;
            case 0x16:
                if (gDialogVars.unk_6C != 2) {
                    obj->unk_170 = Cyclops_Update;
                } else {
                    Cyclops_Collide(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1, 1);
                    if (obj->unk_170 == func_80034F4C) {
                        obj->unk_170 = Cyclops_Update;
                    }
                }
                break;
            case 0x19:
                Thief_Contact(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = Thief_Update;
                }
                break;
            case 0xF:
                obj->unk_58 = 6;
                func_80055308(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = func_80054D70;
                }
                break;
            case 0x1B:
                func_80057144(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = func_800568DC;
                }
                break;
            case 0x10:
                Witch_Contact(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = Witch_Update;
                }
                break;
            case 0x11:
                Harpy_Contact(obj, NULL, NULL, 0, obj->unk_98, 0x23, 0, 1);
                if (obj->unk_170 == func_80034F4C) {
                    obj->unk_170 = Harpy_Update;
                }
                break;
        }
        obj->unk_28 = 0;
        obj->unk_30 = 0;
    }
}

/* Stunned breakable object: shakes like func_80034F4C (unless unk_88 is -1), then takes the
 * pending damage (Spawner_Contact) and switches to Spawner_Update once broken (unk_50). */
void func_80035278(Object *obj) {
    if (obj->unk_88 != -1) {
        if (guRandom() % 3 == 0) {
            obj->unk_28 = RandRange(130, 190);
        } else {
            obj->unk_28 = 0;
        }
    }
    if (obj->unk_78 == 0) {
        obj->unk_28 = 0;
        obj->unk_30 = 0;
        Spawner_Contact(obj, NULL, obj->unk_98, 0x23, 1);
        if (obj->unk_50 != 0) {
            obj->unk_170 = Spawner_Update;
        }
    }
}

/* Breakable object of kind 7 (Throwable_Init): once its health unk_B4 is gone and the piece
 * model D_800BDA54 is free, deactivates itself and starts the piece animation (func_8000E438)
 * at its place. */
void func_80035330(Object *obj) {
    Object *piece;

    if (obj->unk_30 == 7) {
        piece = D_800BDA54;
        if (obj->unk_B4 <= 0 && piece->unk_170 == Obj_NoOp) {
            obj->unk_170 = obj->update = piece->unk_170;
            obj->unk_C0 = 0;
            Audio_PlaySfxAt(0x7B, 0, 6000.0f, obj->unk_FC, 0);
            ModelActor_RestartAnim(piece, 6, 0x180);
            piece->update = ModelActor_Draw;
            piece->unk_18 = 0xFF;
            piece->unk_170 = func_8000E438;
            piece->unk_2C = (s32)obj;
            piece->unk_FC[0] = obj->unk_FC[0];
            piece->unk_FC[1] = obj->unk_FC[1];
            piece->unk_FC[2] = obj->unk_FC[2];
            piece->unk_8 = obj->unk_8;
            piece->unk_C = obj->unk_C;
            piece->unk_4 = obj->unk_4;
        }
    }
}

/* Applies the effect of the floor object stood on (gFloorObject->unk_8C): -999 kills the
 * object (99999 damage), -998 calls func_8000B75C. */
void Actor_FloorHazard(Object *obj) {
    if (gFloorObject != NULL) {
        if (gFloorObject->unk_8C == -999) {
            Obj_TakeDamage(NULL, obj, 99999);
        } else if (gFloorObject->unk_8C == -998) {
            func_8000B75C(obj);
        }
    }
}

/* Returns whether the way back is clear: no wall between the object's middle (unk_12C / 2
 * up) and the point unk_12C behind it. */
s32 Obj_CanMoveBack(Object *obj) {
    f32 mid[3];
    f32 back[3];

    mid[0] = obj->unk_FC[0];
    mid[1] = obj->unk_FC[1] + obj->unk_12C / 2.0f;
    mid[2] = obj->unk_FC[2];
    back[0] = obj->unk_FC[0] + func_8001C724(obj->unk_12C, (obj->unk_8 + 0x8000) & 0xFFFF);
    back[1] = mid[1];
    back[2] = obj->unk_FC[2] + func_8001C6E4(obj->unk_12C, (obj->unk_8 + 0x8000) & 0xFFFF);
    return !Collision_SegmentBlocked((Vec3f *)back, (Vec3f *)mid);
}

/* Returns whether the way ahead is clear: like Obj_CanMoveBack for the point unk_12C in front. */
s32 Obj_CanMoveForward(Object *obj) {
    f32 mid[3];
    f32 front[3];

    mid[0] = obj->unk_FC[0];
    mid[1] = obj->unk_FC[1] + obj->unk_12C / 2.0f;
    mid[2] = obj->unk_FC[2];
    front[0] = obj->unk_FC[0] + func_8001C724(obj->unk_12C, obj->unk_8);
    front[1] = mid[1];
    front[2] = obj->unk_FC[2] + func_8001C6E4(obj->unk_12C, obj->unk_8);
    return !Collision_SegmentBlocked((Vec3f *)front, (Vec3f *)mid);
}
