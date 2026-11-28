#include "common.h"
#include "src/game/core/zlib_hook.h"

extern s32 gZlibYield; /* yield in zlib's loops (never set) */

/* Called by the vendored zlib inside its decompression loops: yields the thread while
 * gZlibYield is set. */
void zlib_YieldHook(void) {
    if (gZlibYield) {
        osYieldThread();
    }
}
