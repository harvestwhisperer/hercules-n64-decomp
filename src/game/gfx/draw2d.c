#include "common.h"
#include "src/game/core/main.h"
#include "src/game/math/matrix.h"
#include "src/game/core/memory.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/texstate.h"
#include "src/game/world/actor.h"
#include "src/game/math/vecmath.h"
#include "types/rsc.h"
#include "types/gfx.h"

#if defined(VERSION_PAL)
#define FONT0_GLYPHS 109
#else
#define FONT0_GLYPHS 108
#endif

extern Font gFont0;   /* font 0: 16x12 glyphs from ' ' */
extern Font gFontDigits;   /* font 1: 8x10 digits " +-./0-9" */
extern s32 gFontWidth;            /* current font: cell width */
extern s32 gFontHeight;            /* current font: cell height */
extern s32 D_800B43C0;            /* current font: unk_4 */
extern s32 gTextR;            /* text color red */
extern s32 gTextB;            /* text color blue */
extern s32 gTextG;            /* text color green */
extern s16 sDissolveOfsS;            /* dissolve: random s offset of the current tile */
extern s16 sDissolveOfsT;            /* dissolve: random t offset of the current tile */
extern s32 sPanoramaScrollS;            /* panorama: texture s scroll */
extern s32 sPanoramaScrollT;            /* panorama: texture t scroll */
extern s32 sDissolveStep;            /* dissolve: TLUT entries stepped so far (0..255) */
extern s32 sDissolveImage;            /* dissolve: pattern image resource id */
extern s32 sDissolveTlut;            /* dissolve: TLUT resource id */
extern s32 sDissolveDir;            /* dissolve: direction (1 show entries, 0 hide them) */
extern s32 sDissolveSpeed;            /* dissolve: TLUT entries per 10 ms */
extern s32 sTileScrollS;            /* background scroll s */
extern s32 sTileScrollT;            /* background scroll t */
extern u8 gGlyphWidths[256];        /* current font: glyph widths */
extern u8 *gFontGlyphs;            /* current font: glyph cells */
extern s32 gTextX;            /* text cursor x */
extern s32 gTextY;            /* text cursor y */

/* Selects font 0 or 1 and measures its glyph widths. */
void Text_SetFont(s32 font) {
    u8 *glyphs;
    s32 width;
    s32 height;
    s32 unk_4;
    void (*putChar)(u8);

    if (font == gFontId) {
        return;
    }
    gFontId = font;
    switch (font) {
        case 0:
            glyphs = gFont0.glyphs;
            width = gFont0.width;
            height = gFont0.height;
            unk_4 = gFont0.unk_4;
            putChar = gFont0.putChar;
            gFontWidth = width;
            gFontHeight = height;
            D_800B43C0 = unk_4;
            gFontGlyphs = glyphs;
            gTextCharFunc = putChar;
            Font_MeasureGlyphs(glyphs, width, height, FONT0_GLYPHS);
            break;
        case 1:
            glyphs = gFontDigits.glyphs;
            width = gFontDigits.width;
            height = gFontDigits.height;
            unk_4 = gFontDigits.unk_4;
            putChar = gFontDigits.putChar;
            gFontWidth = width;
            gFontHeight = height;
            D_800B43C0 = unk_4;
            gFontGlyphs = glyphs;
            gTextCharFunc = putChar;
            Font_MeasureGlyphs(glyphs, width, height, 14);
            break;
        default:
            fatal_error("Bad fontid:%d\n", font);
            break;
    }
}

/* Draws a string at the text cursor. */
void Text_Puts(char *s) {
    u8 c;

    while (TRUE) {
        c = *s++;
        if (c == 0) {
            break;
        }
        gTextCharFunc(c);
    }
}

/* gDPSetPrimColor(0, 0, r, g, b, a). */
void SetPrimColor(s32 r, s32 g, s32 b, s32 a) {
    gDPSetPrimColor(gDisplayListHead++, 0, 0, r, g, b, a);
}

/* Sets the text color (opaque). */
void Text_SetColor(s32 r, s32 g, s32 b) {
    gTextR = r;
    gTextG = g;
    gTextB = b;
    SetPrimColor(r, g, b, 255);
}

