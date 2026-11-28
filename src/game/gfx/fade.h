#ifndef SRC_GAME_GFX_FADE_H
#define SRC_GAME_GFX_FADE_H

#include "ultra64.h"

extern s32 gFadeState; /* 0 = none; 1-3 to/at/from black; 4-5 dissolve; 6-8 full-screen quad */

void Fade_Start(s32 out, s32 kind);
void Fade_ResetDissolve(void);
void Fade_DrawBlack(void);
void Fade_Stop(void);
void Fade_Update(void);
void Fade_DrawEmblem(void);

#endif
