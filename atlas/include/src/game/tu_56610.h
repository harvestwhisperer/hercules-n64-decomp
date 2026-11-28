#ifndef SRC_GAME_TU_56610_H
#define SRC_GAME_TU_56610_H

#include "ultra64.h"
#include "types/object.h"

void func_80055A10(s32 area);
s32 func_80055A50(s32 dist);
s32 func_80055AC8(Object *obj);
s32 func_80055B04(Object *obj);
s32 func_80055C60(Object *obj);
s32 func_80055CFC(Object *obj);
s32 func_80055E18(Object *obj);
s32 func_80056038(Object *obj);
s32 func_80056138(Object *obj);
s32 func_80056348(Object *obj);
s32 func_80056464(Object *obj);
s32 func_80056698(Object *obj);
s32 func_800566D4(Object *obj);
s32 func_80056764(Object *obj);
Object *func_8005676C(s32 x, s32 y, s32 z);
void func_800568DC(Object *obj);
void func_80056B28(Object *obj);
void func_80056CDC(Object *obj);
void func_80056D8C(Object *obj);
void func_80056E68(Object *obj);
s32 func_80057144(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8);
void Arrow_Destroy(Object *obj);
Object *Arrow_CreatePlayer(Object *shooter, Object *target, s32 aim);
Object *Arrow_Create(Object *shooter, Object *target);
void Arrow_Update(Object *obj);
void func_80058634(Object *obj, s32 sfx);

#endif
