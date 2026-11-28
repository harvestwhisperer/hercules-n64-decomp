#include "common.h"
#include "src/game/core/memory.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/core/heap.h"

extern s32 D_800A86C0;
extern s32 D_800C81C0;
extern s32 D_800C81C4;
extern s32 D_800CC1EC;
extern s32 D_800CC1F0;
extern s32 D_800CC1F4;
extern s32 D_800CCB70;
extern s32 D_800CCB74;
extern s32 D_800CCB78[];

/* Returns the vertex stack top if `count` more vertices fit in this frame's 0x200. */
s32 DynVtx_Begin(s32 count) {
    s32 top = gDynVtxTop;

    if (top - gDynVtxFrameBase + count > 0x200) {
        fatal_error("!!!!! WARNING !!!!!  USING TOO MANY VERTICIES\n");
        return -1;
    }
    return top;
}

/* Reserves `count` vertices; returns the new top. */
s32 DynVtx_Commit(s32 count) {
    gDynVtxTop += count;
    if (gDynVtxTop > 0x400) {
        fatal_error("Dynamic Vertex stack overrun stack=%d max=%d %s %d\n", gDynVtxTop, 0x400,
                    "D:/Dev/Hercules/MEMORY.c", 128);
    }
    return gDynVtxTop;
}

void Memory_Init(void) {
    s32 size = 0x18000;

    gDisplayListBuffers[0] = malloc(size);
    gDisplayListBuffers[1] = malloc(size);
    gDisplayListLimits[1] = gDisplayListBuffers[1] + size - 1000;
    gDisplayListLimits[0] = gDisplayListBuffers[0] + size - 1000;
    Resource_Init();
}

/* Per-frame reset; the vertex stack starts at 0 or at 0x200 (double buffer). */
void Memory_BeginFrame(s32 arg0) {
    D_800A86C0 = -1;
    if (rot_num >= 0x140) {
        DebugPrintf("rot_num overflow: %d\n", rot_num);
    }
    rot_num = 0;
    if (arg0) {
        gDynVtxTop = 0;
    } else {
        gDynVtxTop = 0x200;
    }
    D_800CC1F4 = 0;
    D_800C81C0 = 0;
    D_800C81C4 = 0;
    D_800CCB78[0] = 0xFF;
    D_800CC1F0 = 0;
    D_800CC1EC = 0;
    D_800CCB78[0] = 0xFF;
    D_800CCB74 = 0;
    D_800CCB70 = 0;
    gDynVtxFrameBase = gDynVtxTop;
}
