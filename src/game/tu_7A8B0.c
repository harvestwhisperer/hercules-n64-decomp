#include "common.h"
#include "src/game/ares.h"
#include "src/game/audio.h"
#include "src/game/draw2d.h"
#include "src/game/heap.h"
#include "src/game/main.h"
#include "src/game/matrix.h"
#include "src/game/memory.h"
#include "src/game/mtxf.h"
#include "src/game/object.h"
#include "src/game/pause.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/rumble.h"
#include "src/game/serena.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_13540.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/tu_23C40.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_272F0.h"
#include "src/game/tu_304C0.h"
#include "src/game/iolaus.h"
#include "src/game/hercules.h"
#include "src/game/tu_7A8B0.h"
#include "src/game/vecmath.h"
#include "types/rsc.h"
#include "types/unknown.h"

#if defined(VERSION_PAL)
#define RES(us, pal) (pal)
#elif defined(VERSION_P1999)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#elif defined(VERSION_P2000)
#define RES(us, pal) ((us) >= 2006 ? (us) - 2 : (us))
#else
#define RES(us, pal) (us)
#endif

/* gIconTable slots of the sprite animation frames: PAL has two more entries before them. */
#if defined(VERSION_PAL)
#define ICON(us) ((us) + 2)
#else
#define ICON(us) (us)
#endif

extern Object *D_800BD2D0;
extern s32 D_800BDE08;
extern s32 D_800BCD04;
extern s32 D_800BDA08;
extern Object *D_800BDE60[];
extern s32 D_8017A8E8[2];
extern s32 D_800BDA90;
extern f32 D_800BD358[3];
extern s32 D_8017A850;
extern s32 D_8017A8C0[1];
extern s32 D_8017A8BC[1];
extern s32 D_8017A8A8[5];
extern s32 D_800BD2D4;     /* weather intensity of the current sector (0..255) */
extern s32 D_800BD9D8;     /* weather state: 0 off, 1 steady, 2 fading */
extern f32 D_800C81A0[3];  /* weather drift velocity */
extern s32 D_800B8160;     /* weather wind angle */
extern f32 (*D_8017A89C)[3]; /* 15 x 15 grid of weather cell offsets */
extern s32 D_800C818C;
extern s32 D_800BD680;       /* ambient fade: 0 off, 1 on, 2 fading out, 3 fading in */
extern f32 D_800C8180[3];    /* ambient drift velocity */
extern s32 D_800B8194;       /* area 9 wind direction, 16-bit angle */
extern Unk_80082A7C *D_8017A880; /* ambient particles */
extern u8 D_800B8164[32];     /* particle kinds, indexed by a random number masked with the kinds wanted */
extern u8 D_800B8184[16];     /* four rgba colours for kind 8 */
extern s32 D_8017A840[4];     /* kind 4 animation frames (texture resources) */
extern s32 D_8017A860[4];     /* kind 8 animation frames */
extern s32 D_8017A870[4];     /* kind 0x10 animation frames */
extern s32 D_8017A888[5];     /* kind 1 animation frames */
extern s32 D_8017A8C8[6];     /* kind 2 animation frames */
extern s32 D_8017A854[1];    /* texture list of the func_80083B1C object */
extern s32 D_8017A858;       /* texture of the func_80083C58 object, loaded by Mojo_LoadLevel */

/* Player effect (type 0x58, update func_80079DC8): collects up to five targets, enemies within
 * 2400 of the player, then objects of type 3/0x48 within 10000, and plays two sounds. */
Object *func_80079CB0(Object *caster) {
    Object *obj = func_800267EC();
    s32 count;

    obj->priority = 3;
    obj->unk_170 = func_80079DC8;
    obj->update = func_80012CE0;
    obj->type = 0x58;
    obj->unk_AC = &D_800BCD04;
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    obj->unk_30 = 0;
    obj->unk_34 = 0;
    obj->unk_38 = 0;
    obj->unk_3C = 2;
    obj->unk_40 = 0;
    obj->unk_2C = D_800BDE08;
    D_800BDA08 = count = func_8007A740(D_800BD2D0, 2400, 0x10000, 1);
    D_800BDA08 = func_8007A8AC(D_800BD2D0, 10000, 0x10000, 1, count);
    Audio_PlaySfxAt(0x65, 0, 4000.0f, caster->unk_FC, 0);
    Audio_PlaySfxAt(0x19, 2, 7000.0f, caster->unk_FC, 0);
    return obj;
}

/* State machine of func_80079CB0: 0 waits for unk_34, 1 links a beam (func_8007A19C), a pgen and
 * a func_80081F48 burst to every target, 2 runs while the player plays animation 0x16D (until
 * unk_124 reaches 64), 3 ends all effects (D_800BDE60) and frees alloc tag 0xD. */
void func_80079DC8(Object *obj) {
    s32 state = obj->unk_30;
    s32 count = obj->unk_38;
    f32 pos[3];
    Object *effect;
    s32 i;

    switch (state) {
        case 0:
            if (obj->unk_34 != 0) {
                state = 1;
            }
            break;
        case 1:
            state = 3;
            if (D_800BDA08 != 0) {
                for (i = 0; i < D_800BDA08; i++) {
                    if (count < 15) {
                        effect = func_8007A19C(obj, D_800BCC60[i]);
                        D_800BDE60[count++] = effect;
                        D_800BDE60[count++] =
                            ParticleGen_Create(2, 0, 0, 70, 5, 0, D_800BCC60[i], (Object *)effect->unk_7C, 700,
                                          300, -1100, (void *)11, 12);
                        pos[0] = D_800BCC60[i]->unk_FC[0];
                        pos[1] = D_800BCC60[i]->unk_FC[1] + effect->unk_7C;
                        pos[2] = D_800BCC60[i]->unk_FC[2];
                        D_800BDE60[count++] = func_80081F48(pos, NULL, 12, 3.0f);
                    }
                }
                D_800BDE60[count++] = func_8007A510(0x50);
                D_800BDE60[count++] =
                    ParticleGen_Create(2, 0, 0, 70, 5, 0, obj, NULL, 700, 300, -1100, (void *)11, 12);
                state = 2;
            }
            break;
        case 2:
            if (D_800BD2D0->unk_A4 != 0x16D || D_800BD2D0->unk_124 >= 64.0f) {
                state = 3;
            }
            break;
        case 3:
            if (obj->unk_40 == 0) {
                obj->unk_40 = 1;
                for (i = 0; i < count; i++) {
                    effect = D_800BDE60[i];
                    switch (effect->type) {
                        case 0x50:
                            effect->unk_44 = 2;
                            break;
                        case 0x56:
                            effect->unk_68 = 3;
                            break;
                        case 0x52:
                            effect->unk_44 = 1;
                            break;
                        case 0x47:
                            effect->destroy(effect);
                            break;
                    }
                }
                for (i = 0; i < D_800BDA08; i++) {
                    switch (D_800BCC60[i]->type) {
                        case 0xF:
                        case 0x10:
                        case 0x11:
                        case 0x15:
                        case 0x16:
                        case 0x18:
                        case 0x19:
                        case 0x1B:
                        case 0x40:
                            D_800BCC60[i]->unk_78 = 0;
                            break;
                    }
                }
            }
            if (--obj->unk_3C <= 0) {
                Resource_FreeTag(0xD);
                obj->destroy(obj);
            }
            break;
    }
    obj->unk_30 = state;
    obj->unk_38 = count;
}

/* Beam object (type 0x50, model slot 0x6E, two animated images) from owner to target; unk_7C is
 * the target's aim height by type. */
Object *func_8007A19C(Object *owner, Object *target) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(0xD);
    func_8001B018(0x6E, RES(0x31F, 0x301), 0, 0);
    D_8017A8E8[0] = Resource_Load(RES(0x804, 0x7E4));
    D_8017A8E8[1] = Resource_Load(RES(0x805, 0x7E5));
    SetAllocTag(tag);
    obj = func_80026748(0x6E);
    obj->unk_170 = func_8007A36C;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x50;
    obj->update = (void (*)(Object *))func_80013090;
    obj->priority = 7;
    obj->unk_18 = 0xF0;
    obj->unk_74 = (s32)owner;
    obj->unk_78 = (s32)target;
    obj->unk_20 = obj->unk_48 = RandRange(0, 15);
    obj->unk_30 = 2;
    obj->unk_2C = 0;
    obj->unk_38 = 0xFF;
    obj->unk_40 = (u32)D_8017A8E8;
    obj->unk_44 = 1;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = 16;
    obj->unk_68 = 0xFF;
    obj->unk_6C = 0xFF;
    obj->unk_70 = 0xFF;
    obj->unk_80 = 0;
    obj->unk_4C.w = D_800BDE08;
    switch (target->type) {
        default:
            obj->unk_7C = 50;
            break;
        case 15:
            obj->unk_7C = 100;
            break;
        case 16:
            obj->unk_7C = 75;
            break;
        case 22:
            obj->unk_7C = 220;
            break;
        case 17:
        case 18:
        case 19:
        case 21:
        case 24:
        case 25:
        case 27:
        case 30:
            obj->unk_7C = 150;
            break;
    }
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Beam update: points from the owner to the target's aim point, stretches to the distance and
 * pulses its red tint; state 2 destroys it. */
void func_8007A36C(Object *obj) {
    s32 state = obj->unk_44;
    Object *owner = (Object *)obj->unk_74;
    Object *target = (Object *)obj->unk_78;
    f32 delta[3];
    s32 angles[3];
    f32 pos[3];
    f32 dist;

    switch (state) {
        case 1:
            pos[0] = target->unk_FC[0];
            pos[1] = target->unk_FC[1] + obj->unk_7C;
            pos[2] = target->unk_FC[2];
            dist = func_80025C50(owner->unk_FC, pos, delta, angles);
            obj->unk_FC[0] = owner->unk_FC[0];
            obj->unk_FC[1] = owner->unk_FC[1];
            obj->unk_FC[2] = owner->unk_FC[2];
            obj->unk_4 = angles[0];
            obj->unk_8 = angles[1];
            if (--obj->unk_80 <= 0) {
                obj->unk_C = RandRange(0, 0xFFFF);
                obj->unk_80 = RandRange(16, 35);
                obj->unk_48 = RandRange(6, 23);
            }
            obj->scale[2] = dist / 750.0f * 256.0f;
            obj->scale[0] = obj->scale[1] = RandRange(0, 256) + 256.0f;
            obj->unk_68 = (s32)(sinf((D_800BDE08 << 12) * 3.1415927f / 32768.0f) * 127.0f) + 0x80;
            break;
        case 2:
            obj->destroy(obj);
            break;
    }
    obj->unk_44 = state;
}

/* Glow object (type 0x52, model slot 0x71) at D_800BD358; kind 0x50 selects the image and a
 * pulsing tint. */
#ifdef NON_MATCHING
/* The constant 1 stays in $s2 across the calls. */
Object *func_8007A510(s32 kind) {
    s32 tag = GetAllocTag();
    Object *obj;
    s32 id;
    s32 alpha;

    SetAllocTag(0xD);
    func_8001B018(0x71, RES(0x7CB, 0x7AB), 0, 0);
    id = RES(0x885, 0x865);
    if (kind == 0x50) {
        id = RES(0x6BC, 0x69D);
    }
    D_800BDA90 = Resource_Load(id);
    SetAllocTag(tag);
    obj = func_80026748(0x71);
    obj->unk_170 = func_8007A668;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x52;
    obj->update = (void (*)(Object *))func_80013090;
    obj->priority = 7;
    alpha = 0x50;
    if (kind == 0x50) {
        alpha = 0x80;
    }
    obj->unk_18 = alpha;
    obj->unk_30 = 1;
    obj->unk_20 = obj->unk_48 = 0;
    obj->unk_2C = 0;
    obj->unk_38 = 0xFF;
    obj->unk_40 = (u32)&D_800BDA90;
    obj->unk_44 = 0;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = 0;
    obj->unk_68 = 0;
    obj->unk_6C = 0xFF;
    obj->unk_70 = 0xFF;
    obj->unk_7C = kind;
    obj->unk_4C.w = D_800BDE08;
    obj->scale[0] = 512.0f;
    obj->scale[1] = 512.0f;
    obj->scale[2] = 512.0f;
    return obj;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007A510);
#endif

/* Glow update: follows D_800BD358; state 1 destroys it. */
void func_8007A668(Object *obj) {
    s32 state = obj->unk_44;

    switch (state) {
        case 0:
            obj->unk_FC[0] = D_800BD358[0];
            obj->unk_FC[1] = D_800BD358[1];
            obj->unk_FC[2] = D_800BD358[2];
            if (obj->unk_7C == 0x50) {
                obj->unk_68 = (s32)(sinf((D_800BDE08 << 12) * 3.1415927f / 32768.0f) * 127.0f) + 0x80;
            }
            break;
        case 1:
            obj->destroy(obj);
            break;
    }
    obj->unk_44 = state;
}

/* Fills D_800BCC60 with up to five live enemies (types 0xE..0x1E, 0x40) closer than range to self
 * and within angle (Obj_InView); returns the count. */
s32 func_8007A740(Object *self, s32 range, s32 angle, s32 arg3) {
    Object **list = D_800BCC60;
    Object *obj;
    s32 count;
    s32 maxRank = 2;

    memset((char *)D_800BCC60, 0, sizeof(D_800BCC60));
    count = 0;
    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if ((IN_RANGE(obj->type, 0xE, 0x1F) || obj->type == 0x40) && obj->unk_B4 > 0 &&
            (obj->type == 0x40 || obj->unk_4C.h[1] < maxRank) && obj->unk_170 != func_8004F9DC &&
            Obj_Distance(obj, self, 1, 0) < range && Obj_InView(self, obj, angle, arg3)) {
            if (count >= 5) {
                return count;
            }
            *list++ = obj;
            count++;
        }
    }
    return count;
}

/* Appends objects of type 3 or 0x48 to D_800BCC60 after count entries, as func_8007A740. */
s32 func_8007A8AC(Object *self, s32 range, s32 angle, s32 arg3, s32 count) {
    Object *obj;

    for (obj = gObjPoolStart; obj < gObjPoolEnd; obj++) {
        if ((obj->type == 3 || obj->type == 0x48) && Obj_Distance(obj, self, 1, 0) < range &&
            Obj_InView(self, obj, angle, arg3)) {
            if (count >= 5) {
                return count;
            }
            D_800BCC60[count++] = obj;
        }
    }
    return count;
}

/* Spinning ring (type 0x51, model slot 0x6F) on the player; copies tint's alpha each frame. */
Object *func_8007A9BC(Object *tint) {
    Object *obj = func_80026748(0x6F);

    obj->unk_170 = func_8007AB04;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x51;
    obj->update = (void (*)(Object *))func_80013090;
    obj->unk_18 = 0xFF;
    obj->scale[0] = 24.0f;
    obj->scale[1] = 24.0f;
    obj->scale[2] = 24.0f;
    obj->unk_FC[0] = D_800BD2D0->unk_FC[0];
    obj->unk_FC[1] = D_800BD2D0->unk_FC[1];
    obj->unk_FC[2] = D_800BD2D0->unk_FC[2];
    obj->unk_20 = obj->unk_48 = 10;
    obj->unk_40 = (u32)&D_8017A850;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->unk_4 = obj->unk_8 = 0;
    obj->unk_C = 0;
    obj->unk_2C = 0;
    obj->unk_30 = 1;
    obj->unk_38 = 0xFF;
    obj->unk_44 = 0;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = -16;
    obj->unk_4C.w = D_800BDE08;
    obj->unk_68 = 0xFF;
    obj->unk_6C = 0xFF;
    obj->unk_70 = 0xFF;
    if (tint != NULL) {
        obj->unk_7C = (s32)tint;
    } else {
        obj->unk_7C = 0;
    }
    return obj;
}

/* Ring update: follows the player, spins and ends after 100 frames. */
void func_8007AB04(Object *obj) {
    Object *tint;

    obj->unk_FC[0] = D_800BD2D0->unk_FC[0];
    obj->unk_FC[1] = D_800BD2D0->unk_FC[1];
    obj->unk_FC[2] = D_800BD2D0->unk_FC[2];
    obj->unk_8 -= 0x600;
    tint = (Object *)obj->unk_7C;
    if (tint != NULL) {
        obj->unk_68 = obj->unk_6C = obj->unk_70 = obj->unk_18 = tint->unk_18;
    }
    if (D_800BDE08 - obj->unk_4C.w > 100) {
        obj->destroy(obj);
        if (--D_8017A8A0 <= 0) {
            D_8017A8A0 = 0;
            Resource_FreeTag(0xD);
        }
    }
}

/* Player effect (type 0x58, update func_8007AC8C) on up to five enemies within 2400 of the player. */
Object *func_8007ABB8(Object *caster) {
    Object *obj;

    Audio_PlaySfxAt(0x8E, 1, 6000.0f, caster->unk_FC, 0);
    obj = func_800267EC();
    obj->priority = 3;
    obj->unk_170 = func_8007AC8C;
    obj->update = func_80012CE0;
    obj->type = 0x58;
    obj->unk_AC = &D_800BCD04;
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    obj->unk_30 = 0;
    obj->unk_34 = 0;
    obj->unk_38 = 0;
    obj->unk_3C = 4;
    obj->unk_40 = 0;
    obj->unk_44 = 0;
    obj->unk_2C = D_800BDE08;
    D_800BDA08 = func_8007A740(D_800BD2D0, 2400, 0x10000, 1);
    return obj;
}

