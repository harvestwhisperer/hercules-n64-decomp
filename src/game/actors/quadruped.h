#ifndef SRC_GAME_ACTORS_QUADRUPED_H
#define SRC_GAME_ACTORS_QUADRUPED_H

#include "ultra64.h"
#include "types/object.h"

Object *Quadruped_Create(s32 x, s32 y, s32 z, s32 model);
void Quadruped_Defeated(Object *obj);
void Quadruped_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Quadruped_Fight(Object *obj, s32 dist);
void Quadruped_PlayHitSounds(Object *obj);
void Quadruped_Hurt(Object *obj);
void Quadruped_TurnToPlayer(Object *obj);
void Quadruped_Update(Object *obj);
s32 Quadruped_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7);
void Quadruped_Footsteps(Object *obj, s32 sfx);

#endif
