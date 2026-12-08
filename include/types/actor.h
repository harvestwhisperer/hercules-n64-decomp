#ifndef TYPES_ACTOR_H
#define TYPES_ACTOR_H

/* Actor helpers: aim target, lock-on list, level info, walk paths. */

#include "ultra64.h"
#include "macros.h"
#include "types/math.h"
#include "types/object.h"

/* Walking path (src/game/actors/npc sChironPaths[2], Chiron's paths, set by Chiron_Create). */
typedef struct WalkPath {
    /* 0x00 */ s32 count;
    /* 0x04 */ Vec3f pts[14]; /* the longest path, Iolaus' in area 0x3C, has 14 points */
} WalkPath;
SIZE_ASSERT(WalkPath, 0xAC);

/* Aim target of the first-person view (gAimTarget, chosen by Player_FindAimTarget in src/game/player/serena). */
typedef struct AimTarget {
    /* 0x00 */ Object *obj;
    /* 0x04 */ s32 dist;   /* Obj_Distance distance to the viewer */
    /* 0x08 */ s32 box;    /* aim box of the object hit: 0 head, 1 body */
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 x0;     /* screen rectangle of the box */
    /* 0x12 */ s16 y0;
    /* 0x14 */ s16 x1;
    /* 0x16 */ s16 y1;
} AimTarget;
SIZE_ASSERT(AimTarget, 0x18);

/* Lock-on candidate (gLockOnList[10]). */
typedef struct LockOnEntry {
    /* 0x0 */ Object *obj;
    /* 0x4 */ s16 dist;
} LockOnEntry;
SIZE_ASSERT(LockOnEntry, 0x8);

/* Level table entry (gLevelTable[64]): MOJO and texture bank resources of an area, and its name. */
typedef struct LevelInfo {
    /* 0x00 */ s32 mojoId;
    /* 0x04 */ s32 texBankId;
    /* 0x08 */ char name[12];
} LevelInfo;
SIZE_ASSERT(LevelInfo, 0x14);

#endif
