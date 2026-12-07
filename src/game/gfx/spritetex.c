#include "common.h"
#include "src/game/gfx/spritetex.h"
#include "src/game/core/main.h"
#include "src/game/gfx/texstate.h"

/* Loads a 32x32 texture of `depth` bits per texel (4 and 8: colour-indexed with its palette
 * `tlut`; 8 without a palette: an 8x8 I8 texture; 16 and 32: RGBA) into the render tile.
 * `unused` is never read (Draw3DSprite passes 0). */
void LoadSpriteTex32(s32 depth, void *tex, void *tlut, s32 unused) {
    s32 mask = 5;
    s32 cm = G_TX_WRAP;

    if (depth == 4) {
        gDPLoadTextureBlock_4b(gDisplayListHead++, tex, G_IM_FMT_CI, 32, 32, 0, cm, cm, mask, mask,
                               G_TX_NOLOD, G_TX_NOLOD);
        gDPLoadTLUT_pal16(gDisplayListHead++, 0, tlut);
        TexState_Set(0x60);
    }
    if (depth == 8) {
        if (tlut != NULL) {
            gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_CI, G_IM_SIZ_8b, 32, 32, 0, cm, cm, mask,
                                mask, G_TX_NOLOD, G_TX_NOLOD);
            gDPLoadTLUT_pal256(gDisplayListHead++, tlut);
            TexState_Set(0x60);
        } else {
            gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_I, G_IM_SIZ_8b, 8, 8, 0, cm, cm, mask,
                                mask, G_TX_NOLOD, G_TX_NOLOD);
            TexState_Set(0x50);
        }
    }
    if (depth == 16) {
        gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_RGBA, G_IM_SIZ_16b, 32, 32, 0, cm, cm, mask,
                            mask, G_TX_NOLOD, G_TX_NOLOD);
        TexState_Set(0x50);
    }
    if (depth == 32) {
        gDPLoadTextureBlock(gDisplayListHead++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 0, cm, cm, mask,
                            mask, G_TX_NOLOD, G_TX_NOLOD);
        TexState_Set(0x50);
    }
}
