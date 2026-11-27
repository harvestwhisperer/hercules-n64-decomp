#include "common.h"

INCLUDE_ASM("lib/zlib/src/inftrees", huft_build);

INCLUDE_RODATA("lib/zlib/src/inftrees", inflate_copyright);

INCLUDE_RODATA("lib/zlib/src/inftrees", cplens);

INCLUDE_RODATA("lib/zlib/src/inftrees", D_8000777C);

INCLUDE_RODATA("lib/zlib/src/inftrees", cpdist);

INCLUDE_RODATA("lib/zlib/src/inftrees", D_80007870);

INCLUDE_ASM("lib/zlib/src/inftrees", inflate_trees_bits);

INCLUDE_ASM("lib/zlib/src/inftrees", inflate_trees_dynamic);

INCLUDE_ASM("lib/zlib/src/inftrees", falloc);

INCLUDE_ASM("lib/zlib/src/inftrees", inflate_trees_fixed);

INCLUDE_ASM("lib/zlib/src/inftrees", inflate_trees_free);
