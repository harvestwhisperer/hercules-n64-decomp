#include "common.h"
#include "src/game/tu_13540.h"
#include "src/game/main.h"
#include "src/game/matrix.h"
#include "src/game/pause.h"
#include "src/game/memory.h"
#include "src/game/mtxf.h"
#include "src/game/renderstate.h"
#include "src/game/resource.h"
#include "src/game/string.h"
#include "src/game/tu_0A450.h"
#include "src/game/tu_1C7E0.h"
#include "src/game/draw2d.h"
#include "src/game/tu_23C40.h"
#include "src/game/tu_25AE0.h"
#include "src/game/tu_26510.h"
#include "src/game/tu_27150.h"
#include "types/rsc.h"
#include "src/game/vecmath.h"

extern Object *gShadowObjects[];
extern f32 D_800BD358[3];
extern s32 gSceneLights[15];
extern s32 D_800CD990;     /* lightning flash running */
extern s32 D_800CD994;     /* texture scroll s of the last func_80015190 */
extern s32 D_800CD998;     /* texture scroll t of the last func_80015190 */
extern f32 gViewRotInv[3][3]; /* inverse view rotation */
extern u8 D_800CD9A8[3];  /* saved ambient color */
extern u8 D_800CD9AC[3];  /* saved light 1 color */
extern s32 D_800CD9B0;     /* tint r, g, b (255 = none) */
extern s32 D_800CD9B4;
extern s32 D_800CD9B8;

/* Whether the object is within `range` of the camera on every world axis and every view axis
 * (view-space position left in obj->pos). */
s32 Obj_InViewRange(Object *obj, s32 range) {
    f32 d[3];

    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    if (fabsf(d[0]) > range) {
        return FALSE;
    }
    if (fabsf(d[1]) > range) {
        return FALSE;
    }
    if (fabsf(d[2]) > range) {
        return FALSE;
    }
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (fabsf(obj->pos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > range) {
        return FALSE;
    }
    return TRUE;
}

/* Sets the default texture state and the object's render state. */
void Obj_SetDrawState(Object *obj) {
    TexState_Set(-1);
    TexState_Set(0x57);
    RenderState_Set(obj->unk_14);
}

/* Draws the object's display list (fixed-point rotation), translucent when unk_18 < 255;
 * type 0x46 objects are also queued in gShadowObjects. FALSE when beyond 16000 of the camera. */
s32 func_80012AB8(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];

    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (fabsf(obj->pos[0]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > 16000.0f) {
        return FALSE;
    }
    if (obj->type == 0x46) {
        gShadowObjects[D_800BD2E4] = obj;
        if (++D_800BD2E4 > 50) {
            fatal_error("Too many shadows. Max %d\n", 50);
        }
    }
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->unk_8);
    Mtx3i_RotateX(rotA, rotB, obj->unk_4);
    Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
    func_8001751C(obj, rotB, 1);
    Obj_SetDrawState(obj);
    if (obj->unk_18 < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->unk_18);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0,
                          TEXEL0, 0, PRIMITIVE, 0);
    }
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return TRUE;
}

/* Places the object at the position of model matrix unk_AC[0] of D_800BD2D0. */
void func_80012CE0(Object *obj) {
    Obj_GetMtxWorldPos(D_800BD2D0, D_800BD358, NULL, *(s32 *)obj->unk_AC);
    obj->unk_FC[0] = D_800BD358[0];
    obj->unk_FC[1] = D_800BD358[1];
    obj->unk_FC[2] = D_800BD358[2];
    obj->unk_34 = 1;
}

/* World position of the translation of `mtx` (or of model matrix `mtxIndex` when NULL), taken
 * relative to the object and turned by its heading. */
s32 Obj_GetMtxWorldPos(Object *obj, f32 *pos, Mtx *mtx, s32 mtxIndex) {
    f32 rotA[3][3];
    f32 rotB[3][3];
    f32 mf[4][4];
    f32 t[3];
    f32 x, z;

    if (mtx != NULL) {
        guMtxL2F(mf, mtx);
    } else {
        guMtxL2F(mf, &D_800BDEA8[mtxIndex][gDisplayListIndex]);
    }
    mtxf_get_translation(mf, t);
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->unk_8 * 3.1415927f / 32768.0f);
    x = t[0];
    z = t[2];
    pos[0] = x * rotB[0][0] + z * rotB[0][2] + obj->unk_FC[0];
    pos[1] = t[1] + obj->unk_FC[1];
    pos[2] = x * rotB[2][0] + z * rotB[2][2] + obj->unk_FC[2];
    return TRUE;
}

/* Draws the object's display list (float rotation), translucent when unk_18 < 255. FALSE when
 * beyond 16000 of the camera. */
s32 func_80012E64(Object *obj) {
    f32 d[3];
    f32 rotA[3][3];
    f32 rotB[3][3];

    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (fabsf(obj->pos[0]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > 16000.0f) {
        return FALSE;
    }
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->unk_8 * 3.1415927f / 32768.0f);
    Mtx3_RotateX(rotA, rotB, obj->unk_4 * 3.1415927f / 32768.0f);
    Mtx3_RotateZ(rotB, rotA, obj->unk_C * 3.1415927f / 32768.0f);
    func_80017A50(obj, rotB, 1);
    Obj_SetDrawState(obj);
    if (obj->unk_18 < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->unk_18);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0,
                          TEXEL0, 0, PRIMITIVE, 0);
    }
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return TRUE;
}

/* Draws the object's display list with an animated RGBA16/32 image texture: frame unk_2C of
 * the image list unk_40 (unk_30 frames, unk_48 ticks each), scrolled by (unk_5C, unk_60) per
 * frame and tinted with color unk_68..unk_70 and alpha unk_18. */