/* Sets the text color and alpha. */
void Text_SetColorAlpha(s32 r, s32 g, s32 b, s32 a) {
    gTextR = r;
    gTextG = g;
    gTextB = b;
    SetPrimColor(r, g, b, a);
}

/* Sets the text color and alpha. */
void Text_SetColorRGBA(s32 r, s32 g, s32 b, s32 a) {
    gTextR = r;
    gTextG = g;
    gTextB = b;
    SetPrimColor(r, g, b, a);
}

/* Width of a string in the current font, in pixels. */
s32 Text_GetWidth(char *s) {
    s32 width = 0;
    s32 c;

    while (TRUE) {
        c = *s++;
        if (c == 0) {
            break;
        }
        if ((u8)(c - ' ') < 95) {
            width += gGlyphWidths[(c - ' ') & 0xFF];
        }
    }
    return width;
}

/* Measures each glyph's width: one past the first set pixel in the cell's first row. */
void Font_MeasureGlyphs(u8 *glyphs, s32 width, s32 height, s32 count) {
    s32 i;
    s32 x;
    u8 *p;
    s32 size = width * height;

    for (i = 0; i < count; i++) {
        p = &glyphs[i * size];
        x = 0;
        while (x < width) {
            if (*p != 0) {
                gGlyphWidths[i] = x + 1;
                break;
            }
            x++;
            p++;
        }
    }
}

/* Draws a string centred on the text cursor. */
void Text_PutsCentered(char *s) {
    u8 c;

    gTextX -= Text_GetWidth(s) / 2;
    while (TRUE) {
        c = *s++;
        if (c == 0) {
            break;
        }
        gTextCharFunc(c);
    }
}

/* Moves the text cursor. */
void Text_SetPos(s32 x, s32 y) {
    gTextX = x;
    gTextY = y;
}

/* Draws one character of the current font at the text cursor (an I8 texture rectangle in the
 * prim color) and advances the cursor by the glyph's width. Font 1 has glyphs for ' ', '+', '-',
 * '/' and '0'-'9' only. */
void Text_PutChar(u8 c) {
    s32 unused[14];
    u8 glyph;
    s32 dy;

    if (gFontId == 1) {
        if ((u8)(c - ' ') >= 26) {
            return;
        }
        switch ((u8)c) {
            case ' ':
                glyph = 0;
                break;
            case '+':
                glyph = 1;
                break;
            case '-':
                glyph = 2;
                break;
            case '/':
                glyph = 3;
                break;
            default: /* '0'-'9' -> 4-13 */
                glyph = c - ',';
                break;
        }
    } else {
        glyph = c - ' ';
    }
    gDPPipeSync(gDisplayListHead++);
    gDPLoadTextureBlock(gDisplayListHead++,
                        (u32)&gFontGlyphs[gFontWidth * gFontHeight * glyph + gFontWidth] & ~7,
                        G_IM_FMT_I, G_IM_SIZ_8b, gFontWidth, gFontHeight - 1, 0,
                        G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    TexState_Set(0x59);
    dy = 0;
    gTextY += dy;
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0,
                      PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0);
    gSPTextureRectangle(gDisplayListHead++, gTextX << 2, gTextY << 2,
                        (gTextX + gFontWidth) << 2, (gTextY + (gFontHeight - 1)) << 2,
                        G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
    gTextY += dy;
    gTextX += gGlyphWidths[glyph];
}

/* Draws a decimal number at the text cursor. */
void Text_PutInt(s32 n) {
    u8 digits[20];
    s32 count;
    s32 i;

    if (n < 0) {
        gTextCharFunc('-');
        n = -n;
    }
    for (count = 0; count < 20; count++) {
        digits[count] = n % 10;
        n /= 10;
        if (n == 0) {
            break;
        }
    }
    for (i = count; i >= 0; i--) {
        gTextCharFunc(digits[i] + '0');
    }
}

/* Fills the screen with a 32x32 image resource repeated and scrolled a little every frame;
 * dsdx/dtdy are the texture rectangle's steps (1 << 10 = 1:1). */
void DrawScrollingTile(s32 id, s32 dsdx, s32 dtdy, s32 arg3) {
    RscImage *image;
    u8 *texels;
    s32 width;
    s32 height;

    texels = rsc_get_data(id);
    image = (RscImage *)texels;
    texels += sizeof(RscImage);
    RenderState_Set(RenderState_Pack(0, 0, 0, 2, 0, 0, 1, 1));
    TexState_Set(0x5B);
    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    width = 320;
    height = 256;
    switch (image->depth) {
        case 16:
            gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0,
                                G_TX_WRAP, G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD);
            break;
        case 32:
            gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0,
                                G_TX_WRAP, G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD);
            break;
    }
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, sTileScrollS, sTileScrollT, sTileScrollS + 32,
                   sTileScrollT + 32);
    sTileScrollS += 3;
    sTileScrollT -= 2;
    gSPTextureRectangle(gDisplayListHead++, 0, 0, width << 2, height << 2, G_TX_RENDERTILE, 0, 0,
                        dsdx, dtdy);
}

