#ifndef SRC_GAME_TU_304C0_H
#define SRC_GAME_TU_304C0_H

#include "ultra64.h"
#include "types/object.h"

f32 Vec3_Distance(f32 *a, f32 *b);
extern s32 D_8014606C;
s32 func_8002F8C0(Object *a, Object *b, s32 arg2, s32 arg3);
s32 func_8002F98C(Object *obj, s32 arg1, s32 arg2);
s32 func_8002F9F0(Object *obj, s32 arg1, s32 arg2, s32 arg3);
s32 func_80030F68(Object *obj, Object *target, s32 angle, s32 arg3);
s32 func_800311B4(Object *obj, Object *target, s32 angle);
void func_80031F44(Object *obj, Object *target, s32 arg2);

#endif
