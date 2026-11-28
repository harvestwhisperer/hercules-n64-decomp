#ifndef SRC_GAME_WORLD_SETUP_H
#define SRC_GAME_WORLD_SETUP_H

#include "ultra64.h"
#include "types/object.h"

void Game_Init(void);
void Game_CreateBaseObjects(void);
Object *Obj_CreateModel(s32 slot);
Object *Obj_CreateGeneric(void);
void Fog_Apply(void);
void Game_ResetProgress(void);
void Game_InitGlobals(void);

#endif