/* Covers the screen with the window (x0, y0)-(x1, y1) of a 64x64 I8 image resource, drawn black
 * where the texel intensity (as alpha) passes the blend-color alpha 100. */
void DrawI8Mask(s32 id, s32 x0, s32 y0, s32 x1, s32 y1) {
    u8 *texels = rsc_get_data(id);
    s32 width;
    s32 height;

    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    TexState_Set(0x5B);
    gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, PRIMITIVE, 0, 0, 0, TEXEL0, 0, 0, 0, PRIMITIVE, 0,
                      0, 0, TEXEL0);
    gDPSetRenderMode(gDisplayListHead++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_THRESHOLD);
    gDPSetBlendColor(gDisplayListHead++, 0, 0, 0, 100);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    Text_SetColorRGBA(0, 0, 0, 255);
    gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
    gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_I, G_IM_SIZ_8b, 64, 64, 0, G_TX_CLAMP,
                        G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    width = 320;
    height = 240;
    gSPTextureRectangle(gDisplayListHead++, 0, 0, width << 2, height << 2, G_TX_RENDERTILE, x0 << 5,
                        y0 << 5, ((x1 - x0 + 1) << 10) / (width + 1),
                        ((y1 - y0 + 1) << 10) / (height + 1));
}

/* Dissolve: a 64x32 CI8 pattern tiled over the screen with random offsets every frame, whose
 * TLUT entries are shown or hidden one by one through their alpha bit.
 * cmd 1 starts (dir 1: from all hidden, entries shown in turn; 0: entries hidden in turn),
 * 0 steps by sDissolveSpeed entries per 10 ms and draws, 2 only draws, 3 hides all entries.
 * Returns 1 once all entries are shown, 2 once all are hidden, else 0.
 * Register allocation differs: the ROM keeps the result on the stack and 0x04000400 in $fp. */
