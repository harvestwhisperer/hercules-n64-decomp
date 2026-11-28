#ifndef SRC_GAME_CORE_HEAP_H
#define SRC_GAME_CORE_HEAP_H

#include "ultra64.h"

/* Game heap: first-fit blocks with 8-byte headers {size | free, tag}. */
void free(void *ptr);
s32 Heap_GetFreeTotal(void);
u32 Heap_GetLargestFree(void);
void *calloc(s32 count, s32 size);
void *malloc(s32 size);
void *Heap_Alloc(s32 size);
void Heap_Init(void *start, void *end);
void Heap_Reserve(void *ptr, s32 size);
s32 Heap_FreeTag(s32 tag);
void Heap_Coalesce(void);
void *Heap_Shrink(void *ptr, u32 size);
s32 Heap_Check(void);

#endif
