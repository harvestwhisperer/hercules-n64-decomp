#ifndef LIB_LIBSN_SRC_HOST_EXC_H
#define LIB_LIBSN_SRC_HOST_EXC_H

#include "ultra64.h"

void host_install_vectors(void);
u32 host_get_sr(void);     /* returns the CP0 Status register */
void host_set_sr(u32 sr);  /* writes the CP0 Status register */

#endif
