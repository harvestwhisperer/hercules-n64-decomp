#include "common.h"
#include "ultra64.h"
#include "src/game/math/mathutil.h"

static f32 sPi = 3.1415925f; /* pi */
static s32 sTanTable[65] = {
    0, 402, 804, 1207, 1610, 2013, 2417, 2822, 3227, 3634, 4041, 4450, 4861, 5272, 5686, 6101,
    6518, 6937, 7358, 7782, 8208, 8636, 9068, 9502, 9940, 10381, 10825, 11273, 11724, 12180, 12640,
    13104, 13573, 14046, 14525, 15008, 15498, 15993, 16494, 17001, 17514, 18035, 18562, 19097,
    19640, 20190, 20749, 21317, 21894, 22481, 23077, 23684, 24302, 24931, 25572, 26225, 26891,
    27571, 28265, 28974, 29698, 30439, 31197, 31972, 32767,
}; /* tan(i * pi / 256) * 0x8000, i = 0..64 */

/* -1, 0 or 1 by the sign of x. */
s32 sign(s32 x) {
    if (x >= 0) {
        return x > 0;
    }
    return -1;
}

/* Random integer from min(a, b) up to, not including, max(a, b). */
s32 RandRange(s32 a, s32 b) {
    s32 range;

    if (a < b) {
        range = b - a;
        return guRandom() % range + a;
    }
    range = a - b;
    return guRandom() % range + b;
}

s32 Rand(void) {
    return guRandom();
}

/* Taylor series of atan(x) to the x^11 term; x2 = x * x. */
#define ATAN_SERIES(x, x2)                                                                       \
    (x - x * x2 / 3.0f + x * x2 * x2 / 5.0f - x * x2 * x2 * x2 / 7.0f +                        \
     x * x2 * x2 * x2 * x2 / 9.0f - x * x2 * x2 * x2 * x2 * x2 / 11.0f)

/* Arctangent (radians) by its Taylor series: |x| >= 1 uses atan(x) = pi/2 - atan(1/x), and
 * |x| > 0.5 is halved first with atan(x) = 2 * atan(x / (1 + sqrt(1 + x * x))). */
f32 atanf(f32 x) {
    f32 x2;
    f32 r;

    if (x >= 1.0 || x < -1.0) {
        x = 1.0f / x;
        if (x > 0.5 || x <= -0.5) {
            x = (sqrtf(x * x + 1.0f) - 1.0) / x;
            x2 = x * x;
            r = ATAN_SERIES(x, x2);
            r = sPi / 2.0f - 2.0f * r;
        } else {
            x2 = x * x;
            r = ATAN_SERIES(x, x2);
            r = sPi / 2.0f - r;
        }
    } else if (x > 0.5 || x <= -0.5) {
        x = (sqrtf(x * x + 1.0f) - 1.0) / x;
        x2 = x * x;
        r = ATAN_SERIES(x, x2);
        r = 2.0f * r;
    } else {
        x2 = x * x;
        r = ATAN_SERIES(x, x2);
    }
    return r;
}

/* Angle of (x, y) in radians, 0 to 2 pi. */
f32 atan2f(f32 y, f32 x) {
    s32 quadrant;
    f32 a;

    if (y == 0.0f) {
        if (x < 0.0f) {
            return sPi;
        }
        return 0.0f;
    }
    if (x == 0.0f) {
        if (y < 0.0f) {
            return sPi * 3.0f / 2.0f;
        }
        return sPi / 2.0f;
    }
    quadrant = 0;
    if (y < 0.0) {
        quadrant = 1;
        y = -y;
    }
    if (x < 0.0) {
        quadrant |= 2;
        x = -x;
    }
    a = atanf(y / x);
    switch (quadrant) {
        case 0:
            return a;
        case 1:
            return 2.0f * sPi - a;
        case 2:
            return sPi - a;
        case 3:
            return sPi + a;
    }
    return 0.0f;
}

/* atan2f as a 16-bit angle (0x10000 = full turn). */
s32 atan2s(f32 y, f32 x) {
    return (u16)(s32)(atan2f(y, x) * 65536.0f / (2.0f * sPi));
}

s32 abs(s32 x) {
    if (x < 0) {
        x = -x;
    }
    return x;
}

f32 tanf(f32 x) {
    return sinf(x) / cosf(x);
}

/* out = in * rotation about X by a 16-bit angle; 1.15 fixed-point matrices. */
void Mtx3i_RotateX(s32 out[3][3], s32 in[3][3], s32 angle) {
    s32 r[3][3];
    s32 c = icos(angle);
    s32 s = isin(angle);

    r[0][0] = 0x7FFF;
    r[0][1] = 0;
    r[0][2] = 0;
    r[1][0] = 0;
    r[1][1] = c;
    r[1][2] = -s;
    r[2][0] = 0;
    r[2][1] = s;
    r[2][2] = c;
    Mtx3i_Mul(out, in, r);
}

/* x >> shift, rounding away from zero. */
s32 DivPow2Away(s32 x, s32 shift) {
    if (x > 0) {
        x = -(-x >> shift);
    } else {
        x >>= shift;
    }
    return x;
}

/* x >> shift, rounding toward zero. */
s32 DivPow2(s32 x, s32 shift) {
    if (x < 0) {
        x = -(-x >> shift);
    } else {
        x >>= shift;
    }
    return x;
}

