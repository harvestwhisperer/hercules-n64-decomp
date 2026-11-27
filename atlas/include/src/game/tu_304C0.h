#ifndef SRC_GAME_TU_304C0_H
#define SRC_GAME_TU_304C0_H

#include "ultra64.h"
#include "types/object.h"

f32 Vec3_Distance(f32 *a, f32 *b);
extern s32 D_8014606C;
s32 func_8002F8C0(Object *a, Object *b, s32 arg2, s32 arg3);
s32 func_8002F98C(Object *obj, s32 arg1, s32 arg2);
s32 func_8002F9F0(Object *obj, s32 arg1, s32 arg2, s32 arg3);
void func_8002FAD4(Object *a, Object *b, s32 arg2, s32 arg3);
void func_800303AC(Object *obj, Object *target);
s32 func_80030F68(Object *obj, Object *target, s32 angle, s32 arg3);
s32 func_8003109C(f32 x, f32 z, s32 angle, f32 targetX, f32 targetZ, s32 range);
s32 func_800310FC(Object *obj, Object *target, s32 angle, s32 dist);
s32 func_800311B4(Object *obj, Object *target, s32 angle);
s32 func_80031770(Object *attacker, Object *target, s32 damage);
void func_800318C4(Object *obj);
Object *func_80031AB0(Object *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void func_80031F44(Object *obj, Object *target, s32 arg2);
s32 ObjectisInSector(Object *obj, s32 sector);
s32 func_80032960(Object *obj, s32 arg1);
void func_80032E68(Object *obj);
s32 func_8003382C(Object *a, Object *b, s32 arg2, s32 angle);
s32 func_800338C0(Object *obj);
void func_8003390C(Object *obj);
s32 func_80033D74(Object *obj, s32 dist, s32 range);
void func_80034CD4(Object *obj, s32 arg1);
s32 func_80034D7C(Object *obj, f32 x, f32 y, f32 z, s32 arg4, s32 arg5, s32 arg6);
void func_80034F4C(Object *obj);
void func_8003541C(Object *obj);
s32 func_8003547C(Object *obj);
s32 func_80035550(Object *obj);

#endif
