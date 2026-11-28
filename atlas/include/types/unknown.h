#ifndef TYPES_UNKNOWN_H
#define TYPES_UNKNOWN_H

#include "ultra64.h"
#include "macros.h"
#include "types/object.h"

/* Audio thread command (src/game/audio ring of 16, posted by Audio_SendCmd). */
typedef struct ThreadCmd {
    /* 0x0 */ s32 cmd;
    /* 0x4 */ s32 arg;
} ThreadCmd;
SIZE_ASSERT(ThreadCmd, 0x8);

/* Rumble motor command (src/game/cont, posted by Rumble_MotorOn / Rumble_MotorOff). */
typedef struct MotorCmd {
    /* 0x0 */ s16 start;    /* 1 = start, 0 = stop */
    /* 0x4 */ s32 port;
} MotorCmd;
SIZE_ASSERT(MotorCmd, 0x8);

/* Song in the cartridge (src/game/audio table of 18): cartridge start/end, size filled at init. */
typedef struct SongEntry {
    /* 0x0 */ u32 start;
    /* 0x4 */ u32 end;
    /* 0x8 */ s32 size;
} SongEntry;
SIZE_ASSERT(SongEntry, 0xC);

/* Model node (docs/resources.md "model", node table at ModelHeader.nodes): bind pose and
 * children, read by the SKA player (src/game/ska). */
typedef struct ModelNode {
    /* 0x00 */ u8 *name;
    /* 0x04 */ s16 parent;     /* parent node index, -1 for the root (model data) */
    /* 0x06 */ s16 childCount;
    /* 0x08 */ s16 *children;  /* node indices */
    /* 0x0C */ u8 pad_0C[0x4];
    /* 0x10 */ f32 trans[3];
    /* 0x1C */ f32 rot[3];     /* radians */
} ModelNode;
SIZE_ASSERT(ModelNode, 0x28);

/* Model texture (ModelHeader.textures): `data` is an offset in the model, or 0 and `bankIndex`
 * selects an entry of the level texture bank (TexBank_Get). The data starts with the texture
 * bank entry header: u8 format, u8 flags, u8 log2 width, u8 log2 height, u8 TLUT colors - 1. */
typedef struct ModelTexture {
    /* 0x00 */ char *name;
    /* 0x04 */ u8 *data;
    /* 0x08 */ s16 bankIndex;
    /* 0x0A */ u8 pad_0A[0x2];
} ModelTexture;
SIZE_ASSERT(ModelTexture, 0xC);

/* Model header (docs/resources.md "model", version 0x0103); the loaders turn the offsets into
 * addresses by adding the header's own address. */
typedef struct ModelHeader {
    /* 0x00 */ u16 version;
    /* 0x02 */ u16 flags;
    /* 0x04 */ s32 vtxCount;
    /* 0x08 */ s32 dlCount;    /* display-list count ("#dls=%d" debug print) */
    /* 0x0C */ s16 nodeCount;
    /* 0x0E */ s16 rootNode;    /* root node (Model_BuildNodeMatrices with node -1) */
    /* 0x10 */ s16 texCount;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ ModelNode *nodes;
    /* 0x18 */ ModelTexture *textures;
    /* 0x1C */ Vtx *vertices;
    /* 0x20 */ u8 *commands;  /* command stream */
    /* 0x24 */ f32 scale;    /* model scale: node translations and the skeleton are scaled by it */
} ModelHeader;
SIZE_ASSERT(ModelHeader, 0x28);

