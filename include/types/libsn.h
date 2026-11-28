#ifndef TYPES_LIBSN_H
#define TYPES_LIBSN_H

#include "ultra64.h"
#include "macros.h"

/* Access bits of a HostMemRegion. */
#define HOST_MEM_READ    (1 << 0) /* the host may read (peek) it */
#define HOST_MEM_WRITE   (1 << 1) /* the host may write (poke) it */
#define HOST_MEM_BYTES   (1 << 2) /* accessed one byte at a time, through the PI */
#define HOST_MEM_PACKED  (1 << 3) /* written with read-modify-write word stores */

/* One region of the address map the SN debug monitor lets the host access: it ends at
 * `lastAddr` (inclusive) and starts after the previous entry's. */
typedef struct HostMemRegion {
    /* 0x0 */ u32 lastAddr;
    /* 0x4 */ u32 access; /* HOST_MEM_* */
} HostMemRegion;
SIZE_ASSERT(HostMemRegion, 0x8);

#endif
