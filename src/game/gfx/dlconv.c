#include "common.h"
#include "src/game/gfx/dlconv.h"
#include "src/game/core/resource.h"

static u32 D_800A86F0[2] = { 255, 0xFFFFFFFF };
/* Light 1 colors (r, g, b) selected by command 0x7012 in DlConv_LightColor. */
static s32 sDlConvLightColors[4][3] = { { 200, 0, 0 }, { 200, 0, 0 }, { 200, 0, 0 }, { 200, 0, 0 } };
static u32 D_800A8728[25] = {
    0, 0, 0, 0, 0x00008000, 0x00008000, 0, 0, 1, 0, 0, 0x00002000, 0x00008000, 0, 0, 0x00080000,
    0xFCFFFFFF, 0xFFFCF279, 0xE200001C, 0x005049D8, 0xFCFFFFFF, 0xFFFCF279, 0xE200001C, 0x005049D8,
    0x00220005,
};

/*
 * Converts the command stream `cmd` (u16 opcodes 0x7000 + n with operands) into an F3DEX2
 * display list at `dl`, loading vertices from `vtx` in order (alpha forced to 0x80). Two
 * consecutive triangles become one G_TRI2. Command 0x7012 sets light 1 to color `sDlConvLightColors[i & 3]`
 * and lights 2 and 3 to black. Returns the end of the display list.
 */
Gfx *DlConv_LightColor(s16 *cmd, Vtx *vtx, Gfx *dl) {
    s32 alpha = 0x80;
    s32 vtxIndex = 0;
    s32 i;
    s32 n;
    s32 a, b, c, d, e, f;
    s32 idx;
    s32 color;
    s32 red, green, blue;

    while (TRUE) {
        switch ((s16)(*cmd++ - 0x7000)) {
            case 0x13: /* 0x7013 n: load the next n vertices */
                n = *cmd++;
                gSPVertex(dl++, &vtx[vtxIndex], n, 0);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = alpha;
                }
                vtxIndex += n;
                break;
            case 0x03: /* 0x7003 a b c: triangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                if (*cmd == 0x7003) {
                    cmd++;
                    d = *cmd++;
                    e = *cmd++;
                    f = *cmd++;
                    /* second triangle (e, f, a), both with flag d */
                    gSP2Triangles(dl++, a, b, c, d, e, f, a, d);
                } else {
                    gSP1Triangle(dl++, a, b, c, a);
                }
                break;
            case 0x04: /* 0x7004 a b c d: quadrangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                d = *cmd++;
                gSP1Quadrangle(dl++, a, b, c, d, a);
                break;
            case 0x12: /* 0x7012 i: light color */
                idx = *cmd++ & 3;
                gDPPipeSync(dl++);
                gSPLightColor(dl++, LIGHT_3, 0);
                gSPLightColor(dl++, LIGHT_2, 0);
                red = sDlConvLightColors[idx][0];
                green = sDlConvLightColors[idx][1];
                blue = sDlConvLightColors[idx][2];
                color = (blue << 8) | (green << 16) | (red << 24);
                gSPLightColor(dl++, LIGHT_1, color);
                break;
            case 0x00: /* 0x7000: end */
                gSPEndDisplayList(dl++);
                return dl;
        }
    }
}

/*
 * As DlConv_LightColor without triangle pairing, vertex alpha 0xA0; command 0x7012 loads texture
 * `TexList_GetData(i + texBase)` as 32x32 RGBA32.
 */
Gfx *DlConv_TexRGBA32(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase) {
    s32 alpha = 0xA0;
    s32 vtxIndex = 0;
    s32 i;
    s32 n;
    s32 a, b, c, d;
    s16 tex;

    while (TRUE) {
        switch ((s16)(*cmd++ - 0x7000)) {
            case 0x13: /* 0x7013 n: load the next n vertices */
                n = *cmd++;
                gSPVertex(dl++, &vtx[vtxIndex], n, 0);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = alpha;
                }
                vtxIndex += n;
                break;
            case 0x03: /* 0x7003 a b c: triangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                gSP1Triangle(dl++, a, b, c, a);
                break;
            case 0x04: /* 0x7004 a b c d: quadrangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                d = *cmd++;
                gSP1Quadrangle(dl++, a, b, c, d, a);
                break;
            case 0x12: /* 0x7012 i: texture */
                tex = *cmd++;
                gDPPipeSync(dl++);
                gDPLoadTextureBlock(dl++, TexList_GetData(tex + texBase), G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
                                    G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 5, 5, G_TX_NOLOD,
                                    G_TX_NOLOD);
                break;
            case 0x00: /* 0x7000: end */
                gSPEndDisplayList(dl++);
                return dl;
        }
    }
}

/*
 * As DlConv_LightColor (vertex alpha 0x80, triangle pairing); command 0x7012 loads texture
 * `TexList_GetData((i & 0x3F) + texBase)` as 32x32 RGBA16.
 */
