#include "common.h"
#include "src/game/gfx/texstate.h"
#include "src/game/core/main.h"

#define TEXSTATE_TEXTURE 2
#define TEXSTATE_FILTER 11
#define TEXSTATE_TLUT 12
#define TEXSTATE_PERSP 15

/* Current texture state, indexed like the local copy in TexState_Set. */
static s32 gTexState[16] = { 0, 0, 0, 32768, 32768, 0, 0, 1, 0, 0, 8192, 32768, 0, 0, 524288, 0 };

/* Sets the default texture state and forgets the cached one. */
void TexState_Reset(void) {
    gDPPipeSync(gDisplayListHead++);
    gDPSetCombineKey(gDisplayListHead++, G_CK_NONE);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    gDPSetTextureFilter(gDisplayListHead++, G_TF_BILERP);
    gDPSetTextureLOD(gDisplayListHead++, G_TL_TILE);
    gDPSetTexturePersp(gDisplayListHead++, G_TP_PERSP);
    gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
    TexState_Set(-1);
}

/* Emits the texture filter, perspective, TLUT and on/off settings of `mode` that differ from the
 * cached state. */
void TexState_Set(s32 mode) {
    s32 state[16];
    s32 sync = FALSE;

    state[TEXSTATE_FILTER] = gTexState[TEXSTATE_FILTER];
    state[TEXSTATE_PERSP] = gTexState[TEXSTATE_PERSP];
    state[TEXSTATE_TLUT] = gTexState[TEXSTATE_TLUT];
    state[TEXSTATE_TEXTURE] = gTexState[TEXSTATE_TEXTURE];

    if (mode == -1) {
        gTexState[TEXSTATE_FILTER] = mode;
        gTexState[TEXSTATE_TLUT] = mode;
        gTexState[TEXSTATE_PERSP] = mode;
        gTexState[TEXSTATE_TEXTURE] = 0;
        return;
    }

    state[TEXSTATE_TEXTURE] = mode & 0xC0;
    switch (mode & 3) {
        case 1:
            state[TEXSTATE_FILTER] = G_TF_POINT;
            break;
        case 2:
            state[TEXSTATE_FILTER] = G_TF_AVERAGE;
            break;
        case 3:
            state[TEXSTATE_FILTER] = G_TF_BILERP;
            break;
    }
    switch (mode & 0x30) {
        case 0x10:
            state[TEXSTATE_TLUT] = G_TT_NONE;
            break;
        case 0x20:
            state[TEXSTATE_TLUT] = G_TT_RGBA16;
            break;
        case 0x30:
            state[TEXSTATE_TLUT] = G_TT_IA16;
            break;
    }
    switch (mode & 0xC) {
        case 4:
            state[TEXSTATE_PERSP] = G_TP_PERSP;
            break;
        case 8:
            state[TEXSTATE_PERSP] = G_TP_NONE;
            break;
    }

    if (state[TEXSTATE_TEXTURE] != gTexState[TEXSTATE_TEXTURE]) {
        if (sync) {
            gDPPipeSync(gDisplayListHead++);
            sync = FALSE;
        }
        gTexState[TEXSTATE_TEXTURE] = state[TEXSTATE_TEXTURE];
        switch (state[TEXSTATE_TEXTURE]) {
            case 0x40:
                gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
                break;
            case 0x80:
                gSPTexture(gDisplayListHead++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
                break;
        }
    }
    if (state[TEXSTATE_FILTER] != gTexState[TEXSTATE_FILTER]) {
        if (sync) {
            gDPPipeSync(gDisplayListHead++);
            sync = FALSE;
        }
        gTexState[TEXSTATE_FILTER] = state[TEXSTATE_FILTER];
        gDPSetTextureFilter(gDisplayListHead++, state[TEXSTATE_FILTER]);
    }
    if (state[TEXSTATE_PERSP] != gTexState[TEXSTATE_PERSP]) {
        if (sync) {
            gDPPipeSync(gDisplayListHead++);
            sync = FALSE;
        }
        gTexState[TEXSTATE_PERSP] = state[TEXSTATE_PERSP];
        gDPSetTexturePersp(gDisplayListHead++, state[TEXSTATE_PERSP]);
    }
    if (state[TEXSTATE_TLUT] != gTexState[TEXSTATE_TLUT]) {
        if (sync) {
            gDPPipeSync(gDisplayListHead++);
            sync = FALSE;
        }
        gTexState[TEXSTATE_TLUT] = state[TEXSTATE_TLUT];
        gDPSetTextureLUT(gDisplayListHead++, state[TEXSTATE_TLUT]);
    }
}
