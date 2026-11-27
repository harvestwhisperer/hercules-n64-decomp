#ifndef SRC_GAME_MEMORY_H
#define SRC_GAME_MEMORY_H

#include "ultra64.h"

extern s32 D_800A86E0; /* texture generation mode set by RenderState_Set (1, else 0) */

/* Dynamic vertex stack: per-frame vertices, at most 0x400. */
extern s32 D_800C81C8;  /* top (next free index) */
extern Vtx D_800C81D0[0x400];
extern s32 D_800CC1E8;  /* top at the start of the frame */

/* Two 0x18000-byte buffers from malloc, and their ends less 1000 bytes. */
extern u8 *D_800CC1D0[2];
extern u8 *D_800CC1E0[2];

s32 func_80011070(s32 count);
s32 func_800110C4(s32 count);
void func_80011120(void);
void func_800111A8(s32 arg0);

#endif