#ifdef NON_MATCHING
s32 Dissolve_Update(s32 imageId, s32 tlutId, s32 dir, s32 speed, s32 cmd) {
    u8 *texels;
    u16 *tlut;
    s32 width;
    s32 height;
    s32 result;
    s32 steps;
    s32 i;
    s32 row;
    s32 col;
    s32 y0;
    s32 y1;
    s32 color;

    if (cmd == 1) {
        sDissolveStep = 0;
        sDissolveImage = imageId;
        sDissolveTlut = tlutId;
        sDissolveDir = dir;
        sDissolveSpeed = speed;
        if (dir == 1) {
            tlut = rsc_get_data(tlutId);
            for (i = 0; i < 255; i++) {
                color = tlut[i] & ~1;
                tlut[i] = color;
            }
        }
    } else if (cmd == 3) {
        sDissolveStep = 0;
        tlut = rsc_get_data(sDissolveTlut);
        for (i = 0; i < 255; i++) {
            color = tlut[i] & ~1;
            tlut[i] = color;
        }
        return;
    }
    width = 64;
    texels = rsc_get_data(sDissolveImage);
    result = 0;
    tlut = rsc_get_data(sDissolveTlut);
    height = 32;
    if (cmd != 2) {
        steps = sDissolveSpeed * gDeltaTicks / 10 + 1;
        for (i = 0; i < steps; i++) {
            sDissolveStep++;
            if (sDissolveStep >= 256) {
                sDissolveStep = 0;
                if (sDissolveDir == 1) {
                    result = 1;
                } else if (sDissolveDir == 0) {
                    result = 2;
                }
            }
            if (sDissolveDir == 1) {
                tlut[sDissolveStep] |= 1;
            } else if (sDissolveDir == 0) {
                color = tlut[255 - sDissolveStep] & ~1;
                tlut[255 - sDissolveStep] = color;
            }
        }
    }
    gDPSetTextureImage(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b_LOAD_BLOCK, 1, texels);
    gDPSetTile(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b_LOAD_BLOCK, 0, 0, G_TX_LOADTILE, 0,
               G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 6, G_TX_NOLOD);
    gDPLoadSync(gDisplayListHead++);
    gDPLoadBlock(gDisplayListHead++, G_TX_LOADTILE, 0, 0,
                 ((width * height + G_IM_SIZ_8b_INCR) >> G_IM_SIZ_8b_SHIFT) - 1,
                 CALC_DXT(width, G_IM_SIZ_8b_BYTES));
    gDPPipeSync(gDisplayListHead++);
    gDPSetTile(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b, ((width * G_IM_SIZ_8b_LINE_BYTES) + 7) >> 3,
               0, G_TX_RENDERTILE, 0, G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 6, G_TX_NOLOD);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_THRESHOLD);
    gDPSetBlendColor(gDisplayListHead++, 0, 0, 0, 100);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
    gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
    gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    TexState_Set(0x6B);
    gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, 0, 0, 0, TEXEL0, 0, 0, 0, TEXEL0, 0, 0, 0,
                      TEXEL0);
    y0 = 0;
    y1 = height;
    for (row = 0; row < 8; row++) {
        for (col = 0; col < 5; col++) {
            sDissolveOfsS = RandRange(-63, 63);
            sDissolveOfsT = RandRange(-31, 31);
            gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, sDissolveOfsS, sDissolveOfsT,
                           sDissolveOfsS + width, sDissolveOfsT + height);
            gSPTextureRectangle(gDisplayListHead++, (col * width) << 2, y0 << 2,
                                ((col + 1) * width) << 2, y1 << 2, G_TX_RENDERTILE, 0, 0,
                                1 << 10, 1 << 10);
        }
        y0 += height;
        y1 += height;
    }
    return result;
}
#else
INCLUDE_ASM("src/game/gfx/draw2d", Dissolve_Update);
#endif

/* Sets the alpha bit of all 256 TLUT colors (all shown). */
void Tlut_SetAlphaAll(u16 *tlut) {
    s32 i;

    for (i = 0; i < 256; i++) {
        tlut[i] |= 1;
    }
}

/* Clears the alpha bit of TLUT color idx and sets it on all others. */
void Tlut_ClearAlphaAt(u16 *tlut, s32 idx) {
    s32 i;
    s32 color;

    for (i = 0; i < 256; i++) {
        if (i == idx) {
            color = tlut[i] & ~1;
        } else {
            color = tlut[i] | 1;
        }
        tlut[i] = color;
    }
}

/* Sets the alpha bit of TLUT color idx and clears it on all others. */
void Tlut_SetAlphaOnly(u16 *tlut, s32 idx) {
    s32 i;
    s32 color;

    for (i = 0; i < 256; i++) {
        if (i == idx) {
            color = tlut[i] | 1;
        } else {
            color = tlut[i] & ~1;
        }
        tlut[i] = color;
    }
}

/* Clears the alpha bit of all 256 TLUT colors, and black (0x0001) becomes 0. */
void Tlut_ClearAlphaAll(s16 *tlut) {
    s32 i;
    s16 color;

    for (i = 0; i < 256; i++) {
        color = tlut[i];
        if ((color & 0xFFFE) == 0) {
            tlut[i] = 0;
        } else {
            tlut[i] = color & ~1;
        }
    }
}

/* Draws rows [firstRow, firstRow + rows) (all if rows is 0) of a width x height CI8 image with a
 * 256-color RGBA16 TLUT at (x, y), at prim depth depth * 8, in strips that fit TMEM.
 * Returns width. */
