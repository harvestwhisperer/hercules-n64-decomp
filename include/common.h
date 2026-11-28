#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"
#include "macros.h"
#include "ids.h"

/* Game code is built with -fno-builtin, yet every sqrtf call is the builtin (sqrt.s, then
 * sqrtf only for NaN): the game mapped sqrtf to it. */
#define sqrtf(x) __builtin_sqrtf(x)

#endif
