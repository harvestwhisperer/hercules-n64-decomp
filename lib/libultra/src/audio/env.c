#include "common.h"

INCLUDE_ASM("lib/libultra/src/audio/env", alEnvmixerPull);

INCLUDE_ASM("lib/libultra/src/audio/env", alEnvmixerParam);

INCLUDE_ASM("lib/libultra/src/audio/env", _pullSubFrame);

INCLUDE_ASM("lib/libultra/src/audio/env", _frexpf);

INCLUDE_ASM("lib/libultra/src/audio/env", _ldexpf);

INCLUDE_RODATA("lib/libultra/src/audio/env", D_80007E90);

INCLUDE_ASM("lib/libultra/src/audio/env", _getRate);

INCLUDE_ASM("lib/libultra/src/audio/env", _getVol);
