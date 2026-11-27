#include "common.h"

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonGetGRegisters);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonSetGRegisters);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonGetFRegisters);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonSetFRegisters);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", rmonGetRcpRegister);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonGetSRegs);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonSetSRegs);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonGetVRegs);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonSetVRegs);

INCLUDE_ASM("lib/libultra/src/rmon/rmonregs", __rmonGetRegisterContents);
