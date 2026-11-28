#include "common.h"
#include "ultra64.h"
#include "src/game/math/quat.h"
#include "src/game/core/main.h"
#include "src/game/math/mathutil.h"

/* Builds a quaternion from three binary angles; `order` (0..2) picks the rotation order. */
void eulertoquat(s32 x, s32 y, s32 z, f32 q[4], s32 order) {
    f32 hx = x * 3.1415927f / 32768.0f / 2.0f;
    f32 hy = y * 3.1415927f / 32768.0f / 2.0f;
    f32 hz = z * 3.1415927f / 32768.0f / 2.0f;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 cx;
    f32 cy;
    f32 cz;

    sx = sinf(hx);
    sy = sinf(hy);
    sz = sinf(hz);
    cx = cosf(hx);
    cy = cosf(hy);
    cz = cosf(hz);

    switch (order) {
        case 0:
            q[0] = cx * cy * cz - sx * sy * sz;
            q[1] = sx * cy * cz - cx * sy * sz;
            q[2] = cx * sy * cz + sx * cy * sz;
            q[3] = cx * cy * sz + sx * sy * cz;
            break;
        case 1:
            q[0] = cx * cy * cz + sx * sy * sz;
            q[1] = sx * cy * cz + cx * sy * sz;
            q[2] = cx * sy * cz + sx * cy * sz;
            q[3] = cx * cy * sz - sx * sy * cz;
            break;
        case 2:
            q[0] = cx * cy * cz - sx * sy * sz;
            q[1] = sx * cy * cz + cx * sy * sz;
            q[2] = cx * sy * cz + sx * cy * sz;
            q[3] = cx * cy * sz + sx * sy * cz;
            break;
        default:
            DebugPrintf("bad eulertoquat() type\n");
            break;
    }
}

/* Writes the rotation matrix of unit quaternion q to m. */
void quattomatrix(f32 q[4], f32 m[4][4]) {
    f32 x2 = q[1] + q[1];
    f32 y2 = q[2] + q[2];
    f32 z2 = q[3] + q[3];
    f32 wx = q[0] * x2;
    f32 wy = q[0] * y2;
    f32 wz = q[0] * z2;
    f32 xx = q[1] * x2;
    f32 xy = q[1] * y2;
    f32 xz = q[1] * z2;
    f32 yy = q[2] * y2;
    f32 yz = q[2] * z2;
    f32 zz = q[3] * z2;

    m[0][0] = 1.0 - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0 - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0 - (xx + yy);
    m[0][3] = m[1][3] = m[2][3] = m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;
}

/* out = a * b (Hamilton product). */
void quatmul(f32 a[4], f32 b[4], f32 out[4]) {
    f32 t1[3];
    f32 t2[3];
    f32 t3[3];

    out[0] = a[0] * b[0] - (a[1] * b[1] + a[2] * b[2] + a[3] * b[3]);
    t1[0] = a[0] * b[1];
    t1[1] = a[0] * b[2];
    t1[2] = a[0] * b[3];
    t2[0] = b[0] * a[1];
    t2[1] = b[0] * a[2];
    t2[2] = b[0] * a[3];
    t3[0] = a[2] * b[3] - b[2] * a[3];
    t3[1] = -(a[1] * b[3] - b[1] * a[3]);
    t3[2] = a[1] * b[2] - b[1] * a[2];
    out[1] = t1[0] + t2[0] + t3[0];
    out[2] = t1[1] + t2[1] + t3[1];
    out[3] = t1[2] + t2[2] + t3[2];
}

/* acos(x) as atan(sqrt(1 - x*x) / x), so only right for x >= 0 (off by pi below);
 * prints an error and returns 0 outside [-1, 1]. */
f32 arccos(f32 x) {
    if (x < -1.0 || x > 1.0) {
        DebugPrintf("arccos parm out of range!\n");
        return 0.0f;
    }
    if (x == 1.0) {
        return 0.0f;
    }
    if (x == -1.0) {
        return 3.1415927f;
    }
    return atanf(sqrtf(1.0 - x * x) / x);
}

/* Spherical linear interpolation from a (t = 0) to b (t = 1), along the shorter arc. */
void quatslerp(f32 a[4], f32 b[4], f32 t, f32 out[4]) {
    f32 to[4];
    f32 cosom;
    f32 omega;
    f32 sinom;
    f32 scale0;
    f32 scale1;

    if (t < 0.0) {
        t = 0.0f;
    } else if (t > 1.0) {
        t = 1.0f;
    }
    cosom = a[1] * b[1] + a[2] * b[2] + a[3] * b[3] + a[0] * b[0];
    if (cosom < 0.0f) {
        cosom = -cosom;
        to[0] = -b[1];
        to[1] = -b[2];
        to[2] = -b[3];
        to[3] = -b[0];
    } else {
        to[0] = b[1];
        to[1] = b[2];
        to[2] = b[3];
        to[3] = b[0];
    }
    if (1.0f - cosom > 0.0001f) {
        omega = arccos(cosom);
        sinom = sinf(omega);
        scale0 = sinf((1.0f - t) * omega) / sinom;
        scale1 = sinf(t * omega) / sinom;
    } else {
        scale0 = 1.0 - t;
        scale1 = t;
    }
    out[1] = scale0 * a[1] + scale1 * to[0];
    out[2] = scale0 * a[2] + scale1 * to[1];
    out[3] = scale0 * a[3] + scale1 * to[2];
    out[0] = scale0 * a[0] + scale1 * to[3];
}

INCLUDE_RODATA("src/game/math/quat", D_80004C48);
