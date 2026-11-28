#ifndef SRC_GAME_WORLD_MOJO_H
#define SRC_GAME_WORLD_MOJO_H

#include "ultra64.h"
#include "types/mojo.h"
#include "types/object.h"

void Mojo_SetDrawClass(Object *tmpl, s32 kind);
void Obj_CopyProps(Object *obj, Object *tmpl);
void Mojo_SetProperty(Object *tmpl, MojoChunk *chunk);
void Mojo_LoadLevel(s32 mojoId, s32 texBankId, s32 noPlayerStart);
void actor_type_load(s32 type);
Object *actor_spawn(s32 type, s32 x, s32 y, s32 z);
void Actor_SetParams(Object *obj, Object *tmpl, s32 type);

#endif
