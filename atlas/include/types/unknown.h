#ifndef TYPES_UNKNOWN_H
#define TYPES_UNKNOWN_H

#include "ultra64.h"
#include "macros.h"
#include "types/object.h"

/* Audio thread command (src/game/audio ring of 16, posted by Audio_SendCmd). */
typedef struct Unk_80104440 {
    /* 0x0 */ s32 cmd;
    /* 0x4 */ s32 arg;
} Unk_80104440;
SIZE_ASSERT(Unk_80104440, 0x8);

/* Song in the cartridge (src/game/audio table of 18): cartridge start/end, size filled at init. */
typedef struct Unk_800B4A54 {
    /* 0x0 */ u32 start;
    /* 0x4 */ u32 end;
    /* 0x8 */ s32 size;
} Unk_800B4A54;
SIZE_ASSERT(Unk_800B4A54, 0xC);

/* Model header (docs/resources.md "model", version 0x0103); the loaders turn the offsets into
 * addresses by adding the header's own address. */
typedef struct Unk_8001B5A4 {
    /* 0x00 */ u16 version;
    /* 0x02 */ u16 flags;
    /* 0x04 */ s32 vtxCount;
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s16 nodeCount;
    /* 0x0E */ s16 unk_0E;
    /* 0x10 */ s16 texCount;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ u8 *nodes;     /* 0x28 bytes each */
    /* 0x18 */ u8 *textures;  /* 0x0C bytes each */
    /* 0x1C */ u8 *vertices;  /* Vtx */
    /* 0x20 */ u8 *commands;  /* command stream */
    /* 0x24 */ f32 unk_24;
} Unk_8001B5A4;
SIZE_ASSERT(Unk_8001B5A4, 0x28);

/* Sector (src/game/tu_0A450 table, filled by Sector_Load from a `#` model): a closed polygon. */
typedef struct Unk_800BD6C8 {
    /* 0x00 */ s32 id;         /* sector number (color byte 1 of point 0), 999 until set */
    /* 0x04 */ s32 count;      /* points, the first repeated at the end */
    /* 0x08 */ s32 unk_08;
    /* 0x0C */ s32 unk_0C;     /* color byte 2 of point 0 */
    /* 0x10 */ s32 unk_10;     /* color byte 1 of point 1, -1 for 0 */
    /* 0x14 */ s32 (*points)[2]; /* (x, z) */
} Unk_800BD6C8;
SIZE_ASSERT(Unk_800BD6C8, 0x18);

/* Loaded resource (src/game/resource table, indexed by resource ID). */
typedef struct Unk_800FA8F0 {
    /* 0x0 */ void *data;
    /* 0x4 */ s32 size;
    /* 0x8 */ s32 tag;   /* gAllocTag when loaded */
} Unk_800FA8F0;
SIZE_ASSERT(Unk_800FA8F0, 0xC);

/* Render state applied by RenderState_Apply (built by RenderState_Set from a packed mode word). */
typedef struct RenderState {
    /* 0x00 */ Gfx combine;      /* G_SETCOMBINE command */
    /* 0x08 */ Gfx renderMode;   /* G_SETOTHERMODE_L render mode command */
    /* 0x10 */ u32 geometryMode; /* G_SETGEOMETRYMODE bits */
    /* 0x14 */ u32 cycleType;    /* G_CYC_* */
} RenderState;
SIZE_ASSERT(RenderState, 0x18);
/* 4x4 float matrix as a struct, so it can be copied by assignment (src/game/mtxf). */
typedef struct MtxF {
    /* 0x00 */ f32 m[4][4];
} MtxF;
SIZE_ASSERT(MtxF, 0x40);
/* Event trigger (src/game/tu_66480 table of 25, added by Trigger_Add, tested each frame by
 * Trigger_Update): when it fires it starts its dialog and calls its callback. */
typedef struct Trigger {
    /* 0x00 */ s32 kind;           /* 1..7: how it is tested */
    /* 0x04 */ s32 repeat;         /* nonzero: may fire again */
    /* 0x08 */ s32 done;           /* fired (and not repeating) */
    /* 0x0C */ s32 unk_C;          /* kind 1 fires while set; kinds 6/7 set it when they fire */
    /* 0x10 */ s32 range;          /* fires within this distance of the player */
    /* 0x14 */ s32 unk_14;
    /* 0x18 */ s32 unk_18;
    /* 0x1C */ s32 unk_1C;
    /* 0x20 */ struct Object *obj;
    /* 0x24 */ char dialog[0x14];  /* name for Dialog_LoadByName; empty for none */
    /* 0x38 */ void (*callback)(struct Object *obj);
} Trigger;
SIZE_ASSERT(Trigger, 0x3C);

