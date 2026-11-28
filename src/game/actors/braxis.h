#ifndef SRC_GAME_ACTORS_BRAXIS_H
#define SRC_GAME_ACTORS_BRAXIS_H

#include "ultra64.h"
#include "types/object.h"

Object *Braxis_Create(s32 x, s32 y, s32 z);
void Braxis_Defeated(Object *obj);
void Braxis_Hurt(Object *obj);
void Braxis_Update(Object *obj);

#endif
