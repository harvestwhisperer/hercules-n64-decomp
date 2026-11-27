#include "common.h"

INCLUDE_ASM("lib/zlib/src/inflate", inflateReset);

INCLUDE_ASM("lib/zlib/src/inflate", inflateEnd);

INCLUDE_ASM("lib/zlib/src/inflate", inflateInit2_);

INCLUDE_ASM("lib/zlib/src/inflate", inflateInit_);

INCLUDE_ASM("lib/zlib/src/inflate", inflate);

INCLUDE_ASM("lib/zlib/src/inflate", inflateSetDictionary);

INCLUDE_ASM("lib/zlib/src/inflate", inflateSync);

INCLUDE_ASM("lib/zlib/src/inflate", inflateSyncPoint);

INCLUDE_RODATA("lib/zlib/src/inflate", mark);
