#ifndef TYPES_RESOURCE_H
#define TYPES_RESOURCE_H

/* Resource slots. */

#include "ultra64.h"
#include "macros.h"

/* Loaded resource (src/game/core/resource table, indexed by resource ID). */
typedef struct ResourceSlot {
    /* 0x0 */ void *data;
    /* 0x4 */ s32 size;
    /* 0x8 */ s32 tag;   /* gAllocTag when loaded */
} ResourceSlot;
SIZE_ASSERT(ResourceSlot, 0xC);

#endif
