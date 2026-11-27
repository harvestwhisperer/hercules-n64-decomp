#ifndef SRC_GAME_TU_1C7E0_H
#define SRC_GAME_TU_1C7E0_H

#include "ultra64.h"

/* Integer helpers, float arctangent, and 1.15 fixed-point (0x7FFF = 1) rotation matrices
 * (s32[3][3]) with 16-bit angles (0x10000 = full turn). */
s32 sign(s32 x);
s32 RandRange(s32 a, s32 b);
s32 Rand(void);
f32 atanf(f32 x);
f32 atan2f(f32 y, f32 x);
s32 atan2s(f32 y, f32 x);
s32 abs(s32 x);
f32 tanf(f32 x);
void Mtx3i_RotateX(s32 out[3][3], s32 in[3][3], s32 angle);
s32 func_8001C280(s32 x, s32 shift);
s32 func_8001C2A0(s32 x, s32 shift);
s32 isqrt(s32 x);
void Mtx3i_RotateY(s32 out[3][3], s32 in[3][3], s32 angle);
void Mtx3i_RotateZ(s32 out[3][3], s32 in[3][3], s32 angle);
void Mtx3i_Mul(s32 out[3][3], s32 a[3][3], s32 b[3][3]);
void Mtx3i_Identity(s32 m[3][3]);
s32 func_8001C69C(s32 angle);
s32 func_8001C6C0(s32 angle);
s32 func_8001C6E4(s32 v, s32 angle);
s32 func_8001C724(s32 v, s32 angle);
s32 iatan(s32 t);
s32 iatan2(s32 y, s32 x);

#endif
