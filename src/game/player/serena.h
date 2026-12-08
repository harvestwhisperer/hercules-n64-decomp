#ifndef SRC_GAME_PLAYER_SERENA_H
#define SRC_GAME_PLAYER_SERENA_H

#include "ultra64.h"
#include "types/object.h"

void Serena_LoadModel(void);
void Serena_LoadPlayer(void);
Object *Serena_CreateNpc(s32 x, s32 y, s32 z);
Object *Serena_InitNpc(Object *obj, s32 x, s32 y, s32 z);
void Serena_NpcUpdate(Object *obj);
Object *Serena_Create(void);
Object *Serena_Init(Object *obj);
void Serena_Die(Object *obj);
s32 Serena_AimPitch(Object *obj, Object *target);
void Serena_Jump(Object *obj);
void Serena_Update(Object *obj);
void Serena_UpdateSector(Object *obj);
void Serena_Actions(Object *obj, s32 animDone);
s32 Serena_ScanContacts(Object *obj);
s32 Serena_TakeHit(Object *attacker, Object *obj, s32 health);
void Serena_LockedUpdate(Object *obj);
void Serena_WalkPath(Object *obj);
void Serena_InitPath(Object *obj);
Object *Player_FindAimTarget(Object *viewer, s32 lo, s32 hi);
void Serena_Footsteps(Object *obj, s32 surface, s32 bank);

#endif
