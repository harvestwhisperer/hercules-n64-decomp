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

/* Rumble motor command (src/game/cont, posted by Rumble_MotorOn / Rumble_MotorOff). */
typedef struct Unk_801038F0 {
    /* 0x0 */ s16 start;    /* 1 = start, 0 = stop */
    /* 0x4 */ s32 port;
} Unk_801038F0;
SIZE_ASSERT(Unk_801038F0, 0x8);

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
    /* 0x14 */ f32 x;              /* position kinds 2 (x, z) and 3 (x, y, z) are tested against */
    /* 0x18 */ f32 y;
    /* 0x1C */ f32 z;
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
    /* 0x04 */ s32 unk_4;      /* >= 0: the camera follows the player object (type 13) */
    /* 0x08 */ s32 unk_8;      /* copied to the camera's unk_30 */
    /* 0x0C */ s32 unk_C;      /* copied to the camera's unk_34 */
    /* 0x10 */ s32 unk_10;     /* copied to the camera's unk_38 */
    /* 0x14 */ s32 unk_14[4];  /* distances, copied to D_80145FC0..D_80145FCC */
    /* 0x24 */ s32 unk_24;     /* copied to the camera's unk_40 (16-bit angle) */
    /* 0x28 */ s32 unk_28;     /* copied to the camera's unk_44 (16-bit angle) */
    /* 0x2C */ s32 unk_2C;     /* copied to the camera's unk_48 */
    /* 0x30 */ s32 unk_30;     /* copied to the camera's unk_60 */
} Unk_800B4C40;
SIZE_ASSERT(Unk_800B4C40, 0x34);
/* Camera preset (src/game/camera .data, 10 entries), applied to the camera table by ModifyCamera. */
typedef struct Unk_800B507C {
    /* 0x00 */ s16 unk_0[4];   /* distances (camera table unk_14) */
    /* 0x08 */ s16 unk_8;      /* camera table unk_24 */
    /* 0x0A */ s16 unk_A;      /* camera table unk_28 */
    /* 0x0C */ s16 unk_C;      /* camera table entry 2's unk_2C */
    /* 0x0E */ s16 unk_E;      /* camera table unk_30 */
    /* 0x10 */ s16 unk_10;     /* D_800B505C */
    /* 0x12 */ s16 unk_12;     /* D_800B5060 */
} Unk_800B507C;
SIZE_ASSERT(Unk_800B507C, 0x14);
/* Game progress state (src/game/dialog .bss), saved in and restored from a checkpoint. The
 * atlas labels D_801506F4..D_80150858 are its fields. */
typedef struct Unk_801506F0 {
    /* 0x000 */ s32 unk_0;      /* Chiron's path (1, 2), 0 = stand, < 0 = wander */
    /* 0x004 */ s32 unk_4;      /* D_801506F4: advanced when Chiron ends a path */
    /* 0x008 */ s32 unk_8;      /* D_801506F8: 1 while the timer of trigger D_80151818 runs */
    /* 0x00C */ s32 unk_C[20];  /* cleared on entering an area (func_8000F264) */
    /* 0x05C */ s32 unk_5C;     /* D_8015074C: the cat stays put when set */
    /* 0x060 */ s32 unk_60;     /* D_80150750: cleared when the player reaches the cat */
    /* 0x064 */ u8 pad_64[0x4];
    /* 0x068 */ s32 unk_68;     /* D_80150758 */
    /* 0x06C */ s32 unk_6C;
    /* 0x070 */ s32 unk_70;     /* D_80150760: -1 on entering an area */
    /* 0x074 */ s32 unk_74;     /* D_80150764: chest (unk_48) to play animation 7 */
    /* 0x078 */ s32 unk_78;     /* D_80150768: chest (unk_48) to play animation 8 */
    /* 0x07C */ s32 unk_7C;     /* D_8015076C: 0 on entering an area; carried objects dropped while unk_4 is 1 or 2 (area 0) */
    /* 0x080 */ u8 pad_80[0x4];
    /* 0x084 */ s32 unk_84;     /* D_80150774 */
    /* 0x088 */ s32 unk_88;     /* D_80150778 */
    /* 0x08C */ s32 unk_8C;     /* D_8015077C */
    /* 0x090 */ s32 unk_90;     /* D_80150780 */
    /* 0x094 */ s32 unk_94;     /* D_80150784 */
    /* 0x098 */ s32 unk_98;     /* D_80150788: pillars raised in the Mnemosyne fight */
    /* 0x09C */ s32 unk_9C;     /* D_8015078C: pending mempak command */
    /* 0x0A0 */ s32 unk_A0;     /* D_80150790: result of the last mempak command */
    /* 0x0A4 */ u8 pad_A4[0x8];
    /* 0x0AC */ s32 unk_AC;     /* D_8015079C */
    /* 0x0B0 */ s32 unk_B0;     /* D_801507A0: story picture number */
    /* 0x0B4 */ s32 unk_B4;     /* D_801507A4: pending story command */
    /* 0x0B8 */ s32 unk_B8;     /* D_801507A8 */
    /* 0x0BC */ s32 unk_BC;     /* D_801507AC */
    /* 0x0C0 */ s32 unk_C0;     /* D_801507B0: area to change to; -1 = none */
    /* 0x0C4 */ u8 pad_C4[0x4];
    /* 0x0C8 */ s32 unk_C8;     /* D_801507B8: current item (%CURRINV in dialog text) */
    /* 0x0CC */ s32 unk_CC;     /* D_801507BC: the mayor's glow fades at 1 (absent when set at creation) */
    /* 0x0D0 */ s32 unk_D0;     /* D_801507C0: Chiron starts at (-2826, 67, 3098) */
    /* 0x0D4 */ s32 unk_D4;     /* D_801507C4 */
    /* 0x0D8 */ s32 unk_D8;     /* D_801507C8 */
    /* 0x0DC */ s32 unk_DC;     /* D_801507CC */
    /* 0x0E0 */ u8 pad_E0[0x90];
} Unk_801506F0;
SIZE_ASSERT(Unk_801506F0, 0x170);
/* Save-file slot (gSaveFile[3], the file written to the Controller Pak by Save_WriteSlot and
 * restored by Checkpoint_Restore): a 16-byte header, then the game state. */
