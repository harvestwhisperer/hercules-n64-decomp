#include "common.h"
#include "ultra64.h"
#include "types/object.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static f32 sCameraSmoothTarget[3];
static s32 D_80145F1C;
static s32 D_80145F20[20];
Object *gDialogCamTargets[19]; /* dialog camera targets (DialogCam.obj, .obj2), set by their creators */
s32 D_80145FBC;
s32 sCameraDist0;
s32 sCameraDist1;
s32 sCameraDist2;
s32 sCameraDist3;
f32 sCameraClearPos[3];
s32 D_80145FDC;
s32 D_80145FE0[17];

#include "src/game/gfx/camera.h"
#include "src/game/core/main.h"
#include "src/game/math/mtxf.h"
#include "src/game/world/collision.h"
#include "src/game/core/cont.h"
#include "src/game/gfx/fade.h"
#include "src/game/world/object.h"
#include "src/game/math/quat.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/motion.h"
#include "src/game/world/actor.h"
#include "src/game/player/serena.h"
#include "types/camera.h"
#include "types/math.h"

/* Camera state saved with a checkpoint (copied by Camera_Save / Camera_Restore). */
extern Object gSavedCamera;
extern s32 gSavedCameraHold;
extern f32 gSavedCameraHoldPos[3];
extern s32 gSavedCameraAutoTurn;
extern s32 gSavedCameraRecenterBlocked;
extern s32 gSavedStickIdleFrames;
extern s32 gSavedCameraDist0, gSavedCameraDist1, gSavedCameraDist2, gSavedCameraDist3;
extern s32 gSavedCameraSnap;
extern s32 gSavedCameraBlockedFrames;

extern s32 gStickIdleFrames;
extern s32 gNearPlane;
extern s32 gCameraPreset;
extern s32 gRestorePlayerAlpha;
extern Object *gSegmentHitObject; /* object hit by Collision_SegmentBlocked */
extern s32 gAimPitch;
extern s32 gZHeldFrames;

CameraMode gCameraModes[20] = {
    { Camera_UpdateFollow, 0, 0, 0, 0, { 0, 0, 0, 0 }, 0, 0, 0, 0 },
    { Camera_UpdateFollow, 13, 0, 300, 0, { 800, 800, 800, 800 }, 1024, 32768, 4915, 24576 },
    { Camera_UpdateFollow, 13, 0, 300, 0, { 0, 0, 0, 0 }, 0, 32768, 1638, 21504 },
    { Camera_UpdateFirstPerson, 0, 0, 300, 0, { 0, 0, 0, 0 }, 0, 0, 0, 0 },
    { Camera_UpdateAim, 0, 0, 300, 0, { 0, 0, 0, 0 }, 0, 0, 0, 0 },
    {
        Camera_UpdateFollow,
        13,
        0,
        300,
        0,
        { 1800, 1800, 1800, 1800 },
        11520,
        32768,
        3276,
        21504,
    },
    { Camera_UpdateFollow, 13, 0, 300, 0, { 800, 800, 800, 800 }, 2184, 2457, 0, 12288 },
    { Camera_UpdateFollow, 13, 0, 300, 0, { 0, 0, 0, 0 }, 0, 32768, 21299, 21504 },
    {
        Camera_UpdateFollow,
        13,
        0,
        300,
        0,
        { 1600, 1400, 1200, 1000 },
        11008,
        32768,
        21299,
        21504,
    },
    { Camera_UpdateFollow, 13, 0, 300, 0, { 0, 0, 0, 0 }, 5461, 2457, 4915, 21504 },
    { Camera_UpdateFromEyeSmooth, -1, 0, 300, 0, { 0, 0, 0, 0 }, 2184, 2457, 0, 0 },
    { Camera_UpdateMoveToClear, -1, 0, 300, 0, { 0, 0, 0, 0 }, 1638, 1911, 0, 0 },
    { Camera_UpdateFromEye, -1, 0, 300, 0, { 0, 0, 0, 0 }, 1092, 1365, 0, 0 },
    { Camera_UpdateFollow, -1, 0, 180, 0, { 380, 380, 380, 380 }, 2816, 0, 27852, 0 },
    { Camera_UpdateFollow, -1, 0, 180, 0, { 800, 800, 800, 800 }, 2816, 12288, 27852, 0 },
    { Camera_UpdateFollow, -1, 0, 300, 0, { 380, 380, 380, 380 }, 2816, 0, 27852, 0 },
    { Camera_UpdateFollow, -1, 0, 349, 0, { 1640, 1640, 1640, 1640 }, 4544, 0, 27852, 0 },
    { Camera_UpdateFollow, -1, 0, 250, 0, { 400, 400, 400, 400 }, -2048, 0, 27852, 0 },
    { Camera_UpdateApproach, -1, 0, 300, 0, { 0, 0, 0, 0 }, 2184, 2457, 0, 0 },
    { Camera_UpdateBoss, -1, 0, 300, 0, { 0, 0, 0, 0 }, 2184, 2457, 0, 0 },
};
Vec3f gCameraHoldPos = { 0.0f, 0.0f, 0.0f }; /* point the camera looks at */
static s32 sCameraTurnMinSpeed = 30;
static s32 sCameraTurnIdleFrames = 13;
static s32 sCameraBlockedFrames = 0;
static s32 sCameraRecenterBlocked = 0;
static s32 sCameraReturnMode = -1;
static u32 D_800B5070 = 0;
s32 gCameraHoldFrames = -1; /* frames left of the look-at point gCameraHoldPos, -1 = none */
static s32 sCameraTookControl = 0;
static CameraPreset gCameraPresets[10] = {
    { { 880, 860, 840, 820 }, 1088, -32768, 2785, 21504, 30, 10 },
    { { 710, 710, 710, 710 }, 2000, -32768, 3276, 21504, 1, 0 },
    { { 1313, 1313, 1313, 1313 }, 5312, -32768, 2785, 21504, 30, 10 },
    { { 1313, 1313, 1313, 1313 }, 7232, -32768, 2785, 21504, 30, 10 },
    { { 790, 790, 790, 790 }, -64, -32768, 2785, 21504, 30, 10 },
    { { 850, 850, 850, 850 }, 1000, -32768, 2785, 21504, 30, 10 },
    { { 500, 500, 500, 500 }, 0, -32768, 3276, 21504, 1, 0 },
    { { 880, 860, 840, 820 }, 6584, -32768, 3276, 21504, 30, 10 },
    { { 880, 860, 840, 820 }, 1088, -32768, 4096, 21504, 1, 0 },
    { { 710, 710, 710, 710 }, 2000, -32768, 3276, 21504, 1, 0 },
};
/* camera offsets, default */
static f32 sCameraOffsetsDefault[16][3] = {
    { 9e+02f, 0.0f, 0.0f },
    { -9e+02f, 0.0f, 0.0f },
    { 6.5e+02f, 0.0f, 0.0f },
    { -6.5e+02f, 0.0f, 0.0f },
    { 3.5e+02f, 0.0f, 0.0f },
    { -3.5e+02f, 0.0f, 0.0f },
    { 0.0f, 2e+02f, 0.0f },
    { 0.0f, -2e+02f, 0.0f },
    { 0.0f, 4.5e+02f, 0.0f },
    { 0.0f, -4.5e+02f, 0.0f },
    { 0.0f, 0.0f, 5e+02f },
    { 0.0f, 0.0f, 1e+03f },
    { 3e+02f, 3e+02f, 3e+02f },
    { -3e+02f, 3e+02f, 3e+02f },
    { 8e+02f, 8e+02f, 8e+02f },
    { -8e+02f, 8e+02f, 8e+02f },
};
/* camera offsets, presets 1 and 6 */
static f32 sCameraOffsetsAlt[16][3] = {
    { 3e+02f, 0.0f, 0.0f },
    { -3e+02f, 0.0f, 0.0f },
    { 6e+02f, 0.0f, 0.0f },
    { -6e+02f, 0.0f, 0.0f },
    { 1e+03f, 0.0f, 0.0f },
    { -1e+03f, 0.0f, 0.0f },
    { 0.0f, 2e+02f, 0.0f },
    { 0.0f, 4.5e+02f, 0.0f },
    { 0.0f, 7e+02f, 0.0f },
    { 0.0f, -2e+02f, 0.0f },
    { 0.0f, 0.0f, 5e+02f },
    { 0.0f, 0.0f, 1e+03f },
    { 3e+02f, 3e+02f, 3e+02f },
    { -3e+02f, 3e+02f, 3e+02f },
    { 8e+02f, 8e+02f, 8e+02f },
    { -8e+02f, 8e+02f, 8e+02f },
};
/* camera offsets when facing away from the player */
static f32 sCameraOffsetsBehind[16][3] = {
    { 0.0f, 2e+02f, 0.0f },
    { 0.0f, 4e+02f, 0.0f },
    { 0.0f, 6e+02f, 0.0f },
    { 0.0f, 8e+02f, 0.0f },
    { 1e+02f, 0.0f, 0.0f },
    { -1e+02f, 0.0f, 0.0f },
    { 3e+02f, 0.0f, 0.0f },
    { -3e+02f, 0.0f, 0.0f },
    { 6.5e+02f, 0.0f, 0.0f },
    { -6.5e+02f, 0.0f, 0.0f },
    { 8e+02f, 0.0f, 0.0f },
    { -8e+02f, 0.0f, 0.0f },
    { 3e+02f, 3e+02f, 3e+02f },
    { -3e+02f, 3e+02f, 3e+02f },
    { 8e+02f, 8e+02f, 8e+02f },
    { -8e+02f, 8e+02f, 8e+02f },
};
static f32 (*sCameraOffsets)[3] = sCameraOffsetsDefault; /* current camera offsets (sCameraOffsetsDefault or sCameraOffsetsAlt) */
/* ray offsets of Camera_RaysBlocked */
static f32 sCameraRayOffsets[9][3] = {
    { 0.0f, 0.0f, 0.0f },
    { 4e+01f, 4e+01f, 4e+01f },
    { 4e+01f, 4e+01f, -4e+01f },
    { -4e+01f, 4e+01f, -4e+01f },
    { -4e+01f, 4e+01f, 4e+01f },
    { 4e+01f, -4e+01f, 4e+01f },
    { 4e+01f, -4e+01f, -4e+01f },
    { -4e+01f, -4e+01f, -4e+01f },
    { -4e+01f, -4e+01f, 4e+01f },
};
static u32 D_800B53F4 = 1;
s32 gCameraHold = 0; /* look at gCameraHoldPos */
static s32 sCameraAutoTurn = 0;
static u32 D_800B5400[4] = { 0, 0x3F800000, 0, 0 };
s32 gLevelLowestY = -3000; /* lowest point of the level (LevelBounds_AddModel) */
static u32 D_800B5414[25] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0x3F800000, 0, 0, 0xBF800000, 0, 0x3F800000, 0, 0, 0xBF800000, 0, 0, 0,
    0, 0x3F800000, 0, 0, 0xBF800000,
};

