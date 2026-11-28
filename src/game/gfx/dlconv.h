#ifndef SRC_GAME_GFX_DLCONV_H
#define SRC_GAME_GFX_DLCONV_H

#include "ultra64.h"

/* Command stream (u16 opcodes 0x7000 + n) to F3DEX2 display list converters; return the list end. */
Gfx *DlConv_LightColor(s16 *cmd, Vtx *vtx, Gfx *dl);
Gfx *DlConv_TexRGBA32(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *DlConv_TexRGBA16(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *DlConv_TexRenderMode(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *DlConv_Plain(s16 *cmd, Vtx *vtx, Gfx *dl);

#endif