/* State machine of func_8007ABB8: 1 links a beam (func_8007B208), a pgen and a func_8007AFA8
 * object to every target, 2 runs while the player plays animation 0x16F (until unk_124 reaches
 * 95), 3 ends the effects and waits for the func_8007AFA8 objects (unk_44) to finish. */
#ifdef NON_MATCHING
/* count and i get swapped saved registers. */
void func_8007AC8C(Object *obj) {
    s32 state = obj->unk_30;
    s32 count = obj->unk_38;
    Object *effect;
    Object *spark;
    s32 i;
    s32 unused[2];

    switch (state) {
        case 0:
            if (obj->unk_34 != 0) {
                state = 1;
            }
            break;
        case 1:
            if (D_800BDA08 != 0) {
                for (i = 0; i < D_800BDA08; i++) {
                    if (count < 15) {
                        effect = func_8007B208(obj, D_800BCC60[i]);
                        D_800BDE60[count++] = effect;
                        D_800BDE60[count++] =
                            ParticleGen_Create(10, 0, 0, 70, 5, 0, D_800BCC60[i], (Object *)effect->unk_7C, 300,
                                          100, -300, (void *)8, 12);
                        D_800BDE60[count] = spark = func_8007AFA8(D_800BCC60[i], obj);
                        if (spark != NULL) {
                            count++;
                            obj->unk_44++;
                        }
                    }
                }
            }
            D_800BDE60[count++] = func_8007A510(0x4F);
            D_800BDE60[count++] = ParticleGen_Create(10, 0, 0, 70, 5, 0, obj, NULL, 300, 100, -300, (void *)8, 12);
            state = 2;
            break;
        case 2:
            if (D_800BD2D0->unk_A4 != 0x16F || D_800BD2D0->unk_124 >= 95.0f) {
                state = 3;
            }
            break;
        case 3:
            if (obj->unk_40 == 0) {
                obj->unk_40 = 1;
                for (i = 0; i < count; i++) {
                    effect = D_800BDE60[i];
                    switch (effect->type) {
                        case 0x52:
                            effect->unk_44 = 1;
                            break;
                        case 0x4F:
                            effect->unk_44 = 2;
                            break;
                        case 0x56:
                            effect->unk_68 = 3;
                            break;
                        case 0x5D:
                            effect->unk_44 = 2;
                            break;
                    }
                }
            }
            if (obj->unk_44 <= 0 && --obj->unk_3C <= 0) {
                Resource_FreeTag(0xD);
                obj->destroy(obj);
            }
            break;
    }
    obj->unk_30 = state;
    obj->unk_38 = count;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007AC8C);
#endif

/* Object (type 0x5D, model slot 0x72) that fades in on the target. */
Object *func_8007AFA8(Object *target, Object *owner) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(0xD);
    func_8001B018(0x72, RES(0x4EE, 0x4D0), 0, 0);
    SetAllocTag(tag);
    obj = func_80026748(0x72);
    obj->unk_170 = func_8007B0CC;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x5D;
    obj->update = (void (*)(Object *))func_80012AB8;
    obj->priority = 7;
    obj->unk_18 = 0;
    obj->unk_8 = RandRange(0, 0xFFFF);
    obj->unk_54 = 140;
    obj->unk_78 = (s32)target;
    obj->unk_38 = 0;
    obj->unk_44 = 1;
    obj->unk_58 = (s32)owner;
    obj->unk_7C = 8;
    obj->unk_4C.w = D_800BDE08;
    obj->scale[0] = 512.0f;
    obj->scale[1] = 512.0f;
    obj->scale[2] = 512.0f;
    return obj;
}

/* Fades in on the target, setting its unk_28 (at most 170); state 2 counts unk_54 down, then
 * plays sound 0x8D, clears the target's unk_78 and destroys itself. */
void func_8007B0CC(Object *obj) {
    s32 state = obj->unk_44;
    Object *target = (Object *)obj->unk_78;
    Object *owner = (Object *)obj->unk_58;

    switch (state) {
        case 1:
            obj->unk_FC[0] = target->unk_FC[0];
            obj->unk_FC[1] = target->unk_FC[1];
            obj->unk_FC[2] = target->unk_FC[2];
            obj->unk_18 += obj->unk_7C;
            if (obj->unk_18 >= 0xFF) {
                obj->unk_18 = 0xFE;
            }
            target->unk_28 = obj->unk_18 > 170 ? 170 : obj->unk_18;
            break;
        case 2:
            if (--obj->unk_54 < 0) {
                if (owner->unk_DC != 0) {
                    Audio_PlaySfxAt(0x8D, 1, 6000.0f, D_800BD2D0->unk_FC, 0);
                    owner->unk_DC = 9;
                }
                owner->unk_44--;
                target->unk_78 = 0;
                obj->unk_18 = 0;
                obj->update = Obj_NoOp;
                obj->destroy(obj);
            }
            break;
    }
    D_800BD2D0->unk_20 = 15;
    obj->unk_44 = state;
}

/* Beam object (type 0x4F, model slot 0x6D) from owner to target, as func_8007A19C. */
Object *func_8007B208(Object *owner, Object *target) {
    s32 tag = GetAllocTag();
    Object *obj;

    SetAllocTag(0xD);
    func_8001B018(0x6D, RES(0x4EF, 0x4D1), 0, 0);
    D_8017A8C0[0] = Resource_Load(RES(0x4ED, 0x4CF));
    SetAllocTag(tag);
    obj = func_80026748(0x6D);
    obj->unk_170 = func_8007B3B0;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x4F;
    obj->update = (void (*)(Object *))func_80013090;
    obj->priority = 7;
    obj->unk_18 = 0xF0;
    obj->unk_74 = (s32)owner;
    obj->unk_78 = (s32)target;
    obj->unk_20 = obj->unk_48 = 0;
    obj->unk_2C = 0;
    obj->unk_30 = 1;
    obj->unk_38 = 0xFF;
    obj->unk_40 = (u32)D_8017A8C0;
    obj->unk_44 = 1;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = 41;
    obj->unk_68 = 0xFF;
    obj->unk_6C = 0xFF;
    obj->unk_70 = 0xFF;
    obj->unk_80 = 0;
    obj->unk_4C.w = D_800BDE08;
    switch (target->type) {
        default:
            obj->unk_7C = 50;
            break;
        case 15:
            obj->unk_7C = 100;
            break;
        case 16:
            obj->unk_7C = 75;
            break;
        case 17:
        case 18:
        case 19:
        case 21:
        case 22:
        case 24:
        case 25:
        case 27:
        case 30:
            obj->unk_7C = 150;
            break;
    }
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    return obj;
}

/* Beam update of func_8007B208. */
void func_8007B3B0(Object *obj) {
    s32 state = obj->unk_44;
    Object *owner = (Object *)obj->unk_74;
    Object *target = (Object *)obj->unk_78;
    f32 delta[3];
    s32 angles[3];
    f32 pos[3];
    f32 dist;

    switch (state) {
        case 1:
            pos[0] = target->unk_FC[0];
            pos[1] = target->unk_FC[1] + obj->unk_7C;
            pos[2] = target->unk_FC[2];
            dist = func_80025C50(owner->unk_FC, pos, delta, angles) / 750.0f;
            obj->unk_FC[0] = owner->unk_FC[0];
            obj->unk_FC[1] = owner->unk_FC[1];
            obj->unk_FC[2] = owner->unk_FC[2];
            obj->unk_4 = angles[0];
            obj->unk_8 = angles[1];
            obj->unk_80--;
            obj->scale[0] = obj->scale[1] = 256.0f;
            obj->unk_68 = 0xFF;
            obj->scale[2] = dist * 256.0f;
            break;
        case 2:
            obj->destroy(obj);
            break;
    }
    obj->unk_44 = state;
}

/* Expanding shock-wave object (type 0x4E, model slot 0x6B) with a sound emitter, at the caster. */
Object *func_8007B4B8(Object *caster) {
    f32 pos[3];
    Object *obj;
    s32 tag;
    s32 i;

    pos[0] = caster->unk_FC[0];
    pos[1] = caster->unk_FC[1];
    pos[2] = caster->unk_FC[2];
    D_8017A8A0 = 0;
    for (i = 0; i < 1; i++) {
        tag = GetAllocTag();
        SetAllocTag(0xD);
        func_8001B018(0x6B, RES(0x31C, 0x2FE), 0, 0);
        D_8017A8BC[0] = Resource_Load(RES(0x31D, 0x2FF));
        SetAllocTag(tag);
        obj = func_80026748(0x6B);
        obj->unk_170 = func_8007B6B8;
        obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
        obj->type = 0x4E;
        obj->update = (void (*)(Object *))func_80013090;
        obj->scale[0] = 3.0f;
        obj->scale[1] = 3.0f;
        obj->scale[2] = 3.0f;
        obj->unk_18 = 0xFF;
        obj->unk_FC[0] = pos[0];
        obj->unk_FC[1] = pos[1] + (i + 1) * 50;
        obj->unk_FC[2] = pos[2];
        obj->unk_3C = 90;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->unk_4 = obj->unk_8 = 0;
        obj->unk_C = 0;
        obj->unk_20 = obj->unk_48 = 10;
        obj->unk_2C = 0;
        obj->unk_30 = 1;
        obj->unk_38 = 0xFF;
        obj->unk_40 = (u32)D_8017A8BC;
        obj->unk_54 = 0;
        obj->unk_58 = 0;
        obj->unk_5C = 0;
        obj->unk_60 = -8;
        obj->unk_68 = 0xFF;
        obj->unk_6C = 0xFF;
        obj->unk_70 = 0xFF;
        obj->unk_190 = (s32)SoundEmitter_Create(0x15, 0, 0);
        D_8017A8A0++;
    }
    return obj;
}

/* Shock-wave update: grows, shakes the screen and fades until its size passes unk_3C. */
void func_8007B6B8(Object *obj) {
    Object *sound;

    obj->scale[0] += 5.2f;
    obj->scale[1] += 2.0f;
    obj->scale[2] = obj->scale[0];
    ScreenShake(10);
    if (obj->unk_3C < obj->scale[0]) {
        sound = (Object *)obj->unk_190;
        sound->destroy(sound);
        obj->destroy(obj);
        if (--D_8017A8A0 <= 0) {
            D_8017A8A0 = 0;
        }
    } else {
        obj->unk_18 = obj->unk_38 - (s32)(obj->unk_38 * (obj->scale[0] / obj->unk_3C));
    }
}

/* As func_8007B6B8 without the screen shake or the D_8017A8A0 count. */
void func_8007B798(Object *obj) {
    Object *sound;

    obj->scale[0] += 5.2f;
    obj->scale[1] += 2.0f;
    obj->scale[2] = obj->scale[0];
    if (obj->unk_3C < obj->scale[0]) {
        sound = (Object *)obj->unk_190;
        sound->destroy(sound);
        obj->destroy(obj);
    } else {
        obj->unk_18 = obj->unk_38 - (s32)(obj->unk_38 * (obj->scale[0] / obj->unk_3C));
    }
}

/* Column object (type 0x4D, model slot 0x6A) at the caster plus a func_8007A9BC ring. */
Object *func_8007B848(Object *caster) {
    f32 pos[3];
    Object *obj;
    s32 tag;
    s32 i;

    pos[0] = caster->unk_FC[0];
    pos[1] = caster->unk_FC[1];
    pos[2] = caster->unk_FC[2];
    D_8017A8A0 = 0;
    for (i = 0; i < 1; i++) {
        tag = GetAllocTag();
        SetAllocTag(0xD);
        func_8001B018(0x6A, RES(0x3A2, 0x384), 0, 0);
        D_8017A8A8[0] = Resource_Load(RES(0x406, 0x3E8));
        D_8017A8A8[1] = Resource_Load(RES(0x407, 0x3E9));
        D_8017A8A8[2] = Resource_Load(RES(0x408, 0x3EA));
        D_8017A8A8[3] = Resource_Load(RES(0x409, 0x3EB));
        D_8017A8A8[4] = Resource_Load(RES(0x40A, 0x3EC));
        func_8001B018(0x6F, RES(0x5DA, 0x5BB), 0, 0);
        D_8017A850 = Resource_Load(RES(0x3A3, 0x385));
        SetAllocTag(tag);
        obj = func_80026748(0x6A);
        obj->unk_170 = func_8007BAD0;
        obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
        obj->type = 0x4D;
        obj->priority = 7;
        obj->update = (void (*)(Object *))func_80013090;
        obj->scale[0] = 3.0f;
        obj->scale[2] = 3.0f;
        obj->unk_18 = 0xFF;
        obj->scale[1] = 50.0f;
        obj->unk_FC[0] = pos[0];
        obj->unk_FC[1] = pos[1] + (i + 1);
        obj->unk_FC[2] = pos[2];
        obj->unk_3C = 90;
        obj->vel[0] = 0.0f;
        obj->vel[1] = 0.0f;
        obj->vel[2] = 0.0f;
        obj->unk_4 = obj->unk_8 = 0;
        obj->unk_C = 0;
        obj->unk_20 = obj->unk_48 = 5;
        obj->unk_2C = 0;
        obj->unk_30 = 5;
        obj->unk_38 = 0xFF;
        obj->unk_40 = (u32)D_8017A8A8;
        obj->unk_44 = 0;
        obj->unk_4C.w = D_800BDE08;
        obj->unk_50 = 6;
        obj->unk_54 = 0;
        obj->unk_58 = 0;
        obj->unk_5C = 0;
        obj->unk_60 = 0;
        obj->unk_68 = 0xFF;
        obj->unk_6C = 0xFF;
        obj->unk_70 = 0xFF;
        D_8017A8A0++;
    }
    func_8007A9BC(obj);
    D_8017A8A0++;
    Audio_PlaySfxAt(0x18, 2, 7000.0f, caster->unk_FC, 0);
    return obj;
}

/* Column update: widens until unk_3C, holds 50 frames, then shrinks and frees alloc tag 0xD. */
void func_8007BAD0(Object *obj) {
    switch (obj->unk_44) {
        case 0:
            obj->scale[2] = obj->scale[0] += 3.0f;
            obj->unk_18 = obj->unk_38 - (s32)(obj->unk_38 * (obj->unk_50 / obj->scale[1]));
            if (obj->unk_3C < obj->scale[0]) {
                obj->unk_44 = 1;
                obj->unk_4C.w = D_800BDE08;
            }
            break;
        case 1:
            obj->unk_18 = obj->unk_38 - (s32)(obj->unk_38 * (obj->unk_50 / obj->scale[1]));
            if (D_800BDE08 - obj->unk_4C.w > 50) {
                obj->unk_44 = 2;
                obj->unk_4C.w = D_800BDE08;
            }
            break;
        case 2:
            obj->scale[1] -= 2.0f;
            if (obj->scale[1] <= obj->unk_50) {
                obj->scale[1] = obj->unk_50;
                obj->destroy(obj);
                if (--D_8017A8A0 <= 0) {
                    D_8017A8A0 = 0;
                    Resource_FreeTag(0xD);
                }
            }
            obj->unk_18 = obj->unk_38 - (s32)(obj->unk_38 * (obj->unk_50 / obj->scale[1]));
            break;
    }
    obj->unk_8 += 0x500;
}

/* Creates the weather object (type 0x53): snow (kind 0) or rain streaks (kind 1), its drift,
 * and the 15 x 15 grid of cells around the camera with random heights. */
#ifdef NON_MATCHING
/* Matches except for the scheduling of the stores after the object is created. */
void func_8007BC94(s32 state, f32 *vel, s32 kind, s32 intensity) {
    f32 (*cell)[3];
    s32 i;
    s32 j;
    s32 x;
    s32 z;
    Object *obj;
    f32 scale;
    u8 *buf;
    f32 fx;
    s32 opaque;

    cell = D_8017A89C = malloc(15 * 15 * sizeof(f32[3]));
    for (i = 0, x = -1005; i < 15; i++, x += 134) {
        for (j = 0, fx = x, z = -1005; j < 15; j++, z += 134) {
            s32 shift;

            (*cell)[0] = fx;
            shift = RandRange(1, 16);
            (*cell)[1] = (s32)(((u32)Rand() >> shift) & 0x7FF) - 400;
            (*cell)[2] = z;
            cell++;
        }
    }
    D_800C81A0[0] = vel[0];
    D_800C81A0[1] = vel[1];
    D_800BD9D8 = state;
    D_800C81A0[2] = vel[2];

    opaque = 0xFF;
    obj = func_800267EC();
    obj->priority = 8;
    obj->unk_170 = func_8007BFAC;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x53;
    obj->update = Obj_NoOp;
    obj->unk_18 = opaque;
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    obj->vel[0] = D_800C81A0[0];
    obj->vel[1] = D_800C81A0[1];
    obj->vel[2] = D_800C81A0[2];
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    obj->unk_54 = 0;
    obj->unk_5C = D_800BD2D4;
    obj->unk_60 = 2;
    obj->unk_58 = kind;
    if (kind == 0) {
        obj->unk_1C = Resource_Load(RES(0x68A, 0x66B));
        obj->unk_2C = opaque;
        obj->unk_30 = opaque;
        scale = 2.0f * D_800BD2D4 / 255.0f;
    } else {
        obj->unk_1C = Resource_Load(RES(0x689, 0x66A));
        scale = 1.5f;
        obj->unk_2C = 0xC4;
        obj->unk_30 = 0xC4;
    }
    obj->unk_34 = opaque;
    obj->scale[0] = scale;
    obj->scale[1] = scale;
    obj->scale[2] = scale;
    obj->unk_3C = 10;
    obj->unk_20 = 10;
    buf = malloc(0x7080);
    memset(buf, 0, 0x7080);
    obj->unk_78 = (s32)buf;
    switch (state) {
        case 0:
            obj->unk_38 = 0;
            break;
        case 2:
            obj->unk_38 = intensity;
            break;
        case 1:
            obj->unk_38 = D_800BD2D4;
            break;
    }
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007BC94);
#endif

