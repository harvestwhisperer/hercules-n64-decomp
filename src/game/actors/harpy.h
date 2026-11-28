#ifndef SRC_GAME_ACTORS_HARPY_H
#define SRC_GAME_ACTORS_HARPY_H

#include "ultra64.h"
#include "types/object.h"

Object *Harpy_Create(s32 x, s32 y, s32 z);
void Harpy_Defeated(Object *obj);
void Harpy_PickWanderPoint(Object *obj);
void Harpy_Update(Object *obj);
void Harpy_PlayHitSounds(Object *obj);
void Harpy_Hurt(Object *obj);
s32 Harpy_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 push, s32 arg7);
void Obj_PlayAnimCycleSfx(Object *obj);

#endif