s32 DrawImageCI8Plain(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows,
                   s32 width, s32 height) {
    s32 offset;
    s32 lines;

    if (rows != 0) {
        height = rows;
    }
    RenderState_SetPrimDepth(depth * 8);
    gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    TexState_Set(-1);
    TexState_Set(0x69);
    offset = firstRow * width;
    while (height > 0) {
        lines = height;
        if (width * height > 2048) {
            lines = 2048 / width;
        }
        gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_CI, G_IM_SIZ_8b, width, lines,
                            0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width) << 2, (y + lines) << 2,
                            G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
        height -= lines;
        y += lines;
        offset += width * lines;
    }
    RenderState_ClearPrimDepth();
    return width;
}

/* DrawImageCI8Plain drawn at scale 0.5, 1 or 2 (texture rectangle steps of 2, 1 or 0.5 texels).
 * Returns width. Two loads of stack arguments (width, scale) are scheduled in the other order in
 * the ROM. */
#ifdef NON_MATCHING
s32 DrawImageCI8Scaled(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows,
                  s32 width, s32 height, f32 scale) {
    s32 offset;
    s32 lines;
    s32 shift;

    if (rows != 0) {
        height = rows;
    }
    RenderState_SetPrimDepth(depth * 8);
    gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    TexState_Set(-1);
    TexState_Set(0x69);
    if (scale == 0.5f) {
        shift = 1;
    } else if (scale == 2.0f) {
        shift = -1;
    } else {
        shift = 0;
    }
    offset = firstRow * width;
    while (height > 0) {
        lines = height;
        if (width * height > 2048) {
            lines = 2048 / width;
        }
        gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_CI, G_IM_SIZ_8b, width, lines,
                            0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        height -= lines;
        gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + (s32)(width * scale)) << 2,
                            (y + (s32)(lines * scale)) << 2, G_TX_RENDERTILE, 0, 0,
                            1 << (10 + shift), 1 << (10 + shift));
        y += (s32)(lines * scale);
        offset += width * lines;
    }
    RenderState_ClearPrimDepth();
    return width;
}
#else
INCLUDE_ASM("src/game/gfx/draw2d", DrawImageCI8Scaled);
#endif

/* DrawImageCI8Plain with color = {r, g, b, a}: alpha below 255 multiplies the texel alpha by it.
 * Two loads of stack arguments (width, color) are scheduled in the other order in the ROM. */
#ifdef NON_MATCHING
s32 DrawImageCI8(u8 *texels, u16 *tlut, s32 x, s32 y, s32 depth, s32 firstRow, s32 rows,
                 s32 width, s32 height, u8 *color) {
    s32 offset;
    s32 lines;

    if (rows != 0) {
        height = rows;
    }
    RenderState_SetPrimDepth(depth * 8);
    gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    TexState_Set(-1);
    TexState_Set(0x69);
    if (color[3] < 255) {
        SetPrimColor(color[0], color[1], color[2], color[3]);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, PRIMITIVE, 0, TEXEL0, 0, 0, 0, 0,
                          TEXEL0, PRIMITIVE, 0, TEXEL0, 0);
    }
    offset = firstRow * width;
    while (height > 0) {
        lines = height;
        if (width * height > 2048) {
            lines = 2048 / width;
        }
        gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_CI, G_IM_SIZ_8b, width, lines,
                            0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width) << 2, (y + lines) << 2,
                            G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
        height -= lines;
        y += lines;
        offset += width * lines;
    }
    RenderState_ClearPrimDepth();
    return width;
}
#else
INCLUDE_ASM("src/game/gfx/draw2d", DrawImageCI8);
#endif

/* Draws rows [firstRow, firstRow + rows) (all if rows is 0) of an RGBA16/RGBA32 image resource at
 * (x, y) and prim depth z, magnified by 1 << zoom (0 or 1), in strips that fit TMEM.
 * Returns the image width. */
