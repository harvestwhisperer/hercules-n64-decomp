#ifndef TYPES_MATH_H
#define TYPES_MATH_H

/* Float matrix and vector types. */

#include "ultra64.h"
#include "macros.h"

/* 4x4 float matrix as a struct, so it can be copied by assignment (src/game/math/mtxf). */
typedef struct MtxF {
    /* 0x00 */ f32 m[4][4];
} MtxF;
SIZE_ASSERT(MtxF, 0x40);

/* Float 3-vector as a struct, so it can be copied by assignment (src/game/world/geometry hit records). */
typedef struct Vec3f {
    /* 0x0 */ f32 x;
    /* 0x4 */ f32 y;
    /* 0x8 */ f32 z;
} Vec3f;
SIZE_ASSERT(Vec3f, 0xC);

/* Axis-aligned box (src/game/world/collision Box_Translate, Box_Union). */
typedef struct Box3f {
    /* 0x00 */ Vec3f min;
    /* 0x0C */ Vec3f max;
} Box3f;
SIZE_ASSERT(Box3f, 0x18);

#endif
