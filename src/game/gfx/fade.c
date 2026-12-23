#include "common.h"
#include "ultra64.h"

/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */
static s32 sFadeLevel; /* fade level: 0 (clear) .. 255 (opaque) */
static s32 D_80145E44;
#include "src/game/core/audio.h"
#include "src/game/gfx/fade.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/core/main.h"
#include "src/game/gfx/draw2d.h"

/* Resources: the dissolve pattern CI8_FADE_DISSOLVE (64x32 CI8) and its palette TLUT_FADE_DISSOLVE, and the
 * 64x64 I8 "H" emblem I8_FADE_EMBLEM that masks the middle of a fade to black. */

/* Commands of Dissolve_Update (dissolve). */
#define DISSOLVE_STEP 0
#define DISSOLVE_START 1
#define DISSOLVE_DRAW 2
#define DISSOLVE_RESET 3

/* gFadeState */
#define FADE_NONE 0
#define FADE_TO_BLACK 1
#define FADE_BLACK 2
#define FADE_FROM_BLACK 3
#define FADE_DISSOLVE 4
#define FADE_DISSOLVE_DONE 5
#define FADE_QUAD_OUT 6
#define FADE_QUAD_HELD 7
#define FADE_QUAD_IN 8

extern s32 gDemoEnded;

s32 gFadeState = 0; /* 0 = none; 1-3 to/at/from black; 4-5 dissolve; 6-8 full-screen quad */
static u32 D_800B4BC4[2] = { 0 };
static f32 sFadeEmblemAngle = 0.0f; /* emblem rotation angle */

/* Starts a fade. kind 0: to black (out != 0) or back from it; kind 1: dissolve, out of the
 * scene (out != 0) or into it, fading the music; kind 2: as kind 0 with a full-screen quad. */
void Fade_Start(s32 out, s32 kind) {
    switch (kind) {
        case 0:
            if (out) {
                Audio_FadeOut(23);
                if (gFadeState != FADE_BLACK) {
                    gFadeState = FADE_TO_BLACK;
                }
            } else {
                switch (gFadeState) {
                    case FADE_NONE:
                        break;
                    case FADE_TO_BLACK:
                    case FADE_BLACK:
                        gFadeState = FADE_FROM_BLACK;
                        break;
                    case FADE_FROM_BLACK:
                        gFadeState = FADE_FROM_BLACK;
                        break;
                }
            }
            break;
        case 1:
            if (gDemoPlaying) {
                if (gDemoEnded) {
                    Audio_FadeOut(23);
                } else {
                    Audio_SetMusicFade(-(gMusicVolume / 14));
                }
            } else {
                Audio_SetMusicFade(-(gMusicVolume / 23));
            }
            gFadeState = FADE_DISSOLVE;
            if (out) {
                Dissolve_Update(Resource_Load(CI8_FADE_DISSOLVE), Resource_Load(TLUT_FADE_DISSOLVE), 1, 14,
                              DISSOLVE_START);
            } else {
                Dissolve_Update(Resource_Load(CI8_FADE_DISSOLVE), Resource_Load(TLUT_FADE_DISSOLVE), 0, 14,
                              DISSOLVE_START);
            }
            Audio_PlaySfxAt(SFX1_UNK_133, 1, 0.0f, NULL, 0);
            break;
        case 2:
            if (out) {
                Audio_FadeOut(23);
                if (gFadeState != FADE_QUAD_HELD) {
                    gFadeState = FADE_QUAD_OUT;
                }
            } else {
                switch (gFadeState) {
                    case FADE_NONE:
                        break;
                    case FADE_QUAD_OUT:
                    case FADE_QUAD_HELD:
                        gFadeState = FADE_QUAD_IN;
                        break;
                    case FADE_QUAD_IN:
                        gFadeState = FADE_QUAD_IN;
                        break;
                }
            }
            break;
    }
}

/* Resets the dissolve and ends any fade. */
void Fade_ResetDissolve(void) {
    Dissolve_Update(Resource_Load(CI8_FADE_DISSOLVE), Resource_Load(TLUT_FADE_DISSOLVE), 1, 48,
                  DISSOLVE_RESET);
    gFadeState = FADE_NONE;
}

