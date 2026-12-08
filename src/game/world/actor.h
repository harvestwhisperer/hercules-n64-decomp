#ifndef SRC_GAME_WORLD_ACTOR_H
#define SRC_GAME_WORLD_ACTOR_H

#include "ultra64.h"
#include "types/object.h"
#include "types/actor.h"

extern s32 gInteractPressed;
extern LockOnEntry gLockOnList[10]; /* lock-on candidates, nearest first (LockOn_Next) */
extern s32 D_801460C8;               /* 0: hit arcs are halved (Obj_InHitArc); 1: attacks turn to the nearest enemy */
extern Object *gThrownObject;           /* object thrown last (Obj_Throw) */
extern s32 gNoAttackerFrames;

/* Stick magnitude to player speed (0..82): full speed at a raw magnitude of 72. */
#define STICK_SPEED_SCALE (82.0f / 72.0f)

s32 Obj_Distance(Object *a, Object *b, s32 arg2, s32 arg3);
s32 Obj_DistanceXZ(Object *obj, f32 x, f32 z);
s32 Obj_DistanceTo(Object *obj, f32 x, f32 y, f32 z);
f32 Vec3_Distance(f32 *a, f32 *b);
void Obj_PushOut(Object *a, Object *b, s32 arg2, s32 arg3);
void PushBlock_Init(Object *obj);
void Throwable_Init(Object *obj);
s32 Throwable_Fly(Object *obj);
void Obj_PickUp(Object *obj, Object *target);
void Obj_Release(Object *carrier);
void Obj_PutDown(Object *carrier, s32 throwIt);
void Obj_Throw(Object *carrier);
void Carried_Update(Object *obj);
s32 Obj_SideOf(Object *obj, Object *other);
s32 Obj_InView(Object *obj, Object *target, s32 angle, s32 arg3);
s32 PointInCone(f32 x, f32 z, s32 angle, f32 targetX, f32 targetZ, s32 range);
s32 Obj_CanHit(Object *obj, Object *target, s32 angle, s32 dist);
s32 Obj_FacingEachOther(Object *obj, Object *target, s32 angle);
Object *Obj_FindNearestInCone(Object *obj, s32 lo, s32 hi, s32 range, s32 angle, s32 orBehind);
Object *Obj_FindNearest(Object *obj, s32 lo, s32 hi, s32 range, s32 arg4, s32 arg5);
Object *LockOn_Next(Object *obj, Object *current, s32 lo, s32 hi, s32 range, s32 arg5);
void LockOn_Sort(LockOnEntry *list, s32 left, s32 right);
void LockOn_Swap(LockOnEntry *list, s32 i, s32 j);
s32 Obj_TakeDamage(Object *attacker, Object *target, s32 damage);
void DazeFx_Spawn(Object *obj);
void DazeFx_Update(Object *obj);
Object *Obj_BumpActors(Object *obj, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
void Obj_TurnToward(Object *obj, Object *target, s32 arg2);
void Spawner_Update(Object *obj);
Object *Spawner_CreateModel(Object *src);
void SpawnerModel_Update(Object *obj);
void Spawner_Destroyed(Object *obj);
s32 Spawner_Contact(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4);
s32 ScriptObj_Contact(Object *obj, Object *other, s32 damage, s32 arg3, s32 arg4);
s32 ObjectisInSector(Object *obj, s32 sector);
s32 Obj_InSectorKind(Object *obj, s32 kind);
s32 PointInSector(s32 x, s32 z, s32 sector);
void Obj_UpdateSector(Object *obj, s32 x, s32 z);
s32 Pickup_Bounce(Object *obj, s32 bounce);
void Pickup_Update(Object *obj);
void Obj_DropItem(Object *obj);
s32 Pickup_Contact(Object *obj, Object *other);
s32 Obj_InHitArc(Object *a, Object *b, s32 dir, s32 angle);
s32 Obj_TakeAttackSlot(Object *obj);
void Obj_ReleaseAttackSlot(Object *obj);
s32 Chest_Contact(Object *obj, Object *other);
s32 Fire_Contact(Object *obj, Object *other);
void Obj_SpawnDebris(Object *src, s32 model, s32 anim);
void Debris_Update(Object *obj);
s32 Obj_UpdateVisible(Object *obj);
s32 Actor_OutOfRange(Object *obj, s32 dist, s32 range);
void Actor_Wander(Object *obj, s32 walkAnim, s32 standAnim, s32 homeX, s32 homeZ);
void Actor_Grabbed(Object *obj, Object *holder);
void Actor_HeldUpdate(Object *obj);
void Actor_HeldHit(Object *holder);
void Actor_Release(Object *holder);
void Actor_PlaceInFront(Object *holder, Object *held);
void Obj_FallToFloor(Object *obj);
s32 Solid_Contact(Object *obj, Object *other, s32 *range, s32 maxDist, s32 arg4);
void Actor_PlayFootstep(Object *obj, s32 arg1);
s32 Obj_MoveTowards(Object *obj, f32 x, f32 y, f32 z, s32 arg4, s32 arg5, s32 arg6);
void Actor_SpellHit(Object *obj, s32 damage);
void Breakable_SpellHit(Object *obj, s32 damage);
void Actor_SpellHitUpdate(Object *obj);
void Breakable_SpellHitUpdate(Object *obj);
void Throwable_Update(Object *obj);
void Actor_FloorHazard(Object *obj);
s32 Obj_CanMoveBack(Object *obj);
s32 Obj_CanMoveForward(Object *obj);

#endif
