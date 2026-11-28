#ifndef SRC_GAME_CORE_MEMORY_H
#define SRC_GAME_CORE_MEMORY_H

#include "ultra64.h"

extern s32 gTexGenMode; /* texture generation mode set by RenderState_Set (1, else 0) */

/* Dynamic vertex stack: per-frame vertices, at most 0x400. */
extern s32 gDynVtxTop;  /* top (next free index) */
extern Vtx gDynVtx[0x400];
extern s32 gDynVtxFrameBase;  /* top at the start of the frame */

/* Two 0x18000-byte buffers from malloc, and their ends less 1000 bytes. */
extern u8 *gDisplayListLimits[2];
extern u8 *gDisplayListBuffers[2];

s32 DynVtx_Begin(s32 count);
s32 DynVtx_Commit(s32 count);
void Memory_Init(void);
void Memory_BeginFrame(s32 arg0);

#endif