Gfx *DlConv_TexRGBA16(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase) {
    s32 alpha = 0x80;
    s32 vtxIndex = 0;
    s32 i;
    s32 n;
    s32 a, b, c, d, e, f;
    s32 tex;

    while (TRUE) {
        switch ((s16)(*cmd++ - 0x7000)) {
            case 0x13: /* 0x7013 n: load the next n vertices */
                n = *cmd++;
                gSPVertex(dl++, &vtx[vtxIndex], n, 0);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = alpha;
                }
                vtxIndex += n;
                break;
            case 0x03: /* 0x7003 a b c: triangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                if ((u16)*cmd == 0x7003) {
                    cmd++;
                    d = *cmd++;
                    e = *cmd++;
                    f = *cmd++;
                    /* second triangle (e, f, a), both with flag d */
                    gSP2Triangles(dl++, a, b, c, d, e, f, a, d);
                } else {
                    gSP1Triangle(dl++, a, b, c, a);
                }
                break;
            case 0x04: /* 0x7004 a b c d: quadrangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                d = *cmd++;
                gSP1Quadrangle(dl++, a, b, c, d, a);
                break;
            case 0x12: /* 0x7012 i: texture */
                tex = *cmd++ & 0x3F;
                gDPPipeSync(dl++);
                gDPLoadTextureBlock(dl++, TexList_GetData(tex + texBase), G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0,
                                    G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 5, 5, G_TX_NOLOD,
                                    G_TX_NOLOD);
                break;
            case 0x00: /* 0x7000: end */
                gSPEndDisplayList(dl++);
                return dl;
        }
    }
}

/*
 * As DlConv_TexRGBA16, with the texture index unmasked; starts with the opaque render mode and
 * after each texture load switches to the render mode of the texture's type
 * (TexList_GetRenderClass: 0 opaque, 1 texture edge, 2 translucent) when it changes.
 */
Gfx *DlConv_TexRenderMode(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase) {
    s32 alpha = 0x80;
    s32 mode = 0;
    s32 vtxIndex;
    s32 i;
    s32 n;
    s32 a, b, c, d, e, f;
    s16 tex;
    s32 type;

    gDPSetRenderMode(dl++, G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2);
    vtxIndex = 0;
    while (TRUE) {
        switch ((s16)(*cmd++ - 0x7000)) {
            case 0x13: /* 0x7013 n: load the next n vertices */
                n = *cmd++;
                gSPVertex(dl++, &vtx[vtxIndex], n, 0);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = alpha;
                }
                vtxIndex += n;
                break;
            case 0x03: /* 0x7003 a b c: triangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                if (*cmd == 0x7003) {
                    cmd++;
                    d = *cmd++;
                    e = *cmd++;
                    f = *cmd++;
                    gSP2Triangles(dl++, a, b, c, a, d, e, f, d);
                } else {
                    gSP1Triangle(dl++, a, b, c, a);
                }
                break;
            case 0x04: /* 0x7004 a b c d: quadrangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                d = *cmd++;
                gSP1Quadrangle(dl++, a, b, c, d, a);
                break;
            case 0x12: /* 0x7012 i: texture */
                tex = *cmd++;
                gDPPipeSync(dl++);
                gDPLoadTextureBlock(dl++, TexList_GetData(tex + texBase), G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0,
                                    G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 5, 5, G_TX_NOLOD,
                                    G_TX_NOLOD);
                type = TexList_GetRenderClass(tex + texBase);
                if (type == 1) {
                    if (mode != type) {
                        gDPSetRenderMode(dl++, G_RM_AA_ZB_TEX_EDGE, G_RM_AA_ZB_TEX_EDGE2);
                        mode = 1;
                    }
                }
                if (type == 0) {
                    if (mode != type) {
                        gDPSetRenderMode(dl++, G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2);
                        mode = 0;
                    }
                }
                if (type == 2) {
                    if (mode != type) {
                        gDPSetRenderMode(dl++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
                        mode = 2;
                    }
                }
                break;
            case 0x00: /* 0x7000: end */
                gSPEndDisplayList(dl++);
                return dl;
        }
    }
}

/* As DlConv_TexRGBA32 (vertex alpha 0x80) with command 0x7012 skipped. */
Gfx *DlConv_Plain(s16 *cmd, Vtx *vtx, Gfx *dl) {
    s32 alpha = 0x80;
    s32 vtxIndex = 0;
    s32 i;
    s32 n;
    s32 a, b, c, d;

    while (TRUE) {
        switch ((s16)(*cmd++ - 0x7000)) {
            case 0x13: /* 0x7013 n: load the next n vertices */
                n = *cmd++;
                gSPVertex(dl++, &vtx[vtxIndex], n, 0);
                for (i = 0; i < n; i++) {
                    vtx[vtxIndex + i].v.cn[3] = alpha;
                }
                vtxIndex += n;
                break;
            case 0x03: /* 0x7003 a b c: triangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                gSP1Triangle(dl++, a, b, c, a);
                break;
            case 0x04: /* 0x7004 a b c d: quadrangle */
                a = *cmd++;
                b = *cmd++;
                c = *cmd++;
                d = *cmd++;
                gSP1Quadrangle(dl++, a, b, c, d, a);
                break;
            case 0x12: /* 0x7012 i: ignored */
                cmd++;
                break;
            case 0x00: /* 0x7000: end */
                gSPEndDisplayList(dl++);
                return dl;
        }
    }
}
