#ifndef SRC_GAME_PLAYER_HERCULES_H
#define SRC_GAME_PLAYER_HERCULES_H

#include "ultra64.h"
#include "types/object.h"

extern void (*sMagicEffect)(Object *obj); /* spell: effect started after the wind-up (Hercules_Spells) */

void Hercules_LoadModel(s32 type);
void Hercules_LoadPlayer(s32 type);
Object *Hercules_CreateNpc(s32 slot, s32 x, s32 y, s32 z);
Object *Hercules_InitNpc(Object *obj, s32 x, s32 y, s32 z);
void Hercules_NpcUpdate(Object *obj);
Object *Hercules_Create(s32 slot);
Object *Hercules_Init(Object *obj);
void Hercules_Die(Object *obj);
void Hercules_AnimMove(Object *obj);
s32 Hercules_ComboNext(Object *obj);
s32 Hercules_Attack(Object *obj);
void Hercules_Actions(Object *obj, s32 animDone);
void Hercules_Jump(Object *obj);
void Hercules_Update(Object *obj);
void Hercules_UpdateSector(Object *obj);
s32 Hercules_ScanContacts(Object *obj);
void RockPiece_Update(Object *obj);
void EarthSpell_Create(Object *obj);
void Hercules_Spells(Object *obj);
s32 Hercules_TakeHit(Object *attacker, Object *obj, s32 health);
void Hercules_LockedUpdate(Object *obj);
void Hercules_WalkPath(Object *obj);
void Hercules_InitPaths(Object *obj);
void Hercules_Footsteps(Object *obj, s32 surface, s32 bank);

#endif
