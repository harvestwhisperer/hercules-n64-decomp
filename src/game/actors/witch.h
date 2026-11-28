#ifndef SRC_GAME_ACTORS_WITCH_H
#define SRC_GAME_ACTORS_WITCH_H

#include "ultra64.h"
#include "types/object.h"

Object *Witch_Create(s32 x, s32 y, s32 z);
void Witch_Update(Object *obj);
void Witch_PlayHitSounds(Object *obj);
void Witch_Hurt(Object *obj);
void Witch_Rise(Object *obj, s32 step);
void Witch_Sink(Object *obj, s32 step);
void Witch_Defeated(Object *obj);
s32 Witch_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 push, s32 arg7);

#endif
