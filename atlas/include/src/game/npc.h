#ifndef SRC_GAME_NPC_H
#define SRC_GAME_NPC_H

#include "ultra64.h"
#include "types/object.h"
#include "types/unknown.h"

void Npc_PushOut(Object *npc, Object *other);
Object *Salmoneus_Create(s32 x, s32 y, s32 z);
void Salmoneus_Update(Object *obj);
Object *Chiron_Create(s32 x, s32 y, s32 z);
void Chiron_Update(Object *obj);
void Chiron_WalkPath(Object *obj);
void Chiron_Wander(Object *obj, s32 radius, s32 homeX, s32 homeZ);
Object *Aphrodite_Create(s32 x, s32 y, s32 z);
Object *Scribe_Create(s32 x, s32 y, s32 z);
Object *func_800597B4(s32 x, s32 y, s32 z);
Object *Cat_Create(s32 x, s32 y, s32 z);
void Cat_Update(Object *obj);
void func_80059EBC(Object *obj);
s32 Townsperson_Hit(Object *obj, Object *attacker, s32 *range, s32 maxDist, s32 damage, s32 arg5,
                  s32 arg6, s32 angle);
void Townsperson_KnockOver(Object *obj);
void Obj_FadeOut(Object *obj);
Object *func_8005A608(s32 x, s32 y, s32 z);
Object *func_8005A724(s32 x, s32 y, s32 z);
void func_8005A884(Object *obj);
Object *Mayor_Create(s32 x, s32 y, s32 z);
void Npc_Update(Object *obj);
Object *Hephaestus_Create(s32 x, s32 y, s32 z);
void Hephaestus_Update(Object *obj);
void Hephaestus_Talk(Object *obj);
void Npc_Footsteps(Object *obj, s32 ground);
Object *Baker_Create(s32 x, s32 y, s32 z);
Object *Zeus_Create(s32 x, s32 y, s32 z);
Object *Farmer_Create(s32 x, s32 y, s32 z);
Object *func_8005B854(s32 x, s32 y, s32 z);
Object *func_8005B994(s32 x, s32 y, s32 z);
void func_8005BACC(Object *obj);
Object *func_8005BC8C(s32 x, s32 y, s32 z);
void func_8005BDD0(Object *obj);
Object *func_8005C028(s32 x, s32 y, s32 z);
void func_8005C128(Object *obj);

#endif
