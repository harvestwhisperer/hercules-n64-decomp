#include "common.h"
#include "stdarg.h"
#include "PR/os_internal.h"
#include "PRinternal/piint.h" /* osPiRawReadIo */
#include "ultra64.h"
#include "types/sched.h"
#include "types/gfx.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static OSThread sIdleThread; /* idle thread */
static u64 sIdleStack[0x1000 / 8]; /* idle thread stack */
static OSThread sMainThread; /* main thread */
static u64 sMainStack[0x2000 / 8]; /* main thread stack */
static OSMesg sPiMesgBuf[8]; /* PI manager command messages */
static OSMesgQueue sPiMesgQueue; /* PI manager command queue */
static s32 D_800EED98[2];
static OSThread sPreNmiThread; /* pre-NMI thread */
static u64 sPreNmiStack[0x400 / 8]; /* pre-NMI thread stack */
static OSMesgQueue sPreNmiQueue; /* pre-NMI event queue */
static OSMesg sPreNmiMesgBuf[1];
static s32 D_800EF36C;
static s32 D_800EF370[1030];
static u8 *sDisplayListLimit; /* display list limit */
Sched gSched; /* game scheduler */
u32 D_800F0A10;
u64 gDramStack[SP_DRAM_STACK_SIZE64]; /* RSP DRAM stack */
u32 gNtscXScale; /* NTSC LPN1 mode xScale at startup */
u32 gNtscYScale; /* NTSC LPN1 mode yScale at startup */
u32 gClearFillColor; /* fill color of the clear */
u16 gPerspNorm; /* perspective normalization */
s16 D_800F0E26;
s32 gShakeAmplitude; /* screen shake amplitude */
OSMesgQueue gDmaMesgQueue; /* PI DMA completion queue */
OSTime gLastFrameTime; /* time of the previous frame (ns) */
u64 gYieldBuffer[OS_YIELD_DATA_SIZE / 8]; /* RSP yield buffer */
s32 D_800F1A50[12];
Gfx *gDisplayListHead; /* display list write pointer */
s32 D_800F1A84;
s32 D_800F1A88[4];
ViewMatrices gViewMatrices;
s32 gDisplayListSize; /* display list size in bytes */
s32 D_800F1D7C;
s32 D_800F1D80;
Gfx *gDisplayListStart; /* display list start */
s32 D_800F1D88[2];
OSMesg gDmaMesgBuf[1];
s32 D_800F1D94;
s32 D_800F1D98[8];
u32 D_800F1DB8;
ScTask gGfxTasks[2]; /* graphics tasks, by framebuffer */
u16 *gFramebuffers[2]; /* framebuffers */
ViewMatrices *gCurViewMatrices;
s32 D_800F1E7C;
void *gSegment1Base; /* base of segment 1 */
s32 D_800F1E84;
s32 D_800F1E88[2];
s32 gFrameDoneMs; /* ms: frame finished */
s32 gPrevSendMs; /* ms: previous frame sent */
s32 gSendMs; /* ms: frame sent */
u32 gPalVStart0; /* PAL LPN1 mode registers at startup (vStart, yScale) */
u32 gPalVStart1;
u32 gPalYScale0;
u32 gPalYScale1;
s32 gFrameBuildMs; /* ms: frame build time */
s32 gFps; /* frames per second */
s32 gFrameIntervalMs; /* ms: between frames sent */
s32 gFrameWaitMs; /* ms: waiting for the previous task */
OSTime gPrevFrameTime;
u32 D_800F1EC8;
s32 D_800F1ECC;
s32 D_800F1ED0[1030];
s32 gLastShakeAmplitude; /* screen shake amplitude of the last shake */
u32 gAmbientColor; /* ambient light color */
s32 D_800F2EF0[5];

#include "src/game/core/audio.h"
#include "src/game/gfx/camera.h"
#include "src/game/ui/dialog.h"
#include "src/game/gfx/fade.h"
#include "src/game/world/level.h"
#include "src/game/core/memory.h"
#include "src/game/world/object.h"
#include "src/game/ui/pause.h"
#include "src/game/core/resource.h"
#include "src/game/core/sched.h"
#include "src/game/core/string.h"
#include "src/game/world/game.h"
#include "src/game/core/main.h"
#include "src/game/math/mathutil.h"
#include "src/game/core/rsc.h"
#include "src/game/core/cont.h"
#include "src/game/gfx/draw2d.h"
#include "src/game/core/rumble.h"
#include "src/game/world/setup.h"
#include "src/game/core/gfxtask.h"
#include "types/save.h"

/* Two 320x240 16-bit framebuffers, then the Z buffer; code and .bss must end below it. */
#define FRAMEBUFFER0 0x80200000
#define FRAMEBUFFER1 0x80225800
#define ZBUFFER      0x801DA800

/* The rooms (AREA_ROOM1..AREA_ROOM20, AREA_ROOM21..AREA_ROOM25): these fade with type 7 (others with type 2). */
#define AREA_IN_RANGES(a) (IN_RANGE(a, AREA_ROOM1, AREA_ROOM20 + 1) || IN_RANGE(a, AREA_ROOM21, AREA_ROOM25 + 1))

/* Globals of other objects (owner unknown) */
extern s32 gDialogPaused;
extern s32 gNearPlane;          /* near plane */
extern f32 gReflectAt[3];       /* reflection look-at point */
extern f32 gReflectUp[3];       /* reflection up vector */
extern s32 gSavedCameraRecenterBlocked;
extern f32 gReflectEye[3];       /* reflection eye */
extern s32 gSavedCameraAutoTurn;
extern s32 gMusicFadeStep;          /* music fade active */
extern s32 gSavedCameraSnap;
extern Object gSavedCamera;
extern s32 gSavedCameraBlockedFrames;
extern s32 D_800BDD4C;
extern f32 gSavedCameraHoldPos[3];
extern s32 gSavedCameraDist0, gSavedCameraDist1, gSavedCameraDist2, gSavedCameraDist3;
extern s32 gUseReflectLookAt;          /* use the reflection look-at */
extern s32 gSavedStickIdleFrames;
extern s32 gSfxFadeStep;          /* effects fade active */
extern s32 gAimPitch;
extern s32 gFarPlane;          /* far plane */
extern s32 gSaveSlot;          /* checkpoint to restore */
extern s32 gSavedCameraHold;
extern SaveSlot gSaveFile[];
extern u8 main_BSS_END[];

