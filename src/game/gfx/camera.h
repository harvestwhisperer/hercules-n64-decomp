#ifndef SRC_GAME_GFX_CAMERA_H
#define SRC_GAME_GFX_CAMERA_H

#include "ultra64.h"
#include "types/object.h"
#include "types/camera.h"
#include "types/math.h"

/* Camera table, by camera mode (Object.unk_28 of the camera). */
extern CameraMode gCameraModes[];
extern Vec3f gCameraHoldPos;  /* point the camera looks at */
extern s32 gCameraHoldFrames;    /* frames left of the look-at point gCameraHoldPos, -1 = none */
extern s32 gCameraHold;    /* look at gCameraHoldPos */

void Camera_UpdateAim(Object *cam);
void Camera_UpdateFirstPerson(Object *cam);
s32 Camera_BehindPlayerClear(void);
void Camera_UpdateFollow(Object *cam);
s32 Camera_ResolveBlockedView(f32 *from, f32 *to, s32 dist);
s32 Camera_RaysBlocked(f32 *from, f32 *to, MtxF *mtxOut, f32 *firstOut, f32 *alt);
void Camera_SetMode(Object *cam, s32 mode, s32 arg2);
void Camera_UpdateFromEyeSmooth(Object *cam);
void Camera_UpdateBoss(Object *cam);
void Camera_UpdateApproach(Object *cam);
s32 Camera_FindClearBehind(f32 *alt, Object *target, f32 *out);
void Camera_UpdateMoveToClear(Object *cam);
void Camera_UpdateFromEye(Object *cam);
s32 Camera_CanLockOn(s32 mode);
void Camera_Save(void);
void Camera_Restore(void);
void Camera_UseAreaCamera(s32 id);
void Camera_UpdateFixed(Object *obj);
void Camera_SetSectorPreset(s32 id);
void ModifyCamera(s32 idx);
void Camera_ResetDefault(void);

#endif
