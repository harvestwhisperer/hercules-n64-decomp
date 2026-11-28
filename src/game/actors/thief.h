#ifndef SRC_GAME_ACTORS_THIEF_H
#define SRC_GAME_ACTORS_THIEF_H

#include "ultra64.h"
#include "types/object.h"

Object *Thief_Create(s32 x, s32 y, s32 z);
void Thief_Defeated(Object *obj);
void Thief_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Thief_Approach(Object *obj, s32 dist);
void Thief_PlayHitSounds(Object *obj);
void Thief_Hurt(Object *obj);
void Thief_KnockedDown(Object *obj);
void Thief_TurnToPlayer(Object *obj);
void Thief_Update(Object *obj);
s32 Thief_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7, s32 arg8);
void Thief_Footsteps(Object *obj, s32 sfx);

#endif