/* Sets the weather state (3 keeps it) and, when vel is given, the drift velocity. */
void func_8007BF64(s32 state, f32 *vel) {
    if (state != 3) {
        D_800BD9D8 = state;
    }
    if (vel != NULL) {
        D_800C81A0[0] = vel[0];
        D_800C81A0[1] = vel[1];
        D_800C81A0[2] = vel[2];
    }
}

/* Weather update: in areas 8 and 9 the drift turns with a rotating wind; the intensity fades by 2
 * per timer tick towards the sector's D_800BD2D4; drawn by func_8007C344 while not off. */
void func_8007BFAC(Object *obj) {
    f32 vel[3];
    f32 speed;
    s32 target;

    switch (D_800BCC58) {
        case 9:
            if (obj->unk_58 == 0) {
                speed = -100.0f - obj->unk_38 * 200.0f / 255.0f;
            } else {
                speed = -300.0f;
            }
            vel[1] = speed;
            vel[0] = speed * sinf(D_800B8160 * 3.1415927f / 32768.0f);
            vel[2] = speed * cosf(D_800B8160 * 3.1415927f / 32768.0f);
            func_8007BF64(3, vel);
            D_800B8160 = (D_800B8160 + 0x40) & 0xFFFF;
            break;
        case 8:
            if (obj->unk_58 == 0) {
                speed = -100.0f - obj->unk_38 * 200.0f / 255.0f;
            } else {
                speed = -300.0f;
            }
            vel[1] = speed;
            vel[0] = speed * sinf(D_800B8160 * 3.1415927f / 32768.0f);
            vel[2] = speed * cosf(D_800B8160 * 3.1415927f / 32768.0f);
            func_8007BF64(3, vel);
            D_800B8160 = (D_800B8160 + 10) & 0xFFFF;
            break;
    }

    obj->unk_5C = D_800BD2D4;
    if (D_800BD2D4 != obj->unk_38) {
        D_800BD9D8 = 2;
        if (obj->unk_5C > obj->unk_38) {
            obj->unk_54 = 2;
        } else {
            obj->unk_54 = -2;
        }
    } else {
        obj->unk_54 = 0;
    }
    obj->vel[0] = D_800C81A0[0];
    obj->vel[1] = D_800C81A0[1];
    obj->vel[2] = D_800C81A0[2];

    switch (D_800BD9D8) {
        case 0:
            obj->unk_38 = 0;
            break;
        case 1:
            obj->unk_38 = D_800BD2D4;
            break;
        case 2:
            if (Obj_TickTimer(obj)) {
                obj->unk_20 = obj->unk_3C;
                obj->unk_38 += obj->unk_54;
                if (obj->unk_54 > 0) {
                    target = obj->unk_5C;
                    if (obj->unk_38 >= target) {
                        obj->unk_38 = target;
                        D_800BD9D8 = 1;
                    }
                } else {
                    target = obj->unk_5C;
                    if (obj->unk_38 <= target) {
                        obj->unk_38 = target;
                        if (target == 0) {
                            D_800BD9D8 = 0;
                        } else {
                            D_800BD9D8 = 1;
                        }
                    }
                }
            }
            break;
    }

    if (D_800BD9D8 == 0) {
        obj->update = Obj_NoOp;
    } else {
        Obj_SavePos(obj);
        obj->update = (void (*)(Object *))func_8007C344;
        if (gPauseScreen == 0) {
            Obj_ApplyVelocity(obj);
        }
    }
    if (obj->unk_58 == 0) {
        obj->scale[0] = obj->unk_38 * 2.0f / 255.0f;
        obj->scale[1] = obj->unk_38 * 2.0f / 255.0f;
        obj->scale[2] = obj->unk_38 * 2.0f / 255.0f;
    }
}

/* Draws the weather: a textured quad for each of the 225 cells in front of the camera, the
 * cells drifting with the object's velocity and the camera and wrapping around it. */
