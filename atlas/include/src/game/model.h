#ifndef SRC_GAME_MODEL_H
#define SRC_GAME_MODEL_H

#include "ultra64.h"
#include "types/unknown.h"
#include "types/object.h"

void CheckRdramAddr(s32 addr);
Unk_80042120 *SkaAnim_Create(Unk_8001B5A4 *model);
void ModelActor_Draw(Object *obj);
void func_8003EF08(Object *obj);
void func_8003F3F4(Object *obj);
void func_8003F874(s32 arg0);
void ModelActor_Destroy(Object *obj);
Object *ModelActor_Create(s32 model, s32 x, s32 y, s32 z);
s32 ModelActor_AnimLoop(Object *obj);
s32 ModelActor_AnimOnce(Object *obj);
s32 func_8003FB64(Object *obj, f32 t);
s32 func_8003FC00(Object *obj, s32 value, s32 lo, s32 hi);
void ModelActor_SetAnim(Object *obj, s32 anim, s32 speed);
void func_8003FD98(Object *obj, s32 anim, s32 speed);
void ModelActor_RestartAnim(Object *obj, s32 anim, s32 speed);
void func_8003FED4(Object *obj);
void func_8003FF54(Object *obj, s32 anim, s32 speed);
void func_80040014(Object *obj, s32 anim, s32 speed, s32 offset, f32 blend);
void func_800400D8(Object *obj, s32 anim, s32 speed, f32 frame, f32 blend);
u8 *Model_Convert(s32 slot, Unk_8001B5A4 *model, u8 *dl);
u8 *Model_ConvertMode2(s32 slot, Unk_8001B5A4 *model, u8 *dl);
Gfx *func_80042004(Gfx *dl, s32 flags);
s32 Obj_OutsideCameraBox(Object *obj, f32 range);

#endif
