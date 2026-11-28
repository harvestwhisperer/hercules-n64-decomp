#ifndef SRC_GAME_ACTORS_ARES_H
#define SRC_GAME_ACTORS_ARES_H

#include "ultra64.h"
#include "types/object.h"

void Warrior_Draw(Object *obj);
void Warrior_DrawHeld(Object *obj);
Object *Warrior_Create(s32 x, s32 y, s32 z, s32 weaponModel, s32 model);
void Warrior_Defeated(Object *obj);
void WarriorTrail_Update(Object *trail);
void Warrior_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
void Warrior_Fight(Object *obj, s32 dist);
void Warrior_PlayHitSounds(Object *obj);
void Warrior_Hurt(Object *obj);
void Warrior_KnockedDown(Object *obj);
void Warrior_TurnToPlayer(Object *obj);
void Warrior_Update(Object *obj);
s32 Warrior_Collide(Object *obj, Object *other, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 pushOther, s32 knockDown, s32 arg8, s32 canBlock);
void Warrior_WaitDialog(Object *obj);
s32 Warrior_TryBlock(Object *obj);
s32 Warrior_ChooseAttack(Object *obj, f32 speed);
void Warrior_AttackMove(Object *obj);
void Warrior_SpellHit(Object *obj, s32 damage, s32 arg2, s32 arg3);
void Warrior_SpellHitUpdate(Object *obj);
void Warrior_Footsteps(Object *obj, s32 sfx, s32 bank);
void Ares_SummonWaves(Object *obj);
void Ares_Split(Object *obj);
void Ares_CopyVanish(Object *obj);
void Warrior_LoadAnimSet2(void);
void Warrior_LoadAnimSet1(void);

#endif