static Gfx D_800A88B0[1] = {
    gsSPEndDisplayList(),
};
/* texture for render-state texture generation */
u8 gTexGenTexture[0x200] = {
#include "assets/code/gTexGenTexture.inc.c"
};
static Gfx D_800A8AB8[82] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_PASS, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_FOG | G_LIGHTING | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_PRIMITIVE, G_CC_PRIMITIVE),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_DECALRGBA, G_CC_DECALRGBA),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPSetTextureLOD(G_TL_LOD),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK),
    gsDPSetRenderMode(G_RM_PASS, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_TRILERP, G_CC_DECALRGB2),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_MODULATEI_PRIM, G_CC_MODULATEI_PRIM),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPSetTextureLOD(G_TL_LOD),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK),
    gsDPSetRenderMode(G_RM_PASS, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_TRILERP, G_CC_MODULATEI_PRIM2),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_MODULATEI, G_CC_MODULATEI),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPSetTextureLOD(G_TL_LOD),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_PASS, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_TRILERP, G_CC_MODULATEI2),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetPrimColor(0, 0, 175, 175, 175, 18),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_HILITERGBDECALA),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPEndDisplayList(),
};
static Gfx D_800A8D48[17] = {
    gsDPPipeSync(),
    gsDPSetPrimColor(0, 0, 175, 175, 175, 18),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPClearGeometryMode(G_CULL_BOTH),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_HILITERGBDECALA),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPEndDisplayList(),
};
static Gfx D_800A8DD0[16] = {
    gsDPPipeSync(),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPClearGeometryMode(G_CULL_BOTH),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_LIGHTING | G_TEXTURE_GEN | G_SHADING_SMOOTH),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGBA, G_CC_HILITERGBA),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
};
static Gfx D_800A8E50[1] = {
    gsSPEndDisplayList(),
};
static Gfx D_800A8E58[32] = {
    gsDPPipeSync(),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_HILITERGBDECALA),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetPrimColor(0, 0, 255, 255, 255, 255),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGB, G_CC_HILITERGB),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsSPEndDisplayList(),
};
static Gfx D_800A8F58[14] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPClearGeometryMode(G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN | G_SHADING_SMOOTH),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPSetTextureFilter(G_TF_BILERP),
    gsDPSetTexturePersp(G_TP_PERSP),
    gsDPSetTextureDetail(G_TD_CLAMP),
    gsDPSetColorDither(G_CD_MAGICSQ),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPEndDisplayList(),
};
static Gfx D_800A8FC8[14] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPClearGeometryMode(G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN | G_SHADING_SMOOTH),
    gsDPSetCombineMode(G_CC_MODULATEI, G_CC_MODULATEI),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPSetTextureFilter(G_TF_BILERP),
    gsDPSetTexturePersp(G_TP_PERSP),
    gsDPSetTextureDetail(G_TD_CLAMP),
    gsDPSetColorDither(G_CD_MAGICSQ),
    gsDPSetTextureLUT(G_TT_NONE),
    gsSPEndDisplayList(),
};
static Gfx D_800A9038[9] = {
    gsDPPipeSync(),
    gsSPTexture(0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK | G_LIGHTING),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsSPEndDisplayList(),
};
static Gfx D_800A9080[8] = {
    gsDPPipeSync(),
    gsSPTexture(0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON),
    gsSPClearGeometryMode(G_FOG | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsSPEndDisplayList(),
};
static Gfx D_800A90C0[6] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetRenderMode(G_RM_AA_ZB_TEX_EDGE, G_RM_AA_ZB_TEX_EDGE2),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsSPEndDisplayList(),
};
static Gfx D_800A90F0[22] = {
    gsDPPipeSync(),
    gsSPClearGeometryMode(G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2),
    gsDPSetCombineMode(G_CC_MODULATEIA, G_CC_MODULATEIA),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsSPSetGeometryMode(G_ZBUFFER | G_CULL_BACK | G_LIGHTING | G_TEXTURE_GEN),
    gsDPSetRenderMode(G_RM_PASS, G_RM_AA_ZB_OPA_SURF2),
    gsDPSetCombineMode(G_CC_HILITERGBDECALA, G_CC_HILITERGBA2),
    gsSPTexture(0x07C0, 0x07C0, 0, G_TX_RENDERTILE, G_ON),
    gsDPLoadTextureBlock_4b(gTexGenTexture, G_IM_FMT_I, 32, 32, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, 5, 5, G_TX_NOLOD, G_TX_NOLOD),
    gsDPSetTile(G_IM_FMT_I, G_IM_SIZ_4b, 2, 0x0000, 1, 0, G_TX_NOMIRROR | G_TX_WRAP, 5, G_TX_NOLOD, G_TX_NOMIRROR | G_TX_WRAP, 5, G_TX_NOLOD),
    gsSPEndDisplayList(),
};
static Vp D_800A91A0[2] = {
    { { { 640, 480, 511 }, { 640, 480, 511 } } },
    { { { 1920, 1440, 511 }, { 640, 480, 511 } } },
};
static Lights2 D_800A91C0 = {
    { { { 5, 5, 5 }, 0, { 5, 5, 5 }, 0 } },
    {
        { { { 0xAF, 0xAF, 0xAF }, 0, { 0xAF, 0xAF, 0xAF }, 0, { 70, 0, -70 }, 0 } },
        { { { 0xFF }, 0, { 0xFF }, 0, { 50 }, 0 } },
    },
};
static Lights1 D_800A91E8 = {
    { { { 5, 5, 5 }, 0, { 5, 5, 5 }, 0 } },
    { { { { 0xAF, 0xAF, 0xAF }, 0, { 0xAF, 0xAF, 0xAF }, 0, { 70, 50, -70 }, 0 } } },
};
static Gfx sRspInitDL[8] = {
    gsSPClearGeometryMode(G_ZBUFFER | G_SHADE | G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD | G_SHADING_SMOOTH),
    gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF),
    gsSPSetGeometryMode(G_SHADE),
    gsSPSetLights2(D_800A91C0),
    gsSPEndDisplayList(),
};
/* RDP setup */
static Gfx sRdpInitDL[20] = {
    gsDPSetScissor(G_SC_NON_INTERLACE, 0, 0, 320, 240),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetTextureDetail(G_TD_CLAMP),
    gsDPSetTexturePersp(G_TP_PERSP),
    gsDPSetTextureFilter(G_TF_BILERP),
    gsDPSetTextureConvert(G_TC_FILT),
    gsDPSetCombineKey(G_CK_NONE),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsDPSetRenderMode(G_RM_OPA_SURF, G_RM_OPA_SURF2),
    gsDPNoOp(),
    gsDPSetColorDither(G_CD_NOISE),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPPipeSync(),
    gsSPEndDisplayList(),
    gsDPPipeSync(),
    gsDPSetRenderMode(G_RM_OPA_SURF, G_RM_OPA_SURF2),
    gsDPSetColorDither(G_CD_DISABLE),
    gsSPEndDisplayList(),
};
static Gfx *D_800A92E0[9] = {
    D_800A9038, D_800A8F58, D_800A90C0, D_800A9080, D_800A8FC8, D_800A90F0, D_800A8D48, D_800A8DD0,
    D_800A8E58,
};
static u32 D_800A9304[3] = { 0 };
s32 gClearFramebuffer = 1; /* clear the whole framebuffer each frame */
/* palette loaded every frame */
static u16 sFrameTlut[256] = {
#include "assets/code/sFrameTlut.inc.c"
};
static u32 D_800A9514 = 0;
static s32 sFrameMs = 1; /* milliseconds since the previous frame (at least 1) */
static u32 D_800A951C = 3;
static s32 sGfxTaskSent = 0; /* a graphics task has been sent */
static u32 D_800A9524 = 0;
s32 gDeltaTicks = 0; /* time elapsed this frame (10 ms units, at most 10) */
s32 gTimeTicks = 0; /* sum of gDeltaTicks */
static u32 D_800A9530[4] = { 0, 0, 0x3F800000 };
s32 gDisplayListIndex = 0; /* display list buffer index (0 or 1) */
static s32 sRestartRequested = 0; /* restart requested */
s32 gFramebufferIndex = 0; /* framebuffer index (0 or 1) */
static s32 sAreaChangeStep = 0; /* area change step (0..2) */
static s32 sFrameMsCapped = 33; /* sFrameMs, at most 1000 */
s32 gDeltaFrames = 2; /* frame time in 16 ms units, at least 1 */
f32 gDeltaTime = 0.33f; /* frame time in seconds, 0.01..0.2 */
static s32 sClearRed = 0; /* clear color red */
static s32 sClearBlue = 0; /* clear color blue */
static s32 sClearGreen = 0; /* clear color green */
/* [0]: the game's viewport */
static Vp sViewports[2] = {
    { { { 640, 480, 511 }, { 640, 480, 511 } } },
    { { { 640, 480, 511 }, { 640, 480, 511 } } },
};
static u32 D_800A9588[4] = { 70, 50, 0xFFFFFFBA };
/* light 1, by display list buffer */
Light gLight1[2] = {
    { { { 0xFF, 0xFF, 0xFF }, 0xFF, { 0xFF, 0xFF, 0xFF }, 0xFF, { 40, 70, -70 }, 0 } },
    { { { 0xFF, 0xFF, 0xFF }, 0xFF, { 0xFF, 0xFF, 0xFF }, 0xFF, { 40, 70, -70 }, 0 } },
};
/* light 2, by display list buffer */
Light gLight2[2] = {
    { { { 0xFF, 0xFF, 0xFF }, 0xFF, { 0xFF, 0xFF, 0xFF }, 0xFF, { 126 }, 0 } },
    { { { 0xFF, 0xFF, 0xFF }, 0xFF, { 0xFF, 0xFF, 0xFF }, 0xFF, { 126 }, 0 } },
};
static u32 D_800A95D8[69] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 1,
};
static u32 D_800A96EC[3070] = { 0 };

