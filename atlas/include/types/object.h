#ifndef TYPES_OBJECT_H
#define TYPES_OBJECT_H

#include "ultra64.h"
#include "macros.h"

/* Game object: 300 slots of 0x198 bytes in the pool at sObjPool (find_hole, "no more
 * OBJECTS"); also drawn by func_8001751C / func_80017A50. */
typedef struct Object {
    /* 0x000 */ s32 type;          /* 0 = free slot */
    /* 0x004 */ u8 pad_4[0xC];
    /* 0x010 */ s32 unk_10;        /* type at creation */
    /* 0x014 */ u8 pad_14[0x4];
    /* 0x018 */ s32 unk_18;
    /* 0x01C */ u8 pad_1C[0x4];
    /* 0x020 */ s32 unk_20;        /* sound emitter: countdown to the next repeat */
    /* 0x024 */ s32 priority;      /* update pass, 0..15 */
    /* 0x028 */ u8 pad_28[0x4];
    /* 0x02C */ s32 unk_2C;        /* sound emitter: reverb at full volume (0..0x80) */
    /* 0x030 */ s32 unk_30;        /* sound emitter: repeat interval (0 = no repeat) */
    /* 0x034 */ s32 unk_34;        /* sound emitter: effect number */
    /* 0x038 */ s32 unk_38;        /* sound emitter: audible range (0 = everywhere) */
    /* 0x03C */ s32 unk_3C;        /* sound emitter: in range */
    /* 0x040 */ u32 unk_40;        /* sound emitter: libmus handle of the playing effect */
    /* 0x044 */ s32 unk_44;        /* sound emitter: reverb */
    /* 0x048 */ s32 unk_48;        /* sound emitter: frequency offset x10 */
    /* 0x04C */ union {
        s32 w;                     /* sound emitter: pan */
        u16 h[2];                  /* h[1]: compared by Obj_FindTypeRange for types 0x14..0x20 */
    } unk_4C;
    /* 0x050 */ s32 unk_50;        /* sound emitter: volume */
    /* 0x054 */ s32 unk_54;        /* sound emitter: effect to play; -1 = stop */
    /* 0x058 */ u8 pad_58[0x4];
    /* 0x05C */ s32 unk_5C;
    /* 0x060 */ s32 unk_60;        /* sound emitter: random extra repeat delay range */
    /* 0x064 */ u8 pad_64[0x24];
    /* 0x088 */ s32 unk_88;        /* sound emitter: effect bank 0-2 */
    /* 0x08C */ s32 unk_8C;        /* sound emitter: start delay */
    /* 0x090 */ s32 unk_90;        /* sound emitter: active */
    /* 0x094 */ u8 pad_94[0x1C];
    /* 0x0B0 */ s32 unk_B0;
    /* 0x0B4 */ s32 unk_B4;
    /* 0x0B8 */ s32 unk_B8;
    /* 0x0BC */ s32 unk_BC;        /* cleared once unk_CC reaches 3 */
    /* 0x0C0 */ s32 unk_C0;
    /* 0x0C4 */ u8 pad_C4[0x8];
    /* 0x0CC */ s32 unk_CC;        /* frames since creation */
    /* 0x0D0 */ s32 unk_D0;
    /* 0x0D4 */ s32 unk_D4;
    /* 0x0D8 */ s32 unk_D8;
    /* 0x0DC */ s32 unk_DC;        /* countdown, one per frame */
    /* 0x0E0 */ s32 unk_E0;
    /* 0x0E4 */ u8 pad_E4[0x18];
    /* 0x0FC */ f32 unk_FC[3];     /* world position (set at creation; sound distance, shadow) */
    /* 0x108 */ u8 pad_108[0x28];
    /* 0x130 */ f32 unk_130;
    /* 0x134 */ u8 pad_134[0x14];
    /* 0x148 */ f32 pos[3];
    /* 0x154 */ f32 scale[3];      /* 256 = 1.0 */
    /* 0x160 */ u8 pad_160[0xC];
    /* 0x16C */ void (*update)(struct Object *obj);  /* per frame, by priority */
    /* 0x170 */ void (*unk_170)(struct Object *obj); /* per frame, before the updates */
    /* 0x174 */ void (*destroy)(struct Object *obj); /* default Obj_Free frees the slot */
    /* 0x178 */ u8 pad_178[0xC];
    /* 0x184 */ Mtx *mtx;
    /* 0x188 */ u8 pad_188[0x8];
    /* 0x190 */ s32 unk_190;
    /* 0x194 */ s32 unk_194;
} Object;
SIZE_ASSERT(Object, 0x198);

#endif
