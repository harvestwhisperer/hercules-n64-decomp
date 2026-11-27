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

/* `image` resource (docs/resources.md): RGBA16 or RGBA32 texels after a 16-byte header. */
typedef struct RscImage {
    /* 0x00 */ s32 width;
    /* 0x04 */ s32 height;
    /* 0x08 */ s32 depth; /* bits per texel: 16 or 32 */
    /* 0x0C */ s32 unk_C;
    /* 0x10 */ u8 texels[0];
} RscImage;
SIZE_ASSERT(RscImage, 0x10);

#endif
