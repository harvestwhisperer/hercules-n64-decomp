#ifndef SRC_GAME_CORE_RSC_H
#define SRC_GAME_CORE_RSC_H

#include "ultra64.h"

u32 Rsc_Swap32(u32 *word);
void Rsc_LoadIndex(void);
s32 Rsc_Read(s32 id, void *dst);
s32 Rsc_GetSize(s32 id);

#endif
