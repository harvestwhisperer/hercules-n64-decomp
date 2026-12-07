#include "common.h"
#include "PRinternal/piint.h"
#include "ultra64.h"
#include "types/rsc.h"

static s32 sRscCount; /* number of index entries (the last one is the terminator) */
static RscEntry *sRscIndex; /* archive index */

#include "lib/zlib/src/uncompr.h"
#include "types/rsc.h"
#include "src/game/core/audio.h"
#include "src/game/core/heap.h"
#include "src/game/core/resource.h"
#include "src/game/core/main.h"
#include "src/game/core/rsc.h"

/* Resource archive in the ROM (splat segment symbol). */
extern u8 rsc_ROM_START[];

static s32 sRscIndexLoaded = 0; /* archive index loaded */

/* Swaps the byte order of a 32-bit word in place and returns it. */
u32 Rsc_Swap32(u32 *word) {
    s32 unused[2];
    u32 v = *word;
    u32 byte2 = ((u8 *)word)[2];
    u32 mid = v >> 8;

    v = (v >> 24) | (mid & 0xFF00) | (byte2 << 16) | (v << 24);
    *word = v;
    return v;
}

/* Swaps the byte order of a 16-bit value in place. */
void Rsc_Swap16(s16 *half) {
    u32 v = *half;
    u32 lo = v & 0xFF;
    u32 hi = (v >> 8) & 0xFF;

    *half = hi | (lo << 8);
}

/* Loads the archive index once: entry count, then the entries, swapped to big-endian with offsets
 * turned into cartridge addresses. */
void Rsc_LoadIndex(void) {
    s32 count;
    s32 status;
    s32 i;

    if (sRscIndexLoaded == 0) {
        while (osPiGetStatus() != 0) {
        }
        status = osPiRawReadIo(CART(rsc_ROM_START), (u32 *)&count);
        Rsc_Swap32((u32 *)&count);
        if (count > 2230) {
            fatal_error("(%d):Too many files in .RSC num=%d max set=%d\n", status, count, 2230);
        }
        sRscIndex = malloc(count * sizeof(RscEntry));
        PiDmaRead(CART(rsc_ROM_START) + 8, sRscIndex, count * sizeof(RscEntry), 0);
        for (i = 0; i < count; i++) {
            Rsc_Swap32(&sRscIndex[i].offset);
            Rsc_Swap32(&sRscIndex[i].size);
            sRscIndex[i].offset += CART(rsc_ROM_START);
        }
        sRscIndexLoaded = 1;
        sRscCount = count;
    }
}

/* Copies size bytes (rounded up to words) from the cartridge with PI register reads. */
void Rsc_RawRead(u32 *dst, u32 devAddr, s32 size) {
    s32 i;

    for (i = 0; i < (size + 3) >> 2; i++) {
        osPiRawReadIo(devAddr, dst);
        devAddr += 4;
        dst++;
    }
}

/* Inflates resource id into dst and registers it with the resource table; returns its size. */
s32 Rsc_Read(s32 id, void *dst) {
    u32 destLen;
    u32 src;
    s32 srcLen;
    s32 size;
    u8 *buf;

    while (osPiGetStatus() != 0) {
    }
    Rsc_LoadIndex();
    src = sRscIndex[id].offset;
    srcLen = sRscIndex[id + 1].offset - src;
    size = sRscIndex[id].size;
    destLen = size;
    buf = malloc(srcLen);
    PiDmaRead(src, buf, srcLen, 0);
    uncompress(dst, &destLen, buf, srcLen);
    Resource_SetLoaded(id, dst, size);
    free(buf);
    return size;
}

/* Returns the inflated size of resource id. */
s32 Rsc_GetSize(s32 id) {
    Rsc_LoadIndex();
    return sRscIndex[id].size;
}
