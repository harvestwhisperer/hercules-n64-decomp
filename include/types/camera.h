#ifndef TYPES_CAMERA_H
#define TYPES_CAMERA_H

/* Camera modes and presets. */

#include "ultra64.h"
#include "macros.h"
#include "types/object.h"

/* Camera table entry (src/game/gfx/camera .data): per-frame function of the object gSavedCamera. */
typedef struct CameraMode {
    /* 0x00 */ void (*update)(struct Object *obj);
    /* 0x04 */ s32 targetType;      /* >= 0: the camera follows the player object (type 13) */
    /* 0x08 */ s32 aimX;      /* copied to the camera's aimX (CameraVars) */
    /* 0x0C */ s32 aimY;      /* copied to the camera's aimY */
    /* 0x10 */ s32 aimZ;     /* copied to the camera's aimZ */
    /* 0x14 */ s32 dist[4];  /* distances, copied to sCameraDist0..sCameraDist3 */
    /* 0x24 */ s32 pitch;     /* copied to the camera's pitch (16-bit angle) */
    /* 0x28 */ s32 yaw;     /* copied to the camera's yaw (16-bit angle) */
    /* 0x2C */ s32 turnRate;     /* copied to the camera's turnRate */
    /* 0x30 */ s32 turnAngle;     /* copied to the camera's turnAngle */
} CameraMode;
SIZE_ASSERT(CameraMode, 0x34);

/* Camera preset (src/game/gfx/camera .data, 10 entries), applied to the camera table by ModifyCamera. */
typedef struct CameraPreset {
    /* 0x00 */ s16 dist[4];   /* distances (camera table dist) */
    /* 0x08 */ s16 pitch;      /* camera table pitch */
    /* 0x0A */ s16 yaw;      /* camera table yaw */
    /* 0x0C */ s16 turnRate;      /* camera table entry 2's turnRate */
    /* 0x0E */ s16 turnAngle;      /* camera table turnAngle */
    /* 0x10 */ s16 turnMinSpeed;     /* sCameraTurnMinSpeed */
    /* 0x12 */ s16 turnIdleFrames;     /* sCameraTurnIdleFrames */
} CameraPreset;
SIZE_ASSERT(CameraPreset, 0x14);

#endif
