#include "common.h"
#include "src/game/world/motion.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/math/mathutil.h"
#include "src/game/world/actor.h"
#include "src/game/math/vecmath.h"

/* Turns `angle` towards `target` by 1/`steps` of the shortest angular difference. */
s32 AngleApproach(s32 target, s32 angle, s32 steps) {
    s32 diff = WrapAngleS16(target - angle);

    if (steps <= 0) {
        steps = 1;
    }
    diff /= steps;
    return WrapAngleS16(angle + diff);
}

/* Wraps a 16-bit angle to -0x8000..0x7FFF. */
s32 WrapAngleS16(s32 angle) {
    angle &= 0xFFFF;
    if (angle > 0x7FFF) {
        angle -= 0x10000;
    }
    return angle;
}

/* Moves the object by its velocity over the frame time. */
void Obj_ApplyVelocity(Object *obj) {
    f32 dt = gDeltaTicks;
    f32 dx = obj->vel[0] * dt / 100.0f;
    f32 dy = obj->vel[1] * dt / 100.0f;
    f32 dz = obj->vel[2] * dt / 100.0f;

    obj->worldPos[0] += dx;
    obj->worldPos[1] += dy;
    obj->worldPos[2] += dz;
}

/* Accelerates the object over the frame time. */
void Obj_ApplyAccel(Object *obj) {
    f32 dt = gDeltaTicks;
    f32 dx = obj->accel[0] * dt / 100.0f;
    f32 dy = obj->accel[1] * dt / 100.0f;
    f32 dz = obj->accel[2] * dt / 100.0f;

    obj->vel[0] += dx;
    obj->vel[1] += dy;
    obj->vel[2] += dz;
}

/* Moves the object by its velocity times the float frame time. */
void Obj_ApplyVelocityDt(Object *obj) {
    obj->worldPos[0] += obj->vel[0] * gDeltaTime;
    obj->worldPos[1] += obj->vel[1] * gDeltaTime;
    obj->worldPos[2] += obj->vel[2] * gDeltaTime;
}

/* Sets the horizontal velocity to `speed` along the object's heading. */
void Obj_SetForwardSpeed(Object *obj, s32 speed) {
    obj->vel[0] = MulSin(speed, obj->rotY);
    obj->vel[2] = MulCos(speed, obj->rotY);
}

/* Counts the object's timer down by the frame time; true once it has run out. */
s32 Obj_TickTimer(Object *obj) {
    obj->timer -= gDeltaTicks;
    return obj->timer <= 0;
}

/* base raised to exp (exp <= 0 gives 1). */
s32 ipow(s32 base, s32 exp) {
    s32 unused[1];
    s32 result = 1;
    s32 i;

    for (i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}

/* Projects a world point to the 320x240 screen: out = { x, y, depth }. */
void WorldToScreen(f32 *pos, s32 *out) {
    f32 rel[3];
    f32 view[3];
    f32 scale;

    rel[0] = pos[0] - gCamera->worldPos[0];
    rel[1] = pos[1] - gCamera->worldPos[1];
    rel[2] = pos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(view, gViewRot, rel);
    if (view[2] == 0.0f) {
        view[2] = 0.001f;
    }
    scale = D_800BCCF0 / view[2];
    out[0] = view[0] * scale + 160.0f;
    out[1] = 120.0f - view[1] * scale;
    out[2] = view[2];
}

/* delta = to - from; angles = { pitch, yaw, 0 } of delta; returns the distance. */
f32 Vec3_AimAngles(f32 *from, f32 *to, f32 *delta, s32 *angles) {
    f32 horiz;

    delta[0] = to[0] - from[0];
    delta[1] = to[1] - from[1];
    delta[2] = to[2] - from[2];
    horiz = sqrtf(delta[0] * delta[0] + delta[2] * delta[2]);
    angles[1] = atan2s(delta[0], delta[2]);
    angles[0] = -atan2s(delta[1], horiz);
    angles[2] = 0;
    return Vec3_Distance(from, to);
}
