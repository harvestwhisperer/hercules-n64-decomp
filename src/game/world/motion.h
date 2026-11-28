#ifndef SRC_GAME_WORLD_MOTION_H
#define SRC_GAME_WORLD_MOTION_H

#include "ultra64.h"
#include "types/object.h"

/* Object motion and angle helpers, world-to-screen projection. */
s32 AngleApproach(s32 target, s32 angle, s32 steps);
s32 WrapAngleS16(s32 angle);
void Obj_ApplyVelocity(Object *obj);
void Obj_ApplyAccel(Object *obj);
void Obj_ApplyVelocityDt(Object *obj);
void Obj_SetForwardSpeed(Object *obj, s32 speed);
s32 Obj_TickTimer(Object *obj);
s32 ipow(s32 base, s32 exp);
void WorldToScreen(f32 *pos, s32 *out);
f32 Vec3_AimAngles(f32 *from, f32 *to, f32 *delta, s32 *angles);

#endif