s32 DrawImagePlain(RscImage *image, s32 x, s32 y, s32 z, s32 firstRow, s32 rows, s32 zoom) {
    s32 height = image->height;
    s32 depth = image->depth;
    s32 width = image->width;
    u8 *texels = image->texels;
    s32 offset;
    s32 lines;

    if (rows != 0) {
        height = rows;
    }
    RenderState_SetPrimDepth(z);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    gDPSetCombineMode(gDisplayListHead++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    TexState_Set(0x59);
    offset = firstRow * width * depth / 8;
    switch (depth) {
        case 16:
            while (height > 0) {
                lines = height;
                if (width * height > 2048) {
                    lines = 2048 / width;
                }
                gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_RGBA, G_IM_SIZ_16b,
                                    width, lines, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                height -= lines;
                gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width * (zoom + 1)) << 2,
                                    (y + lines * (zoom + 1)) << 2, G_TX_RENDERTILE, 0, 0,
                                    1 << (10 - zoom), 1 << (10 - zoom));
                offset += width * (lines << 1);
                y += lines * (zoom + 1);
            }
            break;
        case 32:
            while (height > 0) {
                lines = height;
                if (width * height > 1024) {
                    lines = 1024 / width;
                }
                gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_RGBA, G_IM_SIZ_32b,
                                    width, lines, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                height -= lines;
                gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width * (zoom + 1)) << 2,
                                    (y + lines * (zoom + 1)) << 2, G_TX_RENDERTILE, 0, 0,
                                    1 << (10 - zoom), 1 << (10 - zoom));
                offset += width * (lines << 2);
                y += lines * (zoom + 1);
            }
            break;
    }
    RenderState_ClearPrimDepth();
    return width;
}

/* DrawImagePlain with the texels multiplied by color = {r, g, b, a}. Returns the image width. */
s32 DrawImage(RscImage *image, s32 x, s32 y, s32 z, s32 firstRow, s32 rows, s32 zoom, u8 *color) {
    s32 height = image->height;
    s32 depth = image->depth;
    s32 width = image->width;
    u8 *texels = image->texels;
    s32 offset;
    s32 lines;

    if (rows != 0) {
        height = rows;
    }
    RenderState_SetPrimDepth(z);
    RenderState_Set(RenderState_Pack(0, 0, 1, 2, 0, 0, 1, 1));
    SetPrimColor(color[0], color[1], color[2], color[3]);
    gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0,
                      PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0);
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    TexState_Set(0x59);
    offset = firstRow * width * depth / 8;
    switch (depth) {
        case 16:
            while (height > 0) {
                lines = height;
                if (width * height > 2048) {
                    lines = 2048 / width;
                }
                gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_RGBA, G_IM_SIZ_16b,
                                    width, lines, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                height -= lines;
                gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width * (zoom + 1)) << 2,
                                    (y + lines * (zoom + 1)) << 2, G_TX_RENDERTILE, 0, 0,
                                    1 << (10 - zoom), 1 << (10 - zoom));
                offset += width * (lines << 1);
                y += lines * (zoom + 1);
            }
            break;
        case 32:
            while (height > 0) {
                lines = height;
                if (width * height > 1024) {
                    lines = 1024 / width;
                }
                gDPLoadTextureBlock(gDisplayListHead++, &texels[offset], G_IM_FMT_RGBA, G_IM_SIZ_32b,
                                    width, lines, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                    G_TX_NOLOD, G_TX_NOLOD);
                height -= lines;
                gSPTextureRectangle(gDisplayListHead++, x << 2, y << 2, (x + width * (zoom + 1)) << 2,
                                    (y + lines * (zoom + 1)) << 2, G_TX_RENDERTILE, 0, 0,
                                    1 << (10 - zoom), 1 << (10 - zoom));
                offset += width * (lines << 2);
                y += lines * (zoom + 1);
            }
            break;
    }
    RenderState_ClearPrimDepth();
    return width;
}

/* Draws a sprite object as a double-sided textured quad of its image's size (CI4 with a 16-color
 * TLUT, RGBA16 or RGBA32; at most 32x32 for TMEM), turned by the object's angles: color
 * (SpriteVars r, g, b), alpha a or alpha when below 255, origin at the bottom edge when
 * bottomOrigin is set, culled beyond cullRange on any view axis. A scale x of -99 scales the
 * sprite with the camera distance divided by |frame|. */
