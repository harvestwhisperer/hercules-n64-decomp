#ifndef SRC_GAME_WORLD_OBJECT_H
#define SRC_GAME_WORLD_OBJECT_H

#include "ultra64.h"
#include "types/object.h"

/* Object pool: slots gObjPoolStart up to the high-water mark gObjPoolEnd. */
extern Object *gObjPoolStart; /* first slot */
extern Object *gObjPoolEnd; /* one past the last slot in use */
extern s32 gObjCount;           /* objects in use */

void Obj_NoOp(Object *obj);
Object *Obj_First(s32 arg0);
Object *Obj_End(s32 arg0);
void Obj_ResetPool(void);
Object *find_hole(void);
Object *find_hole_after(Object *start);
Object *Obj_Create(s32 type, s32 x, s32 y, s32 z);
void Obj_DrawAll(void);
void Obj_RunUpdates(void);
void Obj_DestroyType(s32 type);
void Obj_DestroyOutsideRange(s32 lo, s32 hi);
void Obj_DestroyAll(void);
void Obj_Free(Object *obj);
Object *Obj_FindType(s32 type, Object *prev);
Object *Obj_FindTypeRange(s32 lo, s32 hi, Object *prev, s32 flag);

#endif
