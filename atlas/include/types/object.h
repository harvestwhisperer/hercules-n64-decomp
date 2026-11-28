#ifndef TYPES_OBJECT_H
#define TYPES_OBJECT_H

#include "ultra64.h"
#include "macros.h"

/* Game object: 300 slots of 0x198 bytes in the pool at sObjPool (find_hole, "no more
 * OBJECTS"); also drawn by func_8001751C / func_80017A50. */
typedef struct Object {
    /* 0x000 */ s32 type;          /* 0 = free slot */
    /* 0x004 */ s32 unk_4;
    /* 0x008 */ s32 unk_8;         /* heading, 16-bit angle (velocity direction in Obj_SetForwardSpeed) */
    /* 0x00C */ s32 unk_C;
    /* 0x010 */ s32 unk_10;        /* type at creation */
    /* 0x014 */ s32 unk_14;        /* bit flags packed by RenderState_Pack */
    /* 0x018 */ s32 unk_18;
    /* 0x01C */ s32 unk_1C;        /* save-menu picture: resource drawn by func_80027340 */
    /* 0x020 */ s32 unk_20;        /* sound emitter: countdown to the next repeat */
    /* 0x024 */ s32 priority;      /* update pass, 0..15 */
    /* 0x028 */ s32 unk_28;        /* camera: mode 1..4, -1 while a change is pending */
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
    /* 0x058 */ s32 unk_58;
    /* 0x05C */ s32 unk_5C;
    /* 0x060 */ s32 unk_60;        /* sound emitter: random extra repeat delay range */
    /* 0x064 */ s32 unk_64;
    /* 0x068 */ s32 unk_68;
    /* 0x06C */ s32 unk_6C;
    /* 0x070 */ s32 unk_70;
    /* 0x074 */ s32 unk_74;
    /* 0x078 */ s32 unk_78;
    /* 0x07C */ s32 unk_7C;
    /* 0x080 */ s32 unk_80;        /* camera: second object (Object *), set by dialog */
    /* 0x084 */ s32 unk_84;
    /* 0x088 */ s32 unk_88;        /* sound emitter: effect bank 0-2 */
    /* 0x08C */ s32 unk_8C;        /* sound emitter: start delay */
    /* 0x090 */ s32 unk_90;        /* sound emitter: active */
    /* 0x094 */ s32 unk_94;
    /* 0x098 */ s32 unk_98;
    /* 0x09C */ s32 unk_9C;
    /* 0x0A0 */ s32 unk_A0;        /* set while a dialog animates the object */
    /* 0x0A4 */ s32 unk_A4;        /* current animation (ModelActor_SetAnim; -1 after ModelActor_Create) */
    /* 0x0A8 */ s32 unk_A8;        /* animation started last (ModelActor_SetAnim; player: previous animation) */
    /* 0x0AC */ void *unk_AC;
    /* 0x0B0 */ s32 unk_B0;
    /* 0x0B4 */ s32 unk_B4;
    /* 0x0B8 */ s32 unk_B8;
    /* 0x0BC */ s32 unk_BC;        /* cleared once unk_CC reaches 3 */
    /* 0x0C0 */ s32 unk_C0;
    /* 0x0C4 */ s32 unk_C4;
    /* 0x0C8 */ s32 unk_C8;
    /* 0x0CC */ s32 unk_CC;        /* frames since creation */
    /* 0x0D0 */ s32 unk_D0;
    /* 0x0D4 */ s32 unk_D4;
    /* 0x0D8 */ s32 unk_D8;
    /* 0x0DC */ s32 unk_DC;        /* countdown, one per frame */
    /* 0x0E0 */ s32 unk_E0;
    /* 0x0E4 */ s32 unk_E4;        /* camera mode 0: player position x, set by Camera_SetMode */
    /* 0x0E8 */ s32 unk_E8;        /* camera mode 0: player position y */
    /* 0x0EC */ s32 unk_EC;        /* camera mode 0: player position z */
    /* 0x0F0 */ s32 unk_F0;        /* unk_4..unk_C saved with the position (Obj_SavePos) */
    /* 0x0F4 */ s32 unk_F4;
    /* 0x0F8 */ s32 unk_F8;
    /* 0x0FC */ f32 unk_FC[3];     /* world position (set at creation; sound distance, shadow) */
    /* 0x108 */ f32 vel[3];        /* per 100 ticks; added to unk_FC by Obj_ApplyVelocity */
    /* 0x114 */ f32 accel[3];      /* per 100 ticks; added to vel by Obj_ApplyAccel */
    /* 0x120 */ f32 unk_120;       /* player: reach of the collision scan (Serena_ScanContacts) */
    /* 0x124 */ f32 unk_124;
    /* 0x128 */ f32 unk_128;
    /* 0x12C */ f32 unk_12C;
    /* 0x130 */ f32 unk_130;
    /* 0x134 */ f32 unk_134;       /* surface y of the unk_C0 == -1 object found below (Obj_MoveAndLand) */
    /* 0x138 */ f32 unk_138;
    /* 0x13C */ f32 unk_13C[3];    /* normal of the floor stood on (Obj_MoveAndLand) */
    /* 0x148 */ f32 pos[3];
    /* 0x154 */ f32 scale[3];      /* 256 = 1.0 */
    /* 0x160 */ f32 unk_160[3];    /* position before this frame's movement (Obj_MoveAndLand) */
    /* 0x16C */ void (*update)(struct Object *obj);  /* per frame, by priority */
    /* 0x170 */ void (*unk_170)(struct Object *obj); /* per frame, before the updates */
    /* 0x174 */ void (*destroy)(struct Object *obj); /* default Obj_Free frees the slot */
    /* 0x178 */ struct Unk_80042120 *unk_178; /* skeletal animation state (SkaAnim_Create) */
    /* 0x17C */ void *unk_17C;     /* model slot data (ModelSlot_GetDL) */
    /* 0x180 */ u8 pad_180[0x4];
    /* 0x184 */ Mtx *mtx;
    /* 0x188 */ Mtx *unk_188;      /* node matrices [2][node count] from malloc (func_8003F3F4) */
    /* 0x18C */ u8 pad_18C[0x4];
    /* 0x190 */ s32 unk_190;
    /* 0x194 */ s32 unk_194;       /* animation speed, 256 = normal (ModelActor_SetAnim) */
} Object;
SIZE_ASSERT(Object, 0x198);

#endif
