#include "common.h"
#include "src/game/memory.h"
#include "src/game/resource.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_19450.h"
#include "src/game/tu_1D580.h"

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
s32 func_80011070(s32 count) {
    s32 top = D_800C81C8;

    if (top - D_800CC1E8 + count > 0x200) {
        fatal_error("!!!!! WARNING !!!!!  USING TOO MANY VERTICIES\n");
        return -1;
    }
    return top;
}

/* Reserves `count` vertices; returns the new top. */
s32 func_800110C4(s32 count) {
    D_800C81C8 += count;
    if (D_800C81C8 > 0x400) {
        fatal_error("Dynamic Vertex stack overrun stack=%d max=%d %s %d\n", D_800C81C8, 0x400,
                    "D:/Dev/Hercules/MEMORY.c", 128);
    }
    return D_800C81C8;
}

void func_80011120(void) {
    s32 size = 0x18000;

    D_800CC1E0[0] = malloc(size);
    D_800CC1E0[1] = malloc(size);
    D_800CC1D0[1] = D_800CC1E0[1] + size - 1000;
    D_800CC1D0[0] = D_800CC1E0[0] + size - 1000;
    func_8001AEA0();
}

/* Per-frame reset; the vertex stack starts at 0 or at 0x200 (double buffer). */
void func_800111A8(s32 arg0) {
    D_800A86C0 = -1;
    if (rot_num >= 0x140) {
        func_8001A3FC("rot_num overflow: %d\n", rot_num);
    }
    rot_num = 0;
    if (arg0) {
        D_800C81C8 = 0;
    } else {
        D_800C81C8 = 0x200;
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
    D_800CC1E8 = D_800C81C8;
}