void Draw3DSpriteTex32x32x32Max(Object *obj) {
    f32 rotA[3][3];
    f32 rotB[3][3];
    f32 view[3];
    f32 rel[3];
    f32 scale[3];
    s32 base;
    RscImage *image;
    s32 width;
    s32 height;
    s32 depth;
    u8 *texels;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 top;
    s32 bottom;
    s32 z;
    f32 dist;

    base = DynVtx_Begin(4);
    if (base == -1) {
        DebugPrintf("Draw3DSpriteTex32x32x32Max() no more vtxs. Used:(%d)\n", gDynVtxTop - gDynVtxFrameBase);
        return;
    }
    if (obj->alpha <= 0 || obj->vars.sprite.a <= 0 || obj->image == 0) {
        return;
    }
    rel[0] = obj->worldPos[0] - gCamera->worldPos[0];
    rel[1] = obj->worldPos[1] - gCamera->worldPos[1];
    rel[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(view, gViewRot, rel);
    if (obj->vars.sprite.cullRange > 0) {
        if (fabsf(view[0]) > obj->vars.sprite.cullRange) {
            return;
        }
        if (fabsf(view[1]) > obj->vars.sprite.cullRange) {
            return;
        }
        if (fabsf(view[2]) > obj->vars.sprite.cullRange) {
            return;
        }
    }
    a = obj->vars.sprite.a;
    r = obj->vars.sprite.r;
    g = obj->vars.sprite.g;
    b = obj->vars.sprite.b;
    Obj_SetDrawState(obj);
    if (obj->alpha < 255) {
        a = obj->alpha;
    }
    gDPSetDepthSource(gDisplayListHead, G_ZS_PIXEL);
    gDisplayListHead++;
    image = rsc_get_data(obj->image);
    width = image->width;
    height = image->height;
    depth = image->depth;
    texels = image->texels;
    gDPPipeSync(gDisplayListHead++);
    switch (depth) {
        case 4:
            gDPLoadTextureBlock_4b(gDisplayListHead++, texels, G_IM_FMT_CI, width, height, 0,
                                   G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                   G_TX_NOLOD);
            gDPLoadTLUT_pal16(gDisplayListHead++, 0, NULL);
            TexState_Set(0x60);
            break;
        case 16:
            gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
        case 32:
            gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
            break;
    }
    if (obj->scale[0] == -99.0f) {
        dist = Vec3_Distance(gCamera->worldPos, obj->worldPos);
        dist /= fabsf(obj->vars.sprite.frame);
        scale[0] = scale[1] = scale[2] = dist;
    } else {
        scale[0] = obj->scale[0];
        scale[1] = obj->scale[1];
        scale[2] = obj->scale[2];
    }
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, (u16)obj->rotY * 3.1415927f / 32768.0f);
    Mtx3_RotateX(rotA, rotB, (u16)obj->rotX * 3.1415927f / 32768.0f);
    Mtx3_RotateZ(rotB, rotA, (u16)obj->rotZ * 3.1415927f / 32768.0f);
    RotMat_Load(view, rotB, obj->vars.sprite.worldAligned, scale);
    z = 0;
    if (obj->vars.sprite.bottomOrigin != 0) {
        top = height;
        bottom = 0;
    } else {
        top = height >> 1;
        bottom = -top;
    }
    gDynVtx[base].v.ob[0] = -(width >> 1);
    gDynVtx[base].v.ob[1] = top;
    gDynVtx[base].v.ob[2] = z;
    gDynVtx[base].v.cn[0] = r;
    gDynVtx[base].v.cn[1] = g;
    gDynVtx[base].v.cn[2] = b;
    gDynVtx[base].v.cn[3] = a;
    gDynVtx[base].v.tc[0] = 0;
    gDynVtx[base].v.tc[1] = 0;
    gDynVtx[base + 1].v.ob[0] = width >> 1;
    gDynVtx[base + 1].v.ob[1] = top;
    gDynVtx[base + 1].v.ob[2] = z;
    gDynVtx[base + 1].v.cn[0] = r;
    gDynVtx[base + 1].v.cn[1] = g;
    gDynVtx[base + 1].v.cn[2] = b;
    gDynVtx[base + 1].v.cn[3] = a;
    gDynVtx[base + 1].v.tc[0] = width << 6;
    gDynVtx[base + 1].v.tc[1] = 0;
    gDynVtx[base + 2].v.ob[0] = -(width >> 1);
    gDynVtx[base + 2].v.ob[1] = bottom;
    gDynVtx[base + 2].v.ob[2] = z;
    gDynVtx[base + 2].v.cn[0] = r;
    gDynVtx[base + 2].v.cn[1] = g;
    gDynVtx[base + 2].v.cn[2] = b;
    gDynVtx[base + 2].v.cn[3] = a;
    gDynVtx[base + 2].v.tc[0] = 0;
    gDynVtx[base + 2].v.tc[1] = height << 6;
    gDynVtx[base + 3].v.ob[0] = width >> 1;
    gDynVtx[base + 3].v.ob[1] = bottom;
    gDynVtx[base + 3].v.ob[2] = z;
    gDynVtx[base + 3].v.cn[0] = r;
    gDynVtx[base + 3].v.cn[1] = g;
    gDynVtx[base + 3].v.cn[2] = b;
    gDynVtx[base + 3].v.cn[3] = a;
    gDynVtx[base + 3].v.tc[0] = width << 6;
    gDynVtx[base + 3].v.tc[1] = height << 6;
    gSPVertex(gDisplayListHead++, &gDynVtx[base], 4, 0);
    gSP1Quadrangle(gDisplayListHead++, 0, 1, 3, 2, 0);
    gSP1Quadrangle(gDisplayListHead++, 2, 3, 1, 0, 0);
    DynVtx_Commit(4);
}

