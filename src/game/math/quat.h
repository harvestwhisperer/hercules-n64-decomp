#ifndef SRC_GAME_MATH_QUAT_H
#define SRC_GAME_MATH_QUAT_H

#include "ultra64.h"

/* Quaternions are f32[4] = {w, x, y, z}; angles are binary (0x8000 = pi). */
void eulertoquat(s32 x, s32 y, s32 z, f32 q[4], s32 order);
void quattomatrix(f32 q[4], f32 m[4][4]);
void quatmul(f32 a[4], f32 b[4], f32 out[4]);
f32 arccos(f32 x);
void quatslerp(f32 a[4], f32 b[4], f32 t, f32 out[4]);

#endif
