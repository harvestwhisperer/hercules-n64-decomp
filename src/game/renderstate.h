#ifndef SRC_GAME_RENDERSTATE_H
#define SRC_GAME_RENDERSTATE_H

#include "ultra64.h"
#include "types/unknown.h"

void RenderState_Apply(RenderState *state);
s32 RenderState_Pack(s32 lighting, s32 smooth, s32 renderMode, s32 combine, s32 fog, s32 texGen,
                  s32 dither, s32 arg7);
void RenderState_Set(s32 mode);
void RenderState_SetPrimDepth(s32 z);
void RenderState_ClearPrimDepth(void);

#endif