/* Sector (src/game/game table, filled by Sector_Load from a `#` model): a closed polygon. */
typedef struct Sector {
    /* 0x00 */ s32 id;         /* sector number (color byte 1 of point 0), 999 until set */
    /* 0x04 */ s32 count;      /* points, the first repeated at the end */
    /* 0x08 */ s32 kind;     /* kind (MOJO name prefix): 0 '#', 1 '@' camera, 2 '(' not for the player, 3 ''' weather, 4 ignored */
    /* 0x0C */ s32 weather;     /* color byte 2 of point 0; kind 3: weather intensity (gSectorWeather) */
    /* 0x10 */ s32 cameraPreset;     /* color byte 1 of point 1, -1 for 0: camera preset (ModifyCamera) */
    /* 0x14 */ s32 (*points)[2]; /* (x, z) */
} Sector;
SIZE_ASSERT(Sector, 0x18);

/* Loaded resource (src/game/resource table, indexed by resource ID). */
typedef struct ResourceSlot {
    /* 0x0 */ void *data;
    /* 0x4 */ s32 size;
    /* 0x8 */ s32 tag;   /* gAllocTag when loaded */
} ResourceSlot;
SIZE_ASSERT(ResourceSlot, 0xC);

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
/* Event trigger (src/game/trigger table of 25, added by Trigger_Add, tested each frame by
 * Trigger_Update): when it fires it starts its dialog and calls its callback. */
typedef struct Trigger {
    /* 0x00 */ s32 kind;           /* 1..7: how it is tested */
    /* 0x04 */ s32 repeat;         /* nonzero: may fire again */
    /* 0x08 */ s32 done;           /* fired (and not repeating) */
    /* 0x0C */ s32 activated;          /* kind 1 fires while set; kinds 6/7 set it when they fire */
    /* 0x10 */ s32 range;          /* fires within this distance of the player */
    /* 0x14 */ f32 x;              /* position kinds 2 (x, z) and 3 (x, y, z) are tested against */
    /* 0x18 */ f32 y;
    /* 0x1C */ f32 z;
    /* 0x20 */ struct Object *obj;
    /* 0x24 */ char dialog[0x14];  /* name for Dialog_LoadByName; empty for none */
    /* 0x38 */ void (*callback)(struct Object *obj);
} Trigger;
SIZE_ASSERT(Trigger, 0x3C);

/* Graphics microcode: text and data (src/game/gfxtask table, indexed by Gfx_SendTask). */
typedef struct GfxUcode {
    /* 0x0 */ u64 *text;
    /* 0x4 */ u64 *data;
} GfxUcode;
SIZE_ASSERT(GfxUcode, 0x8);
/* Camera table entry (src/game/camera .data): per-frame function of the object gSavedCamera. */
typedef struct CameraMode {
    /* 0x00 */ void (*update)(struct Object *obj);
    /* 0x04 */ s32 targetType;      /* >= 0: the camera follows the player object (type 13) */
    /* 0x08 */ s32 aimX;      /* copied to the camera's unk_30 */
    /* 0x0C */ s32 aimY;      /* copied to the camera's unk_34 */
    /* 0x10 */ s32 aimZ;     /* copied to the camera's unk_38 */
    /* 0x14 */ s32 dist[4];  /* distances, copied to D_80145FC0..D_80145FCC */
    /* 0x24 */ s32 pitch;     /* copied to the camera's unk_40 (16-bit angle) */
    /* 0x28 */ s32 yaw;     /* copied to the camera's unk_44 (16-bit angle) */
    /* 0x2C */ s32 turnRate;     /* copied to the camera's unk_48 */
    /* 0x30 */ s32 turnAngle;     /* copied to the camera's unk_60 */
} CameraMode;
SIZE_ASSERT(CameraMode, 0x34);
/* Camera preset (src/game/camera .data, 10 entries), applied to the camera table by ModifyCamera. */
typedef struct CameraPreset {
    /* 0x00 */ s16 dist[4];   /* distances (camera table dist) */
    /* 0x08 */ s16 pitch;      /* camera table pitch */
    /* 0x0A */ s16 yaw;      /* camera table yaw */
    /* 0x0C */ s16 turnRate;      /* camera table entry 2's turnRate */
    /* 0x0E */ s16 turnAngle;      /* camera table turnAngle */
    /* 0x10 */ s16 turnMinSpeed;     /* sCameraTurnMinSpeed */
    /* 0x12 */ s16 turnIdleFrames;     /* sCameraTurnIdleFrames */
} CameraPreset;
SIZE_ASSERT(CameraPreset, 0x14);
/* Dialog variables ("dialogtrigger" 0..0x5B, src/game/dialog .bss gDialogVars): the game's story
 * state, read and changed by the dialog scripts (DialogOp, DialogCond) and by the level scripts;
 * saved in and restored from a checkpoint. Dialog code indexes it as s32[0x5C]. Comments name the
 * dialogs (docs/resources.md "dialog") that set or test a word. The atlas labels
 * D_801506F4..D_801507CC are its fields. */
