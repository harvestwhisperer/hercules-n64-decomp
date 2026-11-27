#include "common.h"

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonSetBreak);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonListBreak);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonClearBreak);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonGetBranchTarget);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonSetSingleStep);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonGetExceptionStatus);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonHitBreak);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonHitSpBreak);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", __rmonHitCpuFault);

INCLUDE_ASM("lib/libultra/src/rmon/rmonbrk", rmonFindFaultedThreads);
