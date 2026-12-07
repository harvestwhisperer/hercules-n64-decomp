#include "common.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 D_800C81C0;
static s32 D_800C81C4;
s32 gDynVtxTop; /* top (next free index) */
Vtx gDynVtx[0x400];
u8 *gDisplayListLimits[2];
s32 D_800CC1D8[2];
u8 *gDisplayListBuffers[2];
s32 gDynVtxFrameBase; /* top at the start of the frame */
s32 D_800CC1EC;
s32 D_800CC1F0;
s32 D_800CC1F4;
s32 D_800CC1F8[606];
s32 D_800CCB70;
s32 D_800CCB74;
s32 D_800CCB78[902];

#include "src/game/core/memory.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/core/heap.h"

static s32 D_800A86C0 = -1;
static u32 D_800A86C4[7] = { 0, 0, 0, 0, 0x000007C0, 0x07C007C0, 0x07C00000 };
s32 gTexGenMode = 0; /* texture generation mode set by RenderState_Set (1, else 0) */
static u32 D_800A86E4[3] = { 0x80000000, 255, 255 };

/* Returns the vertex stack top if `count` more vertices fit in this frame's 512. */
s32 DynVtx_Begin(s32 count) {
    s32 top = gDynVtxTop;

    if (top - gDynVtxFrameBase + count > 512) {
        fatal_error("!!!!! WARNING !!!!!  USING TOO MANY VERTICIES\n");
        return -1;
    }
    return top;
}

/* Reserves `count` vertices; returns the new top. */
s32 DynVtx_Commit(s32 count) {
    gDynVtxTop += count;
    if (gDynVtxTop > 1024) {
        fatal_error("Dynamic Vertex stack overrun stack=%d max=%d %s %d\n", gDynVtxTop, 1024,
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

/* Per-frame reset; the vertex stack starts at 0 or at 512 (double buffer). */
void Memory_BeginFrame(s32 arg0) {
    D_800A86C0 = -1;
    if (rot_num >= 320) {
        DebugPrintf("rot_num overflow: %d\n", rot_num);
    }
    rot_num = 0;
    if (arg0) {
        gDynVtxTop = 0;
    } else {
        gDynVtxTop = 512;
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