typedef struct Unk_80150860 {
    /* 0x000 */ char magic[0x10];  /* "hercdatafile44" */
    /* 0x010 */ s32 unk_10;        /* area; <= 0: empty slot */
    /* 0x014 */ s32 unk_14;        /* player type (D_800BD2D0->unk_10) */
    /* 0x018 */ s32 unk_18[3];     /* D_800BD450 */
    /* 0x024 */ f32 unk_24[3];     /* player position */
    /* 0x030 */ s32 unk_30;        /* player unk_4 */
    /* 0x034 */ s32 unk_34;        /* player unk_8 */
    /* 0x038 */ s32 unk_38;        /* player unk_C */
    /* 0x03C */ s32 unk_3C;        /* 13 in an empty slot */
    /* 0x040 */ s32 unk_40;        /* 7 in an empty slot */
    /* 0x044 */ s32 unk_44[91];    /* word 0 of each gItems entry */
    /* 0x1B0 */ Unk_801506F0 unk_1B0; /* gDialogVars */
    /* 0x320 */ Object unk_320;    /* D_800BDB38 */
    /* 0x4B8 */ s32 unk_4B8;       /* D_800C8194 */
    /* 0x4BC */ f32 unk_4BC[3];    /* D_800BDDB8 */
    /* 0x4C8 */ s32 unk_4C8;       /* D_800BDA14 */
    /* 0x4CC */ s32 unk_4CC;       /* D_800BD2E0 */
    /* 0x4D0 */ s32 unk_4D0;       /* D_800C7EB4 */
    /* 0x4D4 */ s32 unk_4D4;       /* D_800BDDCC */
    /* 0x4D8 */ s32 unk_4D8;       /* D_800BDDD4 */
    /* 0x4DC */ s32 unk_4DC;       /* D_800BDDD8 */
    /* 0x4E0 */ s32 unk_4E0;       /* D_800BDDDC */
    /* 0x4E4 */ s32 unk_4E4;       /* D_800BDA8C */
    /* 0x4E8 */ s32 unk_4E8;       /* D_800BDCD8 */
    /* 0x4EC */ s32 unk_4EC;       /* gLanguage (language) */
    /* 0x4F0 */ u8 pad_4F0[0x30];
} Unk_80150860;
SIZE_ASSERT(Unk_80150860, 0x520);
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

/* Float 3-vector as a struct, so it can be copied by assignment (src/game/geometry hit records). */
typedef struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f;
SIZE_ASSERT(Vec3f, 0xC);

/* Axis-aligned box (src/game/collision Box_Translate, Box_Union). */
typedef struct Unk_8002D4EC {
    /* 0x00 */ Vec3f min;
    /* 0x0C */ Vec3f max;
} Unk_8002D4EC;
SIZE_ASSERT(Unk_8002D4EC, 0x18);

