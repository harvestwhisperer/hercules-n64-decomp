#include "common.h"

INCLUDE_ASM("lib/zlib/src/infblock", inflate_blocks_reset);

INCLUDE_ASM("lib/zlib/src/infblock", inflate_blocks_new);

INCLUDE_RODATA("lib/zlib/src/infblock", border);

INCLUDE_ASM("lib/zlib/src/infblock", inflate_blocks);

INCLUDE_ASM("lib/zlib/src/infblock", inflate_blocks_free);

INCLUDE_ASM("lib/zlib/src/infblock", inflate_set_dictionary);

INCLUDE_ASM("lib/zlib/src/infblock", inflate_blocks_sync_point);
