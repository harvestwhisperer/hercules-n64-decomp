#ifndef LIB_LIBULTRA_SRC_IO_PIRAWREAD_H
#define LIB_LIBULTRA_SRC_IO_PIRAWREAD_H

#include "ultra64.h"

/* Not in the 2.0I public headers (PRinternal/piint.h maps __osPiRawReadIo to it). */
s32 osPiRawReadIo(u32 devAddr, u32 *data);

#endif