s32 func_80013090(Object *obj) {
    f32 rotA[3][3];
    f32 rotB[3][3];
    f32 d[3];
    RscImage *img;
    u8 *texels;
    s32 width;
    s32 height;
    s32 depth;
    s32 s;
    s32 t;

    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->unk_8 * 3.1415927f / 32768.0f);
    Mtx3_RotateX(rotA, rotB, obj->unk_4 * 3.1415927f / 32768.0f);
    Mtx3_RotateZ(rotB, rotA, obj->unk_C * 3.1415927f / 32768.0f);
    func_80017A50(obj, rotB, 1);
    Obj_SetDrawState(obj);
    img = rsc_get_data(((s32 *)obj->unk_40)[obj->unk_2C]);
    width = img->width;
    height = img->height;
    depth = img->depth;
    s = obj->unk_54;
    t = obj->unk_58;
    if (gPauseScreen == 0 && Obj_TickTimer(obj)) {
        obj->unk_20 = obj->unk_48;
        obj->unk_54 += obj->unk_5C;
        obj->unk_58 += obj->unk_60;
        if (++obj->unk_2C >= obj->unk_30) {
            obj->unk_2C = 0;
        }
    }
    texels = img->texels;
    if (obj->unk_5C == 0 && obj->unk_60 == 0) {
        switch (depth) {
            case 16:
                gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_16b, width,
                                    height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                    G_TX_NOLOD);
                gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                break;
            case 32:
                gDPLoadTextureBlock(gDisplayListHead++, texels, G_IM_FMT_RGBA, G_IM_SIZ_32b, width,
                                    height, 0, G_TX_CLAMP, G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                                    G_TX_NOLOD);
                gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                break;
        }
    } else {
        gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, s, t, s + width, t + height);
        switch (depth) {
            case 16:
                gDPSetTextureImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b_LOAD_BLOCK, 1, texels);
                gDPSetTile(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b_LOAD_BLOCK, 0, 0, G_TX_LOADTILE, 0,
                           G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 5, G_TX_NOLOD);
                gDPLoadSync(gDisplayListHead++);
                gDPLoadBlock(gDisplayListHead++, G_TX_LOADTILE, 0, 0, width * height - 1,
                             CALC_DXT(width, G_IM_SIZ_16b_BYTES));
                gDPPipeSync(gDisplayListHead++);
                gDPSetTile(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, (width * G_IM_SIZ_16b_LINE_BYTES + 7) >> 3,
                           0, G_TX_RENDERTILE, 0, G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 5, G_TX_NOLOD);
                gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                break;
            case 32:
                gDPSetTextureImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_32b_LOAD_BLOCK, 1, texels);
                gDPSetTile(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_32b_LOAD_BLOCK, 0, 0, G_TX_LOADTILE, 0,
                           G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 5, G_TX_NOLOD);
                gDPLoadSync(gDisplayListHead++);
                gDPLoadBlock(gDisplayListHead++, G_TX_LOADTILE, 0, 0, width * height - 1,
                             CALC_DXT(width, G_IM_SIZ_32b_BYTES));
                gDPPipeSync(gDisplayListHead++);
                gDPSetTile(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_32b, (width * G_IM_SIZ_32b_LINE_BYTES + 7) >> 3,
                           0, G_TX_RENDERTILE, 0, G_TX_WRAP, 5, G_TX_NOLOD, G_TX_WRAP, 5, G_TX_NOLOD);
                gDPSetTextureLUT(gDisplayListHead++, G_TT_NONE);
                break;
        }
    }
    if (obj->unk_18 < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(obj->unk_68, obj->unk_6C, obj->unk_70, obj->unk_18);
        gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    }
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return TRUE;
}

#ifdef NON_MATCHING
/* Register allocation and scheduling differ. */
/* Draws a ribbon trail behind two points (unk_34, offsets in model matrix *unk_30) as a strip
 * of double-sided quads, in vertex color unk_48 fading out along the trail. Ring buffer of
 * unk_44 positions at unk_40, written at unk_4C. unk_50: -50 clears the trail and draws
 * nothing, 0xFFFF clears it and restarts (-40), -60 stops sampling and fades it (unk_3C). */