/* Integer square root (negative x is taken as 0x7FFFFFFF). */
s32 isqrt(s32 x) {
    if (x < 0) {
        x = 0x7FFFFFFF;
    }
    return sqrtf(x);
}

/* out = in * rotation about Y by a 16-bit angle; 1.15 fixed-point matrices. */
void Mtx3i_RotateY(s32 out[3][3], s32 in[3][3], s32 angle) {
    s32 r[3][3];
    s32 c = icos(angle);
    s32 s = isin(angle);

    r[0][0] = c;
    r[0][1] = 0;
    r[0][2] = s;
    r[1][0] = 0;
    r[1][1] = 0x7FFF;
    r[1][2] = 0;
    r[2][0] = -s;
    r[2][1] = 0;
    r[2][2] = c;
    Mtx3i_Mul(out, in, r);
}

/* out = in * rotation about Z by a 16-bit angle; 1.15 fixed-point matrices. */
void Mtx3i_RotateZ(s32 out[3][3], s32 in[3][3], s32 angle) {
    s32 r[3][3];
    s32 c = icos(angle);
    s32 s = isin(angle);

    r[0][0] = c;
    r[0][1] = -s;
    r[0][2] = 0;
    r[1][0] = s;
    r[1][1] = c;
    r[1][2] = 0;
    r[2][0] = 0;
    r[2][1] = 0;
    r[2][2] = 0x7FFF;
    Mtx3i_Mul(out, in, r);
}

/* out = a * b; 1.15 fixed-point matrices. */
void Mtx3i_Mul(s32 out[3][3], s32 a[3][3], s32 b[3][3]) {
    out[0][0] = (a[0][0] * b[0][0] + a[0][1] * b[1][0] + a[0][2] * b[2][0]) >> 15;
    out[0][1] = (a[0][0] * b[0][1] + a[0][1] * b[1][1] + a[0][2] * b[2][1]) >> 15;
    out[0][2] = (a[0][0] * b[0][2] + a[0][1] * b[1][2] + a[0][2] * b[2][2]) >> 15;
    out[1][0] = (a[1][0] * b[0][0] + a[1][1] * b[1][0] + a[1][2] * b[2][0]) >> 15;
    out[1][1] = (a[1][0] * b[0][1] + a[1][1] * b[1][1] + a[1][2] * b[2][1]) >> 15;
    out[1][2] = (a[1][0] * b[0][2] + a[1][1] * b[1][2] + a[1][2] * b[2][2]) >> 15;
    out[2][0] = (a[2][0] * b[0][0] + a[2][1] * b[1][0] + a[2][2] * b[2][0]) >> 15;
    out[2][1] = (a[2][0] * b[0][1] + a[2][1] * b[1][1] + a[2][2] * b[2][1]) >> 15;
    out[2][2] = (a[2][0] * b[0][2] + a[2][1] * b[1][2] + a[2][2] * b[2][2]) >> 15;
}

/* Identity in 1.15 fixed point; the ROM stores it column by column. */
void Mtx3i_Identity(s32 m[3][3]) {
    m[0][0] = 0x7FFF; m[1][0] = 0; m[2][0] = 0;
    m[0][1] = 0; m[1][1] = 0x7FFF; m[2][1] = 0;
    m[0][2] = 0; m[1][2] = 0; m[2][2] = 0x7FFF;
}

s32 isin(s32 angle) {
    return sins(angle);
}

s32 icos(s32 angle) {
    return coss(angle);
}

/* v * cos(angle) in 1.15 fixed point. */
s32 MulCos(s32 v, s32 angle) {
    return (v * coss(angle)) >> 15;
}

/* v * sin(angle) in 1.15 fixed point. */
s32 MulSin(s32 v, s32 angle) {
    return (v * sins(angle)) >> 15;
}

/* Arctangent of t / 0x7FFF (|t| <= 0x7FFF) as a 16-bit angle, by binary search in the tangent
 * table (one entry per 0x80, pi / 256). */
s32 iatan(s32 t) {
    s32 unit = 0x80;
    s32 i;
    u32 step;

    if (t < 0) {
        t = -t;
        unit = -0x80;
    }
    do {
        if (t < sTanTable[1]) {
            return 0;
        }
        if (t > sTanTable[63]) {
            return unit * 64;
        }
        step = 16;
        i = 32;
    loop:
        if (t < sTanTable[i]) {
            i -= step;
            step >>= 1;
            goto loop;
        }
        if (t > sTanTable[i + 1]) {
            i += step;
            step >>= 1;
            goto loop;
        }
    } while (0);
    return i * unit;
}

/* Angle of (x, y) as a 16-bit angle (0x10000 = full turn), in integer arithmetic. */
s32 iatan2(s32 y, s32 x) {
    s32 unit = 0x80;
    s32 quadrant;
    s32 a;

    if (y == 0) {
        return x < 0 ? 0x8000 : 0;
    }
    if (x == 0) {
        return y < 0 ? 0xC000 : 0x4000;
    }
    quadrant = 0;
    if (y < 0) {
        quadrant = 1;
    }
    if (x < 0) {
        quadrant |= 2;
    }
    y = abs(y);
    x = abs(x);
    if (y < x) {
        a = iatan(y * 0x7FFF / x);
    } else {
        a = 0x4000 - iatan(x * 0x7FFF / y);
    }
    switch (quadrant) {
        case 0:
            return a;
        case 1:
            return unit * 512 - a;
        case 2:
            return unit * 256 - a;
        case 3:
            return unit * 256 + a;
    }
    return 0;
}
