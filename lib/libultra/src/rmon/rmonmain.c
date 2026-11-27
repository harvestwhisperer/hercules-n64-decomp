#include "common.h"

INCLUDE_ASM("lib/libultra/src/rmon/rmonmain", __rmonSendHeader);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmain", __rmonSendReply);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmain", __rmonSendData);

INCLUDE_ASM("lib/libultra/src/rmon/rmonmain", rmonMain);
