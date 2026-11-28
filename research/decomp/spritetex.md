# src/game/gfx/spritetex — 32x32 sprite texture loader

## Summary

One function, `LoadSpriteTex32(depth, tex, tlut)`: loads a 32x32 texture into the render tile with
the gbi.h `gDPLoadTextureBlock*` / `gDPLoadTLUT_pal*` macros, then sets the texture state cache
(tu_23C40 `TexState_Set`). All GBI words decode exactly to the standard macros (F3DEX2):

| depth | format | load | `TexState_Set` mode |
|---|---|---|---|
| 4 | CI4 32x32 + `gDPLoadTLUT_pal16(0, tlut)` | `gDPLoadTextureBlock_4b` | `0x60` (texture on, TLUT RGBA16) |
| 8, `tlut != NULL` | CI8 32x32 + `gDPLoadTLUT_pal256(tlut)` | `gDPLoadTextureBlock` | `0x60` |
| 8, `tlut == NULL` | I8 **8x8** (lrs 31, dxt 0x800, line 1) | `gDPLoadTextureBlock` | `0x50` (texture on, no TLUT) |
| 16 | RGBA16 32x32 | `gDPLoadTextureBlock` | `0x50` |
| 32 | RGBA32 32x32 | `gDPLoadTextureBlock` | `0x50` |

All cases use wrap and mask 5 in both directions (also the 8x8 I8 case), no shift. The tests are
four independent `if`s, not `else if`.

- Caller: `Draw3DSprite` (tu_13540) only, which passes depth 4/8/16/32 from the sprite header.
- No data, no `.rodata`. TU is the one function plus 4 bytes of padding (boundary from padding).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `LoadSpriteTex32` | load a 32x32 (or 8x8 I8) texture by bit depth, then set texture state | `Draw3DSprite` | matching | `LoadSpriteTex32` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `LoadSpriteTex32` | `LoadSpriteTex32` | tentative | loads 32x32 textures for `Draw3DSprite`, by depth |

## Proposed atlas changes

None.

## Toolchain / matching notes

- The mask and clamp of the 16/32-bit cases are computed at run time in the ROM
  (`(s3 & 0xF) << 14 | ...` with `s3 = 5`, `s4 = 0`), while the 4/8-bit cases have them folded:
  the source used locals (`mask = 5`, `cm = G_TX_WRAP`) for all cases and CSE only propagated them
  into the first blocks. Writing both as locals matched at once.

## Identification pass

- TU name proposed: `src/game/gfx/spritetex` (its only function loads sprite textures).
