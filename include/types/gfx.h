#ifndef TYPES_GFX_H
#define TYPES_GFX_H

/* Render state, graphics microcode table, bitmap fonts, per-frame view matrices. */

#include "ultra64.h"
#include "macros.h"

/* Render state applied by RenderState_Apply (built by RenderState_Set from a packed mode word). */
typedef struct RenderState {
    /* 0x00 */ Gfx combine;      /* G_SETCOMBINE command */
    /* 0x08 */ Gfx renderMode;   /* G_SETOTHERMODE_L render mode command */
    /* 0x10 */ u32 geometryMode; /* G_SETGEOMETRYMODE bits */
    /* 0x14 */ u32 cycleType;    /* G_CYC_* */
} RenderState;
SIZE_ASSERT(RenderState, 0x18);

/* Graphics microcode: text and data (src/game/core/gfxtask table, indexed by Gfx_SendTask). */
typedef struct GfxUcode {
    /* 0x0 */ u64 *text;
    /* 0x4 */ u64 *data;
} GfxUcode;
SIZE_ASSERT(GfxUcode, 0x8);

/* Per-frame camera matrices (src/game/core/main .bss), each double-buffered by gFramebufferIndex. */
typedef struct ViewMatrices {
    /* 0x000 */ Mtx persp[2];      /* guPerspective */
    /* 0x080 */ Mtx view[2];       /* guLookAtHilite */
    /* 0x100 */ u8 pad_100[0xC0];
    /* 0x1C0 */ LookAt lookAt[2];
    /* 0x200 */ Hilite hilite[2];
    /* 0x220 */ LookAt reflLookAt[2]; /* guLookAtReflect */
    /* 0x260 */ Mtx reflMtx[2];
} ViewMatrices;
SIZE_ASSERT(ViewMatrices, 0x2E0);

/* Font descriptor (src/game/gfx/draw2d gFont0 16x12, gFontDigits 8x10 digits): I8 glyph cells of
 * width x height, the first row of each cell marks the glyph's width (see Font_MeasureGlyphs). */
typedef struct Font {
    /* 0x0 */ s16 width;
    /* 0x2 */ s16 height;
    /* 0x4 */ s16 unk_4;
    /* 0x8 */ u8 *glyphs;
    /* 0xC */ void (*putChar)(u8 c);
} Font;
SIZE_ASSERT(Font, 0x10);

#endif
