#ifndef SRC_GAME_ACTORS_MINOTAUR_H
#define SRC_GAME_ACTORS_MINOTAUR_H

#include "ultra64.h"
#include "types/object.h"

Object *Minotaur_Create(s32 x, s32 y, s32 z, s32 model);
void Minotaur_Defeated(Object *obj);
void Minotaur_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Minotaur_Fight(Object *obj, s32 dist);
void Minotaur_PlayHitSounds(Object *obj);
void Minotaur_Hurt(Object *obj);
void Minotaur_KnockedDown(Object *obj);
void Minotaur_TurnToPlayer(Object *obj);
void Minotaur_Update(Object *obj);
s32 Minotaur_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 arg7);
void Minotaur_Footsteps(Object *obj, s32 sfx);
s32 Minotaur_TryBlock(Object *obj);

#endif
