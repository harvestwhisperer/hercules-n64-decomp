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

/* A saved 64-bit register; w[0] is its upper half (big-endian). */
typedef union HostReg {
    u64 d;
    u32 w[2];
} HostReg;

/* CPU context the SN debug monitor saves on entry (host_save_context) and restores on exit
 * (host_exc_handler). The host reads and writes it at addresses from 0xF1000000. host_io's C
 * reaches cop0[C0_SR].w[0], running and armed through their own symbols (host_saved_sr,
 * host_monitor_running, host_monitor_armed), the asm reaches excMask as host_exc_mask. */
typedef struct HostContext {
    /* 0x000 */ HostReg gpr[32];  /* gpr[26] ($k0) is the value the vector stub kept in ErrorEPC */
    /* 0x100 */ HostReg lo;
    /* 0x108 */ HostReg hi;
    /* 0x110 */ HostReg pc;       /* resume PC: ErrorEPC when Status.ERL is set, else EPC */
    /* 0x118 */ HostReg cop0[32];
    /* 0x218 */ HostReg fpr[32];  /* only when Status.CU1 is set; the odd ones only with Status.FR */
    /* 0x318 */ u32 fcr0;
    /* 0x31C */ u32 fcr31;
    /* 0x320 */ u8 running;       /* 1 while the program runs; on a stop, the exception code (0xFF
                                   * or 0 for the stop service calls) */
    /* 0x321 */ u8 unk321;
    /* 0x322 */ u8 armed;         /* 0xFF: the monitor returns on MON_RESUME; 0 after a stop */
    /* 0x323 */ u8 unk323[5];
    /* 0x328 */ HostReg at;       /* $at and $v0, kept while the handler decides */
    /* 0x330 */ HostReg v0;
    /* 0x338 */ u32 excMask;      /* bit n set: exception code n stops in the monitor */
    /* 0x33C */ s32 inMonitor;    /* 1 between entering and leaving the monitor */
} HostContext;
SIZE_ASSERT(HostContext, 0x340);

#endif
