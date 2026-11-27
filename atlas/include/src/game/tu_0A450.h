#ifndef SRC_GAME_TU_0A450_H
#define SRC_GAME_TU_0A450_H

#include "ultra64.h"

extern s32 D_800BD370[3][3];     /* fixed-point (Q15) rotation */
extern f32 D_800BDA68[3][3];     /* float rotation */
extern s32 rot_num;              /* model matrices used this frame */
extern Mtx D_800BDEA8[0x140][2]; /* model matrices, [index][frame buffer] */

#endif