s32 DrawTrailEffect(Object *obj) {
    f32 v[3];
    Mtx *mtx;
    f32 (*ends)[3];
    f32 (*points)[3];
    s32 count;
    s32 j;
    s32 i;
    s32 n;
    s32 base;
    s32 state;
    u32 color;
    u8 r, g, b, a;
    u8 step;

    if (func_80011070(obj->unk_44) == -1) {
        DebugPrintf("DrawTrailEffect() no more vtxs. Used:(%d)\n", D_800C81C8 - D_800CC1E8);
        return FALSE;
    }
    if (obj->unk_50 == -50) {
        if (obj->unk_4C.w != 0) {
            n = obj->unk_44;
            obj->unk_4C.w = 0;
            obj->unk_3C = 0;
            obj->unk_48 = (obj->unk_48 & ~0xFF) | (u8)obj->unk_38;
            memset((char *)obj->unk_40, 0, n * sizeof(f32[3]));
            return FALSE;
        }
        return FALSE;
    } else if (obj->unk_50 == 0xFFFF) {
        n = obj->unk_44;
        obj->unk_50 = -40;
        obj->unk_4C.w = 0;
        obj->unk_3C = 0;
        obj->unk_48 = (obj->unk_48 & ~0xFF) | (u8)obj->unk_38;
        memset((char *)obj->unk_40, 0, n * sizeof(f32[3]));
    } else if (obj->unk_50 == -60) {
        obj->unk_3C = 1;
    }
    n = obj->unk_44;
    mtx = &D_800BDEA8[*(s32 *)obj->unk_30][gDisplayListIndex];
    ends = (f32 (*)[3])obj->unk_34;
    points = (f32 (*)[3])obj->unk_40;
    func_80017128();
    if (obj->unk_3C == 0) {
        count = 2;
        if (obj->unk_4C.w == 0) {
            count = n;
        }
        for (i = 0; i < count; i++) {
            j = obj->unk_4C.w % n;
            guMtxXFML(mtx, ends[i % 2][0], ends[i % 2][1], ends[i % 2][2], &v[0], &v[1], &v[2]);
            points[j][0] = (s32)v[0];
            points[j][1] = (s32)v[1];
            points[j][2] = (s32)v[2];
            obj->unk_4C.w++;
        }
    }
    state = RenderState_Pack(0, 1, 1, 1, 0, 0, 1, 0);
    TexState_Set(0x57);
    RenderState_Set(state);
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    color = obj->unk_48;
    r = color >> 24;
    g = color >> 16;
    b = color >> 8;
    a = color;
    if (obj->unk_3C != 0) {
        a >>= 1;
        obj->unk_48 = (color & ~0xFF) | a;
    }
    step = (a / n) * 2;
    a = step;
    base = func_80011070(n);
    j = obj->unk_4C.w % n;
    for (i = base; i < base + n; i++) {
        D_800C81D0[i].v.ob[0] = points[j][0];
        D_800C81D0[i].v.ob[1] = points[j][1];
        D_800C81D0[i].v.cn[1] = g;
        D_800C81D0[i].v.cn[2] = b;
        D_800C81D0[i].v.cn[3] = a;
        D_800C81D0[i].v.ob[2] = points[j][2];
        D_800C81D0[i].v.cn[0] = r;
        if (((i - base) & 1) == 0 && i != base) {
            a += step;
        }
        j = (j + 1) % n;
    }
    gSPVertex(gDisplayListHead++, &D_800C81D0[base], n, 0);
    switch ((n - 2) >> 1) {
        case 7:
            gSP1Quadrangle(gDisplayListHead++, 12, 13, 15, 14, 0);
            gSP1Quadrangle(gDisplayListHead++, 14, 15, 13, 12, 0);
        case 6:
            gSP1Quadrangle(gDisplayListHead++, 10, 11, 13, 12, 0);
            gSP1Quadrangle(gDisplayListHead++, 12, 13, 11, 10, 0);
        case 5:
            gSP1Quadrangle(gDisplayListHead++, 8, 9, 11, 10, 0);
            gSP1Quadrangle(gDisplayListHead++, 10, 11, 9, 8, 0);
        case 4:
            gSP1Quadrangle(gDisplayListHead++, 6, 7, 9, 8, 0);
            gSP1Quadrangle(gDisplayListHead++, 8, 9, 7, 6, 0);
        case 3:
            gSP1Quadrangle(gDisplayListHead++, 4, 5, 7, 6, 0);
            gSP1Quadrangle(gDisplayListHead++, 6, 7, 5, 4, 0);
        case 2:
            gSP1Quadrangle(gDisplayListHead++, 2, 3, 5, 4, 0);
            gSP1Quadrangle(gDisplayListHead++, 4, 5, 3, 2, 0);
        case 1:
            gSP1Quadrangle(gDisplayListHead++, 0, 1, 3, 2, 0);
            gSP1Quadrangle(gDisplayListHead++, 2, 3, 1, 0, 0);
            break;
    }
    func_800110C4(n);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/tu_13540", DrawTrailEffect);
#endif

/* Draws the object's display list (float rotation) when within unk_58 (1..32000, else 32000)
 * of the camera: translucent when unk_18 < 255 or with alpha unk_54 when unk_C8 is -1, else
 * shaded by unk_28 (fading by unk_88 per frame; -1 = fixed cyan). Type 0x1E objects are also
 * queued in gShadowObjects. */
s32 func_80014044(Object *obj) {
    f32 rotA[3][3];
    f32 rotB[3][3];
    f32 d[3];
    s32 range;
    s32 alpha;
    f32 ry;
    f32 rx;
    f32 rz;

    range = obj->unk_58;
    alpha = obj->unk_54;
    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->pos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > range) {
        return FALSE;
    }
    Obj_SetDrawState(obj);
    if (obj->unk_18 < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->unk_18);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    } else if (alpha > 0 && obj->unk_C8 == -1) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    } else if (obj->unk_28 != 0) {
        if (obj->unk_88 == -1) {
            SetPrimColor(0, 170, 170, obj->unk_28);
        } else {
            obj->unk_28 -= obj->unk_88;
            if (obj->unk_28 <= 0) {
                obj->unk_28 = 0;
            }
            SetPrimColor(obj->unk_28, obj->unk_28, obj->unk_28, 255);
        }
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, PRIMITIVE, 0, 0, 0, TEXEL0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    }
    if (obj->type == 0x1E) {
        gShadowObjects[D_800BD2E4] = obj;
        if (++D_800BD2E4 > 50) {
            fatal_error("Too many shadows. Max %d\n", 50);
        }
    }
    ry = obj->unk_8;
    ry *= 3.1415927f / 32768.0;
    rx = obj->unk_4;
    rx *= 3.1415927f / 32768.0;
    rz = obj->unk_C;
    rz *= 3.1415927f / 32768.0;
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, ry);
    Mtx3_RotateX(rotA, rotB, rx);
    Mtx3_RotateZ(rotB, rotA, rz);
    func_80017A50(obj, rotB, 1);
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return TRUE;
}

/* Draws the object's display list (fixed-point rotation) with a pulsing grey tint. */
s32 func_800143B4(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    s32 unused[3][3];
    f32 d[3];
    s32 c;

    Obj_SetDrawState(obj);
    c = 255 - (func_8001C6E4(127, D_800A952C * 400) + 128) / 2;
    SetPrimColor(c, c, c, obj->unk_18);
    gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0,
                      0, PRIMITIVE, 0, TEXEL0, 0);
    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->unk_8);
    Mtx3i_RotateX(rotA, rotB, obj->unk_4);
    Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
    func_8001751C(obj, rotB, 1);
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    TexState_Set(-1);
    return TRUE;
}

/* Saves the scene's ambient and light 1 colors and clears unk_90. */
void SceneLights_Save(Object *obj) {
    D_800CD9B0 = 255;
    D_800CD9B4 = 255;
    D_800CD9B8 = 255;
    D_800CD9A8[0] = gSceneLights[0];
    D_800CD9A8[1] = gSceneLights[1];
    D_800CD9A8[2] = gSceneLights[2];
    D_800CD9AC[0] = gSceneLights[6];
    D_800CD9AC[1] = gSceneLights[7];
    D_800CD9AC[2] = gSceneLights[8];
    obj->unk_90 = 0;
}

#ifdef NON_MATCHING
/* The lights-restored test keeps its result in $a0 instead of $v0. */
/* Draws the object centred on the camera horizontally, opaque, spun about Y by unk_8C plus a
 * random amount each frame, and runs a scene lighting effect, mode unk_90:
 * 0 brings the lights back up to the colors saved by SceneLights_Save, 1 dims them, 2 flickers
 * the ambient and light 1 colors, 3 strikes lightning. The resulting tint is passed to the
 * object unk_98 (unk_94 set, color in unk_64..unk_6C), which draws with it in the default mode. */
