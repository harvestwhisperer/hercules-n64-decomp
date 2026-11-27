#include "common.h"

INCLUDE_ASM("lib/libultra/src/audio/reverb", alFxPull);

INCLUDE_ASM("lib/libultra/src/audio/reverb", alFxParam);

INCLUDE_ASM("lib/libultra/src/audio/reverb", alFxParamHdl);

INCLUDE_ASM("lib/libultra/src/audio/reverb", _loadOutputBuffer);

INCLUDE_ASM("lib/libultra/src/audio/reverb", _loadBuffer);

INCLUDE_ASM("lib/libultra/src/audio/reverb", _saveBuffer);

INCLUDE_ASM("lib/libultra/src/audio/reverb", _filterBuffer);

#if defined(VERSION_PAL)
INCLUDE_RODATA("lib/libultra/src/audio/reverb", D_80007F80);

#endif
INCLUDE_ASM("lib/libultra/src/audio/reverb", _doModFunc);