/* Starts the idle thread (entry point after the boot stub). */
void boot(void *arg) {
    u32 buf[16];
#if !defined(VERSION_PAL)
    u32 i;
    u32 addr;
#endif

#if defined(VERSION_PAL)
    DelayLoop();
    DelayLoop();
    DelayLoop();
    DelayLoop();
    DelayLoop();
    osInitialize();
#else
    osInitialize();
    addr = 0xFFB000;
    for (i = 0; i < 16; i++, addr += 4) {
        osPiRawReadIo(addr, &buf[i]);
    }
#endif
#if defined(VERSION_PAL)
    osCreateThread(&sIdleThread, 1, idle, NULL, sIdleStack + ARRAY_COUNT(sIdleStack), 10);
#else
    osCreateThread(&sIdleThread, 1, idle, NULL, sIdleStack + ARRAY_COUNT(sIdleStack), OS_PRIORITY_IDLE);
#endif
    osStartThread(&sIdleThread);
}

/* Idle thread: starts the PI manager, the main thread and the pre-NMI thread, then idles. */
void idle(void *arg) {
#if defined(VERSION_PAL)
    osCreateMesgQueue(&sPreNmiQueue, sPreNmiMesgBuf, ARRAY_COUNT(sPreNmiMesgBuf));
    osSetEventMesg(OS_EVENT_PRENMI, &sPreNmiQueue, (OSMesg)SC_PRE_NMI_MSG);
    osCreateThread(&sPreNmiThread, 25, prenmi_proc, NULL, sPreNmiStack + ARRAY_COUNT(sPreNmiStack), 127);
    osStartThread(&sPreNmiThread);
    DelayLoop();
    DelayLoop();
    osCreatePiManager(OS_PRIORITY_PIMGR, &sPiMesgQueue, sPiMesgBuf, ARRAY_COUNT(sPiMesgBuf));
    osCreateThread(&sMainThread, 3, mainproc, arg, sMainStack + ARRAY_COUNT(sMainStack), 14);
    osStartThread(&sMainThread);
#else
    osCreatePiManager(OS_PRIORITY_PIMGR, &sPiMesgQueue, sPiMesgBuf, ARRAY_COUNT(sPiMesgBuf));
    osCreateThread(&sMainThread, 3, mainproc, arg, sMainStack + ARRAY_COUNT(sMainStack), 14);
    osStartThread(&sMainThread);
    osCreateMesgQueue(&sPreNmiQueue, sPreNmiMesgBuf, ARRAY_COUNT(sPreNmiMesgBuf));
    osSetEventMesg(OS_EVENT_PRENMI, &sPreNmiQueue, (OSMesg)SC_PRE_NMI_MSG);
    osCreateThread(&sPreNmiThread, 25, prenmi_proc, NULL, sPreNmiStack + ARRAY_COUNT(sPreNmiStack), 125);
    osStartThread(&sPreNmiThread);
#endif
    osSetThreadPri(NULL, OS_PRIORITY_IDLE);
    while (TRUE) {
    }
}