s32 func_800145A8(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    s32 (*rot)[3];
    s32 flash;

    Obj_SetDrawState(obj);
    switch (obj->unk_90) {
        case 0: {
            s32 restored;

            D_800CD990 = 0;
            restored = gSceneLights[0] >= D_800CD9A8[0] && gSceneLights[1] >= D_800CD9A8[1] &&
                       gSceneLights[2] >= D_800CD9A8[2] && gSceneLights[6] >= D_800CD9AC[0] &&
                       gSceneLights[7] >= D_800CD9AC[1] && gSceneLights[8] >= D_800CD9AC[2] &&
                       D_800CD9B0 >= 255 && D_800CD9B4 >= 255 && D_800CD9B8 >= 255;
            if (!restored) {
                gSceneLights[0] += 0x20;
                gSceneLights[1] += 0x20;
                gSceneLights[2] += 0x20;
                gSceneLights[6] += 0x20;
                gSceneLights[7] += 0x20;
                gSceneLights[8] += 0x20;
                D_800CD9B0 += 0x20;
                D_800CD9B4 += 0x20;
                D_800CD9B8 += 0x20;
                if (gSceneLights[0] > D_800CD9A8[0]) {
                    gSceneLights[0] = D_800CD9A8[0];
                }
                if (gSceneLights[1] > D_800CD9A8[1]) {
                    gSceneLights[1] = D_800CD9A8[1];
                }
                if (gSceneLights[2] > D_800CD9A8[2]) {
                    gSceneLights[2] = D_800CD9A8[2];
                }
                if (gSceneLights[6] > D_800CD9AC[0]) {
                    gSceneLights[6] = D_800CD9AC[0];
                }
                if (gSceneLights[7] > D_800CD9AC[1]) {
                    gSceneLights[7] = D_800CD9AC[1];
                }
                if (gSceneLights[8] > D_800CD9AC[2]) {
                    gSceneLights[8] = D_800CD9AC[2];
                }
                if (D_800CD9B0 > 255) {
                    D_800CD9B0 = 255;
                }
                if (D_800CD9B4 > 255) {
                    D_800CD9B4 = 255;
                }
                if (D_800CD9B8 > 255) {
                    D_800CD9B8 = 255;
                }
                Lights_Set(gSceneLights);
                SetPrimColor(D_800CD9B0, D_800CD9B4, D_800CD9B8, 255);
                gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
                if (obj->unk_98 != 0) {
                    ((Object *)obj->unk_98)->unk_94 = 1;
                    ((Object *)obj->unk_98)->unk_64 = D_800CD9B0;
                    ((Object *)obj->unk_98)->unk_68 = D_800CD9B4;
                    ((Object *)obj->unk_98)->unk_6C = D_800CD9B8;
                }
            } else if (obj->unk_98 != 0) {
                ((Object *)obj->unk_98)->unk_94 = 0;
            }
            break;
        }
        case 1:
            gSceneLights[0] -= 0x10;
            gSceneLights[1] -= 0x10;
            gSceneLights[2] -= 0x10;
            gSceneLights[6] -= 0x10;
            gSceneLights[7] -= 0x10;
            gSceneLights[8] -= 0x10;
            D_800CD9B0 -= 0x10;
            D_800CD9B4 -= 0x10;
            D_800CD9B8 -= 0x10;
            if (gSceneLights[0] < 0x30) {
                gSceneLights[0] = 0x30;
            }
            if (gSceneLights[1] < 0x30) {
                gSceneLights[1] = 0x30;
            }
            if (gSceneLights[2] < 0x30) {
                gSceneLights[2] = 0x30;
            }
            if (gSceneLights[6] < 0x30) {
                gSceneLights[6] = 0x30;
            }
            if (gSceneLights[7] < 0x30) {
                gSceneLights[7] = 0x30;
            }
            if (gSceneLights[8] < 0x30) {
                gSceneLights[8] = 0x30;
            }
            if (D_800CD9B0 < 0x30) {
                D_800CD9B0 = 0x30;
            }
            if (D_800CD9B4 < 0x30) {
                D_800CD9B4 = 0x30;
            }
            if (D_800CD9B8 < 0x30) {
                D_800CD9B8 = 0x30;
            }
            Lights_Set(gSceneLights);
            SetPrimColor(D_800CD9B0, D_800CD9B4, D_800CD9B8, 255);
            gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            if (obj->unk_98 != 0) {
                ((Object *)obj->unk_98)->unk_94 = 1;
                ((Object *)obj->unk_98)->unk_64 = D_800CD9B0;
                ((Object *)obj->unk_98)->unk_68 = D_800CD9B4;
                ((Object *)obj->unk_98)->unk_6C = D_800CD9B8;
            }
            break;
        case 2:
            gSceneLights[0] -= 0x10;
            gSceneLights[1] -= 0x10;
            gSceneLights[2] -= 0x10;
            gSceneLights[6] -= 0x10;
            gSceneLights[7] -= 0x10;
            gSceneLights[8] -= 0x10;
            if (gSceneLights[0] < 0x80) {
                gSceneLights[0] = RandRange(0x30, 0x80);
            }
            if (gSceneLights[1] < 0x30) {
                gSceneLights[1] = 0x30;
            }
            if (gSceneLights[2] < 0x30) {
                gSceneLights[2] = 0x30;
            }
            if (gSceneLights[6] < 0x80) {
                gSceneLights[6] = RandRange(0x30, 0x80);
            }
            if (gSceneLights[7] < 0x30) {
                gSceneLights[7] = 0x30;
            }
            if (gSceneLights[8] < 0x30) {
                gSceneLights[8] = 0x30;
            }
            Lights_Set(gSceneLights);
            SetPrimColor(gSceneLights[0], gSceneLights[1], gSceneLights[2], 255);
            gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            if (obj->unk_98 != 0) {
                ((Object *)obj->unk_98)->unk_94 = 1;
                ((Object *)obj->unk_98)->unk_64 = gSceneLights[0];
                ((Object *)obj->unk_98)->unk_68 = gSceneLights[1];
                ((Object *)obj->unk_98)->unk_6C = gSceneLights[2];
            }
            break;
        case 3:
            gSceneLights[0] -= 0x10;
            gSceneLights[1] -= 0x10;
            gSceneLights[2] -= 0x10;
            gSceneLights[6] -= 0x10;
            gSceneLights[7] -= 0x10;
            gSceneLights[8] -= 0x10;
            D_800CD9B0 -= 0x10;
            D_800CD9B4 -= 0x10;
            D_800CD9B8 -= 0x10;
            if (guRandom() & 3) {
                flash = 0x30;
            } else {
                flash = guRandom() % 94 + 160;
            }
            if (gSceneLights[0] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[0] = flash;
            }
            if (gSceneLights[1] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[1] = flash;
            }
            if (gSceneLights[2] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[2] = flash;
            }
            if (gSceneLights[6] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[6] = flash;
            }
            if (gSceneLights[7] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[7] = flash;
            }
            if (gSceneLights[8] < 0x30 || D_800CD990 != 0) {
                D_800CD990 = 1;
                gSceneLights[8] = flash;
            }
            if (D_800CD9B0 < 0x30) {
                D_800CD9B0 = 0x30;
            }
            if (D_800CD9B4 < 0x30) {
                D_800CD9B4 = 0x30;
            }
            if (D_800CD9B8 < 0x30) {
                D_800CD9B8 = 0x30;
            }
            Lights_Set(gSceneLights);
            SetPrimColor(D_800CD9B0, D_800CD9B4, D_800CD9B8, 255);
            gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            if (obj->unk_98 != 0) {
                ((Object *)obj->unk_98)->unk_94 = 1;
                ((Object *)obj->unk_98)->unk_64 = D_800CD9B0;
                ((Object *)obj->unk_98)->unk_68 = D_800CD9B4;
                ((Object *)obj->unk_98)->unk_6C = D_800CD9B8;
            }
            break;
        default:
            if (obj->unk_98 == 0 && obj->unk_94 != 0) {
                SetPrimColor(obj->unk_64, obj->unk_68, obj->unk_6C, 255);
                gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            }
            break;
    }
    obj->pos[0] = 0.0f;
    obj->pos[2] = 0.0f;
    Mtx3i_Identity(rotA);
    if (obj->unk_8C != 0) {
        if (gPauseScreen == 0) {
            obj->unk_8 = (obj->unk_8 + obj->unk_8C + RandRange(0, obj->unk_8C)) & 0xFFFF;
        }
        Mtx3i_Identity(rotA);
        Mtx3i_RotateY(rotB, rotA, obj->unk_8);
        rot = rotB;
    } else {
        Mtx3i_Identity(rotA);
        rot = rotA;
    }
    func_8001751C(obj, rot, 1);
    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/tu_13540", func_800145A8);
#endif

/* Builds the view rotation from the camera object's angles: D_800BD370 (fixed point) and
 * D_800BDA68 (float) rotate the world into view space, gViewRotInv back again. */
void Camera_SetViewRotation(Object *cam) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 mA[3][3];
    f32 mB[3][3];
    f32 unused[3][3];
    f32 yaw;
    f32 pitch;
    f32 roll;

    cam->unk_8 = (u16)cam->unk_8;
    cam->unk_4 = (u16)cam->unk_4;
    Mtx3i_Identity(rotA);
    Mtx3i_RotateZ(rotB, rotA, cam->unk_C);
    Mtx3i_RotateX(rotA, rotB, cam->unk_4);
    Mtx3i_RotateY(D_800BD370, rotA, -cam->unk_8);
    yaw = cam->unk_8;
    yaw *= 3.1415927f / 32768.0;
    pitch = cam->unk_4;
    pitch *= 3.1415927f / 32768.0;
    roll = cam->unk_C;
    roll *= 3.1415927f / 32768.0;
    Mtx3_Identity(mA);
    Mtx3_RotateZ(mB, mA, roll);
    Mtx3_RotateX(mA, mB, pitch);
    Mtx3_RotateY(D_800BDA68, mA, -yaw);
    Mtx3_Identity(mA);
    Mtx3_RotateY(mB, mA, yaw);
    Mtx3_RotateX(mA, mB, -pitch);
    Mtx3_RotateZ(gViewRotInv, mA, -roll);
    /* Passes the camera position, which func_8001A64C ignores. */
    ((void (*)(s32, s32, s32))func_8001A64C)(cam->unk_FC[0], cam->unk_FC[1], cam->unk_FC[2]);
}

