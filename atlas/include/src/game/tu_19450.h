#ifndef SRC_GAME_TU_19450_H
#define SRC_GAME_TU_19450_H

#include "ultra64.h"

extern s32 D_800A9540; /* frame buffer index (0 or 1) */
extern Gfx *D_800F1A80; /* display list write pointer */

void func_8001A3FC(const char *fmt, ...);
void fatal_error(const char *fmt, ...);

#endif
