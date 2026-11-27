#ifndef TYPES_UNKNOWN_H
#define TYPES_UNKNOWN_H

#include "ultra64.h"

/* Drawable object passed to func_8001751C / func_80017A50 (size unknown). */
typedef struct Unk_8001751C {
    /* 0x000 */ u8 pad_0[0x148];
    /* 0x148 */ f32 pos[3];   /* translation, clamped to +-32767 */
    /* 0x154 */ f32 scale[3]; /* 256 = 1.0 */
    /* 0x160 */ u8 pad_160[0x24];
    /* 0x184 */ Mtx *mtx;     /* last matrix built for it */
} Unk_8001751C;

#endif