/* Per-frame function: the stick turns the player (pitch -7000..9000); the camera moves to the
 * player's head (y + 300) and eases to its angles. */
void Camera_UpdateAim(Object *cam) {
    s32 stick;
    s32 mag;
    f32 fov;

    Obj_SavePos(cam);
    stick = gContStickX[CONTROLLER_1];
    fov = 27.0f;
    mag = ABS(stick);
    gCameraFov = fov;
    if (mag > 10) {
        gPlayer->rotY += (stick >> 2) * 10;
    }
    stick = gContStickY[CONTROLLER_1];
    mag = ABS(stick);
    if (mag > 10) {
        gPlayer->rotX -= (stick >> 2) * 10;
    }
    gPlayer->rotX = WrapAngleS16(gPlayer->rotX);
    if (gPlayer->rotX < -7000) {
        gPlayer->rotX = -7000;
    }
    if (gPlayer->rotX > 9000) {
        gPlayer->rotX = 9000;
    }
    gAimPitch = -gPlayer->rotX;
    gAimGaugePitch = (gPlayer->rotX - -7000.0f) / 16000.0f;
    cam->worldPos[0] += DivPow2Away(gPlayer->worldPos[0] - cam->worldPos[0], 0);
    cam->worldPos[1] += DivPow2Away(gPlayer->worldPos[1] + 300.0f - cam->worldPos[1], 0);
    cam->worldPos[2] += DivPow2Away(gPlayer->worldPos[2] - cam->worldPos[2], 0);
    cam->rotX = AngleApproach(gPlayer->rotX, cam->rotX, 2);
    cam->rotY = AngleApproach(gPlayer->rotY, cam->rotY, 3);
    Camera_SetViewRotation(cam);
    Player_FindAimTarget(cam, 14, 30);
    cam->rotX = WrapAngleS16(cam->rotX);
}

/* Per-frame function: the stick turns the player (pitch -7000..9000); the camera sits at the
 * player's head and eases to its angles. */
void Camera_UpdateFirstPerson(Object *cam) {
    Obj_SavePos(cam);
    gCameraFov = 40.0f;
    gPlayer->rotY += DivPow2(gContStickX[CONTROLLER_1], 3) * 80;
    gPlayer->rotX -= DivPow2(gContStickY[CONTROLLER_1], 3) * 80;
    if (gPlayer->rotX < -7000) {
        gPlayer->rotX = -7000;
    }
    if (gPlayer->rotX > 9000) {
        gPlayer->rotX = 9000;
    }
    gAimPitch = -gPlayer->rotX;
    gAimGaugePitch = (gPlayer->rotX - -7000.0f) / 16000.0f;
    cam->worldPos[0] = gPlayer->worldPos[0];
    cam->worldPos[1] = gPlayer->worldPos[1] + 300.0f;
    cam->worldPos[2] = gPlayer->worldPos[2];
    cam->rotX = AngleApproach(gPlayer->rotX, cam->rotX, 2);
    cam->rotY = AngleApproach(gPlayer->rotY, cam->rotY, 3);
    Camera_SetViewRotation(cam);
    cam->rotX = WrapAngleS16(cam->rotX);
}

/* Whether the point behind the player at the first camera distance has a clear view of the
 * player. */
s32 Camera_BehindPlayerClear(void) {
    f32 pos[3];

    pos[0] = gPlayer->worldPos[0] + MulSin(-sCameraDist0, gPlayer->rotY);
    pos[1] = gPlayer->worldPos[1] + 300.0f;
    pos[2] = gPlayer->worldPos[2] + MulCos(-sCameraDist0, gPlayer->rotY);
    return Collision_SegmentBlocked((Vec3f *)pos, (Vec3f *)gPlayer->worldPos) == 0;
}

