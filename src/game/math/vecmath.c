#include "common.h"
#include "ultra64.h"
#include "src/game/math/vecmath.h"

/* out = in * rotation about X by `angle` (radians). */
void Mtx3_RotateX(f32 out[3][3], f32 in[3][3], f32 angle) {
    f32 r[3][3];
    f32 c = cosf(angle);
    f32 s = sinf(angle);

    r[0][0] = 1.0f;
    r[0][1] = 0.0f;
    r[0][2] = 0.0f;
    r[1][0] = 0.0f;
    r[1][1] = c;
    r[1][2] = -s;
    r[2][0] = 0.0f;
    r[2][1] = s;
    r[2][2] = c;
    Mtx3_Mul(out, in, r);
}

/* out = in * rotation about Y by `angle` (radians). */
void Mtx3_RotateY(f32 out[3][3], f32 in[3][3], f32 angle) {
    f32 r[3][3];
    f32 c = cosf(angle);
    f32 s = sinf(angle);

    r[0][0] = c;
    r[0][1] = 0.0f;
    r[0][2] = s;
    r[1][0] = 0.0f;
    r[1][1] = 1.0f;
    r[1][2] = 0.0f;
    r[2][0] = -s;
    r[2][1] = 0.0f;
    r[2][2] = c;
    Mtx3_Mul(out, in, r);
}

/* out = in * rotation about Z by `angle` (radians). */
void Mtx3_RotateZ(f32 out[3][3], f32 in[3][3], f32 angle) {
    f32 r[3][3];
    f32 c = cosf(angle);
    f32 s = sinf(angle);

    r[0][0] = c;
    r[0][1] = -s;
    r[0][2] = 0.0f;
    r[1][0] = s;
    r[1][1] = c;
    r[1][2] = 0.0f;
    r[2][0] = 0.0f;
    r[2][1] = 0.0f;
    r[2][2] = 1.0f;
    Mtx3_Mul(out, in, r);
}

/* The ROM stores the off-diagonal zeros column by column, so the source walks columns. */
void Mtx3_Identity(f32 m[3][3]) {
    m[0][0] = 1.0f; m[1][0] = 0.0f; m[2][0] = 0.0f;
    m[0][1] = 0.0f; m[1][1] = 1.0f; m[2][1] = 0.0f;
    m[0][2] = 0.0f; m[1][2] = 0.0f; m[2][2] = 1.0f;
}

/* Flushes tiny elements to zero; only the upper-left 2x2 (the loops stop at 2). */
void Mtx3_FlushTiny(f32 m[3][3]) {
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            if (fabsf(m[i][j]) < 1e-05) {
                m[i][j] = 0.0f;
            }
        }
    }
}

f32 fabsf(f32 x) {
    if (x < 0.0) {
        return -x;
    }
    return x;
}

/* out = m * v */
void Mtx3_MulVec(f32 *out, f32 m[3][3], f32 *v) {
    out[0] = v[0] * m[0][0] + v[1] * m[0][1] + v[2] * m[0][2];
    out[1] = v[0] * m[1][0] + v[1] * m[1][1] + v[2] * m[1][2];
    out[2] = v[0] * m[2][0] + v[1] * m[2][1] + v[2] * m[2][2];
}

/* out = a * b (flushes tiny elements of a and b first) */
void Mtx3_Mul(f32 out[3][3], f32 a[3][3], f32 b[3][3]) {
    Mtx3_FlushTiny(a);
    Mtx3_FlushTiny(b);
    out[0][0] = a[0][0] * b[0][0] + a[0][1] * b[1][0] + a[0][2] * b[2][0];
    out[0][1] = a[0][0] * b[0][1] + a[0][1] * b[1][1] + a[0][2] * b[2][1];
    out[0][2] = a[0][0] * b[0][2] + a[0][1] * b[1][2] + a[0][2] * b[2][2];
    out[1][0] = a[1][0] * b[0][0] + a[1][1] * b[1][0] + a[1][2] * b[2][0];
    out[1][1] = a[1][0] * b[0][1] + a[1][1] * b[1][1] + a[1][2] * b[2][1];
    out[1][2] = a[1][0] * b[0][2] + a[1][1] * b[1][2] + a[1][2] * b[2][2];
    out[2][0] = a[2][0] * b[0][0] + a[2][1] * b[1][0] + a[2][2] * b[2][0];
    out[2][1] = a[2][0] * b[0][1] + a[2][1] * b[1][1] + a[2][2] * b[2][1];
    out[2][2] = a[2][0] * b[0][2] + a[2][1] * b[1][2] + a[2][2] * b[2][2];
}

/* out = a x b; returns out */
f32 *Vec3_Cross(f32 *out, f32 *a, f32 *b) {
    out[0] = a[1] * b[2] - b[1] * a[2];
    out[1] = a[2] * b[0] - b[2] * a[0];
    out[2] = a[0] * b[1] - b[0] * a[1];
    return out;
}

f32 Vec3_Length(f32 *v) {
    return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}

f32 Vec3_Dot(f32 *a, f32 *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* out = in / |in|; a zero-length vector gives (0, 1, 0). */
void Vec3_Normalize(f32 *out, f32 *in) {
    f32 len = sqrtf(in[0] * in[0] + in[1] * in[1] + in[2] * in[2]);

    if (fabsf(len) > 1e-05) {
        out[0] = in[0] / len;
        out[1] = in[1] / len;
        out[2] = in[2] / len;
    } else {
        out[0] = 0.0f;
        out[1] = 1.0f;
        out[2] = 0.0f;
    }
}

/* out = in * s; returns out */
f32 *Vec3_Scale(f32 *out, f32 *in, f32 s) {
    out[0] = s * in[0];
    out[1] = s * in[1];
    out[2] = s * in[2];
    return out;
}

/* out = a - b; returns out */
f32 *Vec3_Sub(f32 *out, f32 *a, f32 *b) {
    out[0] = a[0] - b[0];
    out[1] = a[1] - b[1];
    out[2] = a[2] - b[2];
    return out;
}

/* out = a + b; returns out */
f32 *Vec3_Add(f32 *out, f32 *a, f32 *b) {
    out[0] = a[0] + b[0];
    out[1] = a[1] + b[1];
    out[2] = a[2] + b[2];
    return out;
}

/* Unit normal of triangle (a, b, c): normalize((b - a) x (c - a)); returns out. */
f32 *Vec3_TriNormal(f32 *out, f32 *a, f32 *b, f32 *c) {
    f32 ab[3];
    f32 ac[3];

    Vec3_Sub(ab, b, a);
    Vec3_Sub(ac, c, a);
    Vec3_Cross(out, ab, ac);
    Vec3_Normalize(out, out);
    return out;
}
