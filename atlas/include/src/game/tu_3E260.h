#ifndef SRC_GAME_TU_3E260_H
#define SRC_GAME_TU_3E260_H

#include "ultra64.h"
#include "types/unknown.h"
#include "types/object.h"

void ModelActor_Draw(Object *obj);
/* Convert a loaded RSP model in model slot `slot` to a display list; return its end. */
Object *func_8003F8D4(s32 model, s32 x, s32 y, s32 z);
s32 func_8003F9E4(Object *obj);
s32 func_8003FA90(Object *obj);
void func_8003FCD4(Object *obj, s32 anim, s32 speed);
void func_8003FD98(Object *obj, s32 anim, s32 speed);
void func_8003FE34(Object *obj, s32 anim, s32 speed);
void func_8003FF54(Object *obj, s32 anim, s32 speed);
void func_800400D8(Object *obj, s32 anim, s32 speed, f32 time, s32 arg4);
u8 *func_80040184(s32 slot, Unk_8001B5A4 *model, u8 *dl);
u8 *func_800411C0(s32 slot, Unk_8001B5A4 *model);

#endif
