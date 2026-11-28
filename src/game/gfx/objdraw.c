#include "common.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/core/main.h"
#include "src/game/math/matrix.h"
#include "src/game/ui/pause.h"
#include "src/game/core/memory.h"
#include "src/game/math/mtxf.h"
#include "src/game/gfx/renderstate.h"
#include "src/game/core/resource.h"
#include "src/game/gfx/ska.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/math/mathutil.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/gfx/texstate.h"
#include "src/game/gfx/spritetex.h"
#include "src/game/world/motion.h"
#include "src/game/gfx/lights.h"
#include "types/rsc.h"
#include "src/game/math/vecmath.h"

extern f32 gPlayerNodePos[3];
extern s32 sLightningActive;     /* lightning flash running */
extern s32 sTexScrollS;     /* texture scroll s of the last Obj_DrawModelScroll */
extern s32 sTexScrollT;     /* texture scroll t of the last Obj_DrawModelScroll */
extern f32 gViewRotInv[3][3]; /* inverse view rotation */
extern u8 sSavedAmbient[3];  /* saved ambient color */
extern u8 sSavedLight1Color[3];  /* saved light 1 color */
extern s32 sTintR;     /* tint r, g, b (255 = none) */
extern s32 sTintG;
extern s32 sTintB;

/* Whether the object is within `range` of the camera on every world axis and every view axis
 * (view-space position left in obj->viewPos). */
s32 Obj_InViewRange(Object *obj, s32 range) {
    f32 d[3];

    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    if (fabsf(d[0]) > range) {
        return FALSE;
    }
    if (fabsf(d[1]) > range) {
        return FALSE;
    }
    if (fabsf(d[2]) > range) {
        return FALSE;
    }
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (fabsf(obj->viewPos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > range) {
        return FALSE;
    }
    return TRUE;
}

/* Sets the default texture state and the object's render state. */
void Obj_SetDrawState(Object *obj) {
    TexState_Set(-1);
    TexState_Set(0x57);
    RenderState_Set(obj->renderState);
}

/* Draws the object's display list (fixed-point rotation), translucent when alpha < 255;
 * type 0x46 objects are also queued in gShadowObjects. FALSE when beyond 16000 of the camera. */
s32 Obj_DrawModel(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];

    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (fabsf(obj->viewPos[0]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > 16000.0f) {
        return FALSE;
    }
    if (obj->type == 0x46) {
        gShadowObjects[gShadowCount] = obj;
        if (++gShadowCount > 50) {
            fatal_error("Too many shadows. Max %d\n", 50);
        }
    }
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->rotY);
    Mtx3i_RotateX(rotA, rotB, obj->rotX);
    Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
    RotMat_LoadObj(obj, rotB, 1);
    Obj_SetDrawState(obj);
    if (obj->alpha < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0,
                          TEXEL0, 0, PRIMITIVE, 0);
    }
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
    return TRUE;
}

/* Places the object at the position of model matrix attachMtx[0] of gPlayer. */
void Obj_FollowPlayerNode(Object *obj) {
    Obj_GetMtxWorldPos(gPlayer, gPlayerNodePos, NULL, *obj->attachMtx);
    obj->worldPos[0] = gPlayerNodePos[0];
    obj->worldPos[1] = gPlayerNodePos[1];
    obj->worldPos[2] = gPlayerNodePos[2];
    obj->vars.spell.ready = 1;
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
        guMtxL2F(mf, &gRotMats[mtxIndex][gDisplayListIndex]);
    }
    mtxf_get_translation(mf, t);
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->rotY * 3.1415927f / 32768.0f);
    x = t[0];
    z = t[2];
    pos[0] = x * rotB[0][0] + z * rotB[0][2] + obj->worldPos[0];
    pos[1] = t[1] + obj->worldPos[1];
    pos[2] = x * rotB[2][0] + z * rotB[2][2] + obj->worldPos[2];
    return TRUE;
}

/* Draws the object's display list (float rotation), translucent when alpha < 255. FALSE when
 * beyond 16000 of the camera. */
s32 Obj_DrawModelF(Object *obj) {
    f32 d[3];
    f32 rotA[3][3];
    f32 rotB[3][3];

    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (fabsf(obj->viewPos[0]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > 16000.0f) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > 16000.0f) {
        return FALSE;
    }
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->rotY * 3.1415927f / 32768.0f);
    Mtx3_RotateX(rotA, rotB, obj->rotX * 3.1415927f / 32768.0f);
    Mtx3_RotateZ(rotB, rotA, obj->rotZ * 3.1415927f / 32768.0f);
    RotMat_LoadObjF(obj, rotB, 1);
    Obj_SetDrawState(obj);
    if (obj->alpha < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, TEXEL0,
                          TEXEL0, 0, PRIMITIVE, 0);
    }
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
    return TRUE;
}

/* Draws the object's display list with an animated RGBA16/32 image texture (AnimTexVars): image
 * frame of imageList (frameCount images, frameTicks ticks each), scrolled by (scrollS, scrollT)
 * per image and tinted with tintR..tintB and alpha. */