/* Writes gPalVStart0..gPalYScale1 back into the PAL LPN1 video mode's vStart and yScale. */
void ViMode_RestorePal(void) {
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart = gPalVStart0;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart = gPalVStart1;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale = gPalYScale0;
    osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale = gPalYScale1;
}

/* Pre-NMI thread: on reset, silences audio, restores the video mode and blanks the screen. */
void prenmi_proc(void *arg) {
#if defined(VERSION_PAL)
    s32 i;
#else
    OSMesg msg;
    s32 i;
#endif

    while (TRUE) {
#if defined(VERSION_PAL)
        osRecvMesg(&sPreNmiQueue, NULL, OS_MESG_BLOCK);
        ViMode_RestorePal();
        osViSetYScale(1.0f);
        osViBlack(TRUE);
        gPreNmi = TRUE;
        for (i = 0; i < 4; i++) {
            Rumble_StopNow(i);
        }
        Audio_MuteSfxNow();
        Audio_StopSongNow();
        DelayLoop();
        __osSpSetPc(0);
#else
        osRecvMesg(&sPreNmiQueue, &msg, OS_MESG_BLOCK);
        for (i = 0; i < 4; i++) {
            Rumble_StopNow(i);
        }
        Audio_MuteSfxNow();
        Audio_MuteSfxNow();
        Audio_MuteSfxNow();
        Audio_StopSongNow();
        Audio_StopSongNow();
        Audio_StopSongNow();
        ViMode_RestorePal();
        osViSetYScale(1.0f);
        osViBlack(TRUE);
#endif
        while (TRUE) {
        }
    }
}

/* Main thread: initializes the game, then runs frames; restarts when sRestartRequested is set. */
void mainproc(void *arg) {
#if defined(VERSION_PAL)
    s32 tvType;
#endif

    SetAllocTag(16);
    gFramebuffers[0] = (u16 *)FRAMEBUFFER0;
    gFramebuffers[1] = (u16 *)FRAMEBUFFER1;
    osCreateMesgQueue(&gDmaMesgQueue, gDmaMesgBuf, ARRAY_COUNT(gDmaMesgBuf));
    gNtscXScale = osViModeTable[OS_VI_NTSC_LPN1].comRegs.xScale;
    gNtscYScale = osViModeTable[OS_VI_NTSC_LPN1].fldRegs[0].yScale;
    Viewport_Reset(FALSE);
#if defined(VERSION_PAL)
    /* The TV type is fixed to PAL; any other type blanks the screen forever. */
    tvType = OS_TV_PAL;
    if (tvType != OS_TV_PAL) {
        while (TRUE) {
            osViBlack(TRUE);
        }
    }
    if (tvType == OS_TV_PAL) {
        gPalVStart0 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart;
        gPalVStart1 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart;
        gPalYScale0 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale;
        gPalYScale1 = osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale;
        osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].vStart = 0x3B0258;
        osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].vStart = 0x3B0258;
        osViModeTable[OS_VI_PAL_LPN1].fldRegs[0].yScale = 0x380;
        osViModeTable[OS_VI_PAL_LPN1].fldRegs[1].yScale = 0x380;
        scCreate(&gSched, OS_VI_PAL_LPN1, 1);
    } else {
        while (TRUE) {
            osViBlack(TRUE);
        }
    }
#else
    if (osTvType == OS_TV_MPAL) {
        scCreate(&gSched, OS_VI_MPAL_LPN1, 1);
    } else if (osTvType == OS_TV_NTSC) {
        scCreate(&gSched, OS_VI_NTSC_LPN1, 1);
    } else {
        while (TRUE) {
            osViBlack(TRUE);
        }
    }
