#ifndef SRC_GAME_DIALOG_H
#define SRC_GAME_DIALOG_H

#include "ultra64.h"
#include "types/unknown.h"

extern s32 D_800B6028[][6];    /* 0x18-byte entries; word 0 saved in checkpoints */
extern u8 D_801500C8[0x74];    /* filled with 0xFF by func_800269B8 */
extern Unk_801506F0 D_801506F0; /* 0x170-byte state block, reset by func_80026940 */

s32 Dialog_LoadByName(char *name);

#endif