#ifdef NON_MATCHING
/* Register allocation differs (the vertex pointer and cell loop). */
s32 func_8007C344(Object *obj) {
    f32 rot[3][3];
    f32 rotZ[3][3];
    f32 v[3];
    f32 scale[3];
    f32 camDelta[3];
    s16 quad[4][2];
    s32 screenA[4];
    s32 screenB[4];
    f32 world[3];
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 sMax;
    s32 tMax;
    Vtx *vtx;
    RscImage *image;
    s32 width;
    s32 height;
    f32 (*cell)[3];
    f32 cx;
    f32 cz;
    f32 halfW;
    f32 halfH;
    s32 i;
    s32 x;
    s32 y;
    s32 z;

    vtx = (Vtx *)obj->unk_78 + (D_800BDE08 & 1) * 900;
    Obj_SetDrawState(obj);
    r = obj->unk_2C;
    g = obj->unk_30;
    b = obj->unk_34;
    camDelta[0] = camDelta[1] = camDelta[2] = 0.0f;
    a = obj->unk_38;
    if (obj->unk_60 != 0) {
        obj->unk_60--;
    } else if (gPauseScreen == 0) {
        camDelta[0] = -(gCamera->unk_FC[0] - gCamera->unk_160[0]);
        camDelta[1] = -(gCamera->unk_FC[1] - gCamera->unk_160[1]);
        camDelta[2] = -(gCamera->unk_FC[2] - gCamera->unk_160[2]);
    }
    Mtx3_Identity(rot);
    v[0] = v[1] = v[2] = 0.0f;
    scale[0] = scale[1] = scale[2] = 1.0f;
    func_8001727C(v, rot, 0, scale);

    image = rsc_get_data(obj->unk_1C);
    width = image->width;
    height = image->height;
    gDPPipeSync(gDisplayListHead++);
    switch (image->depth) {
        case 16:
            gDPLoadTextureBlock(gDisplayListHead++, image->texels, G_IM_FMT_RGBA, G_IM_SIZ_16b,
                                width, height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK,
                                G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
        case 32:
            gDPLoadTextureBlock(gDisplayListHead++, image->texels, G_IM_FMT_RGBA, G_IM_SIZ_32b,
                                width, height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK,
                                G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
    }

    cx = sinf(gCamera->unk_8 * 3.1415927f / 32768.0f) * 1000.0f;
    cz = cosf(gCamera->unk_8 * 3.1415927f / 32768.0f) * 1000.0f;
    if (obj->unk_58 == 1) {
        /* streaks: turn the quad along the on-screen direction of motion */
        world[0] = obj->unk_FC[0] + gCamera->unk_FC[0];
        world[1] = obj->unk_FC[1] + gCamera->unk_FC[1];
        world[2] = obj->unk_FC[2] + gCamera->unk_FC[2];
        WorldToScreen(world, screenA);
        world[0] = obj->unk_160[0] + gCamera->unk_FC[0];
        world[1] = obj->unk_160[1] + gCamera->unk_FC[1];
        world[2] = obj->unk_160[2] + gCamera->unk_FC[2];
        WorldToScreen(world, screenB);
        obj->unk_C = atan2s(screenB[0] - screenA[0], screenB[1] - screenA[1]) & 0xFFFF;
    }

    halfW = width >> 1;
    halfH = height >> 1;
    if (obj->unk_C != 0) {
        v[0] = halfW * obj->scale[0];
        v[1] = halfH * obj->scale[1];
        v[2] = 0.0f;
        Mtx3_Identity(rot);
        Mtx3_RotateZ(rotZ, rot, obj->unk_C * 3.1415927f / 32768.0f);
        for (i = 0; i < 4; i++) {
            switch (i) {
                case 2:
                    v[1] = -v[1];
                    break;
                case 1:
                case 3:
                    v[0] = -v[0];
                    break;
            }
            quad[i][0] = v[0] * rotZ[0][0] + v[1] * rotZ[0][1];
            quad[i][1] = v[0] * rotZ[1][0] + v[1] * rotZ[1][1];
        }
    } else {
        x = halfW * obj->scale[0];
        y = halfH * obj->scale[1];
        quad[0][0] = x;
        quad[1][0] = -x;
        quad[2][0] = -x;
        quad[3][0] = x;
        quad[0][1] = y;
        quad[1][1] = y;
        quad[2][1] = -y;
        quad[3][1] = -y;
    }

    cell = D_8017A89C;
    sMax = width << 6;
    tMax = height << 6;
    for (i = 0; i < 15 * 15; i++, cell++) {
        (*cell)[0] += camDelta[0] + obj->unk_FC[0];
        (*cell)[1] += camDelta[1] + obj->unk_FC[1];
        (*cell)[2] += camDelta[2] + obj->unk_FC[2];
        Mtx3_MulVec(v, D_800BDA68, *cell);
        if ((*cell)[0] < cx + -1005.0f) {
            (*cell)[0] += 2010.0f;
        } else if ((*cell)[0] > cx + 1005.0f) {
            (*cell)[0] -= 2010.0f;
        }
        if ((*cell)[2] < cz + -1005.0f) {
            (*cell)[2] += 2010.0f;
        } else if ((*cell)[2] > cz + 1005.0f) {
            (*cell)[2] -= 2010.0f;
        }
        if ((*cell)[1] < 0.0f + -400.0f) {
            (*cell)[1] = (s32)((Rand() & 0x1FF) + 800) + 0.0f;
        } else if ((*cell)[1] > 0.0f + 1312.0f) {
            (*cell)[1] = (s32)((Rand() & 0x1FF) - 400) + 0.0f;
        }
        z = v[2];
        x = v[0];
        y = v[1];
        if (v[2] < fabsf(v[0]) || v[2] < fabsf(v[1]) || v[2] < 32.0f) {
            continue;
        }
        vtx[0].v.ob[0] = quad[2][0] + x;
        vtx[0].v.ob[1] = quad[2][1] + y;
        vtx[0].v.ob[2] = z;
        vtx[0].v.tc[0] = 0;
        vtx[0].v.tc[1] = 0;
        vtx[0].v.cn[0] = r;
        vtx[0].v.cn[1] = g;
        vtx[0].v.cn[2] = b;
        vtx[0].v.cn[3] = a;
        vtx[1].v.ob[0] = quad[3][0] + x;
        vtx[1].v.ob[1] = quad[3][1] + y;
        vtx[1].v.ob[2] = z;
        vtx[1].v.tc[0] = sMax;
        vtx[1].v.tc[1] = 0;
        vtx[1].v.cn[0] = r;
        vtx[1].v.cn[1] = g;
        vtx[1].v.cn[2] = b;
        vtx[1].v.cn[3] = a;
        vtx[2].v.ob[0] = quad[0][0] + x;
        vtx[2].v.ob[1] = quad[0][1] + y;
        vtx[2].v.ob[2] = z;
        vtx[2].v.tc[0] = sMax;
        vtx[2].v.tc[1] = tMax;
        vtx[2].v.cn[0] = r;
        vtx[2].v.cn[1] = g;
        vtx[2].v.cn[2] = b;
        vtx[2].v.cn[3] = a;
        vtx[3].v.ob[0] = quad[1][0] + x;
        vtx[3].v.ob[1] = quad[1][1] + y;
        vtx[3].v.ob[2] = z;
        vtx[3].v.tc[0] = 0;
        vtx[3].v.tc[1] = tMax;
        vtx[3].v.cn[0] = r;
        vtx[3].v.cn[1] = g;
        vtx[3].v.cn[2] = b;
        vtx[3].v.cn[3] = a;
        gSPVertex(gDisplayListHead++, vtx, 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
        vtx += 4;
    }
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    TexState_Set(-1);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007C344);
#endif

/* Creates model layer slot (0x73..0x76) 200 above pos; its alpha pulses at its own rate. */
Object *func_8007CE1C(f32 *pos, s32 slot) {
    Object *obj;
    s32 spin;

    switch (slot) {
        case 0x73:
            func_8001B018(0x73, RES(0x870, 0x850), 0, 0);
            spin = 8;
            break;
        case 0x74:
            func_8001B018(0x74, RES(0x871, 0x851), 0, 0);
            spin = 0;
            break;
        case 0x75:
            func_8001B018(0x75, RES(0x872, 0x852), 0, 0);
            spin = 11;
            break;
        case 0x76:
            func_8001B018(0x76, RES(0x873, 0x853), 0, 0);
            spin = -6;
            break;
    }
    obj = func_80026748(slot);
    obj->unk_170 = func_8007D018;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x54;
    obj->update = (void (*)(Object *))func_80012AB8;
    obj->unk_18 = 0xFF;
    obj->scale[0] = 256.0f;
    obj->scale[1] = 256.0f;
    obj->scale[2] = 256.0f;
    obj->unk_FC[0] = pos[0];
    obj->unk_FC[1] = pos[1] + 200.0f;
    obj->unk_FC[2] = pos[2];
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    obj->unk_48 = 0;
    obj->unk_20 = 0;
    obj->unk_2C = 0;
    obj->unk_30 = 0;
    obj->unk_34 = 0x100;
    obj->unk_6C = spin;
    return obj;
}

/* Creates the four layers 0x73..0x76 at pos. */
void func_8007CFC8(f32 *pos) {
    func_8007CE1C(pos, 0x73);
    func_8007CE1C(pos, 0x74);
    func_8007CE1C(pos, 0x75);
    func_8007CE1C(pos, 0x76);
}


/* Faces the camera, pulses its alpha by unk_6C, and turns the texture coordinates of its model
 * by angle unk_34 around the texture centre, once per frame whenever its timer fires. */
void func_8007D018(Object *obj) {
    f32 m[4][4];
    f32 in[3] = { 0.0f, 0.0f, 0.0f };
    f32 out[3];
    Unk_8001B5A4 *model;
    u8 *texData;
    s32 sBits;
    s32 tBits;
    Vtx *vtx;
    s32 count;
    s32 halfW;
    s32 halfH;
    s32 angle;
    s32 i;

    obj->unk_8 =
        atan2s(obj->unk_FC[0] - gCamera->unk_FC[0], obj->unk_FC[2] - gCamera->unk_FC[2]) & 0xFFFF;
    if (obj->unk_6C > 0) {
        obj->unk_18 = func_8001C724(0x30, D_800BDE08 << obj->unk_6C) + 0x30;
    } else if (obj->unk_6C < 0) {
        obj->unk_18 = func_8001C6E4(0x30, D_800BDE08 << ABS(obj->unk_6C)) + 0x30;
    }
    if (Obj_TickTimer(obj)) {
        obj->unk_20 = obj->unk_48;
        if (obj->unk_2C != D_800BDE08) {
            obj->unk_2C = D_800BDE08;
            model = rsc_get_data(gModelSlotRsc[obj->unk_10]);
            angle = obj->unk_34;
            texData = ((Unk_80040184 *)model->textures)->data;
            count = model->vtxCount;
            vtx = (Vtx *)model->vertices;
            sBits = texData[2];
            tBits = texData[3];
            obj->unk_30 = angle;
            halfW = 1 << sBits;
            halfW >>= 1;
            halfH = 1 << tBits;
            halfH >>= 1;
            mtxf_rotate_y(m, angle * 3.1415927f / 32768.0f);
            for (i = 0; i < count; i++, vtx++) {
                in[0] = vtx->v.tc[0] / 64.0f - halfW;
                in[2] = vtx->v.tc[1] / 64.0f - halfH;
                out[0] = in[0] * m[0][0] + in[2] * m[2][0];
                out[2] = in[0] * m[0][2] + in[2] * m[2][2];
                vtx->v.tc[0] = (out[0] + halfW) * 64.0f;
                vtx->v.tc[1] = (out[2] + halfH) * 64.0f;
            }
        }
    }
}

/* Draws the sprite with a small orange glow. */
void func_8007D258(Object *obj) {
    u8 color[4];

    Draw3DSpriteTex32x32x32Max(obj);
    color[0] = 0xFF;
    color[1] = 0x10;
    color[2] = 0;
    color[3] = 0xFF;
    DrawGourBall(obj->unk_FC, color, 6, 0, 1.0f);
}

/* Creates a flame sprite at (x, y, z), width w and height h (100 when below 1); big flames use
 * frames 0x38C..0x393 in gIconTable[0xF5..0xFC], small ones 0x394..0x39B in [0xFD..0x104]. */
#ifdef NON_MATCHING
/* Float scheduling of the size computations differs (as in the actor creators). */
Object *func_8007D2B8(f32 x, f32 y, f32 z, s32 w, s32 h, s32 arg5, s32 arg6, s32 big) {
    Object *obj;
    f32 fw;
    f32 fh;
    f32 a;
    f32 b;

    fw = w;
    fh = h;
    if (fw < 1.0f) {
        fw = 100.0f;
    }
    if (fh < 1.0f) {
        fh = 100.0f;
    }
    if (big && gIconTable[ICON(0xF5)] == 0) {
        gIconTable[ICON(0xF5)] = Resource_Load(RES(0x38C, 0x36E));
        gIconTable[ICON(0xF6)] = Resource_Load(RES(0x38D, 0x36F));
        gIconTable[ICON(0xF7)] = Resource_Load(RES(0x38E, 0x370));
        gIconTable[ICON(0xF8)] = Resource_Load(RES(0x38F, 0x371));
        gIconTable[ICON(0xF9)] = Resource_Load(RES(0x390, 0x372));
        gIconTable[ICON(0xFA)] = Resource_Load(RES(0x391, 0x373));
        gIconTable[ICON(0xFB)] = Resource_Load(RES(0x392, 0x374));
        gIconTable[ICON(0xFC)] = Resource_Load(RES(0x393, 0x375));
    } else if (gIconTable[ICON(0xFD)] == 0) {
        gIconTable[ICON(0xFD)] = Resource_Load(RES(0x394, 0x376));
        gIconTable[ICON(0xFE)] = Resource_Load(RES(0x395, 0x377));
        gIconTable[ICON(0xFF)] = Resource_Load(RES(0x396, 0x378));
        gIconTable[ICON(0x100)] = Resource_Load(RES(0x397, 0x379));
        gIconTable[ICON(0x101)] = Resource_Load(RES(0x398, 0x37A));
        gIconTable[ICON(0x102)] = Resource_Load(RES(0x399, 0x37B));
        gIconTable[ICON(0x103)] = Resource_Load(RES(0x39A, 0x37C));
        gIconTable[ICON(0x104)] = Resource_Load(RES(0x39B, 0x37D));
    }
    obj = func_800267EC();
    obj->type = 0x3E;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->unk_170 = func_8007E1C0;
    obj->priority = 2;
    obj->update = Draw3DSpriteTex32x32x32Max;
    if (big) {
        obj->unk_1C = gIconTable[ICON(0xF5)];
    } else {
        obj->unk_1C = gIconTable[ICON(0xFD)];
    }
    obj->unk_18 = 0xFF;
    if (big) {
        fw /= 10.0f;
        fh /= 10.0f;
        a = fw / 15.0f;
        b = 12.0f;
    } else {
        fw /= 20.0f;
        fh /= 20.0f;
        a = fw / 7.5f;
        b = 6.0f;
    }
    obj->scale[0] = fw;
    obj->scale[1] = fh;
    obj->unk_7C = a * 80.0f;
    obj->unk_80 = fh / b * 150.0f;
    obj->unk_2C = 0xFF;
    obj->unk_30 = 0xFF;
    obj->unk_34 = 0xFF;
    obj->unk_38 = 0xFF;
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->scale[2] = 1.0f;
    obj->unk_58 = (D_800BCC58 == 12) ? 20000 : 12000;
    obj->unk_5C = 1;
    obj->unk_60 = arg6;
    if (big) {
        obj->unk_3C = RandRange(0, 7) + ICON(0xF5);
        obj->unk_40 = ICON(0xF5);
        obj->unk_44 = ICON(0xFC);
    } else {
        obj->unk_3C = RandRange(0, 7) + ICON(0xFD);
        obj->unk_40 = ICON(0xFD);
        obj->unk_44 = ICON(0x104);
    }
    obj->unk_48 = 0;
    if (arg5 != 0) {
        obj->unk_4C.w = arg5;
    } else {
        obj->unk_4C.w = 4;
    }
    return obj;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007D2B8);
#endif

/* Animates the sprite and grows it by unk_134 per frame. */
void func_8007D66C(Object *obj) {
    func_8007E1C0(obj);
    obj->scale[0] += obj->unk_134;
    obj->scale[1] += obj->unk_134;
    obj->scale[2] += obj->unk_134;
}

/* Draws the sprite with a pale blue glow. */
void func_8007D6C4(Object *obj) {
    u8 color[4];

    Draw3DSpriteTex32x32x32Max(obj);
    color[0] = 0xF0;
    color[1] = 0xF0;
    color[2] = 0xFF;
    color[3] = 0xFF;
    DrawGourBall(obj->unk_FC, color, 12, 0, 1.0f);
}

/* Creates a growing animated sprite at (x, y, z): frames 0x509..0x510 in gIconTable[0xE9..0xF0]. */
Object *func_8007D724(f32 x, f32 y, f32 z) {
    Object *obj;

    if (gIconTable[ICON(0xE9)] == 0) {
        gIconTable[ICON(0xE9)] = Resource_Load(RES(0x509, 0x4EB));
        gIconTable[ICON(0xEA)] = Resource_Load(RES(0x50A, 0x4EC));
        gIconTable[ICON(0xEB)] = Resource_Load(RES(0x50B, 0x4ED));
        gIconTable[ICON(0xEC)] = Resource_Load(RES(0x50C, 0x4EE));
        gIconTable[ICON(0xED)] = Resource_Load(RES(0x50D, 0x4EF));
        gIconTable[ICON(0xEE)] = Resource_Load(RES(0x50E, 0x4F0));
        gIconTable[ICON(0xEF)] = Resource_Load(RES(0x50F, 0x4F1));
        gIconTable[ICON(0xF0)] = Resource_Load(RES(0x510, 0x4F2));
    }
    obj = func_800267EC();
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 15;
    obj->unk_170 = func_8007D66C;
    obj->update = func_8007D6C4;
    obj->unk_1C = gIconTable[ICON(0xE9)];
    obj->scale[0] = 6.0f;
    obj->scale[1] = 6.0f;
    obj->scale[2] = 6.0f;
    obj->unk_134 = 0.2f;
    obj->unk_18 = 0xFF;
    obj->unk_2C = 0xFF;
    obj->unk_30 = 0xFF;
    obj->unk_34 = 0xFF;
    obj->unk_38 = 0xFF;
    obj->unk_58 = 12000;
    obj->unk_90 = -1;
    obj->unk_3C = ICON(0xE9);
    obj->unk_40 = ICON(0xE9);
    obj->unk_44 = ICON(0xF0);
    obj->unk_48 = 1;
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->unk_5C = 0;
    obj->unk_60 = 0;
    obj->unk_4C.w = 3;
    return obj;
}

/* Creates a growing animated sprite at (x, y, z): frames 0x4B9..0x4BC in gIconTable[0xF1..0xF4]. */
Object *func_8007D8E0(f32 x, f32 y, f32 z) {
    Object *obj;

    if (gIconTable[ICON(0xF1)] == 0) {
        gIconTable[ICON(0xF1)] = Resource_Load(RES(0x4B9, 0x49B));
        gIconTable[ICON(0xF2)] = Resource_Load(RES(0x4BA, 0x49C));
        gIconTable[ICON(0xF3)] = Resource_Load(RES(0x4BB, 0x49D));
        gIconTable[ICON(0xF4)] = Resource_Load(RES(0x4BC, 0x49E));
    }
    obj = func_800267EC();
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 15;
    obj->unk_170 = func_8007D66C;
    obj->update = func_8007D6C4;
    obj->unk_1C = gIconTable[ICON(0xF1)];
    obj->scale[0] = 3.0f;
    obj->scale[1] = 3.0f;
    obj->scale[2] = 3.0f;
    obj->unk_134 = 0.1f;
    obj->unk_18 = 0xFF;
    obj->unk_2C = 0xFF;
    obj->unk_30 = 0xFF;
    obj->unk_34 = 0xFF;
    obj->unk_38 = 0xFF;
    obj->unk_58 = 12000;
    obj->unk_90 = -1;
    obj->unk_3C = ICON(0xF1);
    obj->unk_40 = ICON(0xF1);
    obj->unk_44 = ICON(0xF4);
    obj->unk_48 = 1;
    obj->unk_FC[0] = x;
    obj->unk_FC[1] = y;
    obj->unk_FC[2] = z;
    obj->unk_5C = 0;
    obj->unk_60 = 0;
    obj->unk_4C.w = 6;
    return obj;
}

/* Creates a flat ripple ring on the water surface (unk_134) under obj (frame 0x87E in
 * gIconTable[0x10D]), coloured by color and drifting with a quarter of obj's velocity. */
void func_8007DA5C(Object *obj, u8 *color) {
    Object *ring;

    if (gIconTable[ICON(0x10D)] == 0) {
        gIconTable[ICON(0x10D)] = Resource_Load(RES(0x87E, 0x85E));
    }
    ring = func_800267EC();
    ring->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    ring->priority = 7;
    ring->unk_170 = func_8007E11C;
    ring->update = Draw3DSpriteTex32x32x32Max;
    ring->unk_1C = gIconTable[ICON(0x10D)];
    ring->unk_18 = 0xFF;
    ring->scale[0] = 5.0f;
    ring->scale[1] = 5.0f;
    ring->scale[2] = 5.0f;
    ring->unk_FC[0] = obj->unk_FC[0];
    ring->unk_FC[1] = obj->unk_134;
    ring->unk_FC[2] = obj->unk_FC[2];
    ring->unk_4 = -0x4000;
    ring->unk_8 = RandRange(0, 0xFFFF);
    ring->vel[0] = obj->vel[0] / 4.0f;
    ring->vel[1] = 0.0f;
    ring->vel[2] = obj->vel[2] / 4.0f;
    ring->unk_2C = color[0];
    ring->unk_30 = color[1];
    ring->unk_34 = color[2];
    ring->unk_38 = 0xFF;
    ring->unk_58 = 12000;
    ring->unk_5C = 0;
    ring->unk_60 = 1;
}

/* Hides the wading ripple D_800BDCDC and stops its animation. */
void func_8007DBB8(void) {
    if (D_800BDCDC != NULL) {
        D_800BDCDC->unk_18 = 0;
        D_800BDCDC->unk_38 = 0;
        D_800BDCDC->unk_170 = Obj_NoOp;
    }
}

/* Shows the wading ripple D_800BDCDC on the water surface under obj (frames 0x876..0x87D in
 * gIconTable[0x105..0x10C]), creating it on first use, coloured by color. */
void func_8007DBE4(Object *obj, u8 *color) {
    if (gIconTable[ICON(0x105)] == 0) {
        gIconTable[ICON(0x105)] = Resource_Load(RES(0x876, 0x856));
        gIconTable[ICON(0x106)] = Resource_Load(RES(0x877, 0x857));
        gIconTable[ICON(0x107)] = Resource_Load(RES(0x878, 0x858));
        gIconTable[ICON(0x108)] = Resource_Load(RES(0x879, 0x859));
        gIconTable[ICON(0x109)] = Resource_Load(RES(0x87A, 0x85A));
        gIconTable[ICON(0x10A)] = Resource_Load(RES(0x87B, 0x85B));
        gIconTable[ICON(0x10B)] = Resource_Load(RES(0x87C, 0x85C));
        gIconTable[ICON(0x10C)] = Resource_Load(RES(0x87D, 0x85D));
    }
    if (D_800BDCDC == NULL) {
        D_800BDCDC = func_800267EC();
        D_800BDCDC->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
        D_800BDCDC->priority = 7;
        D_800BDCDC->unk_170 = func_8007E1C0;
        D_800BDCDC->update = Draw3DSpriteTex32x32x32Max;
        D_800BDCDC->unk_1C = gIconTable[ICON(0x105)];
        D_800BDCDC->unk_18 = 0xFF;
        D_800BDCDC->scale[0] = 6.0f;
        D_800BDCDC->scale[1] = 6.0f;
        D_800BDCDC->scale[2] = 6.0f;
        D_800BDCDC->unk_FC[0] = obj->unk_FC[0];
        D_800BDCDC->unk_FC[1] = obj->unk_134;
        D_800BDCDC->unk_FC[2] = obj->unk_FC[2];
        D_800BDCDC->unk_4 = -0x4000;
        D_800BDCDC->unk_8 = RandRange(0, 0xFFFF);
        D_800BDCDC->unk_2C = color[0];
        D_800BDCDC->unk_30 = color[1];
        D_800BDCDC->unk_34 = color[2];
        D_800BDCDC->unk_58 = 12000;
        D_800BDCDC->unk_60 = 1;
        D_800BDCDC->unk_3C = ICON(0x105);
        D_800BDCDC->unk_40 = ICON(0x105);
        D_800BDCDC->unk_44 = ICON(0x10C);
        D_800BDCDC->unk_38 = 0xFF;
        D_800BDCDC->unk_5C = 0;
        D_800BDCDC->unk_48 = 0;
        D_800BDCDC->unk_4C.w = 10;
    } else {
        D_800BDCDC->unk_FC[0] = obj->unk_FC[0];
        D_800BDCDC->unk_FC[1] = obj->unk_134;
        D_800BDCDC->unk_FC[2] = obj->unk_FC[2];
        D_800BDCDC->unk_18 = 0xFF;
        D_800BDCDC->unk_38 = 0xFF;
        D_800BDCDC->unk_170 = func_8007E1C0;
        D_800BDCDC->unk_8 += RandRange(-0x40, 0x120);
        D_800BDCDC->unk_2C = color[0];
        D_800BDCDC->unk_30 = color[1];
        D_800BDCDC->unk_34 = color[2];
    }
}

/* Splash: rises and stretches, fading by 30 a frame down to 48, while its frames run. */
void func_8007DE30(Object *obj) {
    f32 dt = D_800A9528;
    s32 alpha;

    obj->unk_FC[0] += obj->vel[0] * dt / 100.0f;
    obj->unk_FC[1] += obj->vel[1] * dt / 100.0f;
    obj->unk_FC[2] += obj->vel[2] * dt / 100.0f;
    obj->unk_18 = alpha = obj->unk_18 - 30;
    obj->scale[0] += 0.85f;
    obj->scale[1] += 0.35f;
    obj->scale[2] += 0.0f;
    if (alpha <= 48) {
        obj->unk_18 = 48;
    }
    func_8007E1C0(obj);
}

/* Creates a water splash behind obj (frames 0x7CC..0x7CF in gIconTable[0x10E..0x111]), coloured
 * by color, 50 higher when high is set. */
#ifdef NON_MATCHING
/* Register allocation of the constant 1 in the final stores differs. */
void func_8007DF00(Object *obj, u8 *color, s32 high) {
    Object *splash;

    if (gIconTable[ICON(0x10E)] == 0) {
        gIconTable[ICON(0x10E)] = Resource_Load(RES(0x7CC, 0x7AC));
        gIconTable[ICON(0x10F)] = Resource_Load(RES(0x7CD, 0x7AD));
        gIconTable[ICON(0x110)] = Resource_Load(RES(0x7CE, 0x7AE));
        gIconTable[ICON(0x111)] = Resource_Load(RES(0x7CF, 0x7AF));
    }
    splash = func_800267EC();
    splash->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    splash->priority = 8;
    splash->unk_170 = func_8007DE30;
    splash->update = Draw3DSpriteTex32x32x32Max;
    splash->unk_1C = gIconTable[ICON(0x10E)];
    splash->unk_18 = 0xFF;
    splash->scale[0] = 1.9f;
    splash->scale[1] = 1.4f;
    splash->scale[2] = 1.6f;
    splash->unk_FC[0] = obj->unk_FC[0] + func_8001C724(35, (obj->unk_8 + 0x8000) & 0xFFFF);
    if (high) {
        splash->unk_FC[1] = obj->unk_134 + 50.0f;
    } else {
        splash->unk_FC[1] = obj->unk_134;
    }
    splash->unk_FC[2] = obj->unk_FC[2] + func_8001C6E4(35, (obj->unk_8 + 0x8000) & 0xFFFF);
    splash->vel[0] = obj->vel[0] / 2.0f;
    splash->vel[1] = -250.0f;
    splash->vel[2] = obj->vel[2] / 2.0f;
    splash->unk_2C = color[0];
    splash->unk_30 = color[1];
    splash->unk_34 = color[2];
    splash->unk_38 = 0xFF;
    splash->unk_58 = 12000;
    splash->unk_3C = ICON(0x10E);
    splash->unk_40 = ICON(0x10E);
    splash->unk_44 = ICON(0x111);
    splash->unk_5C = 1;
    splash->unk_60 = 0;
    splash->unk_48 = 1;
    splash->unk_4C.w = 13;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007DF00);
#endif

/* Ripple ring: drifts, fades by 8 a frame and grows; destroyed when transparent. */
void func_8007E11C(Object *obj) {
    f32 dt = D_800A9528;

    s32 alpha;

    obj->unk_FC[0] += obj->vel[0] * dt / 100.0f;
    obj->unk_FC[2] += obj->vel[2] * dt / 100.0f;
    obj->unk_18 = alpha = obj->unk_18 - 8;
    obj->scale[0] += 0.8f;
    obj->scale[1] += 0.8f;
    obj->scale[2] += 0.8f;
    if (alpha <= 0) {
        obj->unk_18 = 0;
        obj->destroy(obj);
    }
}

/* Animates a sprite: every unk_4C ticks steps unk_3C through gIconTable[unk_40..unk_44] into
 * unk_1C, destroying the object at the end when unk_48 is set. */
void func_8007E1C0(Object *obj) {
    if (Obj_TickTimer(obj)) {
        obj->unk_20 = obj->unk_4C.w;
        obj->unk_3C++;
        if (obj->unk_3C > obj->unk_44) {
            if (obj->unk_48 != 0) {
                obj->destroy(obj);
            }
            obj->unk_3C = obj->unk_40;
        }
        obj->unk_1C = gIconTable[obj->unk_3C];
    }
}

/* Particle generator object (type 0x56): `type` picks the behaviour, pos/rot (3 floats / 3 ints)
 * place it; the generator keeps its parameters in unk_2C..unk_50 and its textures in unk_80,
 * unk_84. */
Object *ParticleGen_Create(s32 type, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, Object *owner,
                      Object *target, s32 arg8, s32 arg9, s32 arg10, void *arg11, s32 arg12) {
    Object *obj = func_800267EC();
    f32 scale;

    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 2, 0);
    obj->priority = 8;
    obj->unk_170 = ParticleGen_Update;
    obj->update = Obj_NoOp;
    obj->type = 0x56;
    obj->unk_AC = (void *)-1;
    if (arg1 != 0) {
        obj->unk_FC[0] = ((f32 *)arg1)[0];
        obj->unk_FC[1] = ((f32 *)arg1)[1];
        obj->unk_FC[2] = ((f32 *)arg1)[2];
    } else {
        obj->unk_FC[0] = 0.0f;
        obj->unk_FC[1] = 0.0f;
        obj->unk_FC[2] = 0.0f;
    }
    if (arg2 != 0) {
        obj->unk_4 = ((s32 *)arg2)[0];
        obj->unk_8 = ((s32 *)arg2)[1];
        obj->unk_C = ((s32 *)arg2)[2];
    } else {
        obj->unk_4 = 0;
        obj->unk_8 = 0;
        obj->unk_C = 0;
    }
    obj->unk_18 = 0xFF;
    obj->unk_2C = arg3;
    obj->unk_30 = arg4;
    obj->unk_34 = arg5;
    obj->unk_38 = (s32)owner;
    obj->unk_3C = (s32)target;
    obj->unk_40 = arg8;
    obj->unk_44 = arg9;
    obj->unk_48 = arg10;
    obj->unk_4C.w = (s32)arg11;
    obj->unk_50 = arg12;
    obj->unk_60 = 5;
    obj->unk_54 = 0;
    obj->unk_68 = 0;
    obj->unk_6C = type;
    obj->unk_70 = 0;
    obj->unk_74 = 0;
    obj->unk_78 = 0;
    obj->unk_7C = 0;
    obj->unk_80 = 0;
    obj->unk_84 = 0;
    obj->unk_88 = 0;
    obj->unk_8C = 0;
    obj->unk_64 = D_800BDE08;
    obj->unk_90 = -1;
    switch (type) {
        case 0x4E:
            obj->unk_80 = Resource_Load(RES(0x697, 0x678));
            break;
        case 0x4D:
            obj->unk_80 = Resource_Load(RES(0x697, 0x678));
            break;
        case 1:
            obj->unk_80 = Resource_Load(RES(0x697, 0x678));
            break;
        case 0x4C:
            obj->unk_80 = Resource_Load(RES(0x6B0, 0x691));
            break;
        case 0x4B:
            obj->unk_80 = Resource_Load(RES(0x6A9, 0x68A));
            break;
        case 3:
            obj->unk_80 = Resource_Load(RES(0x6A9, 0x68A));
            scale = obj->unk_3C / 8000.0f;
            obj->unk_2C += (s32)(scale * 16.0f);
            obj->unk_38 += (s32)(scale * 12.0f);
            break;
        case 4:
            obj->unk_80 = Resource_Load(RES(0x697, 0x678));
            break;
        case 2:
        case 10:
        case 12:
            obj->unk_80 = Resource_Load(RES(0x6AA, 0x68B));
            break;
        case 5:
            obj->unk_80 = Resource_Load(RES(0x6B2, 0x693));
            break;
        case 6:
            obj->unk_80 = Resource_Load(RES(0x695, 0x676));
            break;
        case 7:
            if (gBoss->unk_10 == 9) {
                obj->unk_80 = Resource_Load(RES(0x69E, 0x67F));
                obj->unk_84 = Resource_Load(RES(0x69D, 0x67E));
            } else {
                obj->unk_80 = Resource_Load(RES(0x69C, 0x67D));
                obj->unk_84 = Resource_Load(RES(0x694, 0x675));
            }
            break;
        case 8:
            obj->unk_80 = Resource_Load(RES(0x6B3, 0x694));
            obj->unk_84 = Resource_Load(RES(0x6A9, 0x68A));
            break;
        case 11:
            obj->unk_80 = Resource_Load(RES(0x699, 0x67A));
            break;
        default:
            fatal_error("Unknown pgen type(a):(%d)\n", type);
            break;
    }
    return obj;
}

/* Generator state machine (unk_68): 0 allocates the particles and their vertices, 1 and 3 run the
 * type's updater (1 counts unk_54 down to 3 first), 2 hides the generator and frees it after
 * unk_60 frames. */
#ifdef NON_MATCHING
/* Matches except that the object and size registers ($s1/$s2) are swapped. */
void ParticleGen_Update(Object *obj) {
    s32 state = obj->unk_68;
    s32 type = obj->unk_6C;
    s32 count = obj->unk_2C;
    s32 size;
    void *buf;

    switch (state) {
        case 0:
            size = count * sizeof(Unk_8007E55C);
            if (size < (s32)Heap_GetLargestFree()) {
                buf = malloc(size);
                memset(buf, 0, size);
                obj->unk_74 = (s32)buf;
                size = count * 4 * 2 * sizeof(Vtx);
                if (size < (s32)Heap_GetLargestFree()) {
                    buf = malloc(size);
                    memset(buf, 0, size);
                    obj->unk_78 = (s32)buf;
                    state = 1;
                } else {
                    state = 2;
                }
            } else {
                state = 2;
            }
            break;
        case 1:
            if (obj->unk_54 > 0) {
                if (--obj->unk_54 <= 0) {
                    obj->unk_54 = 0;
                    obj->unk_68 = 3;
                }
            }
            /* fallthrough */
        case 3:
            if (obj->unk_74 == 0) {
                state = 2;
            } else if (obj->unk_78 == 0) {
                state = 2;
            } else {
                switch (type) {
                    case 0x4E:
                        state = func_8007E7B4(obj);
                        break;
                    case 0x4D:
                        state = func_8007ECC8(obj);
                        break;
                    case 1:
                        state = func_8007F070(obj);
                        break;
                    case 0x4B:
                    case 0x4C:
                        state = func_8007F4BC(obj);
                        break;
                    case 3:
                        state = func_8007F948(obj);
                        break;
                    case 4:
                        state = func_8007FD20(obj);
                        break;
                    case 2:
                    case 10:
                    case 12:
                        state = func_800800E4(obj);
                        break;
                    case 5:
                    case 6:
                    case 11:
                        state = func_80080EF0(obj);
                        break;
                    case 7:
                    case 8:
                        state = func_800805C4(obj);
                        break;
                    default:
                        fatal_error("Unknown pgen type(b):(%d)\n", type);
                        break;
                }
            }
            break;
        case 2:
            obj->update = Obj_NoOp;
            if (--obj->unk_60 <= 0) {
                state = 0x63;
                free((void *)obj->unk_74);
                free((void *)obj->unk_78);
                obj->destroy(obj);
            }
            break;
        default:
            fatal_error("Unknown ptmgr state:(%d)\n", state);
            break;
    }
    obj->unk_68 = state;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", ParticleGen_Update);
#endif

/* Type 0x4E: particles rise from the generator, drifting randomly; colour channels selected by
 * unk_4C fade out with height, and each dies after rising unk_48. */
#ifdef NON_MATCHING
/* Matches except for the scheduling of the position update (the x step is multiplied before z is truncated). */
s32 func_8007E7B4(Object *obj) {
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    s32 dx;
    s32 dz;
    f32 t;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x8000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
    } else {
        obj->update = ParticleGen_Draw;
        if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
            toSpawn = obj->unk_30;
            obj->unk_7C = D_800BDE08;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                obj->unk_70++;
                p->pos[0] = obj->unk_FC[0];
                p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
                p->pos[2] = obj->unk_FC[2];
                spawned++;
                if (obj->unk_38 > 0) {
                    p->pos[0] += RandRange(-obj->unk_38, obj->unk_38);
                    p->pos[2] += RandRange(-obj->unk_38, obj->unk_38);
                }
                p->angle = 0;
                p->scaleX = obj->unk_50;
                p->scaleY = obj->unk_50;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = 0.0f;
                p->vel[1] = (s32)obj->unk_40;
                p->vel[2] = 0.0f;
                if (obj->unk_44 > 0) {
                    p->vel[1] += RandRange(-obj->unk_44, obj->unk_44);
                }
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->unk_3E = 0;
                p->birth = D_800BDE08;
            }
            if (p->active != 0) {
                dx = p->vel[0] + RandRange(-120, 120);
                dz = p->vel[2] + RandRange(-120, 120);
                p->pos[2] += dz * D_800A9528 / 100;
                p->pos[0] += dx * D_800A9528 / 100;
                p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
                t = (p->pos[1] - (obj->unk_FC[1] + obj->unk_3C)) / obj->unk_48;
                if (obj->unk_4C.w & 1) {
                    p->color[0] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->unk_4C.w & 2) {
                    p->color[1] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->unk_4C.w & 4) {
                    p->color[2] = 0xFF - (u32)(t * 254.0f);
                }
                if (obj->unk_4C.w & 8) {
                    p->color[3] = 0xFF - (u32)(t * 254.0f);
                }
                if (t > 0.99f) {
                    p->active = 0;
                    obj->unk_70--;
                }
                p->angle = p->angle + p->unk_3E;
            }
        }
    }
    return state;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007E7B4);
