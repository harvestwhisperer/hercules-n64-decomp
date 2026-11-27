#include "common.h"

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonWriteWordTo);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonReadWordAt);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonMemcpy);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonCopyWords);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonReadMem);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonWriteMem);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonListProcesses);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonLoadProgram);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonGetExeName);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonGetRegionCount);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmem", __rmonGetRegions);

INCLUDE_RODATA("lib/libultra/src/rmon/rmonmem", D_80008060);

INCLUDE_RODATA("lib/libultra/src/rmon/rmonmem", D_80008068);
