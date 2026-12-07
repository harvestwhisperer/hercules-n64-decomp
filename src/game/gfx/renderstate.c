#include "common.h"
#include "types/gfx.h"
#include "src/game/core/memory.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/main.h"

static u32 D_800A8790[2] = { 0 };
/* combine modes, 1-cycle */
static Gfx gCombineModes[7] = {
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsDPSetCombineMode(G_CC_DECALRGBA, G_CC_DECALRGBA),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_HILITERGBDECALA),
    gsDPSetCombineLERP(PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0),
    gsDPSetCombineMode(G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM),
};
/* combine modes, 2-cycle (fog) */
static Gfx gCombineModesFog[8] = {
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PASS2),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_PASS2),
    gsDPSetCombineMode(G_CC_DECALRGB, G_CC_PASS2),
    gsDPSetCombineMode(G_CC_MODULATEI, G_CC_PASS2),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_PASS2),
    gsDPSetRenderMode(G_RM_XLU_SURF, G_RM_XLU_SURF2),
    gsDPSetCombineLERP(PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
};
static s32 D_800A8810 = -1;
static s32 D_800A8814 = -1;
static s32 D_800A8818 = 0;
/* render modes, 1-cycle */
static Gfx gRenderModes[5] = {
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetRenderMode(G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2),
    gsDPSetRenderMode(G_RM_AA_ZB_TEX_EDGE, G_RM_AA_ZB_TEX_EDGE2),
    gsDPSetRenderMode(G_RM_ZB_PCL_SURF, G_RM_ZB_PCL_SURF2),
    gsDPSetRenderMode(G_RM_ZB_CLD_SURF, G_RM_ZB_CLD_SURF2),
};
/* render modes, 2-cycle (fog) */
static Gfx gRenderModesFog[5] = {
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_ZB_XLU_SURF2),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_TEX_EDGE2),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_ZB_PCL_SURF2),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_ZB_CLD_SURF2),
};
static s32 D_800A8870 = -1;
static s16 D_800A8874 = 0;
static u16 sTexGenScale = 0x7C0; /* texture scale for texture mode 1 */
static u32 D_800A8878[4] = { 0, 0, 0x00000280, 64 };

/* Emits a render state: pipe sync, all geometry mode bits cleared, cycle type, combine mode,
 * render mode, then the new geometry mode. */
void RenderState_Apply(RenderState *state) {
    gDPPipeSync(gDisplayListHead++);
    gSPClearGeometryMode(gDisplayListHead++, G_ZBUFFER | G_SHADE | G_CULL_BOTH | G_FOG | G_LIGHTING |
                                           G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD |
                                           G_SHADING_SMOOTH | G_CLIPPING);
    gDPSetCycleType(gDisplayListHead++, state->cycleType);
    *gDisplayListHead++ = state->combine;
    *gDisplayListHead++ = state->renderMode;
    gSPSetGeometryMode(gDisplayListHead++, state->geometryMode);
    D_800A8818 = 0;
    D_800A8870 = D_800A8810 = D_800A8814 = -1;
}

/* Packs render-state options into a mode word for RenderState_Set. */
s32 RenderState_Pack(s32 lighting, s32 smooth, s32 renderMode, s32 combine, s32 fog, s32 texGen,
                  s32 dither, s32 arg7) {
    return lighting | (smooth << 1) | (renderMode << 2) | (combine << 5) | (fog << 8) |
           (texGen << 9) | (dither << 12) | (arg7 << 14);
}

/* Unpacks a mode word (RenderState_Pack) and emits the render state it describes: geometry mode,
 * fog (two-cycle), texture generation with its texture, color dither, combine and render mode. */
void RenderState_Set(s32 mode) {
    RenderState state;
    s32 unused[2];
    s32 lighting = mode & 1;
    s32 smooth = (mode >> 1) & 1;
    s32 renderModeBits = (mode >> 2) & 7;
    s32 combineBits = (mode >> 5) & 7;
    s32 fog = (mode >> 8) & 1;
    s32 texGen = (mode >> 9) & 7;
    s32 dither = (mode >> 12) & 3;
    s32 renderMode;
    s32 combine;

    state.geometryMode = G_ZBUFFER | G_SHADE | G_CULL_FRONT;
    gTexGenMode = 0;
    state.cycleType = G_CYC_1CYCLE;
    if (lighting == 1) {
        state.geometryMode = G_ZBUFFER | G_SHADE | G_CULL_FRONT | G_LIGHTING;
    }
    if (smooth == 1) {
        state.geometryMode |= G_SHADING_SMOOTH;
    }
    if (fog == 1) {
        state.cycleType = G_CYC_2CYCLE;
        state.geometryMode |= G_FOG;
    }
    renderMode = renderModeBits;
    combine = combineBits;

    switch (texGen) {
        case 1:
            gTexGenMode = texGen;
            state.geometryMode |= G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR;
            gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
            gDPSetTextureLOD(gDisplayListHead++, G_TL_TILE);
            gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
            gSPTexture(gDisplayListHead++, sTexGenScale, sTexGenScale, 0, G_TX_RENDERTILE, G_ON);
            gDPLoadTextureBlock(gDisplayListHead++, gTexGenTexture, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0,
                                G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 5, 5,
                                G_TX_NOLOD, G_TX_NOLOD);
            break;
        case 2:
            state.geometryMode |= G_TEXTURE_GEN;
            Gfx_SetHiliteTile();
            gSPTexture(gDisplayListHead++, 0x7C0, 0x7C0, 0, G_TX_RENDERTILE, G_ON);
            gDPSetPrimColor(gDisplayListHead++, 0, 0, 0xAF, 0x00, 0xAF, 0x12);
            gDPSetTextureLOD(gDisplayListHead++, G_TL_TILE);
            gDPLoadTextureBlock_4b(gDisplayListHead++, gTexGenTexture, G_IM_FMT_I, 32, 32, 0,
                                   G_TX_WRAP | G_TX_NOMIRROR, G_TX_WRAP | G_TX_NOMIRROR, 5, 5,
                                   G_TX_NOLOD, G_TX_NOLOD);
            break;
    }

    switch (dither) {
        case 1:
            gDPSetColorDither(gDisplayListHead++, G_CD_MAGICSQ);
            break;
        case 0:
            gDPSetColorDither(gDisplayListHead++, G_CD_BAYER);
            break;
        case 2:
            gDPSetColorDither(gDisplayListHead++, G_CD_NOISE);
            break;
        case 3:
            gDPSetColorDither(gDisplayListHead++, G_CD_DISABLE);
            break;
    }

    if (fog == 1) {
        if (renderMode == 2) {
            gDPSetCombineMode(&state.combine, G_CC_MODULATEIDECALA, G_CC_PASS2);
        } else {
            state.combine = gCombineModesFog[combine];
        }
        state.renderMode = gRenderModesFog[renderMode];
    } else {
        state.combine = gCombineModes[combine];
        state.renderMode = gRenderModes[renderMode];
    }
    RenderState_Apply(&state);
}

/* Sets the primitive depth to z and makes it the depth source. */
void RenderState_SetPrimDepth(s32 z) {
    gDPSetPrimDepth(gDisplayListHead++, z, 0);
    gDPSetDepthSource(gDisplayListHead++, G_ZS_PRIM);
}

/* Restores the per-pixel depth source. */
void RenderState_ClearPrimDepth(void) {
    gDPPipeSync(gDisplayListHead++);
    gDPSetDepthSource(gDisplayListHead++, G_ZS_PIXEL);
}
