#ifndef LIB_ZLIB_SRC_UNCOMPR_H
#define LIB_ZLIB_SRC_UNCOMPR_H

#include "ultra64.h"

/* zlib 1.0.8 one-shot inflate (Bytef *, uLongf *, const Bytef *, uLong). */
s32 uncompress(u8 *dest, u32 *destLen, const u8 *source, u32 sourceLen);

#endif
