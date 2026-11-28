#ifndef SRC_GAME_ACTORS_ARES_H
#define SRC_GAME_ACTORS_ARES_H

#include "ultra64.h"
#include "types/object.h"

void func_8004B750(Object *obj);
void func_8004B7D8(Object *obj);
Object *func_8004B80C(s32 x, s32 y, s32 z, s32 weaponModel, s32 model);
void func_8004BC6C(Object *obj);
void func_8004BF44(Object *trail);
void func_8004BFD8(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void func_8004C5A8(Object *obj, s32 dist);
void func_8004CF28(Object *obj);
void func_8004D178(Object *obj);
void func_8004D368(Object *obj);
void func_8004D82C(Object *obj);
void func_8004DA10(Object *obj);
s32 func_8004E72C(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8, s32 canBlock);
void func_8004F9DC(Object *obj);
s32 func_8004FCC8(Object *obj);
s32 func_8004FE40(Object *obj, f32 speed);
void func_80050528(Object *obj);
void func_8005075C(Object *obj, s32 damage, s32 arg2, s32 arg3);
void func_80050934(Object *obj);
void func_80050A0C(Object *obj, s32 sfx, s32 bank);
void Ares_SummonWaves(Object *obj);
void Ares_Split(Object *obj);
void Ares_CopyVanish(Object *obj);
void func_8005154C(void);
void func_8005175C(void);

#endif
