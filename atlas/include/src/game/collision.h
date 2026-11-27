#ifndef SRC_GAME_COLLISION_H
#define SRC_GAME_COLLISION_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

void SwapF32(f32 *a, f32 *b);
void Box_Translate(Unk_8002D4EC *out, Unk_8002D4EC *in, f32 x, f32 y, f32 z);
void Box_Union(Unk_8002D4EC *out, Unk_8002D4EC *a, Unk_8002D4EC *b);
s32 Obj_MoveAndLand(Object *obj, s32 arg1);
s32 Collision_SegmentBlocked(Vec3f *a, Vec3f *b);
s32 Obj_PushOutOfBox(Object *obj, Object *other);
void Obj_CollideWalls(Object *obj, Vec3f *pos, Vec3f *vel, Unk_8002D4EC *box, Vec3f *arg4, f32 *arg5,
                   s32 arg6);

#endif
