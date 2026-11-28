#ifndef SRC_GAME_GFX_OBJDRAW_H
#define SRC_GAME_GFX_OBJDRAW_H

#include "ultra64.h"
#include "types/object.h"

/* Scene lights for Lights_Set: ambient color (r, g, b), light 1 direction (x, y, z) and color,
 * light 2 direction and color. */
extern s32 gSceneLights[15];

s32 Obj_InViewRange(Object *obj, s32 range);
void Obj_SetDrawState(Object *obj);
s32 Obj_DrawModel(Object *obj);
void Obj_FollowPlayerNode(Object *obj);
s32 Obj_GetMtxWorldPos(Object *obj, f32 *pos, Mtx *mtx, s32 mtxIndex);
s32 Obj_DrawModelF(Object *obj);
s32 Obj_DrawModelAnimTex(Object *obj);
s32 DrawTrailEffect(Object *obj);
s32 Obj_DrawModelProp(Object *obj);
s32 Obj_DrawModelPulse(Object *obj);
void SceneLights_Save(Object *obj);
s32 Sky_Draw(Object *obj);
void Camera_SetViewRotation(Object *cam);
s32 Obj_DrawModelScroll(Object *obj);
s32 Obj_DrawModelTile32(Object *obj);
s32 DrawScreenGourQuad(s32 x0, s32 y0, s32 x1, s32 y1, u8 *c0, u8 *c1, u8 *c2, u8 *c3, s32 depth);
void DrawScreenRect(s32 x0, s32 y0, s32 x1, s32 y1, s32 depth, u8 *color);
s32 Draw3DSprite(Object *obj);
void Obj_DrawDisc(Object *obj);
void DrawGourBall(f32 *pos, u8 *color, s32 n, s32 angle, f32 scale);

#endif