/* Per-frame function of the follow modes (camera table default): picks the camera distance and the
 * turn rate from the mode and the player's speed, handles the mode changes (look-behind 7/8, free
 * 9, the C-button view), orbits around the target with quaternion slerps towards the wanted pitch
 * (pitch) and yaw (yaw + target heading), and pulls in when Camera_ResolveBlockedView finds the
 * view blocked. */
void Camera_UpdateFollow(Object *cam) {
    f32 ofs[3];
    f32 out[3];
    MtxF m;
    MtxF rx;
    MtxF rot;
    f32 unused1[4];
    f32 dir[3];
    f32 aim[3];
    f32 qa[4];
    f32 qb[4];
    f32 q[4];
    f32 unused2[12];
    f32 qYaw[4];
    f32 qPitch[4];
    s32 diff;
    Object *target;
    s32 speed;
    s32 angle;
    s32 pitch;
    s32 yaw;
    s32 dirPitch;
    s32 dirYaw;
    f32 dist;
    f32 tYaw;
    f32 tPitch;
    f32 rate;

    speed = Vec3_Distance(gPlayer->prevPos, gPlayer->worldPos);
    Obj_SavePos(cam);
    if (60 / gDeltaFrames * 2 < gZHeldFrames && !gDemoPlaying && !cam->vars.camera.snap) {
        Camera_SetMode(gCamera, 9, 0);
    }
    if (gContHeld[CONTROLLER_1] & B_BUTTON) {
        gCameraHold = 1;
        gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
        gCameraHoldFrames = 80;
    }
    if (gCameraHold) {
        if (gCameraHoldFrames >= 0 && --gCameraHoldFrames < 0) {
            gCameraHoldFrames = -1;
            gCameraHold = 0;
        }
        if (Vec3_Distance(&gCameraHoldPos.x, gPlayer->worldPos) > 150.0f) {
            gCameraHoldFrames = -1;
            gCameraHold = 0;
        }
    }
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    switch (cam->unk_28) {
        case 8:
            angle = WrapAngleS16(cam->rotY - gPlayer->rotY);
            diff = ABS(angle);
            if (diff < 0x200) {
                Camera_SetMode(gCamera, 5, 0);
                return;
            }
            if (speed >= 6) {
                Camera_SetMode(gCamera, 5, 0);
                return;
            }
            break;
        case 7:
            angle = WrapAngleS16(cam->rotY - gPlayer->rotY);
            diff = ABS(angle);
            if (diff < 0x200) {
                if (!gDialogActive && (gContHeld[CONTROLLER_1] & Z_TRIG) && !gDemoPlaying) {
                    Camera_SetMode(gCamera, 9, 0);
                    return;
                }
                Camera_SetMode(gCamera, 2, 0);
                return;
            }
            if (gCameraHold) {
                Camera_SetMode(gCamera, 2, 0);
                return;
            }
            break;
        case 9:
            if (!(gContHeld[CONTROLLER_1] & Z_TRIG) && !gDemoPlaying) {
                Camera_SetMode(gCamera, 2, 0);
                return;
            }
            break;
        case 2:
        case 5:
            angle = WrapAngleS16(cam->rotY - gPlayer->rotY);
            diff = ABS(angle);
            if (gPlayer->vars.player.groundState != 1 && (gPlayer->vars.player.actionState == 0 || gPlayer->vars.player.actionState == 8) &&
                !gDialogActive && !gFadeState && (gContHeld[CONTROLLER_1] & Z_TRIG) && !gDemoPlaying &&
                !(gCameraPreset == 8 || gCameraPreset == 9)) {
                if (!gCameraHold) {
                    if (gCamera->unk_28 == 2) {
                        Camera_SetMode(gCamera, 7, 0);
                        if (!Camera_BehindPlayerClear()) {
                            sCameraRecenterBlocked = 1;
                        }
                    } else {
                        Camera_SetMode(gCamera, 8, 0);
                    }
                } else {
                    sCameraRecenterBlocked = 1;
                }
                if (sCameraRecenterBlocked) {
                    sCameraRecenterBlocked = 1;
                    if (cam->vars.camera.target != NULL) {
                        target = cam->vars.camera.target;
                    } else {
                        fatal_error("Unknown camera target obj99\n");
                    }
                    cam->vars.camera.jumpToClear = Camera_FindClearBehind(gCamera->worldPos, target, sCameraClearPos);
                    Camera_SetMode(gCamera, 11, 0);
                    gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
                }
                return;
            }
            if (cam->vars.camera.turnAngle < diff || speed < sCameraTurnMinSpeed) {
                if (gStickIdleFrames > sCameraTurnIdleFrames && !gCameraHold) {
                    sCameraAutoTurn = 1;
                    cam->vars.camera.turnRate = gCameraModes[cam->unk_28].turnRate;
                } else {
                    sCameraAutoTurn = 0;
                    cam->vars.camera.turnRate = 0;
                }
            } else if (!gCameraHold) {
                sCameraAutoTurn = 0;
                gStickIdleFrames = 0;
                cam->vars.camera.turnRate = gCameraModes[cam->unk_28].turnRate;
            }
            break;
        case 6:
            angle = WrapAngleS16(cam->rotY - gPlayer->rotY);
            diff = ABS(angle);
            if (cam->vars.camera.turnAngle < diff || speed < sCameraTurnMinSpeed || gCameraHold) {
                sCameraAutoTurn = 0;
                cam->vars.camera.turnRate = 0;
            } else {
                cam->vars.camera.turnRate = gCameraModes[cam->unk_28].turnRate;
            }
            break;
        case 1:
            /* diff is not set on this path */
            if ((cam->vars.camera.turnAngle < diff && speed >= 6) || gCameraHold) {
                sCameraAutoTurn = 0;
                cam->vars.camera.turnRate = 0;
            } else {
                cam->vars.camera.turnRate = gCameraModes[cam->unk_28].turnRate;
            }
            break;
        default:
            cam->vars.camera.turnRate = 0x8000;
            break;
    }

    if (cam->vars.camera.target != NULL) {
        target = cam->vars.camera.target;
        aim[0] = target->worldPos[0] + cam->vars.camera.aimX;
        aim[1] = target->worldPos[1] + cam->vars.camera.aimY;
        aim[2] = target->worldPos[2] + cam->vars.camera.aimZ;
        pitch = cam->vars.camera.pitch;
        yaw = (cam->vars.camera.yaw + target->rotY) & 0xFFFF;
        if (target == gPlayer) {
            if (cam->unk_28 == 2 && cam->vars.camera.turnAngle < diff) {
                if (speed > 60) {
                    cam->vars.camera.wantedDist = sCameraDist0 + (sCameraDist0 >> 2);
                } else if (speed > 30) {
                    cam->vars.camera.wantedDist = sCameraDist1 + (sCameraDist1 >> 2);
                } else if (speed > 5) {
                    cam->vars.camera.wantedDist = sCameraDist2 + (sCameraDist2 >> 2);
                } else {
                    cam->vars.camera.wantedDist = sCameraDist3 + (sCameraDist3 >> 2);
                }
            } else if (speed > 60) {
                cam->vars.camera.wantedDist = sCameraDist3;
            } else if (speed > 30) {
                cam->vars.camera.wantedDist = sCameraDist2;
            } else if (speed > 5) {
                cam->vars.camera.wantedDist = sCameraDist1;
            } else {
                cam->vars.camera.wantedDist = sCameraDist0;
            }
        } else {
            cam->vars.camera.wantedDist = sCameraDist0;
        }
    } else {
        fatal_error("Unknown camera target object!\n");
    }
    if (!gCameraHold) {
        if (cam->unk_28 == 13) {
            cam->vars.camera.dist += (cam->vars.camera.wantedDist - cam->vars.camera.dist) >> 1;
        } else {
            cam->vars.camera.dist += (cam->vars.camera.wantedDist - cam->vars.camera.dist) >> 4;
        }
    }
    ofs[0] = 0.0f;
    ofs[1] = 0.0f;
    ofs[2] = cam->vars.camera.dist;
    if (cam->vars.camera.snap || gCameraSnap) {
        mtxf_rotate_y(m.m, yaw * 3.1415927f / 32768.0f);
        mtxf_rotate_x(rx.m, -pitch * 3.1415927f / 32768.0f);
        mtxf_premul(m.m, rx.m);
        dir[0] = ofs[0] * m.m[0][0] + ofs[1] * m.m[1][0] + ofs[2] * m.m[2][0] + (f64)m.m[3][0];
        dir[1] = ofs[0] * m.m[0][1] + ofs[1] * m.m[1][1] + ofs[2] * m.m[2][1] + (f64)m.m[3][1];
        dir[2] = ofs[0] * m.m[0][2] + ofs[1] * m.m[1][2] + ofs[2] * m.m[2][2] + (f64)m.m[3][2];
        dir[0] += aim[0];
        dir[1] += aim[1];
        dir[2] += aim[2];
    } else {
        dir[0] = cam->vars.camera.offsetX;
        dir[1] = cam->vars.camera.offsetY;
        dir[2] = cam->vars.camera.offsetZ;
    }
    rate = cam->vars.camera.turnRate;
    tYaw = rate / 32768.0f;
    rate = gCameraModes[cam->unk_28].turnRate;
    tPitch = rate / 32768.0f;
    dist = sqrtf(dir[0] * dir[0] + dir[2] * dir[2]);
    dirPitch = atan2s(dir[1], dist);
    dirYaw = atan2s(dir[0], dir[2]);
    if (cam->unk_28 == 9) {
        yaw = dirYaw;
    }
    if (cam->vars.camera.snap || gCameraSnap) {
        dirYaw = yaw;
        dirPitch = pitch;
        cam->vars.camera.snap = 0;
        gCameraSnap = 0;
    }
    if (gCameraHold) {
        tPitch = tYaw;
    }
    eulertoquat(-pitch, 0, 0, qa, 1);
    eulertoquat(-dirPitch, 0, 0, qb, 1);
    quatslerp(qb, qa, tPitch, qPitch);
    eulertoquat(0, yaw, 0, qa, 1);
    eulertoquat(0, dirYaw, 0, qb, 1);
    quatslerp(qb, qa, tYaw, qYaw);
    quatmul(qYaw, qPitch, q);
    quattomatrix(q, rot.m);
    out[0] = ofs[0] * rot.m[0][0] + ofs[1] * rot.m[1][0] + ofs[2] * rot.m[2][0] + (f64)rot.m[3][0];
    out[1] = ofs[0] * rot.m[0][1] + ofs[1] * rot.m[1][1] + ofs[2] * rot.m[2][1] + (f64)rot.m[3][1];
    out[2] = ofs[0] * rot.m[0][2] + ofs[1] * rot.m[1][2] + ofs[2] * rot.m[2][2] + (f64)rot.m[3][2];
    cam->worldPos[0] = out[0] + aim[0];
    cam->worldPos[1] = out[1] + aim[1];
    cam->worldPos[2] = out[2] + aim[2];
    if (!gDialogActive && Camera_ResolveBlockedView(gCamera->worldPos, aim, speed) >= 2) {
        Obj_RestorePos(cam);
        out[0] = cam->worldPos[0] - aim[0];
        out[1] = cam->worldPos[1] - aim[1];
        out[2] = cam->worldPos[2] - aim[2];
        gCameraHold = 1;
        gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
    }
    dist = sqrtf(out[0] * out[0] + out[2] * out[2]);
    cam->rotY = atan2s(-out[0], -out[2]);
    cam->rotX = atan2s(-out[1], dist);
    cam->rotZ = 0;
    Camera_SetViewRotation(cam);
    cam->vars.camera.offsetX = out[0];
    cam->vars.camera.offsetY = out[1];
    cam->vars.camera.offsetZ = out[2];
}