#endif

/* Type 0x4D: particles thrown up with random horizontal speed fall back under gravity (unk_48)
 * and bounce on the generator's height, losing a quarter of their speed each time until it is
 * gone. */
s32 func_8007ECC8(Object *obj) {
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    s16 speed;
    f32 dt;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
    } else {
        obj->update = ParticleGen_Draw;
        if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
            toSpawn = obj->unk_30;
            obj->unk_7C = D_800BDE08;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                obj->unk_70++;
                obj->unk_54++;
                p->pos[0] = obj->unk_FC[0];
                p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
                p->pos[2] = obj->unk_FC[2];
                spawned++;
                if (obj->unk_38 > 0) {
                    p->pos[0] += RandRange(-obj->unk_38, obj->unk_38);
                    p->pos[2] += RandRange(-obj->unk_38, obj->unk_38);
                }
                p->angle = 0;
                p->scaleX = obj->unk_50;
                p->scaleY = obj->unk_50;
                p->accel[0] = 0.0f;
                p->accel[1] = obj->unk_48;
                p->accel[2] = 0.0f;
                p->vel[0] = RandRange(-obj->unk_4C.w, obj->unk_4C.w);
                p->vel[1] = (s32)obj->unk_40;
                p->vel[2] = RandRange(-obj->unk_4C.w, obj->unk_4C.w);
                if (obj->unk_44 > 0) {
                    p->vel[1] += RandRange(-obj->unk_44, obj->unk_44);
                }
                p->color[0] = 0xFF;
                p->color[1] = 0x80;
                p->color[2] = 0x80;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->birth = D_800BDE08;
                p->unk_3E = p->vel[1];
            }
            if (p->active != 0) {
                dt = D_800A9528;
                p->vel[1] += p->accel[1] * dt / 100.0f;
                p->pos[0] += p->vel[0] * dt / 100.0f;
                p->pos[1] += p->vel[1] * dt / 100.0f;
                p->pos[2] += p->vel[2] * dt / 100.0f;
                if (p->pos[1] <= obj->unk_FC[1]) {
                    speed = p->unk_3E;
                    p->unk_3E = speed - speed / 4;
                    p->vel[1] = p->unk_3E;
                    if (p->vel[1] == speed) {
                        p->active = 0;
                        obj->unk_70--;
                    }
                }
            }
        }
    }
    return state;
}

/* Type 1: a ring of particles circling the generator at radius unk_38, rising, growing and
 * fading. */
s32 func_8007F070(Object *obj) {
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    f32 t;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
    } else {
        obj->update = ParticleGen_Draw;
        if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
            toSpawn = obj->unk_30;
            obj->unk_7C = D_800BDE08;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                spawned++;
                p->active = 1;
                obj->unk_70++;
                p->unk_42 = spawned << 13;
                p->pos[0] = obj->unk_FC[0] + sinf(p->unk_42 * 3.1415927f / 32768.0f) * obj->unk_38;
                p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
                p->pos[2] = obj->unk_FC[2] + cosf(p->unk_42 * 3.1415927f / 32768.0f) * obj->unk_38;
                p->angle = 0;
                p->scaleX = 0.1f;
                p->scaleY = 0.1f;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = 0.0f;
                p->vel[1] = 700.0f;
                p->vel[2] = 0.0f;
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->unk_3E = 0x80;
            }
            if (p->active != 0) {
                p->unk_42 += p->unk_3E;
                p->pos[0] = obj->unk_FC[0] + sinf(p->unk_42 * 3.1415927f / 32768.0f) * obj->unk_38;
                p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
                p->pos[2] = obj->unk_FC[2] + cosf(p->unk_42 * 3.1415927f / 32768.0f) * obj->unk_38;
                t = (p->pos[1] - (obj->unk_FC[1] + obj->unk_3C)) / obj->unk_48;
                p->color[1] = 0xFF - (u32)(t * 254.0f);
                p->color[2] = 0xFF - (u32)(t * 254.0f);
                p->color[3] = 0xFF - (u32)(t * 254.0f);
                p->scaleX += 0.4f;
                p->scaleY += 0.4f;
                if (t > 0.99f) {
                    p->active = 0;
                    obj->unk_70--;
                }
            }
        }
    }
    return state;
}

/* Types 0x4B and 0x4C: particles spawned along the generator's heading (random offset up to
 * unk_4C), drifting and spinning while they rise and grow; alpha fades from unk_44 over a rise of
 * unk_38. */
s32 func_8007F4BC(Object *obj) {
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    s32 offset;
    f32 t;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
    } else {
        obj->update = ParticleGen_Draw;
        if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
            toSpawn = obj->unk_30;
            obj->unk_7C = D_800BDE08;
        } else {
            toSpawn = 0;
        }
        for (i = 0; i < count; i++) {
            p = &particles[i];
            if ((p->active == 0) & (spawned < toSpawn)) {
                p->active = 1;
                spawned++;
                obj->unk_70++;
                if (obj->unk_4C.w != 0) {
                    offset = RandRange(-obj->unk_4C.w, obj->unk_4C.w);
                    p->pos[0] = obj->unk_FC[0] + func_8001C724(offset, obj->unk_8);
                    p->pos[2] = obj->unk_FC[2] + func_8001C6E4(offset, obj->unk_8);
                } else {
                    p->pos[0] = obj->unk_FC[0];
                    p->pos[2] = obj->unk_FC[2];
                }
                p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
                p->angle = 0;
                p->scaleX = obj->unk_48;
                p->scaleY = obj->unk_48;
                p->accel[0] = 0.0f;
                p->accel[1] = 0.0f;
                p->accel[2] = 0.0f;
                p->vel[0] = RandRange(-40, 40);
                p->vel[1] = (s32)obj->unk_40;
                if (obj->unk_50 > 0) {
                    p->vel[1] += RandRange(-obj->unk_50, obj->unk_50);
                }
                p->vel[2] = RandRange(-40, 40);
                p->color[0] = 0xFF;
                p->color[1] = 0xFF;
                p->color[2] = 0xFF;
                p->color[3] = 0xFF;
                p->tex = 0;
                p->birth = D_800BDE08;
                p->unk_3E = RandRange(-0x500, 0x500);
            }
            if (p->active != 0) {
                p->pos[0] += (s32)p->vel[0] * D_800A9528 / 100;
                p->pos[2] += (s32)p->vel[2] * D_800A9528 / 100;
                p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
                if (obj->unk_6C == 0x4B) {
                    p->scaleX += 0.15f;
                    p->scaleY += 0.15f;
                } else {
                    p->scaleX += 0.11f;
                    p->scaleY += 0.11f;
                }
                t = (p->pos[1] - (obj->unk_FC[1] + obj->unk_3C)) / obj->unk_38;
                p->color[3] = obj->unk_44 - (u32)(obj->unk_44 * t);
                if (t > 0.99f) {
                    p->active = 0;
                    obj->unk_70--;
                }
                p->angle += p->unk_3E;
            }
        }
    }
    return state;
}

/* Type 3: one dust particle per frame thrown out along the generator's heading; all share the
 * generator's alpha (unk_44), which drops by 3 per particle update. Returns 2 (finished) once the
 * alpha is gone, the last particle has died and all unk_2C have been spawned. */
