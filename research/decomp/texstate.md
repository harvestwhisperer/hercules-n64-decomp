# src/game/gfx/texstate — RDP texture state cache

## Summary

Two functions that emit F3DEX2 texture state only when it changes: texture filter, texture
perspective, TLUT type and `gSPTexture` on/off.

- GBI words (F3DEX2, the build's `-DF3DEX_GBI_2`): `0xE3001201` = `gDPSetTextureFilter`,
  `0xE3000C00` = `gDPSetTexturePersp`, `0xE3001001` = `gDPSetTextureLUT`, `0xD7000002/0xD7000000`
  with `0x80008000` = `gSPTexture(0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON/G_OFF)`; the init function
  also sets `G_CK_NONE`, `G_AC_NONE`, `G_TF_BILERP`, `G_TL_TILE`, `G_TP_PERSP`. Written with the
  gbi.h macros; all match.
- `mode` bits of `TexState_Set`: `0x03` filter (1 point, 2 average, 3 bilerp), `0x0C` perspective
  (4 on, 8 off), `0x30` TLUT (0x10 none, 0x20 RGBA16, 0x30 IA16), `0xC0` texturing (0x40 on, 0x80 off).
  A zero field keeps the current setting; `-1` invalidates the cache (filter/TLUT/perspective = -1,
  texturing = 0) so the next call emits everything.
- Data owned: `.data` `0xB5000-0xB5040` (us), exactly one `s32[16]` (`gTexState`). Only indices
  2 (texturing), 11 (filter), 12 (TLUT), 15 (perspective) are used; the function keeps a local
  `s32[16]` copy whose stack offsets (sp+0x8/0x2C/0x30/0x3C in a 0x40 frame) are the same indices,
  which is how it matched. The other words (`[3]=[4]=0x8000`, `[7]=1`, `[10]=0x2000`, `[11]=0x8000`,
  `[14]=0x80000`) are never read by code: leftovers of a bigger state table (values look like
  `gSPTexture` scales, `G_TF_BILERP`, `G_TP_PERSP`).
- The pipe-sync blocks in `TexState_Set` are dead code: the flag (`a3`) starts at 0 and is only
  ever cleared; kept as written so the code matches.
- Callers: `TexState_Set` from 29 drawing functions (tu_13540 `DrawGourBall`, `DrawTrailEffect`,
  ...; tu_1FCA0 `DrawImage`, `DrawImageCI8`, `DrawScrollingPanorama`, ...; tu_3E260
  `ModelActor_Draw`, ...; tu_7A8B0), from `TexState_Reset` and from tu_25AE0 `LoadSpriteTex32`.
  `TexState_Reset` from `Fog_Apply` (tu_272F0) only.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `TexState_Reset` | default texture state (pipesync, combine key off, alpha compare off, bilerp, LOD tile, persp on, texture on), then `TexState_Set(-1)` | `Fog_Apply` | matching | `TexState_Reset` (tentative) |
| `TexState_Set` | emit texture filter/persp/TLUT/on-off from `mode` where it differs from the cache | 29 draw functions + this TU + tu_25AE0 | matching | `TexState_Set` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `TexState_Reset` | `TexState_Reset` | tentative | emits default texture other-modes, invalidates the cache |
| `TexState_Set` | `TexState_Set` | tentative | caches and emits texture filter/persp/TLUT/gSPTexture |
| `gTexState` | `gTexState` | tentative | the cache those two keep |

## Proposed atlas changes

- `gTexState`: size `0x40`, type `s32[16]`; the sub-labels `D_800B4408`, `D_800B442C`,
  `D_800B4430`, `D_800B443C` are elements of it (C now references `gTexState[i]`); they can be
  deleted once the TU's `.data` is written in C.

## Toolchain / matching notes

- The cache copy must be a local `s32 state[16]` indexed with the same constants as the global; with
  scalars the frame and spills differ.
- The texturing choice is a `switch` (0x40 / 0x80), not `if / else if`.

## Identification pass

- TU name proposed: `src/game/gfx/texstate` (the TU is the texture state cache).