#ifdef NON_MATCHING
/* The two texture scroll adds are merged into one block; the ROM keeps them apart. */
/* Draws the object's display list (fixed-point rotation) with alpha unk_54 (clamped to 0..255)
 * and its texture scrolled to (unk_3C, unk_40); within unk_58 (1..32000, else 32000) of the
 * camera. Scroll speeds unk_34/unk_38: n > 0 moves n per frame, n < 0 moves every -n frames. */
s32 func_80015190(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    s32 range;
    s32 alpha;
    s32 s;
    s32 t;
    s32 mask;
    s32 speed;

    range = obj->unk_58;
    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->pos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > range) {
        return FALSE;
    }
    alpha = obj->unk_54 < 0 ? 0 : (obj->unk_54 > 255 ? 255 : obj->unk_54);
    obj->unk_54 = alpha;
    SetPrimColor(255, 255, 255, alpha);
    Obj_SetDrawState(obj);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->unk_8);
    Mtx3i_RotateX(rotA, rotB, obj->unk_4);
    Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
    func_8001751C(obj, rotB, 1);
    s = obj->unk_3C;
    t = obj->unk_40;
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, D_800CD994 = s, D_800CD998 = t, s + 32, t + 32);
    if (gPauseScreen == 0) {
        speed = obj->unk_34;
        if (speed < 0) {
            mask = ABS(speed) - 1;
            if ((D_800BDE08 & mask) == mask) {
                obj->unk_3C += mask;
            }
        } else {
            obj->unk_3C += speed;
        }
        speed = obj->unk_38;
        if (speed < 0) {
            mask = ABS(speed) - 1;
            if ((D_800BDE08 & mask) == mask) {
                obj->unk_40 += mask;
            }
        } else {
            obj->unk_40 += speed;
        }
    }
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/tu_13540", func_80015190);
#endif

/* Draws the object's display list (fixed-point rotation) with alpha unk_54 (clamped to 0..255)
 * and a 32x32 render tile; within unk_58 (1..32000, else 32000) of the camera. */
