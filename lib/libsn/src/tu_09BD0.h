#ifndef LIB_LIBSN_SRC_TU_09BD0_H
#define LIB_LIBSN_SRC_TU_09BD0_H

#include "ultra64.h"

/* CPU context the monitor's exception handler saves (GPR n at n * 8). */
extern u64 host_context[];

void host_install_vectors(void);
u32 host_get_sr(void);     /* returns the CP0 Status register */
void host_set_sr(u32 sr);  /* writes the CP0 Status register */

#endif