/* Checks the view from `from` to `to` (Camera_RaysBlocked) and counts blocked frames in sCameraBlockedFrames.
 * While blocked, tries the 16 camera offsets of sCameraOffsets (sCameraOffsetsBehind when the camera faces away
 * from the player), scaled by dist / 70 (0.55..1). Returns 0 when clear; 2 when an offset is clear
 * (its first ray start goes to sCameraClearPos; unless sCameraAutoTurn, the camera switches to mode 11);
 * 1 when none is (the camera returns to mode 2); 3 when blocked with sCameraAutoTurn == 1. */
s32 Camera_ResolveBlockedView(f32 *from, f32 *to, s32 dist) {
    f32 start[3];
    f32 ofs[3];
    f32 p[3];
    f32 first[3];
    MtxF m;
    MtxF m2;
    f32 t;
    f32 scale;
    f32 (*table)[3];
    s32 angle;
    s32 retry = FALSE;
    s32 i = 0; /* blocked flag, then the offset index */
    s32 result = 0;

    t = dist / 70.0f;
    start[0] = from[0];
    start[1] = from[1];
    start[2] = from[2];
    if (t < 0.55f) {
        scale = 0.55f;
    } else if (t > 1.0f) {
        scale = 1.0f;
    } else {
        scale = t;
    }
    if (Camera_RaysBlocked(from, to, &m, first, NULL)) {
        sCameraBlockedFrames++;
        i++;
        if (sCameraBlockedFrames > 0) {
            retry = TRUE;
        }
    }
    if (i == 0) {
        sCameraBlockedFrames = 0;
    }
    if (sCameraBlockedFrames != 0 && sCameraAutoTurn == 1) {
        result = 3;
    }
    if (retry) {
        result = 1;
        angle = WrapAngleS16(gCamera->rotY - gPlayer->rotY);
        if (angle < 0) {
            angle = -angle;
        }
        if (angle > 0x7000) {
            table = sCameraOffsetsBehind;
        } else {
            table = sCameraOffsets;
        }
        for (i = 0; i < 16; i++) {
            ofs[0] = table[i][0] * scale;
            ofs[1] = table[i][1] * scale;
            ofs[2] = table[i][2] * scale;
            p[0] = ofs[0] * m.m[0][0] + ofs[1] * m.m[1][0] + ofs[2] * m.m[2][0];
            p[1] = ofs[0] * m.m[0][1] + ofs[1] * m.m[1][1] + ofs[2] * m.m[2][1];
            p[2] = ofs[0] * m.m[0][2] + ofs[1] * m.m[1][2] + ofs[2] * m.m[2][2];
            p[0] += start[0];
            p[1] += start[1];
            p[2] += start[2];
            if (!Camera_RaysBlocked(p, to, &m2, first, from)) {
                result = 2;
                if (sCameraAutoTurn == 0) {
                    sCameraBlockedFrames = 0;
                    Camera_SetMode(gCamera, 11, 0);
                    gCameraHold = 1;
                    gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
                }
                sCameraClearPos[0] = first[0];
                sCameraClearPos[1] = first[1];
                sCameraClearPos[2] = first[2];
                break;
            }
        }
    }
    if (result == 1) {
        sCameraRecenterBlocked = 0;
        gCamera->unk_28 = -1;
        Camera_SetMode(gCamera, 2, 1);
        if (!gWarpActive) {
            Player_GiveControl(gPlayer);
        }
    }
    return result;
}