s32 func_80015450(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    s32 range;
    s32 alpha;

    range = obj->unk_58;
    d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
    d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
    d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(obj->pos, D_800BDA68, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->pos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->pos[2]) > range) {
        return FALSE;
    }
    alpha = obj->unk_54 < 0 ? 0 : (obj->unk_54 > 255 ? 255 : obj->unk_54);
    obj->unk_54 = alpha;
    SetPrimColor(255, 255, 255, alpha);
    Obj_SetDrawState(obj);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->unk_8);
    Mtx3i_RotateX(rotA, rotB, obj->unk_4);
    Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
    func_8001751C(obj, rotB, 1);
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, 0, 0, 32, 32);
    gSPDisplayList(gDisplayListHead++, obj->unk_17C);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
    return TRUE;
}

#ifdef NON_MATCHING
/* The return value is built in $a0 instead of $v0. */
/* Draws a screen-space quad from (x0, y0) to (x1, y1) with Gouraud-shaded corner colors c0..c3
 * (clockwise from top left) at depth `depth`. */
s32 DrawScreenGourQuad(s32 x0, s32 y0, s32 x1, s32 y1, u8 *c0, u8 *c1, u8 *c2, u8 *c3, s32 depth) {
    s32 base;
    s32 i;
    s32 ret;

    base = i = func_80011070(4);
    if (base != -1) {
        gDPSetPrimDepth(gDisplayListHead++, depth * 8, 0);
        gDPSetDepthSource(gDisplayListHead++, G_ZS_PRIM);
        TexState_Set(-1);
        TexState_Set(0x57);
        RenderState_Set(RenderState_Pack(0, 1, 1, 1, 0, 0, 1, 0));
        x0 -= 160;
        gDPSetPrimColor(gDisplayListHead++, 0, 0, c0[0], c0[1], c0[2], c0[3]);
        func_80017128();
        y0 = 120 - y0;
        D_800C81D0[i].v.ob[0] = x0;
        D_800C81D0[i].v.ob[1] = y0;
        D_800C81D0[i].v.ob[2] = 290;
        D_800C81D0[i].v.cn[0] = c0[0];
        D_800C81D0[i].v.cn[1] = c0[1];
        D_800C81D0[i].v.cn[2] = c0[2];
        D_800C81D0[i].v.cn[3] = c0[3];
        x1 -= 160;
        i++;
        D_800C81D0[i].v.ob[0] = x1;
        D_800C81D0[i].v.ob[1] = y0;
        D_800C81D0[i].v.ob[2] = 290;
        D_800C81D0[i].v.cn[0] = c1[0];
        D_800C81D0[i].v.cn[1] = c1[1];
        D_800C81D0[i].v.cn[2] = c1[2];
        D_800C81D0[i].v.cn[3] = c1[3];
        y1 = 120 - y1;
        i++;
        D_800C81D0[i].v.ob[0] = x1;
        D_800C81D0[i].v.ob[1] = y1;
        D_800C81D0[i].v.ob[2] = 290;
        D_800C81D0[i].v.cn[0] = c2[0];
        D_800C81D0[i].v.cn[1] = c2[1];
        D_800C81D0[i].v.cn[2] = c2[2];
        D_800C81D0[i].v.cn[3] = c2[3];
        i++;
        D_800C81D0[i].v.ob[0] = x0;
        D_800C81D0[i].v.ob[1] = y1;
        D_800C81D0[i].v.ob[2] = 290;
        D_800C81D0[i].v.cn[0] = c3[0];
        D_800C81D0[i].v.cn[1] = c3[1];
        D_800C81D0[i].v.cn[2] = c3[2];
        D_800C81D0[i].v.cn[3] = c3[3];
        gSPVertex(gDisplayListHead++, &D_800C81D0[base], 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 1, 2, 3, 0);
        func_800110C4(4);
        gDPPipeSync(gDisplayListHead++);
        gDPSetDepthSource(gDisplayListHead++, G_ZS_PIXEL);
        ret = TRUE;
    } else {
        DebugPrintf("DrawScreenGourQuad() no more vtxs. Used:(%d)\n", D_800C81C8 - D_800CC1E8);
        ret = FALSE;
    }
    return ret;
}
#else
INCLUDE_ASM("src/game/tu_13540", DrawScreenGourQuad);
#endif

