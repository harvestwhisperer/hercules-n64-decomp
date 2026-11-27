#include "common.h"

INCLUDE_ASM("lib/libmus/src/aud_dma", __MusIntDmaInit);

INCLUDE_ASM("lib/libmus/src/aud_dma", __MusIntDmaProcess);

INCLUDE_ASM("lib/libmus/src/aud_dma", __CallBackDmaNew);

INCLUDE_ASM("lib/libmus/src/aud_dma", __CallBackDmaProcess);

INCLUDE_ASM("lib/libmus/src/aud_dma", __MusIntDmaSample);
