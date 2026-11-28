#include "common.h"
#include "src/game/core/resource.h"
#include "src/game/core/string.h"
#include "src/game/core/main.h"
#include "src/game/core/heap.h"

/*
 * First-fit heap over end of .bss .. 0x803FFFF0. Each block is an 8-byte header and its data:
 *   word 0: data size in bytes (a multiple of 8), | 1 when the block is free
 *   word 1: tag of the allocation (gAllocTag when allocated), 0 when free
 * The list ends with a header word of -2.
 */

extern s32 sHeapInitialized;   /* heap initialised */
extern s32 sHeapBytesUsed;   /* bytes allocated */
extern s32 sHeapEnd;   /* heap end */
extern s32 sHeapBytesFree;   /* bytes free */
extern s32 *sHeapStart;  /* first block header */
extern s32 sHeapLargestBlock;   /* largest header word, set by Heap_Check */
extern u8 main_BSS_END[]; /* linker: end of .bss */

#define HEAP_FREE 1
#define HEAP_END -2

void free(void *ptr) {
    s32 *block;
    s32 size;

    if (ptr != NULL) {
        block = (s32 *)ptr - 2;
        size = block[0] & ~HEAP_FREE;
        sHeapBytesUsed -= size;
        sHeapBytesFree += size;
        block[0] |= HEAP_FREE;
        Heap_Coalesce();
    }
}

/* Returns the total size of the free blocks. */
s32 Heap_GetFreeTotal(void) {
    s32 *block = sHeapStart;
    s32 total = 0;
    s32 word;

    while ((word = block[0]) > 0) {
        if (word & HEAP_FREE) {
            total += word & ~HEAP_FREE;
        }
        word &= ~HEAP_FREE;
        block += (word + 8) >> 2;
    }
    return total;
}

/* Returns the size of the largest free block. */
u32 Heap_GetLargestFree(void) {
    s32 *block = sHeapStart;
    u32 largest = 0;
    s32 word;

    while ((word = block[0]) > 0) {
        if (word & HEAP_FREE) {
            if (largest < (u32)(word & ~HEAP_FREE)) {
                largest = word & ~HEAP_FREE;
            }
        }
        word &= ~HEAP_FREE;
        block += (word + 8) >> 2;
    }
    return largest;
}

void *calloc(s32 count, s32 size) {
    s32 total = count * size;
    void *ptr = Heap_Alloc(total);

    if ((u32)ptr & 7) {
        fatal_error("unaligned calloc !!!");
    }
    if (ptr == NULL) {
        fatal_error("zero calloc !!!");
    }
    memset(ptr, 0, total);
    return ptr;
}

void *malloc(s32 size) {
    void *ptr = Heap_Alloc(size);

    if ((u32)ptr & 7) {
        fatal_error("unaligned malloc !!!");
    }
    if (ptr == NULL) {
        fatal_error("zero malloc !!!");
    }
    return ptr;
}

/* Allocates `size` bytes (rounded up to 8) from the first free block that fits, splitting off
 * the rest. Sets up the heap on first use. */
void *Heap_Alloc(s32 size) {
    s32 *block;
    s32 *found;
    s32 word;
    s32 isFree;

    if (!sHeapInitialized) {
        sHeapInitialized = TRUE;
        Heap_Init(main_BSS_END, (void *)0x803FFFF0);
    }
    size = (size + 7) & ~7;
    block = sHeapStart;
    sHeapBytesUsed += size;
    sHeapBytesFree -= size;
    while (TRUE) {
        word = block[0];
        isFree = word & HEAP_FREE;
        word &= ~HEAP_FREE;
        if (word < 0) {
            fatal_error("OUT OF MEMORY !!!");
            return NULL;
        }
        if (isFree) {
            if (word == size) {
                block[0] = word;
                block[1] = gAllocTag;
                return block + 2;
            }
            if (word >= size + 8) {
                block[0] = size;
                block[1] = gAllocTag;
                found = block;
                block = (s32 *)((u8 *)block + (size + 8));
                block[0] = (word - size - 8) | HEAP_FREE;
                block[1] = 0;
                return found + 2;
            }
        }
        block = (s32 *)((u8 *)block + (word + 8));
    }
}

/* Makes [start, end) (rounded inwards to 8) one free block and the end marker, then reserves
 * 0x801B5000-0x80296000: six 320x240 16-bit buffers (the Z buffer and both framebuffers among them). */