/* Walking path (src/game/npc gChironPaths[2], Chiron's paths, set by Chiron_Create). */
typedef struct Unk_801465C0 {
    /* 0x00 */ s32 count;
    /* 0x04 */ Vec3f pts[9];
} Unk_801465C0;
SIZE_ASSERT(Unk_801465C0, 0x70);

/* Collision triangle (src/game/geometry, built by Geom_InitTri; D_800F6F00 buffers). */
typedef struct Unk_800F6F00 {
    /* 0x0 */ u16 v[3];  /* vertex indices, lowest vertex (y) first */
    /* 0x6 */ u16 flags; /* 1 = floor, 4 = wall, 0x8000 = hit (Geom_IntersectSegment flag 2) */
} Unk_800F6F00;
SIZE_ASSERT(Unk_800F6F00, 0x8);

/* Candidate triangle (src/game/geometry gGeomSubset, filled by Geom_GatherSubset). */
typedef struct Unk_801466B0 {
    /* 0x0 */ Object *obj;
    /* 0x4 */ u16 tri;  /* index into D_800F6F00[obj->unk_10] */
    /* 0x6 */ u8 pad_6[0x2];
} Unk_801466B0;
SIZE_ASSERT(Unk_801466B0, 0x8);

/* Segment-triangle intersection (src/game/geometry gGeomHits, filled by Geom_IntersectSegment). */
typedef struct Unk_8014E3B0 {
    /* 0x00 */ s32 valid;
    /* 0x04 */ f32 unk_04;     /* segment start y less the hit's object-space y */
    /* 0x08 */ Vec3f normal;   /* unit triangle normal, object space */
    /* 0x14 */ f32 t;          /* hit position along the segment, 0..1 */
    /* 0x18 */ Vec3f pos;      /* hit point, world space */
    /* 0x24 */ Vec3f localPos; /* hit point, object space */
    /* 0x30 */ Object *obj;
    /* 0x34 */ Unk_800F6F00 *tri;
} Unk_8014E3B0;
SIZE_ASSERT(Unk_8014E3B0, 0x38);

/* Dialog name prefix (src/game/dialog table gDialogPrefixes, ended by "POOPY"): names starting with
 * `prefix` are in dialog resource `rscBase` + language. */
typedef struct DialogPrefix {
    /* 0x0 */ s32 rscBase;
    /* 0x4 */ char prefix[8];
} DialogPrefix;
SIZE_ASSERT(DialogPrefix, 0xC);

/* Dialog variable or item change: value = value * mul + add. */
typedef struct DialogOp {
    /* 0x0 */ s16 idx;  /* word of gDialogVars, or item (row of gItems; 2 = player unk_B4) */
    /* 0x2 */ s16 mul;  /* marked once applied: variables -5000 (restored by Dialog_Rearm), items 99 */
    /* 0x4 */ s16 add;
} DialogOp;
SIZE_ASSERT(DialogOp, 0x6);

/* Dialog condition ("dialogif"): when `left op right` holds, go to dialog `next`. */
typedef struct DialogCond {
    /* 0x0 */ s16 idx;   /* left: word of gDialogVars (kind 0) or item count (kind 1) */
    /* 0x2 */ s16 kind;
    /* 0x4 */ s16 op;    /* 0-9: == < <= > >= & && | || != */
    /* 0x6 */ s16 value; /* right, when ref is -1 */
    /* 0x8 */ s16 ref;   /* right: -1 = value; bit 0x4000 = variable, else item */
    /* 0xA */ s16 next;
} DialogCond;
SIZE_ASSERT(DialogCond, 0xC);

/* Dialog animation of an object of D_800BCA38. */
typedef struct DialogAnim {
    /* 0x0 */ s16 obj;
    /* 0x2 */ s16 anim;
    /* 0x4 */ s16 speed;  /* negated when done; Dialog_Rearm restores it */
    /* 0x6 */ s16 loops;  /* 99: play to the end once */
    /* 0x8 */ s16 count;  /* loops left */
} DialogAnim;
SIZE_ASSERT(DialogAnim, 0xA);

/* Dialog camera: points the camera at an object of D_80145F70. */
typedef struct DialogCam {
    /* 0x0 */ s16 obj;
    /* 0x2 */ s16 obj2;   /* camera unk_80, if 0..18 */
    /* 0x4 */ s16 mode;   /* Camera_SetMode mode; negated once applied */
} DialogCam;
SIZE_ASSERT(DialogCam, 0x6);

