#include "common.h"

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemInit);

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemMalloc);

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemRemaining);

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemGetHeapAddr);

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemSet);

INCLUDE_ASM("lib/libmus/src/lib_memory", __MusIntMemMove);
