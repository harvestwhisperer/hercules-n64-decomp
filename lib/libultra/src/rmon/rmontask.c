#include "common.h"

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonMaskIdleThreadInts);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonGetTCB);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonStopUserThreads);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonListThreads);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonGetThreadStatus);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonThreadStatus);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonStopThread);

INCLUDE_ASM("lib/libultra/src/rmon/rmontask", __rmonRunThread);