/* Dialog choice ("Too many choices"): its changes and conditions apply when it is picked. */
typedef struct DialogChoice {
    /* 0x00 */ char *text;
    /* 0x04 */ s16 numVarOps;
    /* 0x08 */ DialogOp *varOps;
    /* 0x0C */ s16 numItemOps;
    /* 0x10 */ DialogOp *itemOps;
    /* 0x14 */ s16 numConds;
    /* 0x18 */ DialogCond *conds;
    /* 0x1C */ s16 next;
} DialogChoice;
SIZE_ASSERT(DialogChoice, 0x20);

/* Dialog: pages of text shown in a box with a face, or a question with choices. */
typedef struct Dialog {
    /* 0x00 */ char *name;       /* Dialog_LoadByName key */
    /* 0x04 */ s16 unk_4;
    /* 0x06 */ s16 face;         /* gDialogFaceIds index; 28 = the player's face */
    /* 0x08 */ s16 faceRight;    /* > 0: face on the right */
    /* 0x0A */ s16 next;         /* -1 = none */
    /* 0x0C */ s16 sfx;          /* > 0: played once (then negated) */
    /* 0x0E */ s16 sfxBank;
    /* 0x10 */ s16 numVarOps;
    /* 0x14 */ DialogOp *varOps;
    /* 0x18 */ s16 numItemOps;
    /* 0x1C */ DialogOp *itemOps;
    /* 0x20 */ s16 numConds;
    /* 0x24 */ DialogCond *conds;
    /* 0x28 */ s16 numAnims;
    /* 0x2C */ DialogAnim *anims;
    /* 0x30 */ s16 numCams;
    /* 0x34 */ DialogCam *cams;
    /* 0x38 */ s16 numPages;
    /* 0x3A */ s16 page;
    /* 0x3C */ char **pages;
    /* 0x40 */ s16 numChoices;
    /* 0x42 */ s16 choice;
    /* 0x44 */ char *question;
    /* 0x48 */ DialogChoice *choices;
} Dialog;
SIZE_ASSERT(Dialog, 0x4C);

/* Dialog resource: offsets from its start, made addresses by Dialog_Relocate. */
typedef struct DialogFile {
    /* 0x0 */ s16 count;
    /* 0x4 */ Dialog *dialogs;
} DialogFile;
SIZE_ASSERT(DialogFile, 0x8);

/* Line of laid-out dialog text (src/game/dialog gDialogLines[10]). */
typedef struct DialogLine {
    /* 0x00 */ char text[0x50];
    /* 0x50 */ s16 x;
} DialogLine;
SIZE_ASSERT(DialogLine, 0x52);

/* Debug menu: title and up to 20 entries (src/game/pause: gPauseMenu "PAUSED", the level selects
 * gLevelSelect1, gLevelSelect2, gLevelSelect3), drawn by PauseMenu_Draw. */
typedef struct Unk_800B7810 {
    /* 0x000 */ s32 count;
    /* 0x004 */ char title[0x14];
    /* 0x018 */ struct {
        /* 0x00 */ char name[0x14];
        /* 0x14 */ s32 arg;                          /* level selects: area */
        /* 0x18 */ void (*func)(struct Object *obj); /* run on A */
    } items[20];
} Unk_800B7810;
SIZE_ASSERT(Unk_800B7810, 0x248);

/* Model node (docs/resources.md "model", node table at Unk_8001B5A4.nodes): bind pose and
 * children, read by the SKA player (src/game/ska). */
typedef struct Unk_800449F8 {
    /* 0x00 */ u8 *name;
    /* 0x04 */ s16 unk_04;
    /* 0x06 */ s16 childCount;
    /* 0x08 */ s16 *children;  /* node indices */
    /* 0x0C */ u8 pad_0C[0x4];
    /* 0x10 */ f32 trans[3];
    /* 0x1C */ f32 rot[3];     /* radians */
} Unk_800449F8;
SIZE_ASSERT(Unk_800449F8, 0x28);

/* SKA node pose (src/game/ska): scale, rotation (radians), translation. */
typedef struct Unk_8004263C {
    /* 0x00 */ f32 scale[3];
    /* 0x0C */ f32 rot[3];
    /* 0x18 */ f32 trans[3];
} Unk_8004263C;
SIZE_ASSERT(Unk_8004263C, 0x24);