typedef struct DialogVars {
    /* 0x000 */ s32 chironPath;      /* Chiron's path (1, 2), 0 = stand, < 0 = wander; DLCHER_START 1, DLCHER_THROW 2 */
    /* 0x004 */ s32 chironStep;      /* D_801506F4: advanced when Chiron ends a path; 1/2 arm the DLCHER lesson triggers */
    /* 0x008 */ s32 chironTimer;      /* D_801506F8: DLCHER_POINT8 sets 1: the "Time Left" race runs */
    /* 0x00C */ s32 areaVars[20];  /* variables 3..22, cleared on entering an area (Area_ResetState) */
    /* 0x05C */ s32 catSearch;     /* D_8015074C: DLLG "I'll find your cat" sets 1; DLCAT_START tests it */
    /* 0x060 */ s32 catReturned;     /* D_80150750: DLLG GIVE_CAT sets 1; cleared when the player reaches the cat */
    /* 0x064 */ s32 unk_64;
    /* 0x068 */ s32 playerType;     /* D_80150758: player type (1, 3, 5 set by the DLHERC/DLIOLAS/DLHIND switch dialogs) */
    /* 0x06C */ s32 cyclopsState;     /* cyclops: DLCYKE_AWAKEN_7 sets 2, DLCYKE_DEFEATED_6 3 */
    /* 0x070 */ s32 unk_70;     /* D_80150760: -1 on entering an area */
    /* 0x074 */ s32 chestOpen;     /* D_80150764: chest (unk_48) to play animation 7; set by DLCHEST_*_OPEN */
    /* 0x078 */ s32 chestClose;     /* D_80150768: chest (unk_48) to play animation 8; set on the next page */
    /* 0x07C */ s32 rocksThrown;     /* D_8015076C: rocks thrown in Chiron's lesson (8 fire DLCHER_ROCKS_DONE) */
    /* 0x080 */ s32 unk_80;
    /* 0x084 */ s32 forestGate1;     /* D_80150774: forest gate 1 open; DLFORES_SWITCH1 tests it */
    /* 0x088 */ s32 forestGate2;     /* D_80150778: forest gate 2 open; DLFORES_SWITCH2 tests it */
    /* 0x08C */ s32 cameraCut;     /* D_8015077C: area camera (unk_2C) to cut to, -1 = none (Camera_UseAreaCamera) */
    /* 0x090 */ s32 cameraRestore;     /* D_80150780: restore the camera (Camera_Restore) */
    /* 0x094 */ s32 mnemStep;     /* D_80150784: Mnemosyne fight step; DLHIND_MNEMLAIR_READ sets 2 */
    /* 0x098 */ s32 mnemPillars;     /* D_80150788: pillars raised in the Mnemosyne fight */
    /* 0x09C */ s32 mempakCommand;     /* D_8015078C: pending mempak command (DLSCRIB_S_* dialogs) */
    /* 0x0A0 */ s32 mempakResult;     /* D_80150790: result of the last mempak command */
    /* 0x0A4 */ s32 unk_A4;
    /* 0x0A8 */ s32 unk_A8;
    /* 0x0AC */ s32 storyArg;     /* D_8015079C: story command argument: story sequence (2) or area (4); DLSTR*, DLMINO_* */
    /* 0x0B0 */ s32 storyPicture;     /* D_801507A0: story picture number (DLSTR*_START ...), -1 = none */
    /* 0x0B4 */ s32 storyCommand;     /* D_801507A4: pending story command (Story_Command) */
    /* 0x0B8 */ s32 storyWarp;     /* D_801507A8: warp point after a story area change, -1 = none */
    /* 0x0BC */ s32 warpPoint;     /* D_801507AC: warp point of the next area change (DLOBJ *_WARP / *_ENTER), -1 = none */
    /* 0x0C0 */ s32 warpArea;     /* D_801507B0: area to change to; -1 = none */
    /* 0x0C4 */ s32 counter;    /* frame counter of the dialogs (TR_11_TIMER, DLSTR06 credits C1..C25) */
    /* 0x0C8 */ s32 currentItem;     /* D_801507B8: current item (%CURRINV in dialog text) */
    /* 0x0CC */ s32 mayorGem;     /* D_801507BC: DLMAYOR GOT_GEM sets 1: the mayor's glow fades (absent when set at creation) */
    /* 0x0D0 */ s32 chironStarted;     /* D_801507C0: DLCHER_START trigger added; Chiron starts at (-2826, 67, 3098) */
    /* 0x0D4 */ s32 gosPedestals;     /* D_801507C4: gos pedestal bits (DLOBJ GOS_n_GOT) */
    /* 0x0D8 */ s32 olympusGems;     /* D_801507C8: olympus gems: bits 0-3 taken (TAKE_*_GEM), 4-7 placed (ACT_*_GEM) */
    /* 0x0DC */ s32 olympusSwitch;     /* D_801507CC: olympus switch (OLY_6..9_YES test 1; DLHIND_OLYMPUS_SWITCH_YES sets 0x5C) */
    /* 0x0E0 */ s32 labyrinthSwitches; /* bits of DLOBJ_LABRINTH_n; switches func_8003D4CC leaves pressed */
    /* 0x0E4 */ s32 unk_E4;     /* DLROOM_11 pie bit */
    /* 0x0E8 */ s32 chironLessons;     /* bits: DLCHER_SMALL_ROCK, ROCKS_DONE, KICK, LADDER, POINT6, POINT8; 0x40 DLSCRIB_FIRST */
    /* 0x0EC */ s32 forestChests;      /* bits of DLCHEST_FOREST_2..4 */
    /* 0x0F0 */ s32 unk_F0;     /* bits: DLOBJ_ROOM1_1, DLROOM_6 (bear), TR_0_UNLOCK, DLVTRAY_7 */
    /* 0x0F4 */ s32 unk_F4;
    /* 0x0F8 */ s32 rdthraceSwitches;  /* bits of DLOBJ_RDTHRACE_n; switches func_8003D4CC leaves pressed */
    /* 0x0FC */ s32 unk_FC;
    /* 0x100 */ s32 unk_100;    /* DLOBJ_SMPASS_1/2 switch */
    /* 0x104 */ s32 unk_104[2];
    /* 0x10C */ s32 unk_10C;    /* bits: DLOBJ_PORTICUS_1, DLVPORT 9 net */
    /* 0x110 */ s32 unk_110;    /* DLOBJ BRAX_HERC / BRAX_HIND bit, set by DLSTR04 */
    /* 0x114 */ s32 unk_114[12];
    /* 0x144 */ s32 gigamazeSwitches;  /* bits of DLOBJ_GIGAMAZE_n; switches func_8003D4CC leaves pressed */
    /* 0x148 */ s32 unk_148;
    /* 0x14C */ s32 unk_14C;    /* DLHEPH CHECK_DIALOG */
    /* 0x150 */ s32 unk_150[7];
    /* 0x16C */ s32 unk_16C;    /* DLSCRIB_PLAYAGAIN choice: 1 or 2 */
} DialogVars;
SIZE_ASSERT(DialogVars, 0x170);
/* Save-file slot (gSaveFile[3], the file written to the Controller Pak by Save_WriteSlot and
 * restored by Checkpoint_Restore): a 16-byte header, then the game state. */
