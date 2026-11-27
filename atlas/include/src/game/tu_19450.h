#ifndef SRC_GAME_TU_19450_H
#define SRC_GAME_TU_19450_H

#include "ultra64.h"
#include "types/sched.h"

extern s32 D_800A9528;         /* time elapsed this frame */
extern s32 D_800A9540;         /* frame buffer index (0 or 1) */
extern Sched gSched;       /* game scheduler */
extern OSMesgQueue D_800F0E30; /* PI DMA completion queue */
extern Gfx *D_800F1A80;        /* display list write pointer */

void func_8001A3FC(const char *fmt, ...);
void fatal_error(const char *fmt, ...);

#endif
