#ifndef SRC_GAME_RESOURCE_H
#define SRC_GAME_RESOURCE_H

#include "ultra64.h"

extern s32 gAllocTag; /* tag stored in each new heap block */
extern s32 gModelSlotRsc[0x267]; /* resource ID loaded in each model slot */

void ModelSlots_Clear(void);
s32 Resource_LoadModel(s32 slot, s32 id);
s32 Resource_LoadSka(s32 slot, s32 id, s32 arg2);
void *Resource_GetSka(s32 slot);
void *Resource_Read(s32 id, s32 *sizeOut);
void Resource_SetLoaded(s32 id, void *data, s32 size);
void Resource_Free(s32 id);
void SetAllocTag(s32 tag);
s32 GetAllocTag(void);
void Resource_FreeTag(s32 tag);
void Resource_FreeAll(void);
void Resource_Init(void);
s32 Resource_Load(s32 id);
void *Resource_GetLoaded(s32 id);
void *rsc_get_data(s32 id);
s32 Resource_GetSize(s32 id);
s32 func_8001AFE0(s32 i);
Gfx *ModelSlot_GetDL(s32 slot);
void func_8001B010(void);
void func_8001B018(s32 slot, s32 id, s32 arg2, s32 arg3);
void *func_8001B038(s32 i);
s32 func_8001B068(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode, s32 withBuffers);
void Sector_Translate(s32 sector, s32 dx, s32 dz);
void Sector_Load(s32 sector, s32 id, s32 arg2);
s32 func_8001B828(s32 slot, s32 id, s32 arg2, s32 arg3, s32 mode);
void TexBank_Set(s32 id);
void *TexBank_Get(s32 i);

#endif
