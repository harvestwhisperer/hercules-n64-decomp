#ifndef COMMON_H
#define COMMON_H

#if !defined(VERSION_US) && !defined(VERSION_PAL) && !defined(VERSION_P1999) && !defined(VERSION_P2000)
#error "define one of VERSION_US, VERSION_PAL, VERSION_P1999, VERSION_P2000"
#endif

#include "macros.h"
#include "ids.h"

/* Game code is built with -fno-builtin, yet every sqrtf call is the builtin (sqrt.s, then
 * sqrtf only for NaN): the game mapped sqrtf to it. */
#define sqrtf(x) __builtin_sqrtf(x)

#endif