s32 Obj_DrawModelAnimTex(Object *obj) {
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

    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, obj->rotY * 3.1415927f / 32768.0f);
    Mtx3_RotateX(rotA, rotB, obj->rotX * 3.1415927f / 32768.0f);
    Mtx3_RotateZ(rotB, rotA, obj->rotZ * 3.1415927f / 32768.0f);
    RotMat_LoadObjF(obj, rotB, 1);
    Obj_SetDrawState(obj);
    img = rsc_get_data(obj->vars.animTex.imageList[obj->vars.animTex.frame]);
    width = img->width;
    height = img->height;
    depth = img->depth;
    s = obj->vars.animTex.texS;
    t = obj->vars.animTex.texT;
    if (gPauseScreen == 0 && Obj_TickTimer(obj)) {
        obj->timer = obj->vars.animTex.frameTicks;
        obj->vars.animTex.texS += obj->vars.animTex.scrollS;
        obj->vars.animTex.texT += obj->vars.animTex.scrollT;
        if (++obj->vars.animTex.frame >= obj->vars.animTex.frameCount) {
            obj->vars.animTex.frame = 0;
        }
    }
    texels = img->texels;
    if (obj->vars.animTex.scrollS == 0 && obj->vars.animTex.scrollT == 0) {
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
    if (obj->alpha < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(obj->vars.animTex.tintR, obj->vars.animTex.tintG, obj->vars.animTex.tintB, obj->alpha);
        gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    }
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
    return TRUE;
}

#ifdef NON_MATCHING
/* Register allocation and scheduling differ. */
/* Draws a ribbon trail behind two points (ends, offsets in model matrix *mtxIndex) as a strip
 * of double-sided quads, in vertex color `color` fading out along the trail (TrailVars). Ring
 * buffer of pointCount positions at points, written at sampleCount. command: -50 clears the trail
 * and draws nothing, 0xFFFF clears it and restarts (-40), -60 stops sampling and fades it
 * (fading). */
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

    if (DynVtx_Begin(obj->vars.trail.pointCount) == -1) {
        DebugPrintf("DrawTrailEffect() no more vtxs. Used:(%d)\n", gDynVtxTop - gDynVtxFrameBase);
        return FALSE;
    }
    if (obj->vars.trail.command == -50) {
        if (obj->vars.trail.sampleCount != 0) {
            n = obj->vars.trail.pointCount;
            obj->vars.trail.sampleCount = 0;
            obj->vars.trail.fading = 0;
            obj->vars.trail.color = (obj->vars.trail.color & ~0xFF) | (u8)obj->vars.trail.baseAlpha;
            memset((char *)obj->vars.trail.points, 0, n * sizeof(f32[3]));
            return FALSE;
        }
        return FALSE;
    } else if (obj->vars.trail.command == 0xFFFF) {
        n = obj->vars.trail.pointCount;
        obj->vars.trail.command = -40;
        obj->vars.trail.sampleCount = 0;
        obj->vars.trail.fading = 0;
        obj->vars.trail.color = (obj->vars.trail.color & ~0xFF) | (u8)obj->vars.trail.baseAlpha;
        memset((char *)obj->vars.trail.points, 0, n * sizeof(f32[3]));
    } else if (obj->vars.trail.command == -60) {
        obj->vars.trail.fading = 1;
    }
    n = obj->vars.trail.pointCount;
    mtx = &gRotMats[*obj->vars.trail.mtxIndex][gDisplayListIndex];
    ends = obj->vars.trail.ends;
    points = obj->vars.trail.points;
    RotMat_LoadIdentity();
    if (obj->vars.trail.fading == 0) {
        count = 2;
        if (obj->vars.trail.sampleCount == 0) {
            count = n;
        }
        for (i = 0; i < count; i++) {
            j = obj->vars.trail.sampleCount % n;
            guMtxXFML(mtx, ends[i % 2][0], ends[i % 2][1], ends[i % 2][2], &v[0], &v[1], &v[2]);
            points[j][0] = (s32)v[0];
            points[j][1] = (s32)v[1];
            points[j][2] = (s32)v[2];
            obj->vars.trail.sampleCount++;
        }
    }
    state = RenderState_Pack(0, 1, 1, 1, 0, 0, 1, 0);
    TexState_Set(0x57);
    RenderState_Set(state);
    gDPSetRenderMode(gDisplayListHead++, G_RM_ZB_XLU_SURF, G_RM_ZB_XLU_SURF2);
    color = obj->vars.trail.color;
    r = color >> 24;
    g = color >> 16;
    b = color >> 8;
    a = color;
    if (obj->vars.trail.fading != 0) {
        a >>= 1;
        obj->vars.trail.color = (color & ~0xFF) | a;
    }
    step = (a / n) * 2;
    a = step;
    base = DynVtx_Begin(n);
    j = obj->vars.trail.sampleCount % n;
    for (i = base; i < base + n; i++) {
        gDynVtx[i].v.ob[0] = points[j][0];
        gDynVtx[i].v.ob[1] = points[j][1];
        gDynVtx[i].v.cn[1] = g;
        gDynVtx[i].v.cn[2] = b;
        gDynVtx[i].v.cn[3] = a;
        gDynVtx[i].v.ob[2] = points[j][2];
        gDynVtx[i].v.cn[0] = r;
        if (((i - base) & 1) == 0 && i != base) {
            a += step;
        }
        j = (j + 1) % n;
    }
    gSPVertex(gDisplayListHead++, &gDynVtx[base], n, 0);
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
    DynVtx_Commit(n);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", DrawTrailEffect);
