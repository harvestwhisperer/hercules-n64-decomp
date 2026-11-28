#ifndef SRC_GAME_GFX_TEXSTATE_H
#define SRC_GAME_GFX_TEXSTATE_H

#include "ultra64.h"

/* RDP texture state cache. Mode bits: 0x03 filter (1 point, 2 average, 3 bilerp),
 * 0x0C perspective (4 on, 8 off), 0x30 TLUT (0x10 none, 0x20 RGBA16, 0x30 IA16),
 * 0xC0 texturing (0x40 on, 0x80 off); a zero field keeps the current setting; -1 resets. */
void TexState_Reset(void);
void TexState_Set(s32 mode);

#endif