/* SKA node key values in stream units (src/game/ska): scale, rotation (2pi / (1 << rotShift)),
 * translation (model units). */
typedef struct Unk_80042D90 {
    /* 0x00 */ s32 scale[3];
    /* 0x0C */ s32 rot[3];
    /* 0x18 */ s32 trans[3];
} Unk_80042D90;
SIZE_ASSERT(Unk_80042D90, 0x24);

/* `ska` resource header (docs/resources.md), followed by the bit stream: a 6-bit channel code
 * per node, then the keys. */
typedef struct Unk_80042438 {
    /* 0x0 */ u16 version;   /* 0x0100 */
    /* 0x2 */ u16 keyCount;
    /* 0x4 */ u16 nodeCount;
    /* 0x6 */ u8 shifts;     /* low nibble: frames per key - 1; high nibble: rotation shift - 1 */
    /* 0x7 */ u8 flags;      /* bit 0: scale keys, and scaleRange follows */
    /* 0x8 */ f32 scaleRange[2];
} Unk_80042438;
SIZE_ASSERT(Unk_80042438, 0x10);

/* SKA node channel flags, from the 6-bit code per node at the start of the stream (ska_load). */
typedef struct Unk_80042F40 {
    /* 0x0 */ s32 hasScale; /* code bit 5 */
    /* 0x4 */ s32 hasTrans; /* code bit 4 */
    /* 0x8 */ s32 rotBits;  /* code bits 0-3, 15 meaning 17: largest rotation delta width */
} Unk_80042F40;
SIZE_ASSERT(Unk_80042F40, 0xC);

/* SKA animation player (src/game/ska; Object.unk_178, 0x60 bytes from malloc): the decoder
 * state of one `ska` resource on one model, and the node pose it produces. The per-node arrays
 * share one malloc block of 0xE4 bytes per node. */
typedef struct Unk_80042120 {
    /* 0x00 */ Unk_80042438 *data; /* `ska` resource */
    /* 0x04 */ f32 *scaleRange;   /* scale = [0] + value * [1]: header +08, else sSkaDefaultScaleRange */
    /* 0x08 */ s32 keyStep;       /* frames per key (header +06 low nibble + 1) */
    /* 0x0C */ s32 rotShift;      /* rotation unit 2pi / (1 << rotShift) (header +06 high nibble + 1) */
    /* 0x10 */ Unk_8001B5A4 *model;
    /* 0x14 */ f32 transScale;    /* 1 / model->unk_24 */
    /* 0x18 */ s32 nodeCount;
    /* 0x1C */ f32 time;          /* frame of the current pose */
    /* 0x20 */ Unk_8004263C *pose;
    /* 0x24 */ f32 blend;         /* frames left blending from blendFrom */
    /* 0x28 */ f32 blendStep;     /* 1 / initial blend frames */
    /* 0x2C */ Unk_8004263C *blendFrom;
    /* 0x30 */ u8 *bits;          /* key stream read position */
    /* 0x34 */ s32 bitPos;
    /* 0x38 */ u8 *bitsStart;     /* first key */
    /* 0x3C */ s32 bitPosStart;
    /* 0x40 */ s32 key;           /* next key to decode */
    /* 0x44 */ Unk_80042F40 *chans;
    /* 0x48 */ Unk_80042D90 *value;
    /* 0x4C */ Unk_80042D90 *delta;
    /* 0x50 */ Unk_8004263C *keyPose[2]; /* decoded keys keyIndex[0], keyIndex[1] */
    /* 0x58 */ s32 keyIndex[2];   /* -1: none */
} Unk_80042120;
SIZE_ASSERT(Unk_80042120, 0x60);

/* Font descriptor (src/game/draw2d gFont0 16x12, gFontDigits 8x10 digits): I8 glyph cells of
 * width x height, the first row of each cell marks the glyph's width (see Font_MeasureGlyphs). */
typedef struct Unk_800B4390 {
    /* 0x0 */ s16 width;
    /* 0x2 */ s16 height;
    /* 0x4 */ s16 unk_4;
    /* 0x8 */ u8 *glyphs;
    /* 0xC */ void (*putChar)(u8 c);
} Unk_800B4390;
SIZE_ASSERT(Unk_800B4390, 0x10);

/* Model texture (Unk_8001B5A4.textures): `data` is an offset in the model, or 0 and `bankIndex`
 * selects an entry of the level texture bank (TexBank_Get). The data starts with the texture
 * bank entry header: u8 format, u8 flags, u8 log2 width, u8 log2 height, u8 TLUT colors - 1. */