#ifdef NON_MATCHING
/* Matches except for register allocation (count and the 1/100 multiplier swap $s6/$s7, float temporaries). */
s32 func_8007F948(Object *obj) {
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    s32 count = obj->unk_2C;
    s32 size = obj->unk_38;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 i;
    Unk_8007E55C *p;
    s32 offset;
    f32 speed;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
    } else {
        obj->update = ParticleGen_Draw;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < 1)) {
            p->active = 1;
            obj->unk_70++;
            obj->unk_34++;
            offset = RandRange(-90, 90);
            p->pos[0] = obj->unk_FC[0] + func_8001C724(offset, obj->unk_8);
            p->pos[2] = obj->unk_FC[2] + func_8001C6E4(offset, obj->unk_8);
            spawned++;
            p->angle = 0;
            p->scaleX = size;
            p->scaleY = size;
            p->accel[0] = 0.0f;
            p->accel[1] = 0.0f;
            p->accel[2] = 0.0f;
            p->pos[1] = obj->unk_FC[1];
            speed = (f32)size * 30.0f / 3.0f + 40.0f;
            p->vel[0] = RandRange(-speed, speed);
            p->vel[1] = 100.0f;
            p->vel[2] = RandRange(-speed, speed);
            p->color[0] = 0x50;
            p->color[1] = 0x43;
            p->color[2] = 0x20;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = D_800BDE08;
            p->unk_3E = RandRange(-0x500, 0x500);
        }
        if (p->active != 0) {
            p->scaleY += 0.4f;
            p->pos[0] += (s32)p->vel[0] * D_800A9528 / 100;
            p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
            p->pos[2] += (s32)p->vel[2] * D_800A9528 / 100;
            p->scaleX += 0.4f;
            p->color[3] = obj->unk_44;
            obj->unk_44 -= 3;
            if (obj->unk_44 < 0) {
                obj->unk_44 = 0;
            }
            if (obj->unk_44 == 0) {
                p->active = 0;
                if (--obj->unk_70 == 0 && obj->unk_34 == count) {
                    return 2;
                }
            }
            p->angle += p->unk_3E;
        }
    }
    return state;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_8007F948);
#endif

/* Type 4: sparks thrown up with random horizontal speed, spinning and fading as they fall back
 * under gravity (unk_48); each dies on reaching the generator's height. With unk_50 set the
 * generator stops after unk_2C sparks and returns 2 (finished) when the last one dies. */
s32 func_8007FD20(Object *obj) {
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    s32 state = obj->unk_68;
    s32 done = 0;
    f32 far = 0.0f;
    s32 spawned = 0;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    f32 dt;

    if (Vec3_Distance(obj->unk_FC, gCamera->unk_FC) > 1000.0f) {
        far = 1.0f;
    }
    if ((far != 0.0f && Obj_InView(gCamera, obj, 0x4000, 0) == 0) || far > 8000.0f) {
        obj->update = Obj_NoOp;
        return state;
    }
    obj->update = ParticleGen_Draw;
    if (obj->unk_50 != 0 && obj->unk_54 >= obj->unk_2C) {
        done = 1;
        toSpawn = 0;
    } else if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
        toSpawn = obj->unk_30;
        obj->unk_7C = D_800BDE08;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < toSpawn)) {
            p->active = 1;
            obj->unk_70++;
            obj->unk_54++;
            p->pos[0] = obj->unk_FC[0];
            p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
            p->pos[2] = obj->unk_FC[2];
            spawned++;
            if (obj->unk_38 > 0) {
                p->pos[0] += RandRange(-obj->unk_38, obj->unk_38);
                p->pos[2] += RandRange(-obj->unk_38, obj->unk_38);
            }
            p->angle = RandRange(-0x100, 0x100);
            p->scaleX = 0.7f;
            p->scaleY = 0.7f;
            p->accel[0] = 0.0f;
            p->accel[1] = obj->unk_48;
            p->accel[2] = 0.0f;
            p->vel[0] = RandRange(-obj->unk_4C.w, obj->unk_4C.w);
            p->vel[1] = (s32)obj->unk_40;
            p->vel[2] = RandRange(-obj->unk_4C.w, obj->unk_4C.w);
            if (obj->unk_44 > 0) {
                p->vel[1] += RandRange(-obj->unk_44, obj->unk_44);
            }
            p->color[0] = 0xFF;
            p->color[1] = 0x80;
            p->color[2] = 0x80;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = D_800BDE08;
            p->unk_3E = p->vel[1];
        }
        if (p->active != 0) {
            dt = D_800A9528;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            p->angle += p->unk_3E;
            p->color[3] -= 0x10;
            if (p->pos[1] <= obj->unk_FC[1]) {
                p->active = 0;
                obj->unk_70--;
                if ((obj->unk_70 == 0) & (done != 0)) {
                    return 2;
                }
            }
        }
    }
    return state;
}

/* Types 2, 10 and 12: a burst at the owner (unk_38: an object, -999 for a fixed spot, or 0 for
 * D_800BD358) thrown out in random directions at speed unk_40 under gravity unk_48; colour
 * channels selected by unk_4C fade over unk_50 frames. Spawns only in state 1; in state 3 the
 * dead particles stay marked 2 and the generator finishes (state 2) when none is left. */
s32 func_800800E4(Object *obj) {
    s32 state = obj->unk_68;
    s32 count = obj->unk_2C;
    s32 spawned;
    s32 toSpawn;
    Unk_8007E55C *particles;
    s32 i;
    Unk_8007E55C *p;
    Object *owner;
    s32 minSpeed;
    s32 speed;
    f32 dt;
    f32 t;

    obj->update = ParticleGen_Draw;
    particles = (Unk_8007E55C *)obj->unk_74;
    spawned = 0;
    if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
        toSpawn = obj->unk_30;
        obj->unk_7C = D_800BDE08;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if (state == 1 && ((p->active == 0) & (spawned < toSpawn))) {
            p->active = 1;
            spawned++;
            obj->unk_70++;
            obj->unk_54++;
            owner = (Object *)obj->unk_38;
            if (owner == (Object *)-999) {
                p->pos[0] = -2735.0f;
                p->pos[1] = 300.0f;
                p->pos[2] = -1546.0f;
            } else if (owner != NULL) {
                p->pos[0] = owner->unk_FC[0];
                p->pos[1] = owner->unk_FC[1] + obj->unk_3C;
                p->pos[2] = owner->unk_FC[2];
            } else {
                p->pos[0] = D_800BD358[0];
                p->pos[1] = D_800BD358[1] + obj->unk_3C;
                p->pos[2] = D_800BD358[2];
            }
            p->angle = 0;
            if (obj->unk_6C == 12) {
                p->scaleX = 1.6f;
                p->scaleY = 1.6f;
            } else {
                p->scaleX = 0.6f;
                p->scaleY = 0.6f;
            }
            p->accel[0] = 0.0f;
            p->accel[1] = obj->unk_48;
            p->accel[2] = 0.0f;
            speed = obj->unk_40;
            if (obj->unk_44 > 0) {
                speed += RandRange(-obj->unk_44, obj->unk_44);
            }
            minSpeed = -speed;
            p->vel[0] = RandRange(minSpeed, speed);
            p->vel[1] = RandRange(minSpeed, speed);
            p->vel[2] = RandRange(minSpeed, speed);
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = D_800BDE08;
            p->unk_3E = p->vel[1];
        }
        if (p->active == 1) {
            dt = D_800A9528;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            t = (f32)(D_800BDE08 - p->birth) / obj->unk_50;
            if (obj->unk_4C.w & 1) {
                p->color[0] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 2) {
                p->color[1] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 4) {
                p->color[2] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 8) {
                p->color[3] = 0xFF - (u32)(t * 254.0f);
            }
            if (t > 0.99f) {
                if (state != 3) {
                    p->active = 0;
                } else {
                    p->active = 2;
                }
                obj->unk_70--;
            }
        }
        if (state == 3 && obj->unk_70 <= 0) {
            state = 2;
        }
    }
    obj->unk_68 = state;
    return state;
}

/* Types 7 and 8: boss shots. Each particle is fired from the owner (unk_38; types 6 and 9 fire
 * from the node *unk_4C) at the target (unk_3C, aimed unk_48 above it) at speed unk_40 with a
 * random spread of 2 * unk_50, and lives unk_44 frames. A shot that reaches the player (type 13)
 * damages it and falls away (active 2); one near a type 18 target bursts into a large fading
 * spinning sprite (active 3). Spawns only in state 1; in state 3 the generator finishes (state 2)
 * once none is alive. */
#ifdef NON_MATCHING
/* Matches except for the stack slots of count/toSpawn/state and one float register. */
s32 func_800805C4(Object *obj) {
    Object *target = (Object *)obj->unk_3C;
    s32 state = obj->unk_68;
    s32 count = obj->unk_2C;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    Object *owner = (Object *)obj->unk_38;
    f32 dir[3];
    f32 spread[3];
    f32 aim[3];
    f32 from[3];
    s32 spawned;
    s32 toSpawn;
    s32 i;
    Unk_8007E55C *p;
    f32 dist;
    f32 speed;
    f32 size;
    f32 range;
    f32 t;
    f32 dx;
    f32 dz;
    f32 xzDist;
    s32 damage;
    s32 health;

    aim[0] = target->unk_FC[0];
    aim[1] = target->unk_FC[1] + obj->unk_48;
    aim[2] = target->unk_FC[2];
    spawned = 0;
    obj->update = ParticleGen_Draw;
    if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
        toSpawn = obj->unk_30;
        obj->unk_7C = D_800BDE08;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if (obj->unk_68 == 1 && ((p->active == 0) & (spawned < toSpawn))) {
            p->active = 1;
            spawned++;
            obj->unk_70++;
            obj->unk_54++;
            if (obj->unk_50 > 0) {
                spread[0] = RandRange(-obj->unk_50, obj->unk_50) * 2;
                spread[1] = RandRange(-obj->unk_50, obj->unk_50) * 2;
                spread[2] = RandRange(-obj->unk_50, obj->unk_50) * 2;
            } else {
                spread[0] = spread[1] = spread[2] = 0.0f;
            }
            if ((owner->unk_10 == 6) | (owner->unk_10 == 9)) {
                Obj_GetMtxWorldPos(owner, from, NULL, *(s32 *)obj->unk_4C.w);
                dir[0] = target->unk_FC[0] - from[0] + spread[0];
                dir[1] = target->unk_FC[1] + obj->unk_48 - from[1] + spread[1];
                dir[2] = target->unk_FC[2] - from[2] + spread[2];
            } else {
                dir[0] = target->unk_FC[0] - owner->unk_FC[0] + spread[0];
                dir[1] = target->unk_FC[1] + obj->unk_48 - owner->unk_FC[1] + spread[1];
                dir[2] = target->unk_FC[2] - owner->unk_FC[2] + spread[2];
            }
            dist = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
            speed = (f32)(s32)obj->unk_40 + RandRange(-0x100, 0x100);
            dir[0] = dir[0] / dist * speed;
            dir[1] = dir[1] / dist * speed;
            dir[2] = dir[2] / dist * speed;
            if (owner->unk_10 == 6) {
                p->pos[0] = from[0] + spread[0];
                p->pos[1] = from[1] + spread[1];
                p->pos[2] = from[2] + spread[2];
            } else {
                p->pos[0] = owner->unk_FC[0] + spread[0];
                p->pos[1] = owner->unk_FC[1] + spread[1];
                p->pos[2] = owner->unk_FC[2] + spread[2];
            }
            p->angle = 0;
            switch (obj->unk_6C) {
                case 7:
                    if (owner->unk_10 == 6) {
                        size = RandRange(0, 7) + 3.0f;
                        p->unk_3E = 0;
                        p->scaleX = size;
                        p->scaleY = size;
                    } else if (owner->unk_10 == 9) {
                        size = RandRange(2, 5) + 3.0f;
                        p->unk_3E = 0;
                        p->scaleX = size;
                        p->scaleY = size;
                    }
                    break;
                case 8:
                    p->unk_3E = 2;
                    p->scaleX = 10.0f;
                    p->scaleY = 10.0f;
                    break;
            }
            p->accel[0] = 0.0f;
            p->accel[1] = 0.0f;
            p->accel[2] = 0.0f;
            p->vel[0] = dir[0];
            p->vel[1] = dir[1];
            p->vel[2] = dir[2];
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = D_800BDE08;
        }
        p->pos[0] += p->vel[0] * D_800A9528 / 100.0f;
        p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
        p->pos[2] += p->vel[2] * D_800A9528 / 100.0f;
        if (owner->unk_10 == 9) {
            p->scaleX += 0.45f;
            p->scaleY += 0.45f;
        } else {
            p->scaleX += p->unk_3E;
            p->scaleY += p->unk_3E;
        }
        if (p->active > 0) {
            t = (f32)(D_800BDE08 - p->birth) / obj->unk_44;
            if (t > 0.99f) {
                if (obj->unk_68 != 3) {
                    p->active = 0;
                } else {
                    p->active = -1;
                }
                obj->unk_70--;
            }
        }
        switch (p->active) {
            case 1:
                switch (target->type) {
                    case 13:
                        range = 100.0f;
                        if (gBoss->unk_10 == 9) {
                            range = 200.0f;
                        }
                        if (target->unk_B4 > 0 && D_800C818C == 0 && Vec3_Distance(p->pos, aim) < range) {
                            p->tex = 1;
                            p->active = 2;
                            p->vel[0] = RandRange(-((s32)obj->unk_40 >> 3), (s32)obj->unk_40 >> 3);
                            p->vel[1] = RandRange(-50, (s32)obj->unk_40 >> 2);
                            p->vel[2] = RandRange(-((s32)obj->unk_40 >> 3), (s32)obj->unk_40 >> 3);
                            p->accel[1] = -1500.0f;
                            p->scaleX = 1.5f;
                            p->scaleY = 1.5f;
                            health = target->unk_B4;
                            damage = 6;
                            if (gBoss->unk_10 == 9) {
                                damage = 50;
                            }
                            if (Obj_TakeDamage(owner, target, damage) != 0) {
                                owner->unk_28 = 0;
                            } else {
                                switch (target->unk_10) {
                                    case 1:
                                    case 2:
                                        Hercules_TakeHit(owner, target, health);
                                        break;
                                    case 3:
                                    case 4:
                                        Iolaus_TakeHit(owner, target, health);
                                        break;
                                    case 5:
                                        Serena_TakeHit(owner, target, health);
                                        break;
                                }
                            }
                        }
                        break;
                    case 18:
                        dx = p->pos[0] - aim[0];
                        dz = p->pos[2] - aim[2];
                        xzDist = sqrtf(dx * dx + dz * dz);
                        if ((target->unk_B4 > 0) & (xzDist < 200.0f)) {
                            p->tex = 1;
                            p->active = 3;
                            p->vel[0] = 0.0f;
                            p->vel[2] = 0.0f;
                            p->unk_3E = 1;
                            p->vel[1] = 600.0f;
                            p->scaleX = 16.0f;
                            p->scaleY = 16.0f;
                            p->pos[0] += RandRange(-500, 500);
                            p->pos[2] += RandRange(-500, 500);
                            p->unk_40 = RandRange(-0x2000, 0x2000);
                        }
                        break;
                }
                break;
            case 2:
                p->vel[1] += p->accel[1] * D_800A9528 / 100.0f;
                break;
            case 3:
                p->angle += p->unk_40;
                p->color[3] = 0xFF - (u32)(t * 254.0f);
                break;
        }
    }
    if (state == 3 && obj->unk_70 <= 0) {
        state = 2;
    }
    obj->unk_68 = state;
    return state;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_800805C4);
#endif

/* Types 5, 6 and 11: a burst at the generator thrown out in random directions at speed unk_40
 * under gravity unk_48; colour channels selected by unk_4C fade over unk_38 frames. Dead
 * particles stay marked 2, and the generator finishes (state 2) once none is alive. */
s32 func_80080EF0(Object *obj) {
    s32 state = obj->unk_68;
    s32 count = obj->unk_2C;
    s32 spawned;
    s32 toSpawn;
    Unk_8007E55C *particles;
    s32 i;
    Unk_8007E55C *p;
    s32 minSpeed;
    s32 speed;
    f32 dt;
    f32 t;

    obj->update = ParticleGen_Draw;
    particles = (Unk_8007E55C *)obj->unk_74;
    spawned = 0;
    if (obj->unk_34 < D_800BDE08 - obj->unk_7C) {
        toSpawn = obj->unk_30;
        obj->unk_7C = D_800BDE08;
    } else {
        toSpawn = 0;
    }
    for (i = 0; i < count; i++) {
        p = &particles[i];
        if ((p->active == 0) & (spawned < toSpawn)) {
            p->active = 1;
            obj->unk_70++;
            obj->unk_54++;
            p->pos[0] = obj->unk_FC[0];
            p->pos[1] = obj->unk_FC[1] + obj->unk_3C;
            p->pos[2] = obj->unk_FC[2];
            p->angle = 0;
            p->scaleX = obj->unk_50;
            p->scaleY = obj->unk_50;
            p->accel[0] = 0.0f;
            p->accel[1] = obj->unk_48;
            p->accel[2] = 0.0f;
            spawned++;
            speed = obj->unk_40;
            if (obj->unk_44 > 0) {
                speed += RandRange(-obj->unk_44, obj->unk_44);
            }
            minSpeed = -speed;
            p->vel[0] = RandRange(minSpeed, speed);
            p->vel[1] = RandRange(minSpeed, speed);
            p->vel[2] = RandRange(minSpeed, speed);
            p->color[0] = 0xFF;
            p->color[1] = 0xFF;
            p->color[2] = 0xFF;
            p->color[3] = 0xFF;
            p->tex = 0;
            p->birth = D_800BDE08;
            p->unk_3E = p->vel[1];
        }
        if (p->active == 1) {
            dt = D_800A9528;
            p->vel[1] += p->accel[1] * dt / 100.0f;
            p->pos[0] += p->vel[0] * dt / 100.0f;
            p->pos[1] += p->vel[1] * dt / 100.0f;
            p->pos[2] += p->vel[2] * dt / 100.0f;
            t = (f32)(D_800BDE08 - p->birth) / obj->unk_38;
            if (obj->unk_4C.w & 1) {
                p->color[0] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 2) {
                p->color[1] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 4) {
                p->color[2] = 0xFF - (u32)(t * 254.0f);
            }
            if (obj->unk_4C.w & 8) {
                p->color[3] = 0xFF - (u32)(t * 254.0f);
            }
            if (t > 0.99f) {
                p->active = 2;
                obj->unk_70--;
            }
        }
        if (obj->unk_70 <= 0) {
            state = 2;
        }
    }
    obj->unk_68 = state;
    return state;
}

