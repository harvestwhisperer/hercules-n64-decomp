#ifndef SRC_GAME_UI_SAVE_H
#define SRC_GAME_UI_SAVE_H

#include "ultra64.h"
#include "types/object.h"

/* Boot screens and Controller Pak menus: one object (type 5) steps through sSaveMenuStates. */
extern s32 gSystemStringsId;         /* resource ID of gSystemStrings */
extern char *gSystemStrings;   /* system messages of the current language */

void SaveMenu_Step(Object *obj, s32 step);
void ScrollingBackdrop_Draw(Object *obj);
void NoController_State(Object *obj);
void PakNotice_State(Object *obj);
void RumbleInsert_State(Object *obj);
void RumbleInsert_Draw(Object *obj);
void PakCheck_State(Object *obj);
void NoPak_State(Object *obj);
void NoPak_Draw(Object *obj);
void PakDamaged_State(Object *obj);
void PakRepairAsk_State(Object *obj);
void PakRepairOk_State(Object *obj);
void PakRepairFailed_State(Object *obj);
void PakDamaged_Draw(Object *obj);
void PakRepairAsk_Draw(Object *obj);
void PakRepairOk_Draw(Object *obj);
void PakRepairFailed_Draw(Object *obj);
void PakFull_State(Object *obj);
void PakFull_Draw(Object *obj);
void SaveMenu_DrawBackground(Object *obj);
char *Strings_Get(char *table, s32 n);
void NoteMenu_State(Object *obj);
void WaitButton_State(Object *obj);
void SaveMenu_End(Object *obj);
void Legal_State(Object *obj);
void DevScreen_State(Object *obj);
void SaveMenu_Create(void);
void NoController_Draw(Object *obj);
void Legal_Draw(Object *obj);
void DevScreen_Draw(Object *obj);
void Menu_MoveCursor(Object *obj, s32 count);
void Menu_SetItemColor(Object *obj, s32 item);
void PakNotice_Draw(Object *obj);
void NoteMenu_Draw(Object *obj);
s32 Save_WriteSlot(s32 slot);
s32 Save_ReadFile(void);
#if defined(VERSION_PAL)
void RegionLockout_Draw(Object *obj);
void RegionCheck_State(Object *obj);
#endif

#endif