/* Graphics microcode: text and data (src/game/tu_7A5D0 table, indexed by Gfx_SendTask). */
typedef struct Unk_800B8140 {
    /* 0x0 */ u64 *text;
    /* 0x4 */ u64 *data;
} Unk_800B8140;
SIZE_ASSERT(Unk_800B8140, 0x8);
/* Camera table entry (src/game/camera .data): per-frame function of the object D_800BDB38. */
typedef struct Unk_800B4C40 {
    /* 0x00 */ void (*unk_0)(struct Object *obj);
    /* 0x04 */ u8 pad_4[0x30];
} Unk_800B4C40;
SIZE_ASSERT(Unk_800B4C40, 0x34);
/* Game progress state (src/game/dialog .bss), saved in and restored from a checkpoint. The
 * atlas labels D_801506F4..D_80150858 are its fields. */
typedef struct Unk_801506F0 {
    /* 0x000 */ u8 pad_0[0x68];
    /* 0x068 */ s32 unk_68;     /* D_80150758 */
    /* 0x06C */ s32 unk_6C;
    /* 0x070 */ u8 pad_70[0x1C];
    /* 0x08C */ s32 unk_8C;     /* D_8015077C */
    /* 0x090 */ s32 unk_90;     /* D_80150780 */
    /* 0x094 */ u8 pad_94[0x8];
    /* 0x09C */ s32 unk_9C;     /* D_8015078C: pending mempak command */
    /* 0x0A0 */ s32 unk_A0;     /* D_80150790: result of the last mempak command */
    /* 0x0A4 */ u8 pad_A4[0x8];
    /* 0x0AC */ s32 unk_AC;     /* D_8015079C */
    /* 0x0B0 */ u8 pad_B0[0x4];
    /* 0x0B4 */ s32 unk_B4;     /* D_801507A4: pending story command */
    /* 0x0B8 */ s32 unk_B8;     /* D_801507A8 */
    /* 0x0BC */ s32 unk_BC;     /* D_801507AC */
    /* 0x0C0 */ s32 unk_C0;     /* D_801507B0: area to change to; -1 = none */
    /* 0x0C4 */ u8 pad_C4[0x14];
    /* 0x0D8 */ s32 unk_D8;
    /* 0x0DC */ u8 pad_DC[0x94];
} Unk_801506F0;
SIZE_ASSERT(Unk_801506F0, 0x170);
/* Checkpoint of the game state (array D_80150870, restored by Checkpoint_Restore). */
typedef struct Unk_80150870 {
    /* 0x000 */ s32 unk_0;       /* area, loaded with func_80009F54 */
    /* 0x004 */ s32 unk_4;
    /* 0x008 */ s32 unk_8[3];    /* D_800BD450; player unk_B4 for types 1-2, 3-4, 5 */
    /* 0x014 */ f32 unk_14[3];   /* player position */
    /* 0x020 */ s32 unk_20;
    /* 0x024 */ s32 unk_24;
    /* 0x028 */ s32 unk_28;
    /* 0x02C */ u8 pad_2C[0x8];
    /* 0x034 */ s32 unk_34[91];  /* first word of each D_800B6028 entry */
    /* 0x1A0 */ Unk_801506F0 unk_1A0;
    /* 0x310 */ Object unk_310;  /* copy of D_800BDB38 */
    /* 0x4A8 */ s32 unk_4A8;
    /* 0x4AC */ f32 unk_4AC[3];
    /* 0x4B8 */ s32 unk_4B8;
    /* 0x4BC */ s32 unk_4BC;
    /* 0x4C0 */ s32 unk_4C0;
    /* 0x4C4 */ s32 unk_4C4;
    /* 0x4C8 */ s32 unk_4C8;
    /* 0x4CC */ s32 unk_4CC;
    /* 0x4D0 */ s32 unk_4D0;
    /* 0x4D4 */ s32 unk_4D4;
    /* 0x4D8 */ s32 unk_4D8;
    /* 0x4DC */ u8 pad_4DC[0x44];
} Unk_80150870;
SIZE_ASSERT(Unk_80150870, 0x520);
/* Per-frame camera matrices (src/game/main .bss), each double-buffered by gFramebufferIndex. */
typedef struct Unk_800F1A98 {
    /* 0x000 */ Mtx persp[2];      /* guPerspective */
    /* 0x080 */ Mtx view[2];       /* guLookAtHilite */
    /* 0x100 */ u8 pad_100[0xC0];
    /* 0x1C0 */ LookAt lookAt[2];
    /* 0x200 */ Hilite hilite[2];
    /* 0x220 */ LookAt reflLookAt[2]; /* guLookAtReflect */
    /* 0x260 */ Mtx reflMtx[2];
} Unk_800F1A98;
SIZE_ASSERT(Unk_800F1A98, 0x2E0);

#endif