/* Covers the screen with black at the fade level. */
void Fade_DrawBlack(void) {
    gDPPipeSync(gDisplayListHead++);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    Text_SetColorAlpha(0, 0, 0, sFadeLevel);
    gDPSetCombineMode(gDisplayListHead++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetRenderMode(gDisplayListHead++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
}

/* Ends any fade. */
void Fade_Stop(void) {
    sFadeLevel = 0;
    gFadeState = FADE_NONE;
}

/* Advances the fade by one frame and draws it. */
void Fade_Update(void) {
    u8 color[4] = { 0, 0, 0, 0 };
    s32 step = gDeltaFrames;
    s32 level;
    s32 done;

    if (step > 17) {
        step = 17;
    }
    switch (gFadeState) {
        case FADE_NONE:
        default:
            sFadeLevel = 0;
            break;
        case FADE_TO_BLACK:
            sFadeLevel += step * 4;
            if (sFadeLevel >= 255) {
                sFadeLevel = 255;
                gFadeState = FADE_BLACK;
            }
            break;
        case FADE_BLACK:
            sFadeLevel = 255;
            break;
        case FADE_FROM_BLACK:
            sFadeLevel -= step * 4;
            if (sFadeLevel < 0) {
                sFadeLevel = 0;
                gFadeState = FADE_NONE;
            }
            break;
        case FADE_DISSOLVE:
            /* Two steps a frame; either can be the last one. */
            done = Dissolve_Update(0, 0, 0, 0, DISSOLVE_STEP);
            if (done == 0) {
                done = Dissolve_Update(0, 0, 0, 0, DISSOLVE_STEP);
            }
            if (done == 1) {
                gFadeState = FADE_DISSOLVE_DONE;
            } else if (done == 2) {
                gFadeState = FADE_NONE;
            }
            break;
        case FADE_DISSOLVE_DONE:
            Dissolve_Update(0, 0, 0, 0, DISSOLVE_DRAW);
            break;
        case FADE_QUAD_OUT:
            sFadeLevel += step * 4;
            if (sFadeLevel >= 255) {
                sFadeLevel = 255;
                gFadeState = FADE_QUAD_HELD;
            }
            color[3] = sFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
        case FADE_QUAD_HELD:
            sFadeLevel = 255;
            color[3] = sFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
        case FADE_QUAD_IN:
            sFadeLevel -= step * 4;
            if (sFadeLevel < 0) {
                sFadeLevel = 0;
                gFadeState = FADE_NONE;
            }
            color[3] = sFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
    }

    if (gFadeState < FADE_DISSOLVE) {
        if (gFadeState > FADE_NONE) {
            /* The emblem mask in between, plain black when nearly clear or opaque. */
            level = sFadeLevel;
            if (level != 255) {
                if (level >= 10) {
                    if (level >= 246) {
                        sFadeLevel = 255;
                        Fade_DrawBlack();
                        sFadeLevel = level;
                    } else {
                        Fade_DrawEmblem();
                    }
                    return;
                }
            }
            Fade_DrawBlack();
        }
    }
}

/* Draws the "H" emblem mask at the fade level. */
void Fade_DrawEmblem(void) {
    s32 level = sFadeLevel;
    s32 id = Resource_Load(I8_FADE_EMBLEM);
    f32 lo;
    f32 hi;

    sFadeEmblemAngle = 0.0f;
    level -= 32;
    lo = -level;
    hi = level + 64;
    /* Rotation by sFadeEmblemAngle: computed, not used. */
    cosf(sFadeEmblemAngle);
    sinf(sFadeEmblemAngle);
    sinf(sFadeEmblemAngle);
    cosf(sFadeEmblemAngle);
    cosf(sFadeEmblemAngle);
    sinf(sFadeEmblemAngle);
    sinf(sFadeEmblemAngle);
    cosf(sFadeEmblemAngle);
    DrawI8Mask(id, lo, lo, hi, hi);
}
