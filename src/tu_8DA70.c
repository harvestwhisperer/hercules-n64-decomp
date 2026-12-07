#include "common.h"
#include "ultra64.h"

static s32 D_8017A8F0;
static s32 D_8017A8F4;

/* Stores n in D_8017A8F4 and returns n squared. */
s32 func_8008CE70(s32 n) {
    D_8017A8F4 = n;
    return n * n;
}
