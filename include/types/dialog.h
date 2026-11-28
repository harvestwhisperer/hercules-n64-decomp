#ifndef TYPES_DIALOG_H
#define TYPES_DIALOG_H

/* Dialog files and script ops, dialog variables, items, event triggers. */

#include "ultra64.h"
#include "macros.h"
#include "types/object.h"

/* Event trigger (src/game/world/trigger table of 25, added by Trigger_Add, tested each frame by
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

/* Dialog variables ("dialogtrigger" 0..0x5B, src/game/ui/dialog .bss gDialogVars): the game's story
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

/* Dialog name prefix (src/game/ui/dialog table gDialogPrefixes, ended by "POOPY"): names starting with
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

/* Line of laid-out dialog text (src/game/ui/dialog gDialogLines[10]). */
typedef struct DialogLine {
    /* 0x00 */ char text[0x50];
    /* 0x50 */ s16 x;
} DialogLine;
SIZE_ASSERT(DialogLine, 0x52);

/* Item (src/game/ui/dialog .data gItems[91]); dialogs change the counts (DialogOp "dialoginventory"),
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

#endif