/* Draw callback of a particle generator: each live particle is a camera-facing textured quad
 * (texture obj->unk_80 + tex, RGBA16 or RGBA32 image resource) at its view-space position,
 * scaled by scaleX/scaleY and rolled by angle; vertices go to this frame's half of obj->unk_78. */
#ifdef NON_MATCHING
/* Matches except for register allocation (vertex pointer and texture width swap $s2/$s3, corner temporaries). */
void ParticleGen_Draw(Object *obj) {
    f32 v[3];
    f32 out[3];
    f32 m[3][3];
    f32 rot[3][3];
    s16 corner[4][2];
    s32 count = obj->unk_2C;
    Vtx *vtx = (Vtx *)obj->unk_78 + count * (D_800BDE08 & 1) * 4;
    s32 i = 0;
    Unk_8007E55C *particles = (Unk_8007E55C *)obj->unk_74;
    Unk_8007E55C *p;
    RscImage *img;
    s32 width;
    s32 height;
    s32 depth;
    u8 *texels;
    s32 x;
    s32 y;
    s32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 *textures;
    f32 halfW;
    f32 halfH;
    s32 k;
    s16 cx;
    s16 cy;
    Vtx *start;

    Obj_SetDrawState(obj);
    Mtx3_Identity(m);
    v[0] = v[1] = v[2] = 0.0f;
    out[0] = out[1] = out[2] = 1.0f;
    func_8001727C(v, m, 0, out);
    obj->unk_1C = -1;
    textures = &obj->unk_80;
    for (; i < count; i++) {
        p = &particles[i];
        if (p->active == 0) {
            continue;
        }
        if (obj->unk_1C != textures[p->tex]) {
            obj->unk_1C = textures[p->tex];
            img = rsc_get_data(obj->unk_1C);
            width = img->width;
            height = img->height;
            texels = img->texels;
            depth = img->depth;
            gDPPipeSync(gDisplayListHead++);
            switch (depth) {
                case 16:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                        G_TX_NOLOD, G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
                case 32:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                        G_TX_NOLOD, G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
            }
        }
        r = p->color[0];
        g = p->color[1];
        b = p->color[2];
        a = p->color[3];
        v[0] = p->pos[0] - gCamera->unk_FC[0];
        v[1] = p->pos[1] - gCamera->unk_FC[1];
        v[2] = p->pos[2] - gCamera->unk_FC[2];
        Mtx3_MulVec(out, D_800BDA68, v);
        x = out[0];
        y = out[1];
        z = out[2];
        if (out[2] < fabsf(out[0]) || out[2] < fabsf(out[1]) || out[2] < 32.0f) {
            continue;
        }
        halfW = width >> 1;
        halfH = height >> 1;
        if (p->angle != 0) {
            v[0] = halfW * p->scaleX;
            v[1] = halfH * p->scaleY;
            v[2] = 0.0f;
            Mtx3_Identity(m);
            Mtx3_RotateZ(rot, m, p->angle * 3.1415927f / 32768.0f);
            for (k = 0; k < 4; k++) {
                switch (k) {
                    case 2:
                        v[1] = -v[1];
                        break;
                    case 1:
                    case 3:
                        v[0] = -v[0];
                        break;
                }
                corner[k][0] = v[0] * rot[0][0] + v[1] * rot[0][1];
                corner[k][1] = v[0] * rot[1][0] + v[1] * rot[1][1];
            }
        } else {
            cx = halfW * p->scaleX;
            cy = halfH * p->scaleY;
            corner[0][0] = cx;
            corner[1][0] = -cx;
            corner[2][0] = -cx;
            corner[3][0] = cx;
            corner[0][1] = cy;
            corner[1][1] = cy;
            corner[2][1] = -cy;
            corner[3][1] = -cy;
        }
        start = vtx;
        vtx->v.ob[0] = corner[0][0] + x;
        vtx->v.ob[1] = corner[0][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = 0;
        vtx->v.tc[1] = 0;
        vtx++;
        vtx->v.ob[0] = corner[1][0] + x;
        vtx->v.ob[1] = corner[1][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = width << 6;
        vtx->v.tc[1] = 0;
        vtx++;
        vtx->v.ob[0] = corner[2][0] + x;
        vtx->v.ob[1] = corner[2][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = width << 6;
        vtx->v.tc[1] = height << 6;
        vtx++;
        vtx->v.ob[0] = corner[3][0] + x;
        vtx->v.ob[1] = corner[3][1] + y;
        vtx->v.ob[2] = z;
        vtx->v.cn[0] = r;
        vtx->v.cn[1] = g;
        vtx->v.cn[2] = b;
        vtx->v.cn[3] = a;
        vtx->v.tc[0] = 0;
        vtx->v.tc[1] = height << 6;
        vtx++;
        gSPVertex(gDisplayListHead++, start, 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
    }
    TexState_Set(-1);
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", ParticleGen_Draw);
#endif

/* Hit effect of a melee blow by obj on target: rumble, a hit sound chosen by the target's kind,
 * then a spark burst (func_8007D8E0) or particle type 0xB. Only one at a time (D_8017A8E0). */
void func_80081BA8(Object *obj, Object *target) {
    f32 pos[3];
    s32 sfx;
    s32 spray = FALSE;

    if (target == NULL) {
        return;
    }
    Rumble_SendCmd(3, 0);
    Rumble_SendCmd(2, 3);
    Rumble_SendCmd(4, 0);
    if (D_8017A8E0 == NULL) {
        switch (obj->unk_10) {
            case 3:
            case 4:
                sfx = 0x81;
                break;
            case 1:
            case 2:
            case 5:
                sfx = 0x74;
                break;
        }
        if (target->type == 0x23 || (target->type == 0x20 && target->unk_30 == 7)) {
            Audio_PlaySfxAt(0x78, 0, 4000.0f, obj->unk_FC, 0);
        } else if (target->type == 0x20 && target->unk_30 == 6) {
            Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->unk_FC, 0);
        } else if (target->type == 3 || target->type == 0x48) {
            switch (target->unk_D8) {
                case 0x3D:
                    Audio_PlaySfxAt(guRandom() % 2 + 0x93, 1, 4000.0f, obj->unk_FC, 0);
                    spray = TRUE;
                    break;
                case 0x47:
                    Audio_PlaySfxAt(sfx, 0, 4000.0f, obj->unk_FC, 0);
                    break;
                case 0x8B:
                    Audio_PlaySfxAt(0x78, 0, 4000.0f, obj->unk_FC, 0);
                    break;
                default:
                    Audio_PlaySfxAt(guRandom() % 2 + 0x93, 1, 4000.0f, obj->unk_FC, 0);
                    spray = TRUE;
                    break;
            }
        } else if (target->unk_170 != Spawner_Update) {
            spray = TRUE;
            Audio_PlaySfxAt(guRandom() % 2 + 0x93, 1, 4000.0f, obj->unk_FC, 0);
        }
        if (!spray) {
            D_8017A8E0 = func_8007D8E0(obj->unk_FC[0] + func_8001C724(40, obj->unk_8),
                                       obj->unk_FC[1] + obj->unk_12C - 50.0f,
                                       obj->unk_FC[2] + func_8001C6E4(40, obj->unk_8));
        } else {
            pos[0] = obj->unk_FC[0] + func_8001C724(50, obj->unk_8);
            pos[1] = obj->unk_FC[1];
            pos[2] = obj->unk_FC[2] + func_8001C6E4(50, obj->unk_8);
            D_8017A8E0 = ParticleGen_Create(11, (s32)pos, 0, 16, 16, 0, (Object *)11,
                                       (Object *)(s32)(obj->unk_12C - 50.0f), 300, 150, -1300,
                                       (void *)15, 1);
        }
        D_8017A8E0->unk_90 = obj->unk_A4;
    } else if (D_8017A8E0->type == 0) {
        D_8017A8E0 = NULL;
    }
}

/* Destroys a func_80081F48 object: frees its buffer. */
void func_80081F10(Object *obj) {
    free((void *)obj->unk_78);
    Obj_Free(obj);
}

/* Creates a type-0x47 object drawn by func_80016044 at pos, with colour rgba (default white),
 * scale and a zeroed buffer of (count + 1) * 32 bytes in unk_78. */
Object *func_80081F48(f32 *pos, u8 *color, s32 count, f32 scale) {
    Object *obj;
    s32 size;
    void *buf;

    obj = func_800267EC();
    obj->destroy = func_80081F10;
    obj->type = 0x47;
    obj->priority = 7;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 1, 0, 0, 2, 0);
    obj->update = func_80016044;
    obj->scale[0] = obj->scale[1] = obj->scale[2] = scale;
    if (pos != NULL) {
        obj->unk_FC[0] = pos[0];
        obj->unk_FC[1] = pos[1];
        obj->unk_FC[2] = pos[2];
    }
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    if (color != NULL) {
        obj->unk_2C = color[0];
        obj->unk_30 = color[1];
        obj->unk_34 = color[2];
        obj->unk_18 = color[3];
    } else {
        obj->unk_2C = 0xFF;
        obj->unk_30 = 0xFF;
        obj->unk_34 = 0xFF;
        obj->unk_18 = 0xFF;
    }
    size = (count + 1) * 32;
    obj->unk_38 = count;
    obj->unk_58 = 12000;
    obj->unk_5C = 0;
    obj->unk_AC = NULL;
    buf = malloc(size);
    memset(buf, 0, size);
    obj->unk_78 = (s32)buf;
    return obj;
}

/* Creates the ambient particle object: a grid x grid field of particles 0x860 wide and 800
 * high, of random kinds from the mask kinds (1, 2, 4, 8, 0x10), each with a random mover;
 * mode is the fade mode (D_800BD680). */
void Ambient_Create(s32 mode, s32 kinds, s32 grid) {
    Object *obj;
    s32 size;
    void *buf;
    Unk_80082A7C *p;
    s32 kind;
    s32 i;
    s32 j;
    s32 c;

    D_800BD680 = mode;
    D_800C8180[0] = 0.0f;
    D_800C8180[1] = 0.0f;
    D_800C8180[2] = 0.0f;
    obj = func_800267EC();
    obj->priority = 10;
    obj->unk_170 = Ambient_Update;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x5C;
    obj->update = (void (*)(Object *))Ambient_Draw;
    obj->unk_18 = 0xFF;
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    obj->vel[0] = D_800C8180[0];
    obj->vel[1] = D_800C8180[1];
    obj->vel[2] = D_800C8180[2];
    obj->unk_58 = grid * grid;
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    obj->unk_54 = grid;
    obj->unk_3C = 10;
    obj->unk_20 = 10;
    obj->unk_64 = 800;
    obj->unk_5C = 0x860 / grid;
    obj->unk_60 = grid * obj->unk_5C / 2;
    size = obj->unk_58 * 128;
    buf = malloc(size);
    memset(buf, 0, size);
    obj->unk_78 = (s32)buf;
    switch (mode) {
        case 0:
        case 3:
            obj->unk_38 = 0;
            break;
        case 1:
        case 2:
            obj->unk_38 = 0xFF;
            break;
    }
    p = malloc(obj->unk_58 * sizeof(Unk_80082A7C));
    D_8017A880 = p;
    if (kinds & 1) {
        D_8017A888[0] = Resource_Load(RES(0x358, 0x33A));
        D_8017A888[1] = Resource_Load(RES(0x359, 0x33B));
        D_8017A888[2] = Resource_Load(RES(0x35A, 0x33C));
        D_8017A888[3] = Resource_Load(RES(0x35B, 0x33D));
        D_8017A888[4] = Resource_Load(RES(0x35C, 0x33E));
    }
    if (kinds & 2) {
        D_8017A8C8[0] = Resource_Load(RES(0x39C, 0x37E));
        D_8017A8C8[1] = Resource_Load(RES(0x39D, 0x37F));
        D_8017A8C8[2] = Resource_Load(RES(0x39E, 0x380));
        D_8017A8C8[3] = Resource_Load(RES(0x39F, 0x381));
        D_8017A8C8[4] = Resource_Load(RES(0x3A0, 0x382));
        D_8017A8C8[5] = Resource_Load(RES(0x3A1, 0x383));
    }
    if (kinds & 8) {
        D_8017A860[0] = Resource_Load(RES(0x1DC, 0x1DE));
        D_8017A860[1] = Resource_Load(RES(0x1DD, 0x1DF));
        D_8017A860[2] = Resource_Load(RES(0x1DE, 0x1E0));
        D_8017A860[3] = Resource_Load(RES(0x1DF, 0x1E1));
    }
    if (kinds & 4) {
        D_8017A840[0] = Resource_Load(RES(0x5C8, 0x5A9));
        D_8017A840[1] = Resource_Load(RES(0x5CA, 0x5AB));
        D_8017A840[2] = Resource_Load(RES(0x5CC, 0x5AD));
        D_8017A840[3] = Resource_Load(RES(0x5CE, 0x5AF));
    }
    if (kinds & 0x10) {
        D_8017A870[0] = Resource_Load(RES(0x5C9, 0x5AA));
        D_8017A870[1] = Resource_Load(RES(0x5CB, 0x5AC));
        D_8017A870[2] = Resource_Load(RES(0x5CD, 0x5AE));
        D_8017A870[3] = Resource_Load(RES(0x5CF, 0x5B0));
    }
    /* Waits for the PI to be idle; i is then 0. */
    while ((i = osPiGetStatus()) != 0) {
    }
    kind = 0;
    for (; i < obj->unk_54; i++) {
        for (j = 0; j < obj->unk_54; j++) {
            while (kind == 0) {
                kind = D_800B8164[((u32)Rand() >> 5) & kinds];
            }
            p->state = 0;
            p->pos[0] = i * obj->unk_5C - obj->unk_60;
            p->pos[1] = RandRange(-obj->unk_64 / 2, obj->unk_64);
            p->pos[2] = j * obj->unk_5C - obj->unk_60;
            if (kind == 4 || kind == 0x10) {
                p->update = func_80082E50;
            } else if (kind == 8) {
                p->update = func_80082A7C;
            } else {
                switch (Rand() & 1) {
                    case 0:
                        p->update = func_80082A7C;
                        break;
                    case 1:
                        p->update = func_80082C58;
                        p->unk_3C = RandRange(0, 0xFFFF);
                        break;
                }
            }
            switch (kind) {
                case 1:
                    p->type = 1;
                    p->frames = D_8017A888;
                    p->frameCount = 5;
                    p->frame = RandRange(0, 5);
                    p->timer = 4;
                    p->frameTime = 4;
                    p->unk_14 = 1.5f;
                    p->unk_18 = 1.5f;
                    p->color[0] = RandRange(0x50, 0xFF);
                    p->color[1] = RandRange(0x50, 0xFF);
                    p->color[2] = RandRange(0x50, 0xFF);
                    p->color[3] = 0xFF;
                    break;
                case 2:
                    p->type = 2;
                    p->frames = D_8017A8C8;
                    p->frameCount = 6;
                    p->frame = RandRange(0, 6);
                    p->timer = 10;
                    p->frameTime = 10;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    p->unk_14 = 1.3f;
                    p->unk_18 = 1.3f;
                    break;
                case 4:
                    p->type = 4;
                    p->frames = D_8017A840;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 5;
                    p->frameTime = 5;
                    p->unk_14 = 1.0f;
                    p->unk_18 = 1.0f;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    break;
                case 0x10:
                    p->type = 0x10;
                    p->frames = D_8017A870;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 5;
                    p->frameTime = 5;
                    p->unk_14 = 1.0f;
                    p->unk_18 = 1.0f;
                    p->color[0] = 0xFF;
                    p->color[1] = 0xFF;
                    p->color[2] = 0xFF;
                    p->color[3] = 0xFF;
                    break;
                case 8:
                    p->type = 8;
                    p->frames = D_8017A860;
                    p->frameCount = 4;
                    p->frame = RandRange(0, 4);
                    p->timer = 3;
                    p->frameTime = 3;
                    p->unk_14 = 1.0f;
                    p->unk_18 = 1.0f;
                    c = ((u32)Rand() >> 6) & 0xC;
                    p->color[0] = D_800B8184[c + 0];
                    p->color[1] = D_800B8184[c + 1];
                    p->color[2] = D_800B8184[c + 2];
                    p->color[3] = D_800B8184[c + 3];
                    break;
                case 0:
                default:
                    fatal_error("Invalid amb type:%d\n", kind);
                    break;
            }
            kind = 0;
            p->rot = 0;
            p++;
        }
    }
}

/* Sets the ambient fade mode (4 keeps it) and drift velocity. */
void func_80082800(s32 mode, f32 *vel) {
    if (mode != 4) {
        D_800BD680 = mode;
    }
    D_800C8180[0] = vel[0];
    D_800C8180[1] = vel[1];
    D_800C8180[2] = vel[2];
}

/* Ambient object pre-update: turns the wind in area 9, fades the alpha in or out, then moves
 * every particle (paused while a pause screen is shown). */
void Ambient_Update(Object *obj) {
    f32 vel[3];
    s32 i;
    s32 alpha;
    Unk_80082A7C *p;

    if (D_800BCC58 == 9) {
        vel[0] = sinf(D_800B8194 * 3.1415927f / 32768.0f) * 300.0f;
        vel[1] = -300.0f;
        vel[2] = cosf(D_800B8194 * 3.1415927f / 32768.0f) * 300.0f;
        func_80082800(4, vel);
        D_800B8194 = (D_800B8194 + 10) & 0xFFFF;
    }
    p = D_8017A880;
    obj->vel[0] = D_800C8180[0];
    obj->vel[1] = D_800C8180[1];
    obj->vel[2] = D_800C8180[2];
    switch (D_800BD680) {
        case 0:
            obj->unk_38 = 0;
            break;
        case 1:
            obj->unk_38 = 0xFF;
            break;
        case 3:
            if (Obj_TickTimer(obj)) {
                alpha = obj->unk_38 + 2;
                obj->unk_38 = alpha;
                obj->unk_20 = obj->unk_3C;
                if (alpha >= 0xFF) {
                    obj->unk_38 = 0xFF;
                    D_800BD680 = 1;
                }
            }
            break;
        case 2:
            if (Obj_TickTimer(obj)) {
                alpha = obj->unk_38 - 2;
                obj->unk_20 = obj->unk_3C;
                obj->unk_38 = alpha;
                if (alpha <= 0) {
                    obj->unk_38 = 0;
                    D_800BD680 = 0;
                }
            }
            break;
    }
    if (D_800BD680 == 0) {
        obj->update = Obj_NoOp;
        return;
    }
    Obj_SavePos(obj);
    obj->update = (void (*)(Object *))Ambient_Draw;
    if (gPauseScreen == 0) {
        for (i = 0; i < obj->unk_58; i++) {
            p->update(p);
            p++;
        }
    }
}

/* Ambient particle that drifts at a random speed (types 1, 2, 8; type 8 also jitters
 * vertically). */
void func_80082A7C(Unk_80082A7C *p) {
    f32 jitter[3];
    s32 range;
    s32 lo;

    switch (p->state) {
        case 0:
            p->unk_3C = 0;
            if (p->type == 1) {
                range = 200;
                p->vel[1] = RandRange(-200, 200);
            } else if (p->type == 2) {
                range = 40;
                p->vel[1] = RandRange(-40, 40);
            } else if (p->type == 8) {
                range = 250;
                p->unk_3C = 1;
                p->vel[1] = RandRange(-75, 75);
            }
            lo = -range;
            p->vel[0] = RandRange(lo, range);
            p->vel[2] = RandRange(lo, range);
            p->state = 1;
            break;
        case 1:
            jitter[0] = jitter[1] = jitter[2] = 0.0f;
            if (p->unk_3C) {
                jitter[1] = RandRange(-200, 200);
            }
            p->pos[0] += (jitter[0] + p->vel[0]) * D_800A9528 / 100.0f;
            p->pos[1] += (jitter[1] + p->vel[1]) * D_800A9528 / 100.0f;
            p->pos[2] += (jitter[2] + p->vel[2]) * D_800A9528 / 100.0f;
            p->timer -= D_800A9528;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}

/* Ambient particle that circles: velocity follows a sine of the frame counter, with per-axis
 * amplitudes picked at start. */
void func_80082C58(Unk_80082A7C *p) {
    f32 ax;
    f32 ay;
    f32 az;
    f32 angle;
    s32 range;
    s32 lo;

    switch (p->state) {
        case 0:
            if (p->type == 1) {
                range = 350;
            } else if (p->type == 2) {
                range = 150;
            } else if (p->type == 8) {
                range = 225;
            }
            lo = -range;
            p->unk_3E = RandRange(lo, range);
            p->unk_40 = RandRange(lo, range);
            p->unk_42 = RandRange(lo, range);
            p->state = 1;
            break;
        case 1:
            angle = (((D_800BDE08 + p->unk_3C) << 7) & 0xFFFF) * 3.1415927f / 32768.0f;
            ax = p->unk_3E;
            p->vel[0] = ax * sinf(angle);
            ay = p->unk_40;
            p->vel[1] = ay * sinf(angle);
            az = p->unk_42;
            p->vel[2] = az * cosf(angle);
            p->pos[0] += p->vel[0] * D_800A9528 / 100.0f;
            p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
            p->pos[2] += p->vel[2] * D_800A9528 / 100.0f;
            p->timer -= D_800A9528;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}

#ifdef NON_MATCHING
/* Float register allocation differs (one more callee-saved register). */
/* Ambient particle that falls and sways (types 4 and 0x10, leaves): unk_3C sway amplitude,
 * unk_3E sway direction, unk_40/unk_42 phase and speed. */
void func_80082E50(Unk_80082A7C *p) {
    f32 sway;
    f32 dir;

    switch (p->state) {
        case 0:
            p->vel[1] = RandRange(-200, -50);
            p->unk_3C = RandRange(75, 400);
            p->unk_3E = RandRange(0, 0xFFFF);
            p->unk_40 = RandRange(0, 8);
            p->unk_42 = RandRange(12, 14);
            p->state = 1;
            break;
        case 1:
            p->pos[1] += p->vel[1] * D_800A9528 / 100.0f;
            sway = p->unk_3C;
            sway = sway * sinf(((D_800BDE08 + p->unk_40) << p->unk_42) * 3.1415927f / 32768.0f) *
                   D_800A9528 / 100.0f;
            dir = p->unk_3E * 3.1415927f / 32768.0f;
            p->pos[0] += sway * sinf(dir);
            p->pos[0] += sway * cosf(dir);
            p->timer -= D_800A9528;
            if (p->timer <= 0) {
                p->timer = p->frameTime;
                if (++p->frame >= p->frameCount) {
                    p->frame = 0;
                }
            }
            break;
    }
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", func_80082E50);
#endif

#ifdef NON_MATCHING
/* Register allocation and scheduling differ. */
/* Draws the ambient particles as camera-facing textured quads (render mode XLU, no z-buffer);
 * the field moves with the camera and particles that leave it wrap around. Returns 1. */
s32 Ambient_Draw(Object *obj) {
    f32 rot0[3][3];
    f32 rot[3][3];
    f32 v[3];
    f32 scale[3];
    f32 camDelta[3];
    s16 corners[4][2];
    s32 unused[8];
    RscImage *img;
    u8 *texels;
    s32 width;
    s32 height;
    s32 i;
    s32 j;
    Vtx *vtx;
    s32 lastFrame;
    Unk_80082A7C *p;
    s32 lastType;
    s32 halfW;
    s32 fieldH;
    f32 aheadX;
    f32 aheadZ;
    f32 hw;
    f32 hh;
    s32 sx;
    s32 sy;
    s32 lo;
    s32 x;
    s32 y;
    s32 z;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    f32 baseY;

    lastFrame = -1;
    lastType = -1;
    p = D_8017A880;
    vtx = &((Vtx *)obj->unk_78)[obj->unk_58 * (D_800BDE08 & 1) * 4];
    halfW = obj->unk_60;
    fieldH = obj->unk_64;
    Obj_SetDrawState(obj);
    gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    if (gPauseScreen != 0) {
        camDelta[0] = camDelta[1] = camDelta[2] = 0.0f;
    } else {
        camDelta[0] = -(gCamera->unk_FC[0] - gCamera->unk_160[0]);
        camDelta[1] = -(gCamera->unk_FC[1] - gCamera->unk_160[1]);
        camDelta[2] = -(gCamera->unk_FC[2] - gCamera->unk_160[2]);
    }
    Mtx3_Identity(rot0);
    baseY = 0.0f;
    v[0] = v[1] = v[2] = baseY;
    scale[0] = scale[1] = scale[2] = 1.0f;
    func_8001727C(v, rot0, 0, scale);
    aheadX = sinf(gCamera->unk_8 * 3.1415927f / 32768.0f) * 1000.0f;
    i = 0;
    aheadZ = cosf(gCamera->unk_8 * 3.1415927f / 32768.0f) * 1000.0f;
    for (; i < obj->unk_58; i++) {
        if (p->frame != lastFrame || p->type != lastType) {
            lastFrame = p->frame;
            lastType = p->type;
            img = rsc_get_data(p->frames[p->frame]);
            width = img->width;
            texels = img->texels;
            height = img->height;
            gDPPipeSync(gDisplayListHead++);
            switch (img->depth) {
                case 16:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                        G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
                case 32:
                    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                        height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                        G_TX_NOLOD);
                    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                    break;
            }
        }
        hw = width >> 1;
        hh = height >> 1;
        if (p->rot != 0) {
            v[0] = hw * p->unk_14;
            v[1] = hh * p->unk_18;
            v[2] = 0.0f;
            Mtx3_Identity(rot0);
            Mtx3_RotateZ(rot, rot0, p->rot * 3.1415927f / 32768.0f);
            for (j = 0; j < 4; j++) {
                switch (j) {
                    case 2:
                        v[1] = -v[1];
                        break;
                    case 1:
                    case 3:
                        v[0] = -v[0];
                        break;
                }
                corners[j][0] = v[0] * rot[0][0] + v[1] * rot[0][1];
                corners[j][1] = v[0] * rot[1][0] + v[1] * rot[1][1];
            }
        } else {
            sx = hw * p->unk_14;
            sy = hh * p->unk_18;
            corners[0][0] = sx;
            corners[1][0] = -sx;
            corners[2][0] = -sx;
            corners[3][0] = sx;
            corners[0][1] = sy;
            corners[1][1] = sy;
            corners[2][1] = -sy;
            corners[3][1] = -sy;
        }
        p->pos[0] += camDelta[0] + obj->unk_FC[0];
        p->pos[1] += camDelta[1] + obj->unk_FC[1];
        p->pos[2] += camDelta[2] + obj->unk_FC[2];
        Mtx3_MulVec(v, D_800BDA68, p->pos);
        if (p->pos[0] < -halfW + aheadX) {
            p->pos[0] += 2 * (f32)halfW;
        } else if (halfW + aheadX < p->pos[0]) {
            p->pos[0] -= 2 * (f32)halfW;
        }
        if (p->pos[2] < -halfW + aheadZ) {
            p->pos[2] += 2 * (f32)halfW;
        } else if (halfW + aheadZ < p->pos[2]) {
            p->pos[2] -= 2 * (f32)halfW;
        }
        lo = -fieldH / 2;
        if (p->pos[1] < lo + baseY) {
            p->pos[1] = fieldH + (Rand() & 0x1FF) + baseY;
        } else if (fieldH + 0x200 + baseY < p->pos[1]) {
            p->pos[1] = lo + (Rand() & 0x1FF) + baseY;
        }
        r = p->color[0];
        g = p->color[1];
        b = p->color[2];
        a = p->color[3];
        z = v[2];
        x = v[0];
        y = v[1];
        p++;
        if (!(v[2] < fabsf(v[0])) && !(v[2] < fabsf(v[1])) && !(v[2] < 32.0f)) {
            vtx[0].v.ob[0] = corners[2][0] + x;
            vtx[0].v.ob[1] = corners[2][1] + y;
            vtx[0].v.ob[2] = z;
            vtx[0].v.tc[0] = 0;
            vtx[0].v.tc[1] = 0;
            vtx[0].v.cn[0] = r;
            vtx[0].v.cn[1] = g;
            vtx[0].v.cn[2] = b;
            vtx[0].v.cn[3] = a;
            vtx[1].v.ob[0] = corners[3][0] + x;
            vtx[1].v.ob[1] = corners[3][1] + y;
            vtx[1].v.ob[2] = z;
            vtx[1].v.tc[0] = width << 6;
            vtx[1].v.tc[1] = 0;
            vtx[1].v.cn[0] = r;
            vtx[1].v.cn[1] = g;
            vtx[1].v.cn[2] = b;
            vtx[1].v.cn[3] = a;
            vtx[2].v.ob[0] = corners[0][0] + x;
            vtx[2].v.ob[1] = corners[0][1] + y;
            vtx[2].v.ob[2] = z;
            vtx[2].v.tc[0] = width << 6;
            vtx[2].v.tc[1] = height << 6;
            vtx[2].v.cn[0] = r;
            vtx[2].v.cn[1] = g;
            vtx[2].v.cn[2] = b;
            vtx[2].v.cn[3] = a;
            vtx[3].v.ob[0] = corners[1][0] + x;
            vtx[3].v.ob[1] = corners[1][1] + y;
            vtx[3].v.ob[2] = z;
            vtx[3].v.tc[0] = 0;
            vtx[3].v.tc[1] = height << 6;
            vtx[3].v.cn[0] = r;
            vtx[3].v.cn[1] = g;
            vtx[3].v.cn[2] = b;
            vtx[3].v.cn[3] = a;
            gSPVertex(gDisplayListHead++, vtx, 4, 0);
            gSP1Quadrangle(gDisplayListHead++, 0, 3, 2, 1, 0);
            vtx += 4;
        }
    }
    obj->unk_FC[0] = 0.0f;
    obj->unk_FC[1] = 0.0f;
    obj->unk_FC[2] = 0.0f;
    TexState_Set(-1);
    return 1;
}
#else
INCLUDE_ASM("src/game/tu_7A8B0", Ambient_Draw);
#endif

/* Creates the slot's model object (resource 0x5DA) drawn by func_80013090, with texture
 * resource 0x3A3; type 0x51. */
Object *func_80083B1C(s32 slot) {
    Object *obj;

    func_8001B018(slot, RES(0x5DA, 0x5BB), 0, 0);
    D_8017A854[0] = Resource_Load(RES(0x3A3, 0x385));
    obj = func_80026748(slot);
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x51;
    obj->update = (void (*)(Object *))func_80013090;
    obj->unk_18 = 0xF0;
    obj->unk_48 = 10;
    obj->unk_20 = 10;
    obj->unk_38 = 0xFF;
    obj->unk_5C = 8;
    obj->unk_60 = -3;
    obj->unk_68 = 0x39;
    obj->unk_6C = 0x7B;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    obj->unk_2C = 0;
    obj->unk_30 = 1;
    obj->unk_40 = (u32)D_8017A854;
    obj->unk_44 = 0;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_70 = 0xC6;
    obj->scale[0] = 20.0f;
    obj->scale[1] = 20.0f;
    obj->scale[2] = 20.0f;
    obj->unk_4C.w = D_800BDE08;
    return obj;
}

/* Creates the slot's model object drawn by func_80013090, pre-updated by func_8007B798, with
 * a looping sound emitter (effect 0x15); type 0x4E. */
Object *func_80083C58(s32 slot) {
    s32 unused[4];
    Object *obj;

    obj = func_80026748(slot);
    obj->unk_170 = func_8007B798;
    obj->unk_14 = RenderState_Pack(0, 1, 1, 3, 0, 0, 1, 0);
    obj->type = 0x4E;
    obj->update = (void (*)(Object *))func_80013090;
    obj->unk_18 = 0xFF;
    obj->unk_48 = 10;
    obj->unk_20 = 10;
    obj->unk_3C = 0x78;
    obj->unk_40 = (u32)&D_8017A858;
    obj->vel[0] = 0.0f;
    obj->vel[1] = 0.0f;
    obj->vel[2] = 0.0f;
    obj->unk_8 = 0;
    obj->unk_4 = 0;
    obj->unk_C = 0;
    obj->unk_2C = 0;
    obj->unk_30 = 1;
    obj->unk_38 = 0xFF;
    obj->unk_54 = 0;
    obj->unk_58 = 0;
    obj->unk_5C = 0;
    obj->unk_60 = -8;
    obj->unk_68 = 0xFF;
    obj->unk_6C = 0xFF;
    obj->unk_70 = 0xFF;
    obj->scale[0] = 3.0f;
    obj->scale[1] = 3.0f;
    obj->scale[2] = 3.0f;
    obj->unk_190 = (s32)SoundEmitter_Create(0x15, 0, 0);
    return obj;
}

/* Starts the ambient effect of an area: weather (func_8007BC94) in areas 8 and 9, otherwise
 * ambient particles (Ambient_Create) with the area's particle kinds and grid size. */
void Ambient_InitArea(s32 area) {
    f32 vel[3];

    switch (area) {
        case 9:
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            D_800BD2D4 = 0xFF;
            vel[1] = -300.0f;
            func_8007BC94(1, vel, 0, 0xFF);
            break;
        case 8:
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            D_800BD2D4 = 0;
            vel[1] = -300.0f;
            func_8007BC94(0, vel, 0, 0);
            break;
        case 4:
            Ambient_Create(1, 2, 6);
            break;
        case 1:
        case 0x30:
            Ambient_Create(1, 0x19, 3);
            break;
        case 0x2E:
            Ambient_Create(1, 0xE, 2);
            break;
        case 0:
            Ambient_Create(1, 0x10, 3);
            break;
        case 2:
            Ambient_Create(1, 6, 2);
            break;
        case 6:
            Ambient_Create(1, 0xC, 3);
            break;
        case 0xB:
        case 0xC:
        case 0x3D:
            Ambient_Create(1, 2, 2);
            break;
        case 0x32:
            Ambient_Create(1, 0xA, 4);
            break;
        case 0x3F:
            break;
    }
}
