#ifndef SRC_GAME_TU_54760_H
#define SRC_GAME_TU_54760_H

#include "ultra64.h"
#include "types/object.h"

Object *func_80053B60(s32 x, s32 y, s32 z, s32 model);
void func_80053CEC(Object *obj);
void func_80053F14(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void func_800544E0(Object *obj, s32 dist);
void func_800547BC(Object *obj);
void func_80054890(Object *obj);
void func_80054B8C(Object *obj);
void func_80054D70(Object *obj);
s32 func_80055308(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7);
void func_80055848(Object *obj, s32 sfx);

#endif