#endif

/* Draws the object's display list (float rotation) when within cullRange (1..32000, else 32000)
 * of the camera (PropVars): translucent when alpha < 255 or with vars alpha when unk_C8 is -1,
 * else shaded by unk_28 (fading by flashStep per frame; -1 = fixed cyan). Type 0x1E objects are also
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

    range = obj->vars.prop.cullRange;
    alpha = obj->vars.prop.alpha;
    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->viewPos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > range) {
        return FALSE;
    }
    Obj_SetDrawState(obj);
    if (obj->alpha < 255) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, obj->alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    } else if (alpha > 0 && obj->unk_C8 == -1) {
        gDPSetRenderMode(gDisplayListHead++, G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2);
        SetPrimColor(255, 255, 255, alpha);
        gDPSetCombineLERP(gDisplayListHead++, 0, 0, 0, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    } else if (obj->unk_28 != 0) {
        if (obj->vars.prop.flashStep == -1) {
            SetPrimColor(0, 170, 170, obj->unk_28);
        } else {
            obj->unk_28 -= obj->vars.prop.flashStep;
            if (obj->unk_28 <= 0) {
                obj->unk_28 = 0;
            }
            SetPrimColor(obj->unk_28, obj->unk_28, obj->unk_28, 255);
        }
        gDPSetCombineLERP(gDisplayListHead++, TEXEL0, 0, SHADE, PRIMITIVE, 0, 0, 0, TEXEL0, 0, 0, 0, COMBINED,
                          0, 0, 0, COMBINED);
    }
    if (obj->type == 0x1E) {
        gShadowObjects[gShadowCount] = obj;
        if (++gShadowCount > 50) {
            fatal_error("Too many shadows. Max %d\n", 50);
        }
    }
    ry = obj->rotY;
    ry *= 3.1415927f / 32768.0;
    rx = obj->rotX;
    rx *= 3.1415927f / 32768.0;
    rz = obj->rotZ;
    rz *= 3.1415927f / 32768.0;
    Mtx3_Identity(rotA);
    Mtx3_RotateY(rotB, rotA, ry);
    Mtx3_RotateX(rotA, rotB, rx);
    Mtx3_RotateZ(rotB, rotA, rz);
    RotMat_LoadObjF(obj, rotB, 1);
    gSPDisplayList(gDisplayListHead++, obj->dl);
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
    c = 255 - (MulCos(127, gTimeTicks * 400) + 128) / 2;
    SetPrimColor(c, c, c, obj->alpha);
    gDPSetCombineLERP(gDisplayListHead++, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, TEXEL0,
                      0, PRIMITIVE, 0, TEXEL0, 0);
    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->rotY);
    Mtx3i_RotateX(rotA, rotB, obj->rotX);
    Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
    RotMat_LoadObj(obj, rotB, 1);
    gSPDisplayList(gDisplayListHead++, obj->dl);
    TexState_Set(-1);
    return TRUE;
}

/* Saves the scene's ambient and light 1 colors and clears unk_90. */
void SceneLights_Save(Object *obj) {
    sTintR = 255;
    sTintG = 255;
    sTintB = 255;
    sSavedAmbient[0] = gSceneLights[0];
    sSavedAmbient[1] = gSceneLights[1];
    sSavedAmbient[2] = gSceneLights[2];
    sSavedLight1Color[0] = gSceneLights[6];
    sSavedLight1Color[1] = gSceneLights[7];
    sSavedLight1Color[2] = gSceneLights[8];
    obj->vars.raw.unk_90 = 0;
}

#ifdef NON_MATCHING
/* The lights-restored test keeps its result in $a0 instead of $v0. */
/* Draws the object centred on the camera horizontally, opaque, spun about Y by unk_8C plus a
 * random amount each frame, and runs a scene lighting effect, mode unk_90:
 * 0 brings the lights back up to the colors saved by SceneLights_Save, 1 dims them, 2 flickers
 * the ambient and light 1 colors, 3 strikes lightning. The resulting tint is passed to the
 * object unk_98 (unk_94 set, color in unk_64..unk_6C), which draws with it in the default mode. */
