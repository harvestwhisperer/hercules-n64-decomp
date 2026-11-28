#ifndef SRC_GAME_ACTORS_CYCLOPS_H
#define SRC_GAME_ACTORS_CYCLOPS_H

#include "ultra64.h"
#include "types/object.h"

Object *Cyclops_Create(s32 x, s32 y, s32 z);
void Cyclops_Defeated(Object *obj);
void Cyclops_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Cyclops_Fight(Object *obj, s32 dist);
void Cyclops_TurnToPlayer(Object *obj);
void Cyclops_PlayHitSounds(Object *obj);
void Cyclops_Hurt(Object *obj);
void Cyclops_Update(Object *obj);
void Cyclops_KnockedDown(Object *obj);
s32 Cyclops_TryBlock(Object *obj);
s32 Cyclops_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8);
void Cyclops_Footsteps(Object *obj, s32 sfx);

#endif