typedef struct SaveSlot {
    /* 0x000 */ char magic[0x10];  /* "hercdatafile44" */
    /* 0x010 */ s32 area;        /* area; <= 0: empty slot */
    /* 0x014 */ s32 playerType;        /* player type (gPlayer->vid) */
    /* 0x018 */ s32 health[3];     /* gPlayerHealthByType */
    /* 0x024 */ f32 pos[3];     /* player position */
    /* 0x030 */ s32 unk_30;        /* player rotX */
    /* 0x034 */ s32 heading;        /* player rotY */
    /* 0x038 */ s32 unk_38;        /* player rotZ */
    /* 0x03C */ s32 sfxLevel;        /* 13 in an empty slot */
    /* 0x040 */ s32 musicLevel;        /* 7 in an empty slot */
    /* 0x044 */ s32 itemCounts[91];    /* word 0 of each gItems entry */
    /* 0x1B0 */ DialogVars dialogVars; /* gDialogVars */
    /* 0x320 */ Object camera;    /* gSavedCamera */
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
    /* 0x4EC */ s32 language;       /* gLanguage (language) */
    /* 0x4F0 */ u8 pad_4F0[0x30];
} SaveSlot;
SIZE_ASSERT(SaveSlot, 0x520);
/* Per-frame camera matrices (src/game/main .bss), each double-buffered by gFramebufferIndex. */
typedef struct ViewMatrices {
    /* 0x000 */ Mtx persp[2];      /* guPerspective */
    /* 0x080 */ Mtx view[2];       /* guLookAtHilite */
    /* 0x100 */ u8 pad_100[0xC0];
    /* 0x1C0 */ LookAt lookAt[2];
    /* 0x200 */ Hilite hilite[2];
    /* 0x220 */ LookAt reflLookAt[2]; /* guLookAtReflect */
    /* 0x260 */ Mtx reflMtx[2];
} ViewMatrices;
SIZE_ASSERT(ViewMatrices, 0x2E0);

