#ifndef SRC_GAME_GFX_CAMERA_H
#define SRC_GAME_GFX_CAMERA_H

#include "ultra64.h"
#include "types/object.h"
#include "types/camera.h"
#include "types/math.h"

/* Camera table, by camera mode (Object.unk_28 of the camera). */
extern CameraMode gCameraModes[];
extern Vec3f D_800B5050;  /* point the camera looks at */
extern s32 D_800B5074;    /* frames left of the look-at point D_800B5050, -1 = none */
extern s32 D_800B53F8;    /* look at D_800B5050 */

void func_80029FE0(Object *cam);
void func_8002A230(Object *cam);
s32 func_8002A3A0(void);
void Camera_UpdateFollow(Object *cam);
s32 func_8002B1D8(f32 *from, f32 *to, s32 dist);
s32 Camera_RaysBlocked(f32 *from, f32 *to, MtxF *mtxOut, f32 *firstOut, f32 *alt);
void Camera_SetMode(Object *cam, s32 mode, s32 arg2);
void func_8002BD70(Object *cam);
void func_8002BFF4(Object *cam);
void func_8002C1C8(Object *cam);
s32 func_8002C4B4(f32 *alt, Object *target, f32 *out);
void func_8002C6B4(Object *cam);
void func_8002CB28(Object *cam);
s32 func_8002CD58(s32 mode);
void Camera_Save(void);
void Camera_Restore(void);
void Camera_UseAreaCamera(s32 id);
void Camera_UpdateFixed(Object *obj);
void Camera_SetSectorPreset(s32 id);
void ModifyCamera(s32 idx);
void Camera_ResetDefault(void);

#endif
