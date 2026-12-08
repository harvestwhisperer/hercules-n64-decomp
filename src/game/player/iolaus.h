#ifndef SRC_GAME_PLAYER_IOLAUS_H
#define SRC_GAME_PLAYER_IOLAUS_H

#include "ultra64.h"
#include "types/object.h"

void Iolaus_DestroyTrails(Object *obj);
void Iolaus_Destroy(Object *obj);
void Iolaus_LoadPlayer(s32 type);
void Iolaus_LoadModel(s32 type);
Object *Iolaus_CreateNpc(s32 slot, s32 x, s32 y, s32 z);
Object *Iolaus_InitNpc(Object *obj, s32 x, s32 y, s32 z);
void Iolaus_NpcUpdate(Object *obj);
Object *Iolaus_Create(s32 slot);
Object *Iolaus_Init(Object *obj);
void Iolaus_Die(Object *obj);
void Iolaus_AnimMove(Object *obj);
s32 Iolaus_ComboNext(Object *obj);
s32 Iolaus_Attack(Object *obj);
void Iolaus_Actions(Object *obj, s32 animDone);
void Iolaus_Jump(Object *obj);
void Iolaus_Update(Object *obj);
void Iolaus_UpdateSector(Object *obj);
s32 Iolaus_ScanContacts(Object *obj);
s32 Iolaus_TakeHit(Object *attacker, Object *obj, s32 health);
void Iolaus_LockedUpdate(Object *obj);
void Iolaus_WalkPath(Object *obj);
void Iolaus_InitPath(Object *obj);
void Iolaus_Footsteps(Object *obj, s32 surface, s32 bank);

#endif