/* Draws the 512x152 CI8 panorama (texels after a 16-byte header) at row y in 38 strips of 4 rows,
 * its texture s scrolled by 2 every frame.
 * The ROM hoists the texture rectangle's 0x04000400 step word out of the loop. */
#ifdef NON_MATCHING
void DrawScrollingPanorama(u8 *image, u16 *tlut, s32 y) {
    s32 width = 512;
    s32 lines = 4;
    s32 count = 38;
    u8 *texels = image + 16;
    s32 strip;

    RenderState_Set(RenderState_Pack(0, 0, 0, 2, 0, 0, 1, 1));
    gDPSetCombineMode(gDisplayListHead++, G_CC_DECALRGBA, G_CC_DECALRGBA);
    gDPSetRenderMode(gDisplayListHead++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    sPanoramaScrollS += 2;
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, sPanoramaScrollS, sPanoramaScrollT, sPanoramaScrollS + 32,
                   sPanoramaScrollT + 32);
    gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
    gDPSetTextureLUT(gDisplayListHead++, G_TT_RGBA16);
    TexState_Set(0x69);
    for (strip = 0; strip < count; strip++) {
        gDPSetTextureImage(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b_LOAD_BLOCK, 1, texels);
        gDPSetTile(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b_LOAD_BLOCK, 0, 0, G_TX_LOADTILE, 0,
                   G_TX_WRAP, 2, G_TX_NOLOD, G_TX_WRAP, 9, G_TX_NOLOD);
        gDPLoadSync(gDisplayListHead++);
        gDPLoadBlock(gDisplayListHead++, G_TX_LOADTILE, 0, 0,
                     ((width * lines + G_IM_SIZ_8b_INCR) >> G_IM_SIZ_8b_SHIFT) - 1,
                     CALC_DXT(width, G_IM_SIZ_8b_BYTES));
        gDPPipeSync(gDisplayListHead++);
        gDPSetTile(gDisplayListHead++, G_IM_FMT_CI, G_IM_SIZ_8b, ((width * G_IM_SIZ_8b_LINE_BYTES) + 7) >> 3,
                   0, G_TX_RENDERTILE, 0, G_TX_WRAP, 2, G_TX_NOLOD, G_TX_WRAP, 9, G_TX_NOLOD);
        texels += width * lines;
        gSPTextureRectangle(gDisplayListHead++, 0, (y + strip * lines) << 2, width << 2,
                            (y + (strip + 1) * lines) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
    }
}
#else
INCLUDE_ASM("src/game/gfx/draw2d", DrawScrollingPanorama);
#endif
