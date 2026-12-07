#ifndef TYPES_SAVE_H
#define TYPES_SAVE_H

/* Save file slot. */

#include "ultra64.h"
#include "macros.h"
#include "types/dialog.h"
#include "types/object.h"

/* One Controller Pak note's osPfsFileState result, as save.c reads gPakNoteErr (gPakNoteErrRecs). */
typedef struct PakNoteErrRec {
    /* 0x0 */ s32 err;  /* 0: the note exists */
} PakNoteErrRec;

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
    /* 0x4B8 */ s32 unk_4B8;       /* gSavedCameraHold */
    /* 0x4BC */ f32 unk_4BC[3];    /* gSavedCameraHoldPos */
    /* 0x4C8 */ s32 unk_4C8;       /* gSavedCameraAutoTurn */
    /* 0x4CC */ s32 unk_4CC;       /* gSavedCameraRecenterBlocked */
    /* 0x4D0 */ s32 unk_4D0;       /* gSavedStickIdleFrames */
    /* 0x4D4 */ s32 unk_4D4;       /* gSavedCameraDist0 */
    /* 0x4D8 */ s32 unk_4D8;       /* gSavedCameraDist1 */
    /* 0x4DC */ s32 unk_4DC;       /* gSavedCameraDist2 */
    /* 0x4E0 */ s32 unk_4E0;       /* gSavedCameraDist3 */
    /* 0x4E4 */ s32 unk_4E4;       /* gSavedCameraSnap */
    /* 0x4E8 */ s32 unk_4E8;       /* gSavedCameraBlockedFrames */
    /* 0x4EC */ s32 language;       /* gLanguage (language) */
    /* 0x4F0 */ u8 pad_4F0[0x30];
} SaveSlot;
SIZE_ASSERT(SaveSlot, 0x520);

#endif
