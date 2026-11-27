#ifndef SRC_GAME_MTXF_H
#define SRC_GAME_MTXF_H

#include "ultra64.h"
#include "types/unknown.h"

/* 4x4 float matrices (f32[4][4], row vectors, translation in row 3); angles in radians. */
void mtxf_rotate_x(f32 m[4][4], f32 angle);
void mtxf_rotate_y(f32 m[4][4], f32 angle);
void mtxf_premul(f32 m[4][4], f32 a[4][4]);
void mtxf_get_translation(f32 m[4][4], f32 out[3]);
void mtxf_mul(f32 a[4][4], f32 b[4][4], f32 out[4][4]);

#endif
