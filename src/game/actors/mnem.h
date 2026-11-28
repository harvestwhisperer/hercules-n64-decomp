#ifndef SRC_GAME_ACTORS_MNEM_H
#define SRC_GAME_ACTORS_MNEM_H

#include "ultra64.h"
#include "types/object.h"

Object *Mnem_Create(s32 x, s32 y, s32 z, s32 model);
void Mnem_Defeated(Object *obj);
void Mnem_Update(Object *obj);
void Mnem_Hurt(Object *obj);
void Mnem_Resume(Object *obj);
void Mnem_RockUpdate(Object *obj);

#endif
