#ifndef SRC_GAME_CORE_SPRINTF_H
#define SRC_GAME_CORE_SPRINTF_H

#include "PR/ultratypes.h"

/* Returns `buf` (libultra's os_libc.h declares an int-returning sprintf; this file and
 * PR/os_libc.h are not included together). */
char *sprintf(char *buf, const char *fmt, ...);

#endif
