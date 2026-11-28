#ifndef SRC_GAME_GFX_DLCONV_H
#define SRC_GAME_GFX_DLCONV_H

#include "ultra64.h"

/* Command stream (u16 opcodes 0x7000 + n) to F3DEX2 display list converters; return the list end. */
Gfx *func_80011280(s16 *cmd, Vtx *vtx, Gfx *dl);
Gfx *func_8001176C(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *func_80011B6C(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *func_80012080(s16 *cmd, Vtx *vtx, Gfx *dl, s32 texBase);
Gfx *func_80012648(s16 *cmd, Vtx *vtx, Gfx *dl);

#endif
