#ifndef SRC_GAME_TU_7A8B0_H
#define SRC_GAME_TU_7A8B0_H

#include "ultra64.h"
#include "types/object.h"

void func_8007CFC8(f32 *pos);
Object *func_8007D2B8(f32 x, f32 y, f32 z, s32 arg3, s32 arg4, s32 arg5, s32 arg6, s32 arg7);
void func_8007D724(f32 x, f32 y, f32 z);
void func_8007DA5C(Object *obj, u8 *color);
void func_8007DBB8(void);
void func_8007DBE4(Object *obj, u8 *color);
void func_8007DF00(Object *obj, u8 *color, s32 arg2);
Object *func_8007E248(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, Object *owner,
                      Object *target, s32 arg8, s32 arg9, s32 arg10, void *arg11, s32 arg12);
Object *func_80081F48(f32 *pos, u8 *arg1, s32 arg2, f32 scale);
Object *func_80083B1C(s32 slot);
Object *func_80083C58(s32 arg0);
extern s32 D_8017A8A0;

#endif