#endif
    osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
    osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
    Audio_Init();
    Gfx_InitClient(&gSched);
    Cont_Init();
    Rumble_Init();
    if ((u8 *)ZBUFFER < main_BSS_END) {
        fatal_error("CODE TOO BIG");
    }
    gCameraFov = 45.0f;
    Rsc_LoadIndex();
    Game_Init();
    Game_InitGlobals();
    Gfx_BeginFrame(FALSE);
    Fog_Apply();
    SetClearColor(0, 0, 0);
    while (TRUE) {
        while (!sRestartRequested) {
            Game_Update();
        }
        sRestartRequested = FALSE;
        Game_Reset();
        Game_Reinit();
    }
}

/* One game frame: camera mode button, pending commands, object updates, then the frame swap. */
void Game_Update(void) {
    s32 type;
    s32 mode;

    if (gDialogActive == 0 && gDemoPlaying == 0 && (gContPressed[CONTROLLER_1] & R_CBUTTONS) && gPauseScreen == 0 &&
        gCurrentArea != AREA_TITLELEV && gCurrentArea != AREA_TITLELEV_2) {
        type = gPlayer->vid;
        mode = gCamera->unk_28 + 1;
        if (type == MSLOT_SERENA) {
            gAimGaugePitch = 0;
            gAimPitch = -0x2000;
            if (IN_RANGE(gCamera->unk_28, 1, 5)) {
                if (mode >= 5) {
                    gCameraFov = 45.0f;
                    mode = 2;
                }
            } else {
                mode = 666;
            }
        } else {
            if (gPlayer->vars.player.groundState == -1) {
                mode = 666;
            }
            if ((type == MSLOT_HERCULES_1 || type == MSLOT_HERCULES_2) && gPlayer->vars.hercules.magicMode != 0) {
                mode = 666;
            }
            if (mode != 666 && IN_RANGE(gCamera->unk_28, 1, 4)) {
                if (mode >= 4) {
                    gCameraFov = 45.0f;
                    mode = 2;
                }
            } else {
                mode = 666;
            }
        }
        if (mode != 666) {
            gCamera->unk_28 = -1;
            Camera_SetMode(gCamera, mode, 0);
        }
    }
    gProjScale = 120.0f / tanf(gCameraFov * (f64)3.1415927f / 180.0);
    gAimTarget.obj = NULL;
    if (gDialogVars.cameraCut >= 0) {
        Camera_UseAreaCamera(gDialogVars.cameraCut);
        gDialogVars.cameraCut = -1;
    }
    if (gDialogVars.cameraRestore) {
        gDialogVars.cameraRestore = FALSE;
        Camera_Restore();
    }
    if (gDialogVars.mempakCommand) {
        Mempak_RunCommand(gDialogVars.mempakCommand);
    }
    if (gDemoPlaying) {
        Demo_Update();
    }
    if (gMusicFadeStep) {
        Audio_UpdateMusicFade();
    }
    if (gSfxFadeStep) {
        Audio_UpdateSfxFade();
    }
    if (gDialogVars.storyCommand) {
        Story_Command(gDialogVars.storyCommand);
    }
    if (gPlayerSwitchState) {
        Player_Switch(NULL, NULL, 0, gPlayerSwitchState);
    }
    if (gDialogVars.warpArea >= 0) {
        Area_ChangeStep(gDialogVars.warpArea);
    }
    ScreenShake_End();
    Cont_Read(CONTROLLER_1);
    Obj_RunUpdates();
    Obj_DrawAll();
    Frame_Advance();
    if (D_800BDD4C) {
        D_800BDD4C = 0;
    }
}

/* Runs a mempak command and stores its result in gDialogVars.mempakResult. */
void Mempak_RunCommand(s32 cmd) {
    switch (cmd) {
        case 1:
            gDialogVars.mempakResult = Mempak_CheckPak();
            break;
        case 3:
            gDialogVars.mempakResult = Mempak_SaveCheckpoint();
            break;
        case 5:
            gDialogVars.mempakResult = Mempak_CheckSave();
            break;
        case 7:
            gDialogVars.mempakResult = Mempak_CheckRumble();
            break;
        case 9:
            gDialogVars.mempakResult = Mempak_Repair();
            break;
        case 15:
            gDialogVars.mempakResult = Mempak_ClearDamaged();
            break;
        case 16:
            gDialogVars.mempakResult = Mempak_ClearFlags();
            break;
        case 20:
            gDialogVars.mempakResult = Mempak_KillPak(20);
            break;
        case 100:
            Checkpoint_Restore();
            break;
        case 101:
            Rumble_Reinit(CONTROLLER_1);
            break;
        default:
            fatal_error("bad mempak command id:%d\n", gDialogVars.mempakCommand);
            break;
    }
    gDialogVars.mempakCommand = 0;
}

