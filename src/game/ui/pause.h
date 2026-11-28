#ifndef SRC_GAME_UI_PAUSE_H
#define SRC_GAME_UI_PAUSE_H

#include "ultra64.h"
#include "types/object.h"

extern s32 gPauseScreen;  /* pause screen shown: 0 none, 1-4 debug menus, 5 inventory, 6 map, 7 Vital Statistics */
extern void *gPauseHeapReserve; /* buffer freed while a pause screen is shown (malloc'd again on leaving) */

void Pause_Update(Object *obj);
void Pause_Close(Object *obj);
void Pause_OpenMap(Object *obj);
void Inventory_FillPage(Object *obj);
void Pause_OpenInventory(Object *obj);
void Pause_OpenStats(Object *obj);
void LevelSelect_Go(Object *obj);
void Pause_LevelSelect1(Object *obj);
void Pause_LevelSelect2(Object *obj);
void Pause_LevelSelect3(Object *obj);
void PauseMenu_Draw(Object *obj);
void Pause_FreeStats(Object *obj);
void Pause_DrawStats(Object *obj);
void Pause_FreeMap(void);
void Pause_DrawMap(Object *obj);
void Pause_FreeInventory(Object *obj);
void Inventory_SlotPos(s32 slot, s32 *x, s32 *y);
void Pause_DrawInventory(Object *obj);
void Inventory_DrawCursor(s32 x, s32 y, s32 alpha);
void Inventory_DrawCurrentMark(s32 x, s32 y, s32 alpha);

#endif