/* Float 3-vector as a struct, so it can be copied by assignment (src/game/geometry hit records). */
typedef struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f;
SIZE_ASSERT(Vec3f, 0xC);

/* Axis-aligned box (src/game/collision Box_Translate, Box_Union). */
typedef struct Box3f {
    /* 0x00 */ Vec3f min;
    /* 0x0C */ Vec3f max;
} Box3f;
SIZE_ASSERT(Box3f, 0x18);

/* Walking path (src/game/npc gChironPaths[2], Chiron's paths, set by Chiron_Create). */
typedef struct WalkPath {
    /* 0x00 */ s32 count;
    /* 0x04 */ Vec3f pts[9];
} WalkPath;
SIZE_ASSERT(WalkPath, 0x70);

/* Collision triangle (src/game/geometry, built by Geom_InitTri; gModelSlotTris buffers). */
typedef struct GeomTri {
    /* 0x0 */ u16 v[3];  /* vertex indices, lowest vertex (y) first */
    /* 0x6 */ u16 flags; /* 1 = floor, 4 = wall, 0x8000 = hit (Geom_IntersectSegment flag 2) */
} GeomTri;
SIZE_ASSERT(GeomTri, 0x8);

/* Candidate triangle (src/game/geometry gGeomSubset, filled by Geom_GatherSubset). */
typedef struct GeomCandidate {
    /* 0x0 */ Object *obj;
    /* 0x4 */ u16 tri;  /* index into gModelSlotTris[obj->vid] */
    /* 0x6 */ u8 pad_6[0x2];
} GeomCandidate;
SIZE_ASSERT(GeomCandidate, 0x8);

