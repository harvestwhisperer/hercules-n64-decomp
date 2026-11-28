#ifndef SRC_GAME_DIALOG_H
#define SRC_GAME_DIALOG_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

extern s32 gItems[][6];    /* items, 0x18 bytes each: [0] count, [1] a rise calls Item_ShowPickup, [2] count may change; word 0 saved in checkpoints */
extern char *gItemTable[][6];  /* item names: word 4 of each gItems row */
extern s32 gDialogFaceRsc[29];     /* dialog face resources, -1 = not loaded; filled with 0xFF by func_800269B8 */
extern Unk_801506F0 gDialogVars; /* 0x170-byte state block, reset by func_80026940; dialog variables 0..0x5B */

void Items_LoadNames(void);
Object *Dialog_CreateObject(void);
s32 Dialog_LoadFace(s32 face);
s32 Dialog_LoadByName(char *name);
Dialog *ChainDialog(s32 idx);
s32 DisplayDialog(Object *obj);
void Dialog_End(void);
void Dialog_Update(Object *obj);
s32 Dialog_LayoutText(char *str, s32 x, s32 align, DialogLine *lines, s32 maxLines);
s32 Dialog_LayoutChoices(Dialog *dlg, s32 x, s32 align, DialogLine *lines, s32 maxLines);
s32 Dialog_EvalIf(DialogCond *cond);
void Dialog_Rearm(Dialog *dlg);
void Dialog_Relocate(DialogFile *file);
void Items_Reset(void);
#if defined(VERSION_PAL)
s32 Dialog_CanStart(s32 delay);
#else
s32 Dialog_CanStart(void);
#endif

#endif