/* Restores the game state from checkpoint gSaveSlot and fades in. */
void Checkpoint_Restore(void) {
    s32 slot = gSaveSlot;
    s32 i;

    gDialogVars.playerType = gSaveFile[slot].playerType;
    gPlayerHealthByType[0] = gSaveFile[slot].health[0];
    gPlayerHealthByType[1] = gSaveFile[slot].health[1];
    gPlayerHealthByType[2] = gSaveFile[slot].health[2];
    gPlayer = NULL;
    gPlayerType = gDialogVars.playerType;
    Area_Enter(gSaveFile[slot].area, 1);
    switch (gPlayer->vid) {
        case MSLOT_HERCULES_1:
        case MSLOT_HERCULES_2:
            gPlayer->health = gSaveFile[slot].health[0];
            break;
        case MSLOT_IOLAUS_1:
        case MSLOT_IOLAUS_2:
            gPlayer->health = gSaveFile[slot].health[1];
            break;
        case MSLOT_SERENA:
            gPlayer->health = gSaveFile[slot].health[2];
            break;
    }
    gPlayer->worldPos[0] = gSaveFile[slot].pos[0];
    gPlayer->worldPos[1] = gSaveFile[slot].pos[1];
    gPlayer->worldPos[2] = gSaveFile[slot].pos[2];
    gPlayer->rotX = gSaveFile[slot].unk_30;
    gPlayer->rotY = gSaveFile[slot].heading;
    gPlayer->rotZ = gSaveFile[slot].unk_38;
    gPlayer->vars.player.unk_64 = gPlayer->worldPos[1];
    for (i = 0; i < 91; i++) {
        gItems[i].count = gSaveFile[slot].itemCounts[i];
    }
    gDialogVars = *&gSaveFile[slot].dialogVars;
    gSavedCamera = *&gSaveFile[slot].camera;
    gSavedCamera.vars.camera.target = gPlayer;
    gSavedCamera.draw = Obj_NoOp;
    gSavedCamera.update = gCameraModes[gSavedCamera.unk_28].update;
    gSavedCamera.destroy = Obj_Free;
    gSavedCameraHold = gSaveFile[slot].unk_4B8;
    gSavedCameraHoldPos[0] = gSaveFile[slot].unk_4BC[0];
    gSavedCameraHoldPos[1] = gSaveFile[slot].unk_4BC[1];
    gSavedCameraHoldPos[2] = gSaveFile[slot].unk_4BC[2];
    gSavedCameraAutoTurn = gSaveFile[slot].unk_4C8;
    gSavedCameraRecenterBlocked = gSaveFile[slot].unk_4CC;
    gSavedStickIdleFrames = gSaveFile[slot].unk_4D0;
    gSavedCameraDist0 = gSaveFile[slot].unk_4D4;
    gSavedCameraDist1 = gSaveFile[slot].unk_4D8;
    gSavedCameraDist2 = gSaveFile[slot].unk_4DC;
    gSavedCameraDist3 = gSaveFile[slot].unk_4E0;
    gSavedCameraSnap = gSaveFile[slot].unk_4E4;
    gSavedCameraBlockedFrames = gSaveFile[slot].unk_4E8;
    gCameraRestorePending = TRUE;
    if (AREA_IN_RANGES(gSaveFile[slot].area)) {
        gFadeState = 7;
        Fade_Start(0, 2);
    } else {
        gFadeState = 2;
        Fade_Start(0, 0);
    }
}

/* Loads an area (keeping the state saved in gDialogVars.storyWarp if set) and fades in. */
void Area_Load(s32 area) {
    if (gDialogVars.storyWarp >= 0) {
        Area_Enter(area, 0);
        Player_WarpTo(gDialogVars.storyWarp);
        gDialogVars.storyWarp = -1;
    } else {
        Area_Enter(area, 1);
    }
    if (AREA_IN_RANGES(area)) {
        gFadeState = 7;
        Fade_Start(0, 2);
    } else {
        gFadeState = 2;
        Fade_Start(0, 0);
    }
    gDialogPaused = 0;
    Player_GiveControl(gPlayer);
    gDialogVars.storyArg = -1;
}

/* Area change in steps over several frames: fade out, load the area, fade in. */
void Area_ChangeStep(s32 area) {
    s32 resetCamera = FALSE;

    switch (sAreaChangeStep) {
        case 0:
            gFadeState = 0;
            if (AREA_IN_RANGES(area)) {
                Fade_Start(1, 2);
            } else {
                Fade_Start(1, 0);
            }
            Player_TakeControl(gPlayer);
            sAreaChangeStep = 1;
            break;
        case 1:
            if (gFadeState == 2 || gFadeState == 7) {
                if (AREA_IN_RANGES(area)) {
                    gCamera->type = 7;
                    Camera_Save();
                } else if (AREA_IN_RANGES(gCurrentArea)) {
                    resetCamera = TRUE;
                }
                Area_SelectPlayerType(area, gPlayer->vid);
                if (gDialogVars.warpPoint >= 0) {
                    Area_Enter(area, 0);
                    Player_WarpTo(gDialogVars.warpPoint);
                } else {
                    Area_Enter(area, 1);
                }
                if (resetCamera) {
                    Camera_Restore();
                }
                if (AREA_IN_RANGES(area)) {
                    gFadeState = 7;
                    Fade_Start(0, 2);
                } else {
                    gFadeState = 2;
                    Fade_Start(0, 0);
                }
                sAreaChangeStep = 2;
            }
            break;
        case 2:
            if (gFadeState == 0) {
                gDialogPaused = 0;
                Player_GiveControl(gPlayer);
                gDialogVars.warpPoint = -1;
                gDialogVars.warpArea = -1;
                sAreaChangeStep = 0;
            }
            break;
    }
}

/* Ends the frame, starts the next one and updates the frame timing (gDeltaTime in seconds). */
void Frame_Advance(void) {
    Gfx_EndFrame();
    Gfx_BeginFrame(FALSE);
    Gfx_LoadProjection(gCurViewMatrices);
    gPrevFrameTime = gLastFrameTime;
    sFrameMs = Time_ElapsedMs(&gLastFrameTime);
    gDeltaTime = (f32)sFrameMs / 1000.0;
    if (gDeltaTime < 0.01) {
        gDeltaTime = 0.01f;
    }
    if (gDeltaTime > 0.2) {
        gDeltaTime = 0.2f;
    }
    if (sFrameMs <= 0) {
        sFrameMs = 1;
    }
    gFps = (s32)(f32)(1000.0 / (f32)sFrameMs) + 0.5;
    sFrameMsCapped = sFrameMs;
    if (sFrameMs > 1000) {
        sFrameMsCapped = 1000;
    }
    gDeltaFrames = (sFrameMsCapped + 8) >> 4;
    if (gDeltaFrames <= 0) {
        gDeltaFrames = 1;
    }
    gFrameCount++;
    gDeltaTicks = sFrameMs / 10;
    if (gDeltaTicks > 10) {
        gDeltaTicks = 10;
    }
    gTimeTicks += gDeltaTicks;
    Fog_Apply();
}