/* Segment-triangle intersection (src/game/geometry gGeomHits, filled by Geom_IntersectSegment). */
typedef struct GeomHit {
    /* 0x00 */ s32 valid;
    /* 0x04 */ f32 unk_04;     /* segment start y less the hit's object-space y */
    /* 0x08 */ Vec3f normal;   /* unit triangle normal, object space */
    /* 0x14 */ f32 t;          /* hit position along the segment, 0..1 */
    /* 0x18 */ Vec3f pos;      /* hit point, world space */
    /* 0x24 */ Vec3f localPos; /* hit point, object space */
    /* 0x30 */ Object *obj;
    /* 0x34 */ GeomTri *tri;
} GeomHit;
SIZE_ASSERT(GeomHit, 0x38);

/* Dialog name prefix (src/game/dialog table gDialogPrefixes, ended by "POOPY"): names starting with
 * `prefix` are in dialog resource `rscBase` + language. */
typedef struct DialogPrefix {
    /* 0x0 */ s32 rscBase;
    /* 0x4 */ char prefix[8];
} DialogPrefix;
SIZE_ASSERT(DialogPrefix, 0xC);

/* Dialog variable or item change: value = value * mul + add. */
typedef struct DialogOp {
    /* 0x0 */ s16 idx;  /* word of gDialogVars, or item (row of gItems; 2 = player health) */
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

/* Dialog camera: points the camera at an object of gDialogCamTargets. */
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

/* Item (src/game/dialog .data gItems[91]); dialogs change the counts (DialogOp "dialoginventory"),
 * checkpoints save them. Item 1 is the dinar count. */
typedef struct Item {
    /* 0x00 */ s32 count;        /* -1 = used up */
    /* 0x04 */ s32 showPickup;   /* a rise of the count by a dialog calls Item_ShowPickup */
    /* 0x08 */ s32 changeable;   /* dialogs may change the count */
    /* 0x0C */ s32 inInventory;  /* listed on the pause screen's inventory page */
    /* 0x10 */ char *name;       /* Items_LoadNames: strings resource 1322 + language */
    /* 0x14 */ s32 icon;         /* gIconTable slot of the icon image (its TLUT at +1) */
} Item;
SIZE_ASSERT(Item, 0x18);

/* Debug menu: title and up to 20 entries (src/game/pause: gPauseMenu "PAUSED", the level selects
 * gLevelSelect1, gLevelSelect2, gLevelSelect3), drawn by PauseMenu_Draw. */
typedef struct PauseMenu {
    /* 0x000 */ s32 count;
    /* 0x004 */ char title[0x14];
    /* 0x018 */ struct {
        /* 0x00 */ char name[0x14];
        /* 0x14 */ s32 arg;                          /* level selects: area */
        /* 0x18 */ void (*func)(struct Object *obj); /* run on A */
    } items[20];
} PauseMenu;
SIZE_ASSERT(PauseMenu, 0x248);


/* SKA node pose (src/game/ska): scale, rotation (radians), translation. */
typedef struct SkaPose {
    /* 0x00 */ f32 scale[3];
    /* 0x0C */ f32 rot[3];
    /* 0x18 */ f32 trans[3];
} SkaPose;
SIZE_ASSERT(SkaPose, 0x24);

/* SKA node key values in stream units (src/game/ska): scale, rotation (2pi / (1 << rotShift)),
 * translation (model units). */
typedef struct SkaKey {
    /* 0x00 */ s32 scale[3];
    /* 0x0C */ s32 rot[3];
    /* 0x18 */ s32 trans[3];
} SkaKey;
SIZE_ASSERT(SkaKey, 0x24);

/* `ska` resource header (docs/resources.md), followed by the bit stream: a 6-bit channel code
 * per node, then the keys. */
typedef struct SkaHeader {
    /* 0x0 */ u16 version;   /* 0x0100 */
    /* 0x2 */ u16 keyCount;
    /* 0x4 */ u16 nodeCount;
    /* 0x6 */ u8 shifts;     /* low nibble: frames per key - 1; high nibble: rotation shift - 1 */
    /* 0x7 */ u8 flags;      /* bit 0: scale keys, and scaleRange follows */
    /* 0x8 */ f32 scaleRange[2];
} SkaHeader;
SIZE_ASSERT(SkaHeader, 0x10);

/* SKA node channel flags, from the 6-bit code per node at the start of the stream (ska_load). */
typedef struct SkaChannel {
    /* 0x0 */ s32 hasScale; /* code bit 5 */
    /* 0x4 */ s32 hasTrans; /* code bit 4 */
    /* 0x8 */ s32 rotBits;  /* code bits 0-3, 15 meaning 17: largest rotation delta width */
} SkaChannel;
SIZE_ASSERT(SkaChannel, 0xC);

/* SKA animation player (src/game/ska; Object.skaAnim, 0x60 bytes from malloc): the decoder
 * state of one `ska` resource on one model, and the node pose it produces. The per-node arrays
 * share one malloc block of 0xE4 bytes per node. */
typedef struct SkaAnim {
    /* 0x00 */ SkaHeader *data; /* `ska` resource */
    /* 0x04 */ f32 *scaleRange;   /* scale = [0] + value * [1]: header +08, else sSkaDefaultScaleRange */
    /* 0x08 */ s32 keyStep;       /* frames per key (header +06 low nibble + 1) */
    /* 0x0C */ s32 rotShift;      /* rotation unit 2pi / (1 << rotShift) (header +06 high nibble + 1) */
    /* 0x10 */ ModelHeader *model;
    /* 0x14 */ f32 transScale;    /* 1 / model->scale */
    /* 0x18 */ s32 nodeCount;
    /* 0x1C */ f32 time;          /* frame of the current pose */
    /* 0x20 */ SkaPose *pose;
    /* 0x24 */ f32 blend;         /* frames left blending from blendFrom */
    /* 0x28 */ f32 blendStep;     /* 1 / initial blend frames */
    /* 0x2C */ SkaPose *blendFrom;
    /* 0x30 */ u8 *bits;          /* key stream read position */
    /* 0x34 */ s32 bitPos;
    /* 0x38 */ u8 *bitsStart;     /* first key */
    /* 0x3C */ s32 bitPosStart;
    /* 0x40 */ s32 key;           /* next key to decode */
    /* 0x44 */ SkaChannel *chans;
    /* 0x48 */ SkaKey *value;
    /* 0x4C */ SkaKey *delta;
    /* 0x50 */ SkaPose *keyPose[2]; /* decoded keys keyIndex[0], keyIndex[1] */
    /* 0x58 */ s32 keyIndex[2];   /* -1: none */
} SkaAnim;
SIZE_ASSERT(SkaAnim, 0x60);

/* Font descriptor (src/game/draw2d gFont0 16x12, gFontDigits 8x10 digits): I8 glyph cells of
 * width x height, the first row of each cell marks the glyph's width (see Font_MeasureGlyphs). */
typedef struct Font {
    /* 0x0 */ s16 width;
    /* 0x2 */ s16 height;
    /* 0x4 */ s16 unk_4;
    /* 0x8 */ u8 *glyphs;
    /* 0xC */ void (*putChar)(u8 c);
} Font;
SIZE_ASSERT(Font, 0x10);


/* Aim target of the first-person view (gAimTarget, chosen by Player_FindAimTarget in src/game/serena). */
typedef struct AimTarget {
    /* 0x00 */ Object *obj;
    /* 0x04 */ s32 dist;   /* Obj_Distance distance to the viewer */
    /* 0x08 */ s32 box;    /* aim box of the object hit: 0 head, 1 body */
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 x0;     /* screen rectangle of the box */
    /* 0x12 */ s16 y0;
    /* 0x14 */ s16 x1;
    /* 0x16 */ s16 y1;
} AimTarget;
SIZE_ASSERT(AimTarget, 0x18);

/* Lock-on candidate (gLockOnList[10]). */
typedef struct LockOnEntry {
    /* 0x0 */ Object *obj;
    /* 0x4 */ s16 dist;
} LockOnEntry;
SIZE_ASSERT(LockOnEntry, 0x8);

/* Level table entry (gLevelTable[64]): MOJO and texture bank resources of an area, and its name. */
typedef struct LevelInfo {
    /* 0x00 */ s32 mojoId;
    /* 0x04 */ s32 texBankId;
    /* 0x08 */ char name[12];
} LevelInfo;
SIZE_ASSERT(LevelInfo, 0x14);
/* Particle of a particle generator (pgen object, type 0x56): ParticleGen_Update allocates obj->unk_2C
 * of them at obj->unk_74; the per-type updaters spawn and move them, ParticleGen_Draw draws each as a
 * textured quad (4 Vtx, double-buffered at obj->unk_78). */
typedef struct Particle {
    /* 0x00 */ s32 active;    /* 0 free, 1 live; 2 spent (bursts, shots that hit), 3 shot bursting on a type 18 target */
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 angle;     /* roll of the quad, 16-bit angle; 0 = axis-aligned */
    /* 0x14 */ f32 scaleX;    /* times half the texture width */
    /* 0x18 */ f32 scaleY;    /* times half the texture height */
    /* 0x1C */ f32 accel[3];  /* per 100 ticks, added to vel */
    /* 0x28 */ f32 vel[3];    /* per 100 ticks, added to pos */
    /* 0x34 */ u8 color[4];   /* RGBA */
    /* 0x38 */ s32 birth;     /* frame counter (gFrameCount) at spawn */
    /* 0x3C */ s16 tex;       /* index into the generator's textures (obj->unk_80, unk_84) */
    /* 0x3E */ s16 unk_3E;    /* per type: roll speed, bounce speed, or growth per frame */
    /* 0x40 */ s16 spin;    /* roll speed of a type 7/8 burst sprite */
    /* 0x42 */ s16 orbitAngle;    /* type 1: angle around the generator */
} Particle;
SIZE_ASSERT(Particle, 0x44);

/* Ambient particle (src/game/effects Ambient_Create: arrays of 0x44 bytes, one per grid cell;
 * moved by its update (AmbientParticle_Drift / AmbientParticle_Circle / AmbientParticle_Fall), drawn by Ambient_Draw). */
typedef struct AmbientParticle {
    /* 0x00 */ s16 type;        /* 1, 2, 4, 8 or 0x10 (sAmbientKinds) */
    /* 0x02 */ s16 state;       /* 0 = set up by the update on its first call, 1 = moving */
    /* 0x04 */ f32 pos[3];
    /* 0x10 */ s32 rot;         /* 16-bit angle of the sprite */
    /* 0x14 */ f32 scaleX;      /* sprite width scale */
    /* 0x18 */ f32 scaleY;      /* sprite height scale */
    /* 0x1C */ f32 vel[3];      /* per 100 ticks */
    /* 0x28 */ u8 color[4];
    /* 0x2C */ void (*update)(struct AmbientParticle *p);
    /* 0x30 */ s32 *frames;     /* texture resources of the animation */
    /* 0x34 */ s16 frameCount;
    /* 0x36 */ s16 frame;
    /* 0x38 */ s16 timer;       /* ticks left on the current frame */
    /* 0x3A */ s16 frameTime;
    /* 0x3C */ s16 unk_3C;
    /* 0x3E */ s16 unk_3E;
    /* 0x40 */ s16 unk_40;
    /* 0x42 */ s16 unk_42;
} AmbientParticle;
SIZE_ASSERT(AmbientParticle, 0x44);

#endif