s32 Sky_Draw(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    s32 (*rot)[3];
    s32 flash;

    Obj_SetDrawState(obj);
    switch (obj->vars.raw.unk_90) {
        case 0: {
            s32 restored;

            sLightningActive = 0;
            restored = gSceneLights[0] >= sSavedAmbient[0] && gSceneLights[1] >= sSavedAmbient[1] &&
                       gSceneLights[2] >= sSavedAmbient[2] && gSceneLights[6] >= sSavedLight1Color[0] &&
                       gSceneLights[7] >= sSavedLight1Color[1] && gSceneLights[8] >= sSavedLight1Color[2] &&
                       sTintR >= 255 && sTintG >= 255 && sTintB >= 255;
            if (!restored) {
                gSceneLights[0] += 0x20;
                gSceneLights[1] += 0x20;
                gSceneLights[2] += 0x20;
                gSceneLights[6] += 0x20;
                gSceneLights[7] += 0x20;
                gSceneLights[8] += 0x20;
                sTintR += 0x20;
                sTintG += 0x20;
                sTintB += 0x20;
                if (gSceneLights[0] > sSavedAmbient[0]) {
                    gSceneLights[0] = sSavedAmbient[0];
                }
                if (gSceneLights[1] > sSavedAmbient[1]) {
                    gSceneLights[1] = sSavedAmbient[1];
                }
                if (gSceneLights[2] > sSavedAmbient[2]) {
                    gSceneLights[2] = sSavedAmbient[2];
                }
                if (gSceneLights[6] > sSavedLight1Color[0]) {
                    gSceneLights[6] = sSavedLight1Color[0];
                }
                if (gSceneLights[7] > sSavedLight1Color[1]) {
                    gSceneLights[7] = sSavedLight1Color[1];
                }
                if (gSceneLights[8] > sSavedLight1Color[2]) {
                    gSceneLights[8] = sSavedLight1Color[2];
                }
                if (sTintR > 255) {
                    sTintR = 255;
                }
                if (sTintG > 255) {
                    sTintG = 255;
                }
                if (sTintB > 255) {
                    sTintB = 255;
                }
                Lights_Set(gSceneLights);
                SetPrimColor(sTintR, sTintG, sTintB, 255);
                gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
                if (obj->vars.raw.unk_98 != 0) {
                    ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_94 = 1;
                    ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_64 = sTintR;
                    ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_68 = sTintG;
                    ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_6C = sTintB;
                }
            } else if (obj->vars.raw.unk_98 != 0) {
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_94 = 0;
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
            sTintR -= 0x10;
            sTintG -= 0x10;
            sTintB -= 0x10;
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
            if (sTintR < 0x30) {
                sTintR = 0x30;
            }
            if (sTintG < 0x30) {
                sTintG = 0x30;
            }
            if (sTintB < 0x30) {
                sTintB = 0x30;
            }
            Lights_Set(gSceneLights);
            SetPrimColor(sTintR, sTintG, sTintB, 255);
            gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            if (obj->vars.raw.unk_98 != 0) {
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_94 = 1;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_64 = sTintR;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_68 = sTintG;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_6C = sTintB;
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
            if (obj->vars.raw.unk_98 != 0) {
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_94 = 1;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_64 = gSceneLights[0];
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_68 = gSceneLights[1];
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_6C = gSceneLights[2];
            }
            break;
        case 3:
            gSceneLights[0] -= 0x10;
            gSceneLights[1] -= 0x10;
            gSceneLights[2] -= 0x10;
            gSceneLights[6] -= 0x10;
            gSceneLights[7] -= 0x10;
            gSceneLights[8] -= 0x10;
            sTintR -= 0x10;
            sTintG -= 0x10;
            sTintB -= 0x10;
            if (guRandom() & 3) {
                flash = 0x30;
            } else {
                flash = guRandom() % 94 + 160;
            }
            if (gSceneLights[0] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[0] = flash;
            }
            if (gSceneLights[1] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[1] = flash;
            }
            if (gSceneLights[2] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[2] = flash;
            }
            if (gSceneLights[6] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[6] = flash;
            }
            if (gSceneLights[7] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[7] = flash;
            }
            if (gSceneLights[8] < 0x30 || sLightningActive != 0) {
                sLightningActive = 1;
                gSceneLights[8] = flash;
            }
            if (sTintR < 0x30) {
                sTintR = 0x30;
            }
            if (sTintG < 0x30) {
                sTintG = 0x30;
            }
            if (sTintB < 0x30) {
                sTintB = 0x30;
            }
            Lights_Set(gSceneLights);
            SetPrimColor(sTintR, sTintG, sTintB, 255);
            gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            if (obj->vars.raw.unk_98 != 0) {
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_94 = 1;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_64 = sTintR;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_68 = sTintG;
                ((Object *)obj->vars.raw.unk_98)->vars.raw.unk_6C = sTintB;
            }
            break;
        default:
            if (obj->vars.raw.unk_98 == 0 && obj->vars.raw.unk_94 != 0) {
                SetPrimColor(obj->vars.raw.unk_64, obj->vars.raw.unk_68, obj->vars.raw.unk_6C, 255);
                gDPSetCombineMode(gDisplayListHead++, G_CC_MODULATEIDECALA_PRIM, G_CC_MODULATEIDECALA_PRIM);
            }
            break;
    }
    obj->viewPos[0] = 0.0f;
    obj->viewPos[2] = 0.0f;
    Mtx3i_Identity(rotA);
    if (obj->vars.raw.unk_8C != 0) {
        if (gPauseScreen == 0) {
            obj->rotY = (obj->rotY + obj->vars.raw.unk_8C + RandRange(0, obj->vars.raw.unk_8C)) & 0xFFFF;
        }
        Mtx3i_Identity(rotA);
        Mtx3i_RotateY(rotB, rotA, obj->rotY);
        rot = rotB;
    } else {
        Mtx3i_Identity(rotA);
        rot = rotA;
    }
    RotMat_LoadObj(obj, rot, 1);
    gDPSetRenderMode(gDisplayListHead++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gSPDisplayList(gDisplayListHead++, obj->dl);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", Sky_Draw);
#endif

/* Builds the view rotation from the camera object's angles: gViewRoti (fixed point) and
 * gViewRot (float) rotate the world into view space, gViewRotInv back again. */
void Camera_SetViewRotation(Object *cam) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 mA[3][3];
    f32 mB[3][3];
    f32 unused[3][3];
    f32 yaw;
    f32 pitch;
    f32 roll;

    cam->rotY = (u16)cam->rotY;
    cam->rotX = (u16)cam->rotX;
    Mtx3i_Identity(rotA);
    Mtx3i_RotateZ(rotB, rotA, cam->rotZ);
    Mtx3i_RotateX(rotA, rotB, cam->rotX);
    Mtx3i_RotateY(gViewRoti, rotA, -cam->rotY);
    yaw = cam->rotY;
    yaw *= 3.1415927f / 32768.0;
    pitch = cam->rotX;
    pitch *= 3.1415927f / 32768.0;
    roll = cam->rotZ;
    roll *= 3.1415927f / 32768.0;
    Mtx3_Identity(mA);
    Mtx3_RotateZ(mB, mA, roll);
    Mtx3_RotateX(mA, mB, pitch);
    Mtx3_RotateY(gViewRot, mA, -yaw);
    Mtx3_Identity(mA);
    Mtx3_RotateY(mB, mA, yaw);
    Mtx3_RotateX(mA, mB, -pitch);
    Mtx3_RotateZ(gViewRotInv, mA, -roll);
    /* Passes the camera position, which Gfx_SetupView ignores. */
    ((void (*)(s32, s32, s32))Gfx_SetupView)(cam->worldPos[0], cam->worldPos[1], cam->worldPos[2]);
}

#ifdef NON_MATCHING
/* The two texture scroll adds are merged into one block; the ROM keeps them apart. */
/* Draws the object's display list (fixed-point rotation) with vars alpha (PropVars, clamped to
 * 0..255) and its texture scrolled to (texS, texT); within cullRange (1..32000, else 32000) of the
 * camera. Scroll speeds scrollS/scrollT: n > 0 moves n per frame, n < 0 moves every -n frames. */
s32 Obj_DrawModelScroll(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    s32 range;
    s32 alpha;
    s32 s;
    s32 t;
    s32 mask;
    s32 speed;

    range = obj->vars.prop.cullRange;
    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->viewPos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > range) {
        return FALSE;
    }
    alpha = obj->vars.prop.alpha < 0 ? 0 : (obj->vars.prop.alpha > 255 ? 255 : obj->vars.prop.alpha);
    obj->vars.prop.alpha = alpha;
    SetPrimColor(255, 255, 255, alpha);
    Obj_SetDrawState(obj);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->rotY);
    Mtx3i_RotateX(rotA, rotB, obj->rotX);
    Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
    RotMat_LoadObj(obj, rotB, 1);
    s = obj->vars.prop.texS;
    t = obj->vars.prop.texT;
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, sTexScrollS = s, sTexScrollT = t, s + 32, t + 32);
    if (gPauseScreen == 0) {
        speed = obj->vars.prop.scrollS;
        if (speed < 0) {
            mask = ABS(speed) - 1;
            if ((gFrameCount & mask) == mask) {
                obj->vars.prop.texS += mask;
            }
        } else {
            obj->vars.prop.texS += speed;
        }
        speed = obj->vars.prop.scrollT;
        if (speed < 0) {
            mask = ABS(speed) - 1;
            if ((gFrameCount & mask) == mask) {
                obj->vars.prop.texT += mask;
            }
        } else {
            obj->vars.prop.texT += speed;
        }
    }
    gSPDisplayList(gDisplayListHead++, obj->dl);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", Obj_DrawModelScroll);
#endif

/* Draws the object's display list (fixed-point rotation) with vars alpha (PropVars, clamped to
 * 0..255) and a 32x32 render tile; within cullRange (1..32000, else 32000) of the camera. */
s32 func_80015450(Object *obj) {
    s32 rotA[3][3];
    s32 rotB[3][3];
    f32 d[3];
    s32 range;
    s32 alpha;

    range = obj->vars.prop.cullRange;
    d[0] = obj->worldPos[0] - gCamera->worldPos[0];
    d[1] = obj->worldPos[1] - gCamera->worldPos[1];
    d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(obj->viewPos, gViewRot, d);
    if (range <= 0 || range > 32000) {
        range = 32000;
    }
    if (fabsf(obj->viewPos[0]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[1]) > range) {
        return FALSE;
    }
    if (fabsf(obj->viewPos[2]) > range) {
        return FALSE;
    }
    alpha = obj->vars.prop.alpha < 0 ? 0 : (obj->vars.prop.alpha > 255 ? 255 : obj->vars.prop.alpha);
    obj->vars.prop.alpha = alpha;
    SetPrimColor(255, 255, 255, alpha);
    Obj_SetDrawState(obj);
    Mtx3i_Identity(rotA);
    Mtx3i_RotateY(rotB, rotA, obj->rotY);
    Mtx3i_RotateX(rotA, rotB, obj->rotX);
    Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
    RotMat_LoadObj(obj, rotB, 1);
    gDPSetTileSize(gDisplayListHead++, G_TX_RENDERTILE, 0, 0, 32, 32);
    gSPDisplayList(gDisplayListHead++, obj->dl);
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

    base = i = DynVtx_Begin(4);
    if (base != -1) {
        gDPSetPrimDepth(gDisplayListHead++, depth * 8, 0);
        gDPSetDepthSource(gDisplayListHead++, G_ZS_PRIM);
        TexState_Set(-1);
        TexState_Set(0x57);
        RenderState_Set(RenderState_Pack(0, 1, 1, 1, 0, 0, 1, 0));
        x0 -= 160;
        gDPSetPrimColor(gDisplayListHead++, 0, 0, c0[0], c0[1], c0[2], c0[3]);
        RotMat_LoadIdentity();
        y0 = 120 - y0;
        gDynVtx[i].v.ob[0] = x0;
        gDynVtx[i].v.ob[1] = y0;
        gDynVtx[i].v.ob[2] = 290;
        gDynVtx[i].v.cn[0] = c0[0];
        gDynVtx[i].v.cn[1] = c0[1];
        gDynVtx[i].v.cn[2] = c0[2];
        gDynVtx[i].v.cn[3] = c0[3];
        x1 -= 160;
        i++;
        gDynVtx[i].v.ob[0] = x1;
        gDynVtx[i].v.ob[1] = y0;
        gDynVtx[i].v.ob[2] = 290;
        gDynVtx[i].v.cn[0] = c1[0];
        gDynVtx[i].v.cn[1] = c1[1];
        gDynVtx[i].v.cn[2] = c1[2];
        gDynVtx[i].v.cn[3] = c1[3];
        y1 = 120 - y1;
        i++;
        gDynVtx[i].v.ob[0] = x1;
        gDynVtx[i].v.ob[1] = y1;
        gDynVtx[i].v.ob[2] = 290;
        gDynVtx[i].v.cn[0] = c2[0];
        gDynVtx[i].v.cn[1] = c2[1];
        gDynVtx[i].v.cn[2] = c2[2];
        gDynVtx[i].v.cn[3] = c2[3];
        i++;
        gDynVtx[i].v.ob[0] = x0;
        gDynVtx[i].v.ob[1] = y1;
        gDynVtx[i].v.ob[2] = 290;
        gDynVtx[i].v.cn[0] = c3[0];
        gDynVtx[i].v.cn[1] = c3[1];
        gDynVtx[i].v.cn[2] = c3[2];
        gDynVtx[i].v.cn[3] = c3[3];
        gSPVertex(gDisplayListHead++, &gDynVtx[base], 4, 0);
        gSP1Quadrangle(gDisplayListHead++, 0, 1, 2, 3, 0);
        DynVtx_Commit(4);
        gDPPipeSync(gDisplayListHead++);
        gDPSetDepthSource(gDisplayListHead++, G_ZS_PIXEL);
        ret = TRUE;
    } else {
        DebugPrintf("DrawScreenGourQuad() no more vtxs. Used:(%d)\n", gDynVtxTop - gDynVtxFrameBase);
        ret = FALSE;
    }
    return ret;
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", DrawScreenGourQuad);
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
/* Draws a square sprite of half size halfSize from the object's image (raw RGBA16 texels when
 * rawTexels is set), raised by halfSize * raise, with vertex color `color` (0xBBGGRR) and
 * alpha (Sprite3DVars). rotMode picks the rotation: 0 the object's full rotation, 1 none (faces the camera),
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

    size = obj->vars.sprite3D.halfSize;
    raise = obj->vars.sprite3D.raise;
    base = i = DynVtx_Begin(4);
    if (base == -1) {
        DebugPrintf("Draw3DSprite() no more vtxs. Used:(%d)\n", gDynVtxTop - gDynVtxFrameBase);
        return FALSE;
    }
    color = obj->vars.sprite3D.color;
    g = (color >> 8) & 0xFF;
    b = (color >> 16) & 0xFF;
    r = color & 0xFF;
    if (!Obj_InViewRange(obj, 100000) || obj->viewPos[2] < -obj->vars.sprite3D.halfSize) {
        return FALSE;
    }
    Obj_SetDrawState(obj);
    img = rsc_get_data(obj->image);
    texels = img;
    if (obj->vars.sprite3D.rawTexels == 0) {
        texels = img->texels;
    }
    depth = 16;
    if (obj->vars.sprite3D.rawTexels == 0 && img->depth == 32) {
        depth = 32;
    }
    LoadSpriteTex32(depth, texels, NULL);
    switch (obj->vars.sprite3D.rotMode) {
        case 0:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateY(rotB, rotA, obj->rotY);
            Mtx3i_RotateX(rotA, rotB, obj->rotX);
            Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
            RotMat_LoadObj(obj, rotB, 1);
            break;
        case 1:
            RotMat_LoadIdentity();
            break;
        case 2:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateZ(rotB, rotA, obj->rotZ);
            RotMat_LoadObj(obj, rotB, 0);
            break;
        case 3:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateX(rotB, rotA, obj->rotX);
            RotMat_LoadObj(obj, rotB, 0);
            break;
        case 4:
            Mtx3i_Identity(rotA);
            Mtx3i_RotateY(rotB, rotA, obj->rotY);
            RotMat_LoadObj(obj, rotB, 0);
            break;
    }
    gDynVtx[i].v.ob[0] = size;
    gDynVtx[i].v.ob[1] = size + size * raise;
    gDynVtx[i].v.ob[2] = 0;
    gDynVtx[i].v.cn[0] = r;
    gDynVtx[i].v.cn[1] = g;
    gDynVtx[i].v.cn[2] = b;
    gDynVtx[i].v.cn[3] = obj->alpha;
    gDynVtx[i].v.tc[0] = 0;
    gDynVtx[i].v.tc[1] = 0;
    i++;
    gDynVtx[i].v.ob[0] = size;
    gDynVtx[i].v.ob[1] = -size + size * raise;
    gDynVtx[i].v.ob[2] = 0;
    gDynVtx[i].v.cn[0] = r;
    gDynVtx[i].v.cn[1] = g;
    gDynVtx[i].v.cn[2] = b;
    gDynVtx[i].v.cn[3] = obj->alpha;
    gDynVtx[i].v.tc[0] = 0x7C0;
    gDynVtx[i].v.tc[1] = 0;
    i++;
    gDynVtx[i].v.ob[0] = -size;
    gDynVtx[i].v.ob[1] = -size + size * raise;
    gDynVtx[i].v.ob[2] = 0;
    gDynVtx[i].v.cn[0] = r;
    gDynVtx[i].v.cn[1] = g;
    gDynVtx[i].v.cn[2] = b;
    gDynVtx[i].v.cn[3] = obj->alpha;
    gDynVtx[i].v.tc[0] = 0x7C0;
    gDynVtx[i].v.tc[1] = 0x7C0;
    i++;
    gDynVtx[i].v.ob[0] = -size;
    gDynVtx[i].v.ob[1] = size + size * raise;
    gDynVtx[i].v.ob[2] = 0;
    gDynVtx[i].v.cn[0] = r;
    gDynVtx[i].v.cn[1] = g;
    gDynVtx[i].v.cn[2] = b;
    gDynVtx[i].v.cn[3] = obj->alpha;
    gDynVtx[i].v.tc[0] = 0;
    gDynVtx[i].v.tc[1] = 0x7C0;
    i++;
    gSPVertex(gDisplayListHead++, &gDynVtx[i - 4], 4, 0);
    gSP1Quadrangle(gDisplayListHead++, 0, 1, 2, 3, 0);
    DynVtx_Commit(i - base);
    return TRUE;
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", Draw3DSprite);
#endif

#ifdef NON_MATCHING
/* Register allocation of the vertex pointers differs. */
/* Draws a flat disc (DiscVars) of `segments` segments (radius 50, scaled by obj->scale, turned
 * by rotZ) with center color r/g/b and alpha fading to black at the rim, at the object's position
 * or at model matrix *attachMtx of the object parent. Vertices go to the double-buffered array
 * vtxBuf; within cullRange of the camera. */
void Obj_DrawDisc(Object *obj) {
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

    if (obj->alpha <= 0) {
        return;
    }
    n = obj->vars.disc.segments;
    count = n + 1;
    vtx = obj->vars.disc.vtxBuf + count * (gFrameCount & 1);
    parent = obj->vars.disc.parent;
    if (parent != NULL) {
        if (obj->attachMtx != NULL) {
            if (*obj->attachMtx == -1) {
                return;
            }
            Obj_GetMtxWorldPos(parent, pos, NULL, *obj->attachMtx);
        } else {
            pos[0] = parent->worldPos[0];
            pos[1] = parent->worldPos[1];
            pos[2] = parent->worldPos[2];
        }
        d[0] = pos[0] - gCamera->worldPos[0];
        d[1] = pos[1] - gCamera->worldPos[1];
        d[2] = pos[2] - gCamera->worldPos[2];
    } else {
        d[0] = obj->worldPos[0] - gCamera->worldPos[0];
        d[1] = obj->worldPos[1] - gCamera->worldPos[1];
        d[2] = obj->worldPos[2] - gCamera->worldPos[2];
    }
    Mtx3_MulVec(view, gViewRot, d);
    if (fabsf(view[0]) > obj->vars.disc.cullRange) {
        return;
    }
    if (fabsf(view[1]) > obj->vars.disc.cullRange) {
        return;
    }
    if (fabsf(view[2]) > obj->vars.disc.cullRange) {
        return;
    }
    Obj_SetDrawState(obj);
    Mtx3_Identity(rotA);
    Mtx3_RotateZ(rotB, rotA, (u16)obj->rotZ * 3.1415927f / 32768.0f);
    RotMat_Load(view, rotB, 0, obj->scale);
    step = 0xFFFF / n;
    angle = step & 0xFFFF;
    sn = MulSin(50, angle);
    cs = MulCos(50, angle);
    vtx[0].v.ob[0] = 0;
    vtx[0].v.ob[1] = 0;
    vtx[0].v.ob[2] = 0;
    vtx[0].v.cn[0] = obj->vars.disc.r;
    vtx[0].v.cn[1] = obj->vars.disc.g;
    vtx[0].v.cn[2] = obj->vars.disc.b;
    vtx[0].v.cn[3] = obj->alpha;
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
        sn = MulSin(50, angle);
        cs = MulCos(50, angle);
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
    n = obj->vars.disc.segments;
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
INCLUDE_ASM("src/game/gfx/objdraw", Obj_DrawDisc);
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
    base = DynVtx_Begin(count);
    if (base == -1) {
        DebugPrintf("DrawGourBall() no more vtxs. Used:(%d)\n", gDynVtxTop - gDynVtxFrameBase);
        return;
    }
    d[0] = pos[0] - gCamera->worldPos[0];
    d[1] = pos[1] - gCamera->worldPos[1];
    d[2] = pos[2] - gCamera->worldPos[2];
    Mtx3_MulVec(view, gViewRot, d);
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
    RotMat_Load(view, rotB, 0, scl);
    step = 0xFFFF / k;
    a = step & 0xFFFF;
    sn = MulSin(50, a);
    cs = MulCos(50, a);
    gDynVtx[base].v.ob[0] = 0;
    gDynVtx[base].v.ob[1] = 0;
    gDynVtx[base].v.ob[2] = 0;
    gDynVtx[base].v.cn[0] = color[0];
    gDynVtx[base].v.cn[1] = color[1];
    gDynVtx[base].v.cn[2] = color[2];
    gDynVtx[base].v.cn[3] = color[3];
    gDynVtx[base + 1].v.ob[0] = 0;
    gDynVtx[base + 1].v.ob[1] = 50;
    gDynVtx[base + 1].v.ob[2] = 0;
    gDynVtx[base + 1].v.cn[0] = 0;
    gDynVtx[base + 1].v.cn[1] = 0;
    gDynVtx[base + 1].v.cn[2] = 0;
    gDynVtx[base + 1].v.cn[3] = 0;
    gDynVtx[base + 2].v.ob[0] = sn;
    gDynVtx[base + 2].v.ob[1] = cs;
    gDynVtx[base + 2].v.ob[2] = 0;
    gDynVtx[base + 2].v.cn[0] = 0;
    gDynVtx[base + 2].v.cn[1] = 0;
    gDynVtx[base + 2].v.cn[2] = 0;
    gDynVtx[base + 2].v.cn[3] = 0;
    a = 0;
    i = base + 3;
    for (; k >= 3; k--) {
        a = (a + step) & 0xFFFF;
        sn = MulSin(50, a);
        cs = MulCos(50, a);
        gDynVtx[i].v.ob[0] = sn;
        gDynVtx[i].v.ob[1] = cs;
        gDynVtx[i].v.ob[2] = 0;
        gDynVtx[i].v.cn[0] = 0;
        gDynVtx[i].v.cn[1] = 0;
        gDynVtx[i].v.cn[2] = 0;
        gDynVtx[i].v.cn[3] = 0;
        i++;
    }
    gSPVertex(gDisplayListHead++, &gDynVtx[base], count, 0);
    for (i = 0; i < n - 1; i++) {
        gSP1Triangle(gDisplayListHead++, 0, i + 1, i + 2, 0);
        gSP1Triangle(gDisplayListHead++, i + 2, i + 1, 0, 0);
    }
    gSP1Triangle(gDisplayListHead++, 0, n, 1, 0);
    gSP1Triangle(gDisplayListHead++, 1, n, 0, 0);
    DynVtx_Commit(count);
    gDPPipeSync(gDisplayListHead++);
    TexState_Set(-1);
}
#else
INCLUDE_ASM("src/game/gfx/objdraw", DrawGourBall);
#endif
