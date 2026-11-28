#ifndef SRC_GAME_ACTORS_WOLF_H
#define SRC_GAME_ACTORS_WOLF_H

#include "ultra64.h"
#include "types/object.h"

Object *Wolf_Create(s32 x, s32 y, s32 z, s32 model);
void Wolf_Defeated(Object *obj);
void Wolf_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Wolf_Fight(Object *obj, s32 dist);
void Wolf_PlayHitSounds(Object *obj);
void Wolf_Hurt(Object *obj);
void Wolf_TurnToPlayer(Object *obj);
void Wolf_Update(Object *obj);
s32 Wolf_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7);
void Wolf_Footsteps(Object *obj, s32 sfx);

#endif
