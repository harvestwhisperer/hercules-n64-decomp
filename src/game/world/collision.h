#ifndef SRC_GAME_WORLD_COLLISION_H
#define SRC_GAME_WORLD_COLLISION_H

#include "ultra64.h"
#include "types/object.h"
#include "types/math.h"

void SwapF32(f32 *a, f32 *b);
void Box_Translate(Box3f *out, Box3f *in, f32 x, f32 y, f32 z);
void Box_Union(Box3f *out, Box3f *a, Box3f *b);
s32 Obj_MoveAndLand(Object *obj, s32 arg1);
s32 Collision_SegmentBlocked(Vec3f *a, Vec3f *b);
s32 Obj_PushOutOfBox(Object *obj, Object *other);
void Obj_CollideWalls(Object *obj, Vec3f *pos, Vec3f *vel, Box3f *box, Vec3f *arg4, f32 *arg5,
                   s32 arg6);

#endif