/* Sets the color the framebuffer is cleared to. */
void SetClearColor(s32 r, s32 g, s32 b) {
    sClearRed = r;
    sClearGreen = g;
    sClearBlue = b;
}

/* Starts the frame's display list: segments, RSP/RDP setup, lights, Z and color clear.
 * With messageBox, only the message box area of fatal_error is cleared. */
void Gfx_BeginFrame(s32 messageBox) {
    s32 fb;

    gCurViewMatrices = &gViewMatrices;
    Memory_BeginFrame(gDisplayListIndex);
    fb = gDisplayListIndex;
    gDisplayListStart = (Gfx *)gDisplayListBuffers[fb];
    sDisplayListLimit = gDisplayListLimits[fb];
    gDisplayListIndex = fb ^ 1;
    gDisplayListHead = gDisplayListStart;
    gSPSegment(gDisplayListHead++, 0, 0);
    gSPSegment(gDisplayListHead++, 1, osVirtualToPhysical(gSegment1Base));
    gDPPipelineMode(gDisplayListHead++, G_PM_NPRIMITIVE);
    gSPViewport(gDisplayListHead++, &sViewports[0]);
    gSPDisplayList(gDisplayListHead++, sRdpInitDL);
    gSPDisplayList(gDisplayListHead++, sRspInitDL);
    gSPNumLights(gDisplayListHead++, NUMLIGHTS_2);
    gSPLight(gDisplayListHead++, &gLight1[gDisplayListIndex], 1);
    gSPLight(gDisplayListHead++, &gLight2[gDisplayListIndex], 2);
    gSPLightColor(gDisplayListHead++, LIGHT_3, gAmbientColor);
    gSPNumLights(gDisplayListHead++, NUMLIGHTS_2);
    sViewports[1].vp.vtrans[0] = RandRange(-6, 6) + 640;
    sViewports[1].vp.vtrans[1] = RandRange(-6, 6) + 480;
    gSPClipRatio(gDisplayListHead++, FRUSTRATIO_2);
    gDPSetScissor(gDisplayListHead++, G_SC_NON_INTERLACE, 0, 0, 320, 240);
    gSPSetGeometryMode(gDisplayListHead++, G_ZBUFFER);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_POINT);
    gDPLoadTLUT_pal256(gDisplayListHead++, sFrameTlut);
    gDPSetDepthImage(gDisplayListHead++, OS_K0_TO_PHYSICAL(ZBUFFER));
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320, OS_K0_TO_PHYSICAL(ZBUFFER));
    gDPSetFillColor(gDisplayListHead++, GPACK_ZDZ(G_MAXFBZ, 0) << 16 | GPACK_ZDZ(G_MAXFBZ, 0));
    gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_FILL);
    gDPSetColorImage(gDisplayListHead++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 320,
                     OS_K0_TO_PHYSICAL(gFramebuffers[gFramebufferIndex]));
    gClearFillColor = GPACK_RGBA5551(sClearRed, sClearGreen, sClearBlue, 1) << 16 |
                 GPACK_RGBA5551(sClearRed, sClearGreen, sClearBlue, 1);
    gDPSetFillColor(gDisplayListHead++, gClearFillColor);
    if (!messageBox) {
        if (gClearFramebuffer) {
            gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
        }
    } else {
        gDPFillRectangle(gDisplayListHead++, 20, 10, 300, 60);
    }
    D_800F1DB8 = 0xFF;
    D_800F0A10 = 0xFF;
    D_800F1EC8 = 0xFF;
    gDPPipeSync(gDisplayListHead++);
    gDPSetCycleType(gDisplayListHead++, G_CYC_1CYCLE);
}

/* Ends the display list and sends it as a graphics task; records frame times. */
void Gfx_EndFrame(void) {
    s32 now;

    Fade_Update();
    gDPFullSync(gDisplayListHead++);
    gSPEndDisplayList(gDisplayListHead++);
    osWritebackDCacheAll();
    gFrameDoneMs = Time_ElapsedMs(NULL);
    if (!sGfxTaskSent) {
        sGfxTaskSent = TRUE;
    } else {
        Gfx_WaitFrame();
    }
    gFrameBuildMs = gFrameDoneMs - gPrevSendMs;
    now = Time_ElapsedMs(NULL);
    gSendMs = now;
    gFrameIntervalMs = now - gPrevSendMs;
    gFrameWaitMs = now - gFrameDoneMs;
    gPrevSendMs = now;
    gDisplayListSize = (u8 *)gDisplayListHead - (u8 *)gDisplayListStart;
    Gfx_SendTask(&gGfxTasks[gFramebufferIndex], gDisplayListStart, gDisplayListSize, 0, SC_SWAPBUFFER);
}

