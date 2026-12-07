#include "common.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 D_80145E80[2];
static s32 sZlibYield; /* yield in zlib's loops (never set) */
static s32 D_80145E8C;
static s32 D_80145E90[23];
s32 D_80145EEC;
s32 D_80145EF0[5];

#include "src/game/core/zlib_hook.h"

/* Called by the vendored zlib inside its decompression loops: yields the thread while
 * sZlibYield is set. */
void zlib_YieldHook(void) {
    if (sZlibYield) {
        osYieldThread();
    }
}
