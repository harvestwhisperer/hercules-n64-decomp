#include "common.h"
#include "src/game/core/audio.h"
#include "src/game/gfx/fade.h"
#include "src/game/core/resource.h"
#include "src/game/world/game.h"
#include "src/game/gfx/objdraw.h"
#include "src/game/core/main.h"
#include "src/game/gfx/draw2d.h"

/* Resources: the dissolve pattern (64x32 CI8) and its palette, and the 64x64 I8 "H" emblem
 * that masks the middle of a fade to black. */
#if defined(VERSION_PAL)
#define RES_FADE_TLUT 0x66C
#define RES_FADE_PATTERN 0x66D
#define RES_FADE_EMBLEM 0x5B2
#else
#define RES_FADE_TLUT 0x68B
#define RES_FADE_PATTERN 0x68C
#define RES_FADE_EMBLEM 0x5D1
#endif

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
extern s32 gFadeLevel; /* fade level: 0 (clear) .. 255 (opaque) */
extern f32 sFadeEmblemAngle; /* emblem rotation angle */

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
                Dissolve_Update(Resource_Load(RES_FADE_PATTERN), Resource_Load(RES_FADE_TLUT), 1, 14,
                              DISSOLVE_START);
            } else {
                Dissolve_Update(Resource_Load(RES_FADE_PATTERN), Resource_Load(RES_FADE_TLUT), 0, 14,
                              DISSOLVE_START);
            }
            Audio_PlaySfxAt(0x85, 1, 0.0f, NULL, 0);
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
    Dissolve_Update(Resource_Load(RES_FADE_PATTERN), Resource_Load(RES_FADE_TLUT), 1, 48,
                  DISSOLVE_RESET);
    gFadeState = FADE_NONE;
}

/* Covers the screen with black at the fade level. */
void Fade_DrawBlack(void) {
    gDPPipeSync(gDisplayListHead++);
    gDPSetAlphaCompare(gDisplayListHead++, G_AC_NONE);
    Text_SetColorAlpha(0, 0, 0, gFadeLevel);
    gDPSetCombineMode(gDisplayListHead++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetRenderMode(gDisplayListHead++, G_RM_CLD_SURF, G_RM_CLD_SURF2);
    gDPFillRectangle(gDisplayListHead++, 0, 0, 319, 239);
}

/* Ends any fade. */
void Fade_Stop(void) {
    gFadeLevel = 0;
    gFadeState = FADE_NONE;
}

/* Advances the fade by one frame and draws it. */
void Fade_Update(void) {
    u8 color[4] = { 0, 0, 0, 0 };
    s32 step = gDeltaFrames;
    s32 level;

    if (step > 17) {
        step = 17;
    }
    switch (gFadeState) {
        case FADE_NONE:
        default:
            gFadeLevel = 0;
            break;
        case FADE_TO_BLACK:
            gFadeLevel += step * 4;
            if (gFadeLevel >= 255) {
                gFadeLevel = 255;
                gFadeState = FADE_BLACK;
            }
            break;
        case FADE_BLACK:
            gFadeLevel = 255;
            break;
        case FADE_FROM_BLACK:
            gFadeLevel -= step * 4;
            if (gFadeLevel < 0) {
                gFadeLevel = 0;
                gFadeState = FADE_NONE;
            }
            break;
        case FADE_DISSOLVE:
            if (Dissolve_Update(0, 0, 0, 0, DISSOLVE_STEP) == 1) {
                gFadeState = FADE_DISSOLVE_DONE;
            } else if (Dissolve_Update(0, 0, 0, 0, DISSOLVE_STEP) == 2) {
                gFadeState = FADE_NONE;
            }
            break;
        case FADE_DISSOLVE_DONE:
            Dissolve_Update(0, 0, 0, 0, DISSOLVE_DRAW);
            break;
        case FADE_QUAD_OUT:
            gFadeLevel += step * 4;
            if (gFadeLevel >= 255) {
                gFadeLevel = 255;
                gFadeState = FADE_QUAD_HELD;
            }
            color[3] = gFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
        case FADE_QUAD_HELD:
            gFadeLevel = 255;
            color[3] = gFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
        case FADE_QUAD_IN:
            gFadeLevel -= step * 4;
            if (gFadeLevel < 0) {
                gFadeLevel = 0;
                gFadeState = FADE_NONE;
            }
            color[3] = gFadeLevel;
            DrawScreenGourQuad(0, 0, 320, 240, color, color, color, color, 0);
            break;
    }

    if (gFadeState < FADE_DISSOLVE) {
        if (gFadeState > FADE_NONE) {
            /* The emblem mask in between, plain black when nearly clear or opaque. */
            level = gFadeLevel;
            if (level != 255) {
                if (level >= 10) {
                    if (level >= 246) {
                        gFadeLevel = 255;
                        Fade_DrawBlack();
                        gFadeLevel = level;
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
    s32 level = gFadeLevel;
    s32 id = Resource_Load(RES_FADE_EMBLEM);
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
