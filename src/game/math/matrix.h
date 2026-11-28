#ifndef SRC_GAME_MATH_MATRIX_H
#define SRC_GAME_MATH_MATRIX_H

#include "ultra64.h"
#include "types/object.h"

/* Each builds the next of this frame's model matrices (at most 0x140), loads it with
 * gSPMatrix and returns its index. */
void func_80017120(void);
s32 RotMat_LoadIdentity(void);
s32 RotMat_Load(f32 *pos, f32 rot[3][3], s32 arg2, f32 *scale);
s32 RotMat_LoadObj(Object *obj, s32 rot[3][3], s32 arg2);
s32 RotMat_LoadObjF(Object *obj, f32 rot[3][3], s32 arg2);
void RotMat_Build(s16 *mtx, s32 rot[3][3], s32 arg2, f32 *pos);

#endif