typedef struct Unk_80040184 {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 *data;
    /* 0x08 */ s16 bankIndex;
    /* 0x0A */ u8 pad_0A[0x2];
} Unk_80040184;
SIZE_ASSERT(Unk_80040184, 0xC);

/* Aim target of the first-person view (gAimTarget, chosen by Player_FindAimTarget in src/game/serena). */
typedef struct Unk_800BDD28 {
    /* 0x00 */ Object *obj;
    /* 0x04 */ s32 dist;   /* Obj_Distance distance to the viewer */
    /* 0x08 */ s32 box;    /* aim box of the object hit: 0 head, 1 body */
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 x0;     /* screen rectangle of the box */
    /* 0x12 */ s16 y0;
    /* 0x14 */ s16 x1;
    /* 0x16 */ s16 y1;
} Unk_800BDD28;
SIZE_ASSERT(Unk_800BDD28, 0x18);

/* Lock-on candidate (gLockOnList[10]). */
typedef struct Unk_80146078 {
    /* 0x0 */ Object *obj;
    /* 0x4 */ s16 dist;
} Unk_80146078;
SIZE_ASSERT(Unk_80146078, 0x8);

/* Level table entry (gLevelTable[64]): MOJO and texture bank resources of an area, and its name. */
typedef struct Unk_800B549C {
    /* 0x00 */ s32 mojoId;
    /* 0x04 */ s32 texBankId;
    /* 0x08 */ char name[12];
} Unk_800B549C;
SIZE_ASSERT(Unk_800B549C, 0x14);
/* Particle of a particle generator (pgen object, type 0x56): ParticleGen_Update allocates obj->unk_2C
 * of them at obj->unk_74; the per-type updaters spawn and move them, ParticleGen_Draw draws each as a
 * textured quad (4 Vtx, double-buffered at obj->unk_78). */
typedef struct Unk_8007E55C {
    /* 0x00 */ s32 active;
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 angle;     /* roll of the quad, 16-bit angle; 0 = axis-aligned */
    /* 0x14 */ f32 scaleX;    /* times half the texture width */
    /* 0x18 */ f32 scaleY;    /* times half the texture height */
    /* 0x1C */ f32 accel[3];  /* per 100 ticks, added to vel */
    /* 0x28 */ f32 vel[3];    /* per 100 ticks, added to pos */
    /* 0x34 */ u8 color[4];   /* RGBA */
    /* 0x38 */ s32 birth;     /* frame counter (D_800BDE08) at spawn */
    /* 0x3C */ s16 tex;       /* index into the generator's textures (obj->unk_80, unk_84) */
    /* 0x3E */ s16 unk_3E;    /* per type: roll speed, bounce speed, or growth per frame */
    /* 0x40 */ s16 unk_40;    /* roll speed of a type 7/8 burst sprite */
    /* 0x42 */ s16 unk_42;    /* type 1: angle around the generator */
} Unk_8007E55C;
SIZE_ASSERT(Unk_8007E55C, 0x44);

/* Ambient particle (src/game/tu_7A8B0 Ambient_Create: arrays of 0x44 bytes, one per grid cell;
 * moved by its update (func_80082A7C / func_80082C58 / func_80082E50), drawn by Ambient_Draw). */
typedef struct Unk_80082A7C {
    /* 0x00 */ s16 type;        /* 1, 2, 4, 8 or 0x10 (D_800B8164) */
    /* 0x02 */ s16 state;       /* 0 = set up by the update on its first call, 1 = moving */
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 rot;         /* 16-bit angle of the sprite */
    /* 0x14 */ f32 unk_14;      /* sprite width scale */
    /* 0x18 */ f32 unk_18;      /* sprite height scale */
    /* 0x1C */ f32 vel[3];      /* per 100 ticks */
    /* 0x28 */ u8 color[4];
    /* 0x2C */ void (*update)(struct Unk_80082A7C *p);
    /* 0x30 */ s32 *frames;     /* texture resources of the animation */
    /* 0x34 */ s16 frameCount;
    /* 0x36 */ s16 frame;
    /* 0x38 */ s16 timer;       /* ticks left on the current frame */
    /* 0x3A */ s16 frameTime;
    /* 0x3C */ s16 unk_3C;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ s16 unk_40;
    /* 0x42 */ s16 unk_42;
} Unk_80082A7C;
SIZE_ASSERT(Unk_80082A7C, 0x44);

#endif
