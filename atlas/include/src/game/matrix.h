#ifndef SRC_GAME_MATRIX_H
#define SRC_GAME_MATRIX_H

#include "ultra64.h"
#include "types/unknown.h"

/* Each builds the next of this frame's model matrices (at most 0x140), loads it with
 * gSPMatrix and returns its index. */
void func_80017120(void);
s32 func_80017128(void);
s32 func_8001727C(f32 *pos, f32 rot[3][3], s32 arg2, f32 *scale);
s32 func_8001751C(Unk_8001751C *obj, s32 rot[3][3], s32 arg2);
s32 func_80017A50(Unk_8001751C *obj, f32 rot[3][3], s32 arg2);
void func_80017CFC(s16 *mtx, s32 rot[3][3], s32 arg2, f32 *pos);

#endif
