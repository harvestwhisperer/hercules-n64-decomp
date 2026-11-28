#ifndef SRC_GAME_GFX_MODEL_H
#define SRC_GAME_GFX_MODEL_H

#include "ultra64.h"
#include "types/model.h"
#include "types/ska.h"
#include "types/object.h"

void CheckRdramAddr(s32 addr);
SkaAnim *SkaAnim_Create(ModelHeader *model);
void ModelActor_Draw(Object *obj);
void Obj_DrawAttached(Object *obj);
void ModelActor_DrawAttached(Object *obj);
void Model_SetRgba16Repeat(s32 arg0);
void ModelActor_Destroy(Object *obj);
Object *ModelActor_Create(s32 model, s32 x, s32 y, s32 z);
s32 ModelActor_AnimLoop(Object *obj);
s32 ModelActor_AnimOnce(Object *obj);
s32 ModelActor_AnimSetFraction(Object *obj, f32 t);
s32 ModelActor_AnimSetRange(Object *obj, s32 value, s32 lo, s32 hi);
void ModelActor_SetAnim(Object *obj, s32 anim, s32 speed);
void ModelActor_StartAnim(Object *obj, s32 anim, s32 speed);
void ModelActor_RestartAnim(Object *obj, s32 anim, s32 speed);
void ModelActor_RewindAnim(Object *obj);
void ModelActor_SwitchAnim(Object *obj, s32 anim, s32 speed);
void ModelActor_SwitchAnimBlend(Object *obj, s32 anim, s32 speed, s32 offset, f32 blend);
void ModelActor_SetAnimAt(Object *obj, s32 anim, s32 speed, f32 frame, f32 blend);
u8 *Model_Convert(s32 slot, ModelHeader *model, u8 *dl);
u8 *Model_ConvertMode2(s32 slot, ModelHeader *model, u8 *dl);
Gfx *func_80042004(Gfx *dl, s32 flags);
s32 Obj_OutsideCameraBox(Object *obj, f32 range);

#endif