/* Tests the view from `from` to `to` along nine rays offset by sCameraRayOffsets (rotated to the view
 * direction). Returns 0 when all are clear, else 1 + the first blocked ray (1 also when the first
 * ray's end cannot see `alt`). Optionally returns the view rotation and the first ray's start. */
s32 Camera_RaysBlocked(f32 *from, f32 *to, MtxF *mtxOut, f32 *firstOut, f32 *alt) {
    f32 ofs[3];
    f32 p[3];
    f32 d[3];
    f32 start[3];
    MtxF m;
    MtxF rx;
    f32 dist;
    s32 yaw;
    s32 pitch;
    s32 i;
    s32 blocked = 0;

    start[0] = from[0];
    start[1] = from[1];
    start[2] = from[2];
    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    yaw = atan2s(d[0], d[2]) & 0xFFFF;
    pitch = atan2s(d[1], dist) & 0xFFFF;
    mtxf_rotate_y(m.m, yaw * 3.1415927f / 32768.0f);
    mtxf_rotate_x(rx.m, pitch * 3.1415927f / 32768.0f);
    mtxf_premul(m.m, rx.m);
    for (i = 0; i < 9; i++) {
        ofs[0] = sCameraRayOffsets[i][0];
        ofs[1] = sCameraRayOffsets[i][1];
        ofs[2] = sCameraRayOffsets[i][2];
        p[0] = ofs[0] * m.m[0][0] + ofs[1] * m.m[1][0] + ofs[2] * m.m[2][0];
        p[1] = ofs[0] * m.m[0][1] + ofs[1] * m.m[1][1] + ofs[2] * m.m[2][1];
        p[2] = ofs[0] * m.m[0][2] + ofs[1] * m.m[1][2] + ofs[2] * m.m[2][2];
        p[0] += start[0];
        p[1] += start[1];
        p[2] += start[2];
        if (i == 0) {
            if (firstOut != NULL) {
                firstOut[0] = p[0];
                firstOut[1] = p[1];
                firstOut[2] = p[2];
            }
            if (alt != NULL && Collision_SegmentBlocked((Vec3f *)p, (Vec3f *)alt)) {
                blocked = 1;
                break;
            }
        }
        if (Collision_SegmentBlocked((Vec3f *)p, (Vec3f *)to)) {
            blocked = i + 1;
            break;
        }
    }
    if (mtxOut != NULL) {
        *mtxOut = m;
    }
    return blocked;
}

/* Switches the camera to a mode of the camera table; arg2 == 1 also resets dist. */
void Camera_SetMode(Object *cam, s32 mode, s32 arg2) {
    s32 prev = cam->unk_28;

    if (mode == prev) {
        return;
    }
    if (cam->vars.camera.snap != 0) {
        arg2 = 1;
    }
    sCameraReturnMode = prev;
    if (prev == 7) {
        sCameraReturnMode = 2;
    }
    cam->vars.camera.prevMode = cam->unk_28;
    cam->unk_28 = mode;
    cam->update = gCameraModes[mode].update;
    if (gPlayer != NULL && mode != 4) {
        gPlayer->rotX = 0;
    }
    gNearPlane = 50;
    if (mode == 3) {
        cam->rotX = gPlayer->rotX;
        cam->rotY = gPlayer->rotY;
        cam->rotZ = gPlayer->rotZ;
    }
    switch (mode) {
        case 0:
            cam->worldPos[0] = 0.0f;
            cam->rotZ = cam->rotX = cam->rotY = 0;
            cam->rotX = -0x800;
            cam->worldPos[1] = 2000.0f;
            cam->worldPos[2] = -20000.0f;
            cam->unk_E4 = gPlayer->worldPos[0];
            cam->unk_E8 = gPlayer->worldPos[1];
            cam->unk_EC = gPlayer->worldPos[2];
            cam->vars.camera.aimX = 1100;
            cam->vars.camera.target = NULL;
            cam->vars.camera.aimY = 0;
            cam->vars.camera.aimZ = 5000;
            cam->vars.camera.dist = 1000;
            cam->vars.camera.pitch = -0x800;
            cam->vars.camera.offsetX = 300;
            cam->vars.camera.offsetY = 1000;
            cam->vars.camera.offsetZ = 5000;
            break;
        case 10:
            if (cam->vars.camera.eye == NULL) {
                cam->vars.camera.eye = Obj_FindType(OBJ_TYPE_PLAYER, NULL);
            }
            cam->vars.camera.lookHeight = gCameraModes[2].aimY;
            cam->vars.camera.aimX = gCameraModes[mode].aimX;
            cam->vars.camera.aimY = gCameraModes[mode].aimY;
            cam->vars.camera.aimZ = gCameraModes[mode].aimZ;
            cam->vars.camera.firstFrame = 1;
            break;
        case 11:
        case 19:
            break;
        case 12:
            cam->vars.camera.target = Obj_FindType(OBJ_TYPE_PLAYER, NULL);
            cam->vars.camera.eye = gCamera;
            cam->vars.camera.lookHeight = gCameraModes[2].aimY;
            cam->vars.camera.aimX = gCameraModes[mode].aimX;
            cam->vars.camera.aimY = gCameraModes[mode].aimY;
            cam->vars.camera.aimZ = gCameraModes[mode].aimZ;
            break;
        case 18:
            cam->vars.camera.pitchSettled = 0;
            cam->vars.camera.yawSettled = 0;
            gCamera->vars.camera.lookHeight = gCameraModes[2].aimY;
            cam->vars.camera.aimX = gCameraModes[mode].aimX;
            cam->vars.camera.aimY = gCameraModes[mode].aimY;
            cam->vars.camera.aimZ = gCameraModes[mode].aimZ;
            break;
        default:
            cam->vars.camera.firstFrame = 1;
            if (mode == 2) {
                cam->vars.camera.turnRate = gCameraModes[cam->unk_28].turnRate;
                cam->vars.camera.turnAngle = gCameraModes[cam->unk_28].turnAngle;
            } else {
                cam->vars.camera.turnRate = gCameraModes[mode].turnRate;
                cam->vars.camera.turnAngle = gCameraModes[mode].turnAngle;
            }
            if (gCameraModes[mode].targetType >= 0) {
                cam->vars.camera.target = Obj_FindType(OBJ_TYPE_PLAYER, NULL);
            }
            cam->vars.camera.aimX = gCameraModes[mode].aimX;
            cam->vars.camera.aimY = gCameraModes[mode].aimY;
            cam->vars.camera.aimZ = gCameraModes[mode].aimZ;
            if (arg2 == 1) {
                cam->vars.camera.dist = gCameraModes[mode].dist[0];
            }
            cam->vars.camera.snap = arg2;
            if (sCameraTookControl) {
                Player_GiveControl(gPlayer);
                sCameraTookControl = 0;
            }
            if (mode == 7 || mode == 8) {
                Player_TakeControl(gPlayer);
                sCameraTookControl = 1;
                gCameraHold = 1;
                sCameraAutoTurn = 0;
            }
            switch (mode) {
                case 9:
                    cam->vars.camera.wantedDist = sCameraDist3 = sCameraDist2 = sCameraDist1 = sCameraDist0 =
                        gCameraModes[9].dist[0] - 100;
                    break;
                case 2:
                case 7:
                default:
                    sCameraDist0 = gCameraModes[mode].dist[0];
                    sCameraDist1 = gCameraModes[mode].dist[1];
                    sCameraDist2 = gCameraModes[mode].dist[2];
                    sCameraDist3 = gCameraModes[mode].dist[3];
                    cam->vars.camera.wantedDist = gCameraModes[mode].dist[0];
                    break;
            }
            switch (mode) {
                case 13:
                    cam->vars.camera.pitch = gCameraModes[13].pitch;
                    if (cam->vars.camera.target->vid == MSLOT_HEPHAESTUS) {
                        cam->vars.camera.yaw = 0xC000;
                    } else {
                        cam->vars.camera.yaw = gCameraModes[13].yaw;
                    }
                    break;
                case 2:
                case 7:
                default:
                    cam->vars.camera.pitch = gCameraModes[mode].pitch;
                    cam->vars.camera.yaw = gCameraModes[mode].yaw;
                    break;
            }
            break;
    }
}

