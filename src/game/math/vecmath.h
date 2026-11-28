#ifndef SRC_GAME_MATH_VECMATH_H
#define SRC_GAME_MATH_VECMATH_H

#include "ultra64.h"

/* Float 3-vectors (f32[3]) and 3x3 matrices (f32[3][3]). */
void Mtx3_RotateX(f32 out[3][3], f32 in[3][3], f32 angle);
void Mtx3_RotateY(f32 out[3][3], f32 in[3][3], f32 angle);
void Mtx3_RotateZ(f32 out[3][3], f32 in[3][3], f32 angle);
void Mtx3_Identity(f32 m[3][3]);
void Mtx3_FlushTiny(f32 m[3][3]);
f32 fabsf(f32 x);
void Mtx3_MulVec(f32 *out, f32 m[3][3], f32 *v);
void Mtx3_Mul(f32 out[3][3], f32 a[3][3], f32 b[3][3]);
f32 *Vec3_Cross(f32 *out, f32 *a, f32 *b);
f32 Vec3_Length(f32 *v);
f32 Vec3_Dot(f32 *a, f32 *b);
void Vec3_Normalize(f32 *out, f32 *in);
f32 *Vec3_Scale(f32 *out, f32 *in, f32 s);
f32 *Vec3_Sub(f32 *out, f32 *a, f32 *b);
f32 *Vec3_Add(f32 *out, f32 *a, f32 *b);
f32 *Vec3_TriNormal(f32 *out, f32 *a, f32 *b, f32 *c);

#endif
