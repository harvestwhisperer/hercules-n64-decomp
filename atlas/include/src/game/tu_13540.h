#ifndef SRC_GAME_TU_13540_H
#define SRC_GAME_TU_13540_H

#include "ultra64.h"
#include "types/object.h"

s32 Obj_InViewRange(Object *obj, s32 range);
void Obj_SetDrawState(Object *obj);
s32 func_80012AB8(Object *obj);
void func_80012CE0(Object *obj);
s32 Obj_GetMtxWorldPos(Object *obj, f32 *pos, Mtx *mtx, s32 mtxIndex);
s32 func_80012E64(Object *obj);
s32 func_80013090(Object *obj);
s32 DrawTrailEffect(Object *obj);
s32 func_80014044(Object *obj);
s32 func_800143B4(Object *obj);
void SceneLights_Save(Object *obj);
s32 func_800145A8(Object *obj);
void Camera_SetViewRotation(Object *cam);
s32 func_80015190(Object *obj);
s32 func_80015450(Object *obj);
s32 DrawScreenGourQuad(s32 x0, s32 y0, s32 x1, s32 y1, u8 *c0, u8 *c1, u8 *c2, u8 *c3, s32 depth);
void DrawScreenRect(s32 x0, s32 y0, s32 x1, s32 y1, s32 depth, u8 *color);
s32 Draw3DSprite(Object *obj);
void func_80016044(Object *obj);
void DrawGourBall(f32 *pos, u8 *color, s32 n, s32 angle, f32 scale);

#endif
