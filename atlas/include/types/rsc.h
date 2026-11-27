#ifndef TYPES_RSC_H
#define TYPES_RSC_H

#include "ultra64.h"
#include "macros.h"

/* Resource archive index entry (docs/rom_layout.md); little-endian in the ROM, swapped on load. */
typedef struct RscEntry {
    /* 0x0 */ u32 offset; /* offset of the zlib stream from the archive start; cartridge address once loaded */
    /* 0x4 */ u32 size;   /* inflated size */
} RscEntry;
SIZE_ASSERT(RscEntry, 0x8);

#endif