/* Fills the screen rectangle (x0, y0)-(x1, y1) with RGBA color `color` at depth `depth`. */
void DrawScreenRect(s32 x0, s32 y0, s32 x1, s32 y1, s32 depth, u8 *color) {
    gDPPipeSync(gDisplayListHead++);
    RenderState_SetPrimDepth(depth * 8);
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    gDPSetPrimColor(gDisplayListHead++, 0, 0, color[0], color[1], color[2], color[3]);
    gDPSetCombineMode(gDisplayListHead++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPFillRectangle(gDisplayListHead++, x0, y0, x1, y1);
    RenderState_ClearPrimDepth();
}

#ifdef NON_MATCHING
/* The color bytes are loaded with lbu instead of shifted out of one word; register allocation
 * differs. */
/* Draws a square sprite of half size unk_30 from image resource unk_1C (raw RGBA16 texels when
 * unk_34 is set), raised by unk_30 * unk_40, with vertex color unk_38 (0xBBGGRR) and alpha
 * unk_18. unk_3C picks the rotation: 0 the object's full rotation, 1 none (faces the camera),
 * 2/3/4 only its Z/X/Y angle. */
s32 Draw3DSprite(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    s32 size;
    s32 raise;
    s32 base;
    s32 i;
    s32 color;
    s32 r, g, b;
    RscImage *img;
    void *texels;
    s32 depth;

    size = obj->unk_30;
    raise = obj->unk_40;
    base = i = func_80011070(4);
    if (base == -1) {
        DebugPrintf("Draw3DSprite() no more vtxs. Used:(%d)\n", D_800C81C8 - D_800CC1E8);
        return FALSE;
    }
    color = obj->unk_38;
    g = (color >> 8) & 0xFF;
    b = (color >> 16) & 0xFF;
    r = color & 0xFF;
    if (!Obj_InViewRange(obj, 100000) || obj->pos[2] < -obj->unk_30) {
        return FALSE;
    }
    Obj_SetDrawState(obj);
    img = rsc_get_data(obj->unk_1C);
    texels = img;
    if (obj->unk_34 == 0) {
        texels = img->texels;
    }
    depth = 16;
    if (obj->unk_34 == 0 && img->depth == 32) {
        depth = 32;
    }
    LoadSpriteTex32(depth, texels, NULL);
    switch (obj->unk_3C) {
        case 0:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateY(rotB, rotA, obj->unk_8);
            Mtx3i_RotateX(rotA, rotB, obj->unk_4);
            Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
            func_8001751C(obj, rotB, 1);
            break;
        case 1:
            func_80017128();
            break;
        case 2:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateZ(rotB, rotA, obj->unk_C);
            func_8001751C(obj, rotB, 0);
            break;
        case 3:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateX(rotB, rotA, obj->unk_4);
            func_8001751C(obj, rotB, 0);
            break;
        case 4:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateY(rotB, rotA, obj->unk_8);
            func_8001751C(obj, rotB, 0);
            break;
    }
    D_800C81D0[i].v.ob[0] = size;
    D_800C81D0[i].v.ob[1] = size + size * raise;
    D_800C81D0[i].v.ob[2] = 0;
    D_800C81D0[i].v.cn[0] = r;
    D_800C81D0[i].v.cn[1] = g;
    D_800C81D0[i].v.cn[2] = b;
    D_800C81D0[i].v.cn[3] = obj->unk_18;
    D_800C81D0[i].v.tc[0] = 0;
    D_800C81D0[i].v.tc[1] = 0;
    i++;
    D_800C81D0[i].v.ob[0] = size;
    D_800C81D0[i].v.ob[1] = -size + size * raise;
    D_800C81D0[i].v.ob[2] = 0;
    D_800C81D0[i].v.cn[0] = r;
    D_800C81D0[i].v.cn[1] = g;
    D_800C81D0[i].v.cn[2] = b;
    D_800C81D0[i].v.cn[3] = obj->unk_18;
    D_800C81D0[i].v.tc[0] = 0x7C0;
    D_800C81D0[i].v.tc[1] = 0;
    i++;
    D_800C81D0[i].v.ob[0] = -size;
    D_800C81D0[i].v.ob[1] = -size + size * raise;
    D_800C81D0[i].v.ob[2] = 0;
    D_800C81D0[i].v.cn[0] = r;
    D_800C81D0[i].v.cn[1] = g;
    D_800C81D0[i].v.cn[2] = b;
    D_800C81D0[i].v.cn[3] = obj->unk_18;
    D_800C81D0[i].v.tc[0] = 0x7C0;
    D_800C81D0[i].v.tc[1] = 0x7C0;
    i++;
    D_800C81D0[i].v.ob[0] = -size;
    D_800C81D0[i].v.ob[1] = size + size * raise;
    D_800C81D0[i].v.ob[2] = 0;
    D_800C81D0[i].v.cn[0] = r;
    D_800C81D0[i].v.cn[1] = g;
    D_800C81D0[i].v.cn[2] = b;
    D_800C81D0[i].v.cn[3] = obj->unk_18;
    D_800C81D0[i].v.tc[0] = 0;
    D_800C81D0[i].v.tc[1] = 0x7C0;
    i++;
    gSPVertex(gDisplayListHead++, &D_800C81D0[i - 4], 4, 0);
    gSP1Quadrangle(gDisplayListHead++, 0, 1, 2, 3, 0);
    func_800110C4(i - base);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/tu_13540", Draw3DSprite);
#endif

#ifdef NON_MATCHING
/* Register allocation of the vertex pointers differs. */
/* Draws a flat disc of unk_38 segments (radius 50, scaled by obj->scale, turned by unk_C) with
 * center color unk_2C/unk_30/unk_34 and alpha unk_18 fading to black at the rim, at the
 * object's position or at model matrix *unk_AC of the object unk_5C. Vertices go to the
 * double-buffered array unk_78; within unk_58 of the camera. */
void func_80016044(Object *obj) {
    f32 d[3];
    f32 view[3];
    f32 pos[3];
    f32 rotA[3][3];
    f32 rotB[3][3];
    Object *parent;
    Vtx *vtx;
    Vtx *v;
    s32 n;
    s32 count;
    s32 step;
    s32 angle;
    s32 sn;
    s32 cs;
    s32 i;

    if (obj->unk_18 <= 0) {
        return;
    }
    n = obj->unk_38;
    count = n + 1;
    vtx = (Vtx *)obj->unk_78 + count * (D_800BDE08 & 1);
    parent = (Object *)obj->unk_5C;
    if (parent != NULL) {
        if (obj->unk_AC != NULL) {
            if (*(s32 *)obj->unk_AC == -1) {
                return;
            }
            Obj_GetMtxWorldPos(parent, pos, NULL, *(s32 *)obj->unk_AC);
        } else {
            pos[0] = parent->unk_FC[0];
            pos[1] = parent->unk_FC[1];
            pos[2] = parent->unk_FC[2];
        }
        d[0] = pos[0] - gCamera->unk_FC[0];
        d[1] = pos[1] - gCamera->unk_FC[1];
        d[2] = pos[2] - gCamera->unk_FC[2];
    } else {
        d[0] = obj->unk_FC[0] - gCamera->unk_FC[0];
        d[1] = obj->unk_FC[1] - gCamera->unk_FC[1];
        d[2] = obj->unk_FC[2] - gCamera->unk_FC[2];
    }
    Mtx3_MulVec(view, D_800BDA68, d);
    if (fabsf(view[0]) > obj->unk_58) {
        return;
    }
    if (fabsf(view[1]) > obj->unk_58) {
        return;
    }
    if (fabsf(view[2]) > obj->unk_58) {
        return;
    }
    Obj_SetDrawState(obj);
    Mtx3_Identity(rotA);
    Mtx3_RotateZ(rotB, rotA, (u16)obj->unk_C * 3.1415927f / 32768.0f);
    func_8001727C(view, rotB, 0, obj->scale);
    step = 0xFFFF / n;
    angle = step & 0xFFFF;
    sn = func_8001C724(50, angle);
    cs = func_8001C6E4(50, angle);
    vtx[0].v.ob[0] = 0;
    vtx[0].v.ob[1] = 0;
    vtx[0].v.ob[2] = 0;
    vtx[0].v.cn[0] = obj->unk_2C;
    vtx[0].v.cn[1] = obj->unk_30;
    vtx[0].v.cn[2] = obj->unk_34;
    vtx[0].v.cn[3] = obj->unk_18;
    vtx[1].v.ob[0] = 0;
    vtx[1].v.ob[1] = 50;
    vtx[1].v.ob[2] = 0;
    vtx[1].v.cn[0] = 0;
    vtx[1].v.cn[1] = 0;
    vtx[1].v.cn[2] = 0;
    vtx[1].v.cn[3] = 0;
    vtx[2].v.ob[0] = sn;
    vtx[2].v.ob[1] = cs;
    vtx[2].v.ob[2] = 0;
    vtx[2].v.cn[0] = 0;
    vtx[2].v.cn[1] = 0;
    vtx[2].v.cn[2] = 0;
    vtx[2].v.cn[3] = 0;
    angle = 0;
    v = &vtx[3];
    for (; n >= 3; n--) {
        angle = (angle + step) & 0xFFFF;
        sn = func_8001C724(50, angle);
        cs = func_8001C6E4(50, angle);
        v->v.ob[0] = sn;
        v->v.ob[1] = cs;
        v->v.ob[2] = 0;
        v->v.cn[0] = 0;
        v->v.cn[1] = 0;
        v->v.cn[2] = 0;
        v->v.cn[3] = 0;
        v++;
    }
    gSPVertex(gDisplayListHead++, vtx, count, 0);
    n = obj->unk_38;
    for (i = 0; i < n - 1; i++) {
        gSP1Triangle(gDisplayListHead++, 0, i + 1, i + 2, 0);
        gSP1Triangle(gDisplayListHead++, i + 2, i + 1, 0, 0);
    }
    gSP1Triangle(gDisplayListHead++, 0, n, 1, 0);
    gSP1Triangle(gDisplayListHead++, 1, n, 0, 0);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
}
#else
INCLUDE_ASM("src/game/tu_13540", func_80016044);
#endif

#ifdef NON_MATCHING
/* Register allocation and vertex store scheduling differ. */
/* Draws a camera-facing disc of n segments (radius 50 * scale, turned by `angle`) at world
 * position `pos`, with center color `color` fading to black at the rim; skipped beyond 12000 of
 * the camera. */
void DrawGourBall(f32 *pos, u8 *color, s32 n, s32 angle, f32 scale) {
    f32 d[3];
    f32 view[3];
    f32 scl[3];
    f32 rotA[3][3];
    f32 rotB[3][3];
    s32 count;
    s32 base;
    s32 step;
    s32 a;
    s32 sn;
    s32 cs;
    s32 i;
    s32 k;

    k = n;
    count = k + 1;
    base = func_80011070(count);
    if (base == -1) {
        DebugPrintf("DrawGourBall() no more vtxs. Used:(%d)\n", D_800C81C8 - D_800CC1E8);
        return;
    }
    d[0] = pos[0] - gCamera->unk_FC[0];
    d[1] = pos[1] - gCamera->unk_FC[1];
    d[2] = pos[2] - gCamera->unk_FC[2];
    Mtx3_MulVec(view, D_800BDA68, d);
    if (fabsf(view[0]) > 12000.0f) {
        return;
    }
    if (fabsf(view[1]) > 12000.0f) {
        return;
    }
    if (fabsf(view[2]) > 12000.0f) {
        return;
    }
    TexState_Set(-1);
    TexState_Set(0x57);
    RenderState_Set(RenderState_Pack(0, 1, 1, 1, 0, 0, 2, 0));
    Mtx3_Identity(rotA);
    Mtx3_RotateZ(rotB, rotA, (u16)angle * 3.1415927f / 32768.0f);
    scl[0] = scale;
    scl[1] = scale;
    scl[2] = scale;
    func_8001727C(view, rotB, 0, scl);
    step = 0xFFFF / k;
    a = step & 0xFFFF;
    sn = func_8001C724(50, a);
    cs = func_8001C6E4(50, a);
    D_800C81D0[base].v.ob[0] = 0;
    D_800C81D0[base].v.ob[1] = 0;
    D_800C81D0[base].v.ob[2] = 0;
    D_800C81D0[base].v.cn[0] = color[0];
    D_800C81D0[base].v.cn[1] = color[1];
    D_800C81D0[base].v.cn[2] = color[2];
    D_800C81D0[base].v.cn[3] = color[3];
    D_800C81D0[base + 1].v.ob[0] = 0;
    D_800C81D0[base + 1].v.ob[1] = 50;
    D_800C81D0[base + 1].v.ob[2] = 0;
    D_800C81D0[base + 1].v.cn[0] = 0;
    D_800C81D0[base + 1].v.cn[1] = 0;
    D_800C81D0[base + 1].v.cn[2] = 0;
    D_800C81D0[base + 1].v.cn[3] = 0;
    D_800C81D0[base + 2].v.ob[0] = sn;
    D_800C81D0[base + 2].v.ob[1] = cs;
    D_800C81D0[base + 2].v.ob[2] = 0;
    D_800C81D0[base + 2].v.cn[0] = 0;
    D_800C81D0[base + 2].v.cn[1] = 0;
    D_800C81D0[base + 2].v.cn[2] = 0;
    D_800C81D0[base + 2].v.cn[3] = 0;
    a = 0;
    i = base + 3;
    for (; k >= 3; k--) {
        a = (a + step) & 0xFFFF;
        sn = func_8001C724(50, a);
        cs = func_8001C6E4(50, a);
        D_800C81D0[i].v.ob[0] = sn;
        D_800C81D0[i].v.ob[1] = cs;
        D_800C81D0[i].v.ob[2] = 0;
        D_800C81D0[i].v.cn[0] = 0;
        D_800C81D0[i].v.cn[1] = 0;
        D_800C81D0[i].v.cn[2] = 0;
        D_800C81D0[i].v.cn[3] = 0;
        i++;
    }
    gSPVertex(gDisplayListHead++, &D_800C81D0[base], count, 0);
    for (i = 0; i < n - 1; i++) {
        gSP1Triangle(gDisplayListHead++, 0, i + 1, i + 2, 0);
        gSP1Triangle(gDisplayListHead++, i + 2, i + 1, 0, 0);
    }
    gSP1Triangle(gDisplayListHead++, 0, n, 1, 0);
    gSP1Triangle(gDisplayListHead++, 1, n, 0, 0);
    func_800110C4(count);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
}
#else
INCLUDE_ASM("src/game/tu_13540", DrawGourBall);
#endif