void Heap_Init(void *start, void *end) {
    s32 *heap = (s32 *)(((u32)start + 7) & ~7);
    s32 *block;
    u32 word;

    sHeapEnd = (u32)end & ~7;
    sHeapBytesFree = sHeapEnd - (u32)heap;
    sHeapStart = heap;
    word = ((sHeapBytesFree - 16) & ~7) | HEAP_FREE;
    heap[0] = word;
    block = heap;
    block += (word >> 2) + 2;
    block[0] = HEAP_END;
    Heap_Reserve((void *)0x801B5000, 0xE1000);
}

/* Splits the first (free) block around an allocated block of `size` bytes at `ptr`. */
void Heap_Reserve(void *ptr, s32 size) {
    s32 *first;
    s32 firstWord;
    s32 offset;
    s32 unused[2];

    sHeapBytesUsed += size + 16;
    sHeapBytesFree -= size + 16;
    first = sHeapStart;
    firstWord = first[0];
    offset = (u8 *)ptr - (u8 *)first;
    first[0] = (offset - 16) | HEAP_FREE;
    firstWord &= ~HEAP_FREE;
    ((s32 *)ptr)[-2] = size;
    *(s32 *)((u8 *)ptr + size) = (firstWord - size - offset) | HEAP_FREE;
}

/* Frees every block allocated with `tag`; returns how many, or -1 if the list end is corrupt. */
s32 Heap_FreeTag(s32 tag) {
    s32 *block;
    s32 count = 0;
    s32 word;

restart:
    block = sHeapStart;
    while (TRUE) {
        word = block[0];
        if (word < 0) {
            break;
        }
        if (!(word & HEAP_FREE) && block[1] == tag) {
            free(block + 2);
            count++;
            goto restart;
        }
        word >>= 2;
        block = (s32 *)((u8 *)&block[word] + 8);
    }
    if (word == HEAP_END) {
        return count;
    }
    return -1;
}

#ifdef NON_MATCHING
/* Merges each run of adjacent free blocks into one. Register allocation differs: the ROM keeps
 * word in $a0 and block in $a2 and sums ((run[0] & ~1) + 8) + (word & ~1) in that order. */
void Heap_Coalesce(void) {
    s32 *run = NULL;
    s32 *block = sHeapStart;
    s32 word;
    s32 size;

    while (TRUE) {
        word = block[0];
        if (word <= 0) {
            return;
        }
        if (word & HEAP_FREE) {
            if (run != NULL) {
                size = (run[0] & ~HEAP_FREE) + 8 + (word & ~HEAP_FREE);
                block = run;
                run[0] = size | HEAP_FREE;
                word = size;
            } else {
                run = block;
            }
        } else {
            run = NULL;
        }
        block = (s32 *)((u8 *)block + ((word & ~HEAP_FREE) + 8));
    }
}
#else
INCLUDE_ASM("src/game/core/heap", Heap_Coalesce);
#endif

#ifdef NON_MATCHING
/* Shrinks the allocation at `ptr` to `size` bytes and frees the rest; returns `ptr`.
 * The ROM stores the header through `block`; ours addresses it from `ptr`, so the $s registers
 * differ. */
void *Heap_Shrink(void *ptr, u32 size) {
    s32 *block = (s32 *)ptr - 2;
    u32 oldSize = block[0];
    u32 n;
    s32 *tail;

    if (oldSize < size) {
        fatal_error("OLD LENGTH TOO SMALL");
    }
    n = size + 8;
    block[0] = size;
    block[1] = gAllocTag;
    tail = (s32 *)((u8 *)block + n);
    tail[0] = (oldSize - n) | HEAP_FREE;
    tail[1] = 0;
    free(tail + 2);
    return ptr;
}
#else
INCLUDE_ASM("src/game/core/heap", Heap_Shrink);
#endif

/* Counts the blocks and records the largest header word in sHeapLargestBlock; returns the count, or -1
 * if the list end is corrupt. */
s32 Heap_Check(void) {
    s32 *block = sHeapStart;
    s32 count = 0;
    s32 word;

    sHeapLargestBlock = 0;
    while (TRUE) {
        word = block[0];
        if (word < 0) {
            break;
        }
        if (sHeapLargestBlock < word) {
            sHeapLargestBlock = word;
        }
        word >>= 2;
        block = (s32 *)((u8 *)&block[word] + 8);
        count++;
    }
    if (word == HEAP_END) {
        return count;
    }
    return -1;
}