/* Loads the projection: perspective, then the view matrix. */
void Gfx_LoadProjection(ViewMatrices *m) {
    s32 unused[10];

    guPerspective(&m->persp[gFramebufferIndex], &gPerspNorm, gCameraFov, -4.0f / 3.0f, gNearPlane, gFarPlane,
                  1.0f);
    gSPPerspNormalize(gDisplayListHead++, gPerspNorm);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&m->persp[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&m->view[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
}

/* Milliseconds since *last (which is updated, in ns), or the current time in ms if last is NULL. */
s32 Time_ElapsedMs(OSTime *last) {
    OSTime prev;
    OSTime now;
    s32 ms;

    if (last == NULL) {
        ms = osGetTime() / (OS_CPU_COUNTER / 1000);
    } else {
        prev = *last;
        now = OS_CYCLES_TO_NSEC(osGetTime());
        *last = now;
        ms = (now - prev) / 1000000;
    }
    return ms;
}

/* Debug print: does nothing. */
void DebugPrintf(const char *fmt, ...) {
}

/* Formats the message (%c %C %s %d %x), then shows it on screen and hangs. */
void fatal_error(char *fmt, ...) {
    char buf[256];
    char *out = buf;
    va_list ap;
    char *s;
    s32 i;
    s32 c;

    for (i = 255; i >= 0; i--) {
        buf[i] = 0;
    }
    /* ap steps through the 4-byte argument slots after fmt; a char sits in a slot's last byte. */
    va_start(ap, fmt);
    while (*fmt != '\0') {
        if (*fmt == '%') {
            fmt++;
            switch (*fmt) {
                case 'C':
                case 'c':
                    ap += 4;
                    *out++ = ap[3];
                    break;
                case 's':
                    ap += 4;
                    s = *(char **)ap;
                    memcpy(out, s, strlen(s) + 1);
                    out += strlen(out);
                    break;
                case 'd':
                    ap += 4;
                    itoa(*(s32 *)ap, out, 10);
                    out += strlen(out);
                    break;
                case 'x':
                    ap += 4;
                    itoa(*(s32 *)ap, out, 16);
                    out += strlen(out);
                    break;
                default:
                    ap += 4;
                    break;
            }
            fmt++;
        } else {
            c = *fmt++;
            if (c == '\n') {
                c = ' ';
            }
            if (c == '\r') {
                c = ' ';
            }
            *out++ = c;
        }
    }
    *out = '\0';
    DebugPrintf("\n\n%s\n\n", buf);
    gDisplayListIndex ^= 1;
    SetClearColor(0, 0, 0);
    Fade_Stop();
    Text_SetFont(0);
    for (i = 0; i < 3; i++) {
        Gfx_BeginFrame(TRUE);
        Gfx_LoadProjection(gCurViewMatrices);
        Fog_Apply();
        Text_SetPos(30, 20);
        Text_SetColorRGBA(255, 255, 255, 255);
        Text_Puts(buf);
        Gfx_EndFrame();
    }
    while (TRUE) {
    }
}

/* Builds the frame's view (look-at with specular highlight, or the reflection look-at) and
 * projection matrices. */
void Gfx_SetupView(void) {
    s32 unused[10];
    f32 lx, ly, lz;

    lx = gLight1[gFramebufferIndex].l.dir[0];
    ly = gLight1[gFramebufferIndex].l.dir[1];
    lz = gLight1[gFramebufferIndex].l.dir[2];
    guPerspective(&gCurViewMatrices->persp[gFramebufferIndex], &gPerspNorm, gCameraFov, -4.0f / 3.0f, gNearPlane,
                  gFarPlane, 1.0f);
    guLookAtHilite(&gCurViewMatrices->view[gFramebufferIndex], &gCurViewMatrices->lookAt[gFramebufferIndex],
                   &gCurViewMatrices->hilite[gFramebufferIndex], 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 1.0f, 0.0f,
                   lx, ly, lz, 100.0f, 0.0f, 0.0f, 32, 32);
    if (gUseReflectLookAt) {
        guLookAtReflect(&gCurViewMatrices->reflMtx[gFramebufferIndex], &gCurViewMatrices->reflLookAt[gFramebufferIndex],
                        gReflectEye[0], gReflectEye[1], gReflectEye[2], gReflectAt[0], gReflectAt[1],
                        gReflectAt[2], gReflectUp[0], gReflectUp[1], gReflectUp[2]);
        gSPLookAt(gDisplayListHead++, &gCurViewMatrices->reflLookAt[gFramebufferIndex]);
    } else {
        gSPLookAt(gDisplayListHead++, &gCurViewMatrices->lookAt[gFramebufferIndex]);
    }
    gSPPerspNormalize(gDisplayListHead++, gPerspNorm);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gCurViewMatrices->persp[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gCurViewMatrices->view[gFramebufferIndex]),
              G_MTX_PROJECTION | G_MTX_MUL | G_MTX_NOPUSH);
}

/* Sets tile 0's size for the specular highlight texture (32x32). */
void Gfx_SetHiliteTile(void) {
    gDPSetHilite1Tile(gDisplayListHead++, 0, &gCurViewMatrices->hilite[gFramebufferIndex], 32, 32);
}

/* Restart: destroys all objects and frees the level's resources. */
void Game_Reset(void) {
    Obj_DestroyAll();
    Obj_ResetPool();
    Resource_FreeAll();
    SetClearColor(0, 0, 0);
}

void Game_Reinit(void) {
    ModelSlots_Clear();
    Game_CreateBaseObjects();
}

/* Resets the viewport to the full 320x240 screen; with setMode, also the NTSC LPN1 video mode. */
void Viewport_Reset(s32 setMode) {
    sViewports[0].vp.vscale[0] = 640;
    sViewports[0].vp.vtrans[0] = 640;
    sViewports[0].vp.vscale[1] = 480;
    sViewports[0].vp.vtrans[1] = 480;
    if (setMode) {
        osViSetMode(&osViModeTable[OS_VI_NTSC_LPN1]);
        osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
        osViSetSpecialFeatures(OS_VI_DITHER_FILTER_ON);
    }
}

/* Shakes the screen by up to amplitude pixels (quarter pixels of the viewport) this frame. */
void ScreenShake(s32 amplitude) {
    sViewports[0].vp.vtrans[0] = RandRange(-amplitude, amplitude) + 640;
    sViewports[0].vp.vtrans[1] = RandRange(-amplitude, amplitude) + 480;
    gShakeAmplitude = amplitude;
    Rumble_SendCmd(3, 0);
    Rumble_SendCmd(2, 2);
    Rumble_SendCmd(4, 0);
}

/* Ends this frame's screen shake. */
void ScreenShake_End(void) {
    sViewports[0].vp.vtrans[0] = 640;
    sViewports[0].vp.vtrans[1] = 480;
    gLastShakeAmplitude = gShakeAmplitude;
    gShakeAmplitude = 0;
}

s32 ScreenShake_GetLast(void) {
    return gLastShakeAmplitude;
}
