#ifndef SRC_GAME_ACTORS_SATYR_H
#define SRC_GAME_ACTORS_SATYR_H

#include "ultra64.h"
#include "types/object.h"

void Satyr_InitRanges(s32 area);
s32 Satyr_DistanceClass(s32 dist);
s32 Satyr_Stand(Object *obj);
s32 Satyr_Walk(Object *obj);
s32 Satyr_FacePlayer(Object *obj);
s32 Satyr_Charge(Object *obj);
s32 Satyr_Shoot(Object *obj);
s32 Satyr_BackOff(Object *obj);
s32 Satyr_ShootClose(Object *obj);
s32 Satyr_ChargeBlocked(Object *obj);
s32 Satyr_Stranded(Object *obj);
s32 Satyr_WalkInPlace(Object *obj);
s32 Satyr_Turn(Object *obj);
s32 Satyr_Freeze(Object *obj);
Object *Satyr_Create(s32 x, s32 y, s32 z);
void Satyr_Update(Object *obj);
void Satyr_Defeated(Object *obj);
void Satyr_PlayHitSounds(Object *obj);
void Satyr_Hurt(Object *obj);
void Satyr_KnockedDown(Object *obj);
s32 Satyr_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8);
void Arrow_Destroy(Object *obj);
Object *Arrow_CreatePlayer(Object *shooter, Object *target, s32 aim);
Object *Arrow_Create(Object *shooter, Object *target);
void Arrow_Update(Object *obj);
void Satyr_Footsteps(Object *obj, s32 sfx);

#endif