/* Per-frame function: camera at the object eye, looking at a smoothed position of target. */
void Camera_UpdateFromEyeSmooth(Object *cam) {
    Object *target = cam->vars.camera.target;
    Object *eye = cam->vars.camera.eye;
    f32 d[3];
    f32 unused[3];
    f32 dist;
    f32 dx, dy, dz;

    Obj_SavePos(cam);
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    cam->worldPos[0] = eye->worldPos[0];
    cam->worldPos[1] = eye->worldPos[1];
    cam->worldPos[2] = eye->worldPos[2];
    if (cam->vars.camera.firstFrame) {
        cam->vars.camera.firstFrame = 0;
        sCameraSmoothTarget[0] = target->worldPos[0];
        sCameraSmoothTarget[1] = target->worldPos[1];
        sCameraSmoothTarget[2] = target->worldPos[2];
    }
    sCameraSmoothTarget[0] += (target->worldPos[0] - sCameraSmoothTarget[0]) / 4.0f;
    sCameraSmoothTarget[1] += (target->worldPos[1] - sCameraSmoothTarget[1]) / 4.0f;
    sCameraSmoothTarget[2] += (target->worldPos[2] - sCameraSmoothTarget[2]) / 4.0f;
    d[0] = sCameraSmoothTarget[0] - cam->worldPos[0];
    d[1] = sCameraSmoothTarget[1] + cam->vars.camera.lookHeight - cam->worldPos[1];
    d[2] = sCameraSmoothTarget[2] - cam->worldPos[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    cam->rotY = atan2s(d[0], d[2]);
    cam->rotX = atan2s(d[1], dist);
    cam->rotZ = 0;
    dx = cam->worldPos[0] - sCameraSmoothTarget[0] - cam->vars.camera.aimX;
    dy = cam->worldPos[1] - sCameraSmoothTarget[1] - cam->vars.camera.aimY;
    dz = cam->worldPos[2] - sCameraSmoothTarget[2] - cam->vars.camera.aimZ;
    cam->vars.camera.dist = sqrtf(dx * dx + dy * dy + dz * dz + 1.0f);
    cam->vars.camera.offsetX = dx;
    cam->vars.camera.offsetY = dy;
    cam->vars.camera.offsetZ = dz;
    gCameraHold = 1;
    gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
    Camera_SetViewRotation(cam);
}

/* Per-frame function: camera beyond the player as seen from the boss, looking at the boss. */
void Camera_UpdateBoss(Object *cam) {
    Object *boss;
    Object *player;
    s32 camY;
    s32 lookY;
    f32 fov;
    f32 d[3];
    f32 dx, dz;
    f32 dist;
    s32 angle;
    s32 r;

    Obj_SavePos(cam);
    boss = gBoss;
    player = gPlayer;
    lookY = 800;
    fov = 55.0f;
    camY = -700;
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        player->alpha = 0xFF;
    }
    dx = player->worldPos[0] - boss->worldPos[0];
    dz = player->worldPos[2] - boss->worldPos[2];
    gCameraFov = fov;
    angle = atan2s(dx, dz);
    r = (s32)sqrtf(dx * dx + dz * dz) + 600;
    cam->worldPos[0] = MulSin(r, angle);
    cam->worldPos[1] = camY;
    cam->worldPos[2] = MulCos(r, angle);
    d[0] = boss->worldPos[0] - cam->worldPos[0];
    d[1] = boss->worldPos[1] + lookY - cam->worldPos[1];
    d[2] = boss->worldPos[2] - cam->worldPos[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    cam->rotY = atan2s(d[0], d[2]);
    cam->rotX = atan2s(d[1], dist);
    cam->rotZ = 0;
    Camera_SetViewRotation(cam);
}

/* Per-frame function: camera eases towards the player, turning to face it until each angle has
 * settled. */
void Camera_UpdateApproach(Object *cam) {
    Object *player = gPlayer;
    s32 pitchSettled = cam->vars.camera.pitchSettled;
    s32 yawSettled = cam->vars.camera.yawSettled;
    f32 d[3];
    f32 unused[3];
    f32 dist;
    f32 dx, dy, dz;
    s32 angle;

    Obj_SavePos(cam);
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    cam->worldPos[2] += (s32)(player->worldPos[2] - cam->vars.camera.backZ - cam->worldPos[2]) >> 3;
    cam->worldPos[0] += (s32)(player->worldPos[0] - cam->worldPos[0]) >> 2;
    cam->worldPos[1] += (s32)(player->worldPos[1] + cam->vars.camera.lookHeight - cam->worldPos[1]) >> 2;
    d[0] = player->worldPos[0] - cam->worldPos[0];
    d[1] = player->worldPos[1] + cam->vars.camera.lookHeight - cam->worldPos[1];
    d[2] = player->worldPos[2] - cam->worldPos[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    if (pitchSettled) {
        cam->rotX = 0;
    } else {
        cam->rotX = angle = atan2s(d[1], dist);
        angle = WrapAngleS16(angle);
        if (angle < 0) {
            angle = -angle;
        }
        if (angle < 12) {
            cam->vars.camera.pitchSettled = 1;
        }
    }
    if (yawSettled) {
        cam->rotY = 0;
    } else {
        cam->rotY = angle = atan2s(d[0], d[2]);
        angle = WrapAngleS16(angle);
        if (angle < 0) {
            angle = -angle;
        }
        if (angle < 12) {
            cam->vars.camera.yawSettled = 1;
        }
    }
    cam->rotZ = 0;
    dx = cam->worldPos[0] - player->worldPos[0] - cam->vars.camera.aimX;
    dy = cam->worldPos[1] - player->worldPos[1] - cam->vars.camera.aimY;
    dz = cam->worldPos[2] - player->worldPos[2] - cam->vars.camera.aimZ;
    cam->vars.camera.dist = sqrtf(dx * dx + dy * dy + dz * dz + 1.0f);
    cam->vars.camera.offsetX = dx;
    cam->vars.camera.offsetY = dy;
    cam->vars.camera.offsetZ = dz;
    gCameraHold = 1;
    gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
    Camera_SetViewRotation(cam);
}

/* Places the camera behind target at the first camera distance, pulled in by 100 per try (down to
 * 90) until Camera_RaysBlocked finds the view clear; if it is still blocked at 90, raises the camera
 * 200 instead. Always returns 0. */
s32 Camera_FindClearBehind(f32 *alt, Object *target, f32 *out) {
    f32 unused[3];
    f32 base[3];
    f32 dist;
    s32 blocked;
    s32 ret = 0;

    base[0] = target->worldPos[0] + gCamera->vars.camera.aimX;
    base[1] = target->worldPos[1] + gCamera->vars.camera.aimY;
    base[2] = target->worldPos[2] + gCamera->vars.camera.aimZ;
    dist = sCameraDist0;
    do {
        dist -= 100.0f;
        if (dist < 90.0f) {
            dist = 90.0f;
        }
        out[0] = base[0] + -dist * sinf(target->rotY * 3.1415927f / 32768.0f);
        out[1] = base[1];
        out[2] = base[2] + -dist * cosf(target->rotY * 3.1415927f / 32768.0f);
        blocked = Camera_RaysBlocked(out, base, NULL, NULL, alt);
        if (dist <= 90.0f) {
            if (blocked) {
                out[0] = base[0] + sinf(target->rotY * 3.1415927f / 32768.0f) * -20.0f;
                out[1] = base[1] + 200.0f;
                out[2] = base[2] + cosf(target->rotY * 3.1415927f / 32768.0f) * -20.0f;
                blocked = FALSE;
            }
        } else if (!blocked) {
            ret = 0;
        }
    } while (blocked);
    return ret;
}

/* Per-frame function of mode 11: moves the camera towards sCameraClearPos (the clear position found by
 * Camera_ResolveBlockedView) while looking at the target. Once there, returns to the previous mode (mode 9 when
 * Z_TRIG is held outside the demo); a goal more than 4000 from the aim point is pulled 3/4
 * of the way towards it. */
void Camera_UpdateMoveToClear(Object *cam) {
    Object *target = cam->vars.camera.target;
    f32 v[3];
    f32 d[3];
    f32 aim[3];
    f32 step;
    f32 dx, dy, dz;
    f32 dist;

    Obj_SavePos(cam);
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    if (cam->vars.camera.jumpToClear) {
        step = 1.0f;
    } else if (Vec3_Distance(sCameraClearPos, cam->worldPos) > 150.0f) {
        step = 0.2857143f;
        if (sCameraRecenterBlocked) {
            step = 0.5f;
        }
    } else {
        step = 0.667f;
    }
    dx = (sCameraClearPos[0] - cam->worldPos[0]) * step;
    dy = (sCameraClearPos[1] - cam->worldPos[1]) * step;
    dz = (sCameraClearPos[2] - cam->worldPos[2]) * step;
    cam->worldPos[0] += dx;
    cam->worldPos[1] += dy;
    cam->worldPos[2] += dz;
    v[0] = target->worldPos[0] + cam->vars.camera.aimX - cam->worldPos[0];
    v[2] = target->worldPos[2] + cam->vars.camera.aimZ - cam->worldPos[2];
    cam->rotY = atan2s(v[0], v[2]);
    d[0] = target->worldPos[0] - cam->worldPos[0];
    d[1] = target->worldPos[1] + cam->vars.camera.aimY - cam->worldPos[1];
    d[2] = target->worldPos[2] - cam->worldPos[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    cam->rotY = atan2s(d[0], d[2]);
    cam->rotX = atan2s(d[1], dist);
    cam->rotZ = 0;
    Camera_SetViewRotation(cam);
    dx = sCameraClearPos[0] - cam->worldPos[0];
    dy = sCameraClearPos[1] - cam->worldPos[1];
    dz = sCameraClearPos[2] - cam->worldPos[2];
    dist = sqrtf(dx * dx + dy * dy + dz * dz);
    aim[0] = target->worldPos[0] + cam->vars.camera.aimX;
    aim[1] = target->worldPos[1] + cam->vars.camera.aimY;
    aim[2] = target->worldPos[2] + cam->vars.camera.aimZ;
    if (Vec3_Distance(aim, cam->worldPos) > 4000.0f) {
        sCameraClearPos[0] = cam->worldPos[0] + (aim[0] - cam->worldPos[0]) * 0.75;
        sCameraClearPos[1] = cam->worldPos[1] + (aim[1] - cam->worldPos[1]) * 0.75;
        sCameraClearPos[2] = cam->worldPos[2] + (aim[2] - cam->worldPos[2]) * 0.75;
    } else if (dist < 0.5f) {
        sCameraRecenterBlocked = 0;
        if ((gContHeld[CONTROLLER_1] & Z_TRIG) && !gDemoPlaying) {
            Camera_SetMode(cam, 9, 0);
        } else {
            Camera_SetMode(cam, sCameraReturnMode, 0);
        }
        if (!gWarpActive) {
            Player_GiveControl(gPlayer);
        }
    }
    dx = cam->worldPos[0] - target->worldPos[0] - cam->vars.camera.aimX;
    dy = cam->worldPos[1] - target->worldPos[1] - cam->vars.camera.aimY;
    dz = cam->worldPos[2] - target->worldPos[2] - cam->vars.camera.aimZ;
    cam->vars.camera.dist = sqrtf(dx * dx + dy * dy + dz * dz + 1.0f);
    cam->vars.camera.offsetX = dx;
    cam->vars.camera.offsetY = dy;
    cam->vars.camera.offsetZ = dz;
}

/* Per-frame function: camera at the object eye, looking at target. In olympus, an object that
 * blocks the view of the player is stopped (draw Obj_NoOp, collision = 0). */
void Camera_UpdateFromEye(Object *cam) {
    Object *target = cam->vars.camera.target;
    Object *eye = cam->vars.camera.eye;
    f32 d[3];
    f32 dist;
    f32 dx, dy, dz;

    Obj_SavePos(cam);
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    if (target == gPlayer && gFallTimer == -50) {
        Collision_SegmentBlocked((Vec3f *)eye->worldPos, (Vec3f *)target->worldPos);
        if (gCurrentArea == AREA_OLYMPUS && gSegmentHitObject != NULL) {
            gSegmentHitObject->draw = Obj_NoOp;
            gSegmentHitObject->collision = 0;
        }
    }
    cam->worldPos[0] = eye->worldPos[0];
    cam->worldPos[1] = eye->worldPos[1];
    cam->worldPos[2] = eye->worldPos[2];
    d[0] = target->worldPos[0] - cam->worldPos[0];
    d[1] = target->worldPos[1] + cam->vars.camera.lookHeight - cam->worldPos[1];
    d[2] = target->worldPos[2] - cam->worldPos[2];
    dist = sqrtf(d[0] * d[0] + d[2] * d[2]);
    cam->rotY = atan2s(d[0], d[2]);
    cam->rotX = atan2s(d[1], dist);
    cam->rotZ = 0;
    dx = cam->worldPos[0] - target->worldPos[0] - cam->vars.camera.aimX;
    dy = cam->worldPos[1] - target->worldPos[1] - cam->vars.camera.aimY;
    dz = cam->worldPos[2] - target->worldPos[2] - cam->vars.camera.aimZ;
    cam->vars.camera.dist = sqrtf(dx * dx + dy * dy + dz * dz + 1.0f);
    cam->vars.camera.offsetX = dx;
    cam->vars.camera.offsetY = dy;
    cam->vars.camera.offsetZ = dz;
    Camera_SetViewRotation(cam);
}

s32 Camera_CanLockOn(s32 mode) {
    s32 ret = TRUE;

    switch (mode) {
        case 3:
        case 4:
        case 5:
        case 8:
        case 12:
        case 18:
            ret = FALSE;
            break;
    }
    return ret;
}

/* Saves the camera object and camera globals into the checkpoint copies. */
void Camera_Save(void) {
    gSavedCamera = *gCamera;
    gSavedCameraHold = gCameraHold;
    gSavedCameraHoldPos[0] = gCameraHoldPos.x;
    gSavedCameraHoldPos[1] = gCameraHoldPos.y;
    gSavedCameraHoldPos[2] = gCameraHoldPos.z;
    gSavedCameraAutoTurn = sCameraAutoTurn;
    gSavedCameraRecenterBlocked = sCameraRecenterBlocked;
    gSavedStickIdleFrames = gStickIdleFrames;
    gSavedCameraDist0 = sCameraDist0;
    gSavedCameraDist1 = sCameraDist1;
    gSavedCameraDist2 = sCameraDist2;
    gSavedCameraDist3 = sCameraDist3;
    gSavedCameraSnap = gCameraSnap;
    gSavedCameraBlockedFrames = sCameraBlockedFrames;
}

/* Restores the camera object and camera globals from the checkpoint copies. */
void Camera_Restore(void) {
    *gCamera = gSavedCamera;
    gCameraHold = gSavedCameraHold;
    gCameraHoldPos.x = gSavedCameraHoldPos[0];
    gCameraHoldPos.y = gSavedCameraHoldPos[1];
    gCameraHoldPos.z = gSavedCameraHoldPos[2];
    sCameraAutoTurn = gSavedCameraAutoTurn;
    sCameraRecenterBlocked = gSavedCameraRecenterBlocked;
    gStickIdleFrames = gSavedStickIdleFrames;
    sCameraDist0 = gSavedCameraDist0;
    sCameraDist1 = gSavedCameraDist1;
    sCameraDist2 = gSavedCameraDist2;
    sCameraDist3 = gSavedCameraDist3;
    gCameraSnap = gSavedCameraSnap;
    sCameraBlockedFrames = gSavedCameraBlockedFrames;
}

/* Saves the camera, then replaces it with the area's camera object (GENOBJ) whose MOJO p0 is id. */
void Camera_UseAreaCamera(s32 id) {
    s32 i;

    if (gCurrentArea == AREA_TITLELEV) {
        return;
    }
    gCamera->type = OBJ_TYPE_CAMERA;
    Camera_Save();
    for (i = 0; i < gGenObjCameraCount; i++) {
        if (gGenObjCameras[i]->vars.genObjCamera.id == id) {
            *gCamera = *gGenObjCameras[i];
            gCamera->type = OBJ_TYPE_CAMERA;
            gCamera->update = Camera_UpdateFixed;
            return;
        }
    }
}

/* Per-frame function of a fixed camera: views from the object, turned around, at the player. */
void Camera_UpdateFixed(Object *obj) {
    Object view;

    Obj_SavePos(obj);
    if (gRestorePlayerAlpha) {
        gRestorePlayerAlpha = 0;
        gPlayer->alpha = 0xFF;
    }
    view.rotX = obj->rotX;
    view.rotY = obj->rotY + 0x8000;
    view.rotZ = obj->rotZ;
    view.worldPos[0] = obj->worldPos[0];
    view.worldPos[1] = obj->worldPos[1];
    view.worldPos[2] = obj->worldPos[2];
    gCameraHold = 1;
    gCameraHoldPos = *(Vec3f *)gPlayer->worldPos;
    Camera_SetViewRotation(&view);
}

/* Applies the camera preset of the sector with the given id. */
void Camera_SetSectorPreset(s32 id) {
    s32 found = -1;
    s32 i;

    for (i = 0; i < gSectorMax; i++) {
        if (gSectors[i].id == id) {
            found = i;
            break;
        }
    }
    if (found >= 0) {
        if (gSectors[found].cameraPreset >= 0) {
            ModifyCamera(gSectors[found].cameraPreset);
        }
    } else {
        fatal_error("couldn't find sector.id:%d\n", id);
    }
}

/* Applies camera preset idx (0-9) to the camera table and the camera. */
void ModifyCamera(s32 idx) {
    s32 i;
    s32 d0, d1, d2, d3;

    if (IN_RANGE(idx, 0, 10)) {
        for (i = 0; i < 20; i++) {
            switch (i) {
                case 2:
                    gCameraModes[i].turnRate = gCameraPresets[idx].turnRate;
                    /* fall through */
                case 7:
                    gCameraModes[i].pitch = gCamera->vars.camera.pitch = gCameraPresets[idx].pitch;
                    gCameraModes[i].yaw = gCamera->vars.camera.yaw = gCameraPresets[idx].yaw;
                    gCameraModes[i].turnAngle = gCameraPresets[idx].turnAngle;
                    /* fall through */
                case 9:
                    d0 = gCameraPresets[idx].dist[0];
                    gCameraModes[i].dist[0] = d0;
                    d1 = gCameraPresets[idx].dist[1];
                    gCameraModes[i].dist[1] = d1;
                    d2 = gCameraPresets[idx].dist[2];
                    gCameraModes[i].dist[2] = d2;
                    d3 = gCameraPresets[idx].dist[3];
                    sCameraDist0 = d0;
                    sCameraDist1 = d1;
                    sCameraDist2 = d2;
                    sCameraDist3 = d3;
                    gCameraModes[i].dist[3] = d3;
                    break;
            }
        }
        sCameraTurnMinSpeed = gCameraPresets[idx].turnMinSpeed;
        sCameraTurnIdleFrames = gCameraPresets[idx].turnIdleFrames;
    } else {
        fatal_error("ModifyCamera idx out of range:%d\n", idx);
    }
    switch (idx) {
        case 1:
        case 6:
            sCameraOffsets = sCameraOffsetsAlt;
            break;
        default:
            sCameraOffsets = sCameraOffsetsDefault;
            break;
    }
    gCameraPreset = idx;
}

/* Returns the camera to mode 2 with a 45 degree field of view. */
void Camera_ResetDefault(void) {
    gCamera->unk_28 = -1;
    gCameraFov = 45.0f;
    Camera_SetMode(gCamera, 2, 0);
}
