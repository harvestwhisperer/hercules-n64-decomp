# `src/game/gfx/draw2d` (us 0x1FCA0-0x23C40, 26 functions)

## Summary

2D drawing: bitmap-font text, screen-space image blits (texture rectangles), the dissolve fade,
TLUT alpha helpers and one camera-facing 3D sprite. Everything writes F3DEX2 commands to
`gDisplayListHead` with ultralib's `gbi.h` macros and goes through `RenderState_Set` /
`TexState_Set` (`renderstate`, `tu_23C40`). 22 of 26 functions match; 4 are `NON_MATCHING`
(differences in register allocation or scheduling only).

Evidence:

- Text: `"Bad fontid:%d\n"` (`Text_SetFont`). Two font descriptors in `.data`
  (`gFont0`, `gFontDigits`, `{s16 width, height, unk_4; u8 *glyphs; void (*putChar)(u8)}`,
  new type `Font`): font 0 is 16x12 I8 cells starting at `' '` (`gFont0Glyphs`, 108
  glyphs, 109 in PAL), font 1 is 8x10 digit cells (`gFontDigitsGlyphs`, 14 glyphs for
  `' ' '+' '-' '/' '0'-'9'`, 0x460 bytes = 14 x 8 x 10, data owned by this TU). The first row of
  each cell marks the glyph width (`Font_MeasureGlyphs` stores one past the first set pixel). The
  glyph cell is loaded with `gDPLoadTextureBlock` (`G_IM_FMT_I`, 8-bit), skipping that marker row,
  and drawn with `gSPTextureRectangle` in the prim color (`(PRIM - 0) * TEXEL0`). Cursor
  `gTextX/68`, glyph widths `gGlyphWidths[256]`, current font `gFontId` (`.bss` of another
  TU; `tu_272F0` resets it to -1). Callers: dialog, save menus, pause, front end, HUD
  (`tu_0A450/Hud_Update`), credits.
- Images (resources in `docs/resources.md`): CI8 + 256-color TLUT (`gDPLoadTLUT_pal256`,
  `G_TT_RGBA16`) drawn in strips that fit TMEM (2048 texels for CI8 and RGBA16, 1024 for RGBA32),
  at a prim depth (`RenderState_SetPrimDepth`), render mode `G_RM_ZB_XLU_SURF`. `RscImage`
  (`types/rsc.h`) headers for RGBA images; CI8 images are headerless.
- The dissolve (`Dissolve_Update`): 64x32 CI8 pattern tiled 5x8 over the screen with random tile
  offsets (`RandRange`) every frame; its TLUT alpha bits are switched one entry at a time
  (`sDissolveStep` counter, alpha compare threshold 100). Used only by `fade`.
- `Draw3DSpriteTex32x32x32Max`: own `"Draw3DSpriteTex32x32x32Max() no more vtxs. Used:(%d)\n"`
  string; vertices from the per-frame stack in `src/game/core/memory` (`DynVtx_Begin`,
  `gDynVtx`, `DynVtx_Commit`), like the `Draw*` functions in `tu_13540`. Called only by
  `tu_7A8B0` (6 object draw callbacks).

TU name: the code is a 2D drawing / text module; no file-name string. Proposed (tentative)
`src/game/gfx/draw2d` (or `src/game/text` if the coordinator prefers naming by its first, largest
part; the 3D sprite is the odd one out).

## Functions (ROM order)

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Text_SetFont` | selects font 0/1 (descriptor copied to the current-font globals), measures glyph widths; `fatal_error` otherwise | dialog, level `FrontEnd_Draw`, main, pause, save, tu_0A450, tu_272F0 | matching (PAL `#if`) | (already `Text_SetFont`) |
| `Text_Puts` | `gTextCharFunc` for each char | dialog, level, main, save, tu_0A450 | matching | — |
| `SetPrimColor` | `gDPSetPrimColor(0, 0, r, g, b, a)` | dialog, level, save, tu_13540, tu_3E260, this TU | matching | `SetPrimColor` (tentative) |
| `Text_SetColor` | text color r, g, b (globals `gTextR/E4/E0`) + prim color, alpha 255 | pause, save | matching | `Text_SetColor` (tentative) |
| `Text_SetColorAlpha` | same with alpha | fade | matching | `Text_SetColorAlpha` (tentative) |
| `Text_SetColorRGBA` | identical copy of `Text_SetColorAlpha` | main, pause, save, tu_0A450, `DrawI8Mask` | matching | — (duplicate) |
| `Text_GetWidth` | string width in pixels (sum of glyph widths, chars `' '`..`'~'`) | dialog `Dialog_LayoutText`, level `Credits_Draw`, `Text_PutsCentered` | matching | `Text_GetWidth` (tentative) |
| `Font_MeasureGlyphs` | glyph widths from each cell's first row | `Text_SetFont` | matching | `Font_MeasureGlyphs` (tentative) |
| `Text_PutsCentered` | moves the cursor left by half the width, then as `Text_Puts` | pause, save, tu_0A450 | matching | — |
| `Text_SetPos` | sets the text cursor | 9 TUs | matching | `Text_SetPos` (tentative) |
| `Text_PutChar` | draws one character (the only `putChar` of both fonts, called through `gTextCharFunc`) | via pointer | matching | `Text_PutChar` (tentative) |
| `Text_PutInt` | decimal number, `'-'` first when negative | save, tu_0A450 | matching | — |
| `DrawScrollingTile` | full-screen 320x256 rectangle of a 32x32 RGBA16/32 image, wrapped, scrolled (+3, -2 per call, `sTileScrollS/58`) | save (`0x400, 0x400, 0x7FFF`; 4th arg unused) | matching | `DrawScrollingTile` (tentative) |
| `DrawI8Mask` | 64x64 I8 image window (x0,y0)-(x1,y1) stretched over 320x240, black where intensity passes alpha 100 | fade (`Fade_DrawEmblem`) | matching | `DrawI8Mask` (tentative) |
| `Dissolve_Update` | dissolve: cmd 1 start, 0 step + draw, 2 draw, 3 reset; returns 1/2 when done | fade | NON_MATCHING: register allocation (ROM spills the result to the stack, keeps 0x04000400 in `$fp`) | `Dissolve_Update` (tentative) |
| `Tlut_SetAlphaAll` | sets the alpha bit of all 256 TLUT colors | level, pause, save, tu_0A450 | matching | `Tlut_SetAlphaAll` (tentative) |
| `Tlut_ClearAlphaAt` | clears the alpha bit of one color, sets it on the others | dialog, pause, tu_0A450, tu_6BA50, tu_72FD0 | matching | `Tlut_ClearAlphaAt` (tentative) |
| `Tlut_SetAlphaOnly` | sets the alpha bit of one color, clears it on the others | level `FrontEnd_LanguageMenuUpdate` | matching | `Tlut_SetAlphaOnly` (tentative) |
| `Tlut_ClearAlphaAll` | clears all alpha bits; colors 0x0000/0x0001 become 0 | none found (unreferenced) | matching | `Tlut_ClearAlphaAll` (tentative) |
| `DrawImageCI8Plain` | CI8 image, rows `firstRow..+rows`, at prim depth `depth*8`; returns width | dialog, save, tu_0A450 | matching | `DrawImageCI8Plain` (tentative) |
| `DrawImageCI8Scaled` | same at scale 0.5/1/2 (texture steps 2/1/0.5); returns width | tu_0A450 `Hud_Update` | NON_MATCHING: two stack-argument loads (width, scale) swapped in the prologue | `DrawImageCI8Scaled` (tentative) |
| `DrawImageCI8` | `DrawImageCI8Plain` with `u8 color[4]`: alpha < 255 sets prim color and texel alpha x prim alpha; returns width | level, pause | NON_MATCHING: two stack-argument loads (width, color) swapped in the prologue | (already named) |
| `DrawImagePlain` | RGBA16/32 `RscImage`, rows, prim depth z (not scaled), zoom 0/1; returns width | dialog, tu_0A450 | matching | `DrawImagePlain` (tentative) |
| `DrawImage` | same, texels x prim color `color[4]` (always) | level, pause, tu_0A450 | matching | (already named) |
| `Draw3DSpriteTex32x32x32Max` | double-sided textured quad (CI4 + TLUT, RGBA16, RGBA32) turned by the object's angles; see code comment for fields | tu_7A8B0 (6) | matching | (named) |
| `DrawScrollingPanorama` | 512x152 CI8 title panorama in 38 strips of 4 rows, s scroll +2 per frame (`sPanoramaScrollS`) | level `FrontEnd_Draw` | NON_MATCHING: the ROM hoists the 0x04000400 texture-rectangle word out of the loop | (already named) |

Object fields used by `Draw3DSpriteTex32x32x32Max` (no changes made to `Object`): `unk_18` alpha
override / visibility (> 0), `unk_1C` image resource, `unk_2C/30/34` color r/g/b (low byte),
`unk_38` alpha (low byte, also must be > 0), `unk_3C` distance divisor for scale mode -99,
`unk_58` view-axis cull range (0 = none), `unk_5C` origin at the bottom edge, `unk_60` passed to
`RotMat_Load`, `unk_4/8/C` angles (u16), `scale[3]`.

Findings worth a look elsewhere:

- CI4 sprites load their TLUT from address 0 (`gDPLoadTLUT_pal16(0, NULL)` in
  `Draw3DSpriteTex32x32x32Max`): the ROM stores literal 0.
- The TLUT functions return/keep `u16` colors through an `s32` temporary (that is what produces
  the ROM's `and` with -2 in a register instead of `andi 0xFFFE`).
- `DrawImageCI8Plain`, `DrawImageCI8Scaled`, `DrawImageCI8`, `DrawImagePlain`, `DrawImage` all return the
  image width (`$v0 = width`); callers ignore it.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `SetPrimColor` | `SetPrimColor` | tentative | single `gDPSetPrimColor` |
| `Text_SetColor` | `Text_SetColor` | tentative | stores text color globals + prim color |
| `Text_SetColorAlpha` | `Text_SetColorAlpha` | tentative | same with alpha |
| `Text_GetWidth` | `Text_GetWidth` | tentative | sums glyph widths; used to center text |
| `Font_MeasureGlyphs` | `Font_MeasureGlyphs` | tentative | fills glyph widths for `Text_SetFont` |
| `Text_SetPos` | `Text_SetPos` | tentative | sets cursor read by the char drawer |
| `Text_PutChar` | `Text_PutChar` | tentative | draws one glyph, advances cursor; `putChar` of both fonts |
| `DrawScrollingTile` | `DrawScrollingTile` | tentative | 32x32 wrapped full-screen rectangle, scroll globals |
| `DrawI8Mask` | `DrawI8Mask` | tentative | I8 alpha-threshold mask over the screen |
| `Dissolve_Update` | `Dissolve_Update` | tentative | dissolve state machine (fade kind 1) |
| `Tlut_SetAlphaAll` | `Tlut_SetAlphaAll` | tentative | ORs bit 0 of 256 colors |
| `Tlut_ClearAlphaAt` | `Tlut_ClearAlphaAt` | tentative | behaviour |
| `Tlut_SetAlphaOnly` | `Tlut_SetAlphaOnly` | tentative | behaviour |
| `Tlut_ClearAlphaAll` | `Tlut_ClearAlphaAll` | tentative | behaviour |
| `DrawImageCI8Plain` | `DrawImageCI8Plain` | tentative | `DrawImageCI8` without color |
| `DrawImageCI8Scaled` | `DrawImageCI8Scaled` | tentative | `DrawImageCI8` with scale |
| `DrawImagePlain` | `DrawImagePlain` | tentative | `DrawImage` without color |
| `gTextCharFunc` | (keep) | tentative | |
| `gFontId` | `gFontId` | tentative | compared/stored by `Text_SetFont`, reset to -1 by tu_272F0 |
| `gFont0` | `gFont0` | tentative | font descriptor (16x12) |
| `gFontDigits` | `gFontDigits` | tentative | font descriptor (8x10 digits) |
| `gFontDigitsGlyphs` | `gFontDigitsGlyphs` | tentative | 14 8x10 I8 cells, pointed to by `gFontDigits` |
| `gFont0Glyphs` | `gFont0Glyphs` | tentative | pointed to by `gFont0` |
| `gGlyphWidths` | `gGlyphWidths` | tentative | 256 bytes, filled by `Font_MeasureGlyphs` |
| `gFontGlyphs` | `gFontGlyphs` | tentative | current font cells |
| `gTextX` / `gTextY` | `gTextX` / `gTextY` | tentative | cursor |
| `gFontWidth` / `gFontHeight` | `gFontWidth` / `gFontHeight` | tentative | current cell size |
| `gTextR` / `gTextG` / `gTextB` | `gTextR` / `gTextG` / `gTextB` | tentative | text color setters |
| `Font` | `Font` | tentative | "Bad fontid" + layout |
| TU `src/game/gfx/draw2d` | `src/game/gfx/draw2d` | tentative | text + 2D blits + dissolve (behaviour only) |

## Proposed atlas changes

- `gFont0` and `gFontDigits`: size 0x10, type `Font`; delete the field labels
  `gFont0+0x2`, `gFont0+0x4`, `gFont0+0x8`, `gFont0+0xC`, `gFontDigits+0x2`, `gFontDigits+0x4`,
  `gFontDigits+0x8`, `gFontDigits+0xC` (the C reads them as struct members; they stay as labels in the
  generated `.data` only).
- `gFontDigitsGlyphs`: size 0x460 (`u8[14][10][8]`). `gGlyphWidths`: `u8[256]`.
- `gFontHeight` is a 0xC label: only its first word (font height) is read; the next two words
  (4, 10) and `D_800B43C0`'s trailing words (0, 0, 0xFF, 0xFF, 0.25f) are unreferenced.
- `.rodata` now emitted by the compiler (no labels in the build): `D_80001510` ("Bad fontid"),
  `D_80001528` (sprite string), `D_80001560/64/68` (-99.0f, pi, 32768.0f + pad). `D_80001520/24`
  (0.5f, 2.0f) stay in `DrawImageCI8Scaled`'s asm while it is `INCLUDE_ASM`.
- `gFontId` is declared `extern` locally in both `tu_272F0.c` and here; it would belong in
  its owner's header once that `.bss` owner is known.
- `Tlut_ClearAlphaAll` has no reference anywhere in us (dead code).

## Version differences

- `Text_SetFont`: font 0 has 109 glyphs in PAL, 108 elsewhere (`FONT0_GLYPHS`). Line for
  `docs/version_diffs.md`: "`Text_SetFont` (tu_1FCA0): PAL measures 109 glyphs of font 0 (us,
  p1999, p2000: 108)." No other function of this TU differs.

## Toolchain / matching notes

- Constants held in locals that cross a basic block keep the ROM's unfolded code: `width = 320;
  height = 256;` before a `switch` (`DrawScrollingTile`), `width + 1` as a divisor gives the ROM's
  `div` instead of a reciprocal multiply (`DrawI8Mask`), `width`, `lines`, `count` set at the
  top of `DrawScrollingPanorama`.
- A load + store of a global with no visible change (`gTextY`) is `y += dy` with a local
  `dy = 0`; gcc drops `D = D` and `D += 0`.
- `Font_MeasureGlyphs`: inner `while` (not `for`) so the "found" branch is not predicted taken
  (`beqz` with the fall-through filling the delay slot); `&glyphs[i * size]` instead of a second
  induction variable.
- `Text_PutChar` takes `u8 c` (no `andi` in the callee; callers mask).
- TLUT alpha: `s32 color = tlut[i] & ~1; tlut[i] = color;` gives `and` with -2 in a register.
- `(y + (h - 1)) << 2` vs `(y - 1 + h)`: only the first matches the ROM's operand order.
- Offsets in bytes: `width * (lines << 1)` gives the ROM's `sll` then `mult` order.
- Draw functions returning `width` show up as `addu $v0, $s0, $zero` before the epilogue.
- The prologue swap in `DrawImageCI8` / `DrawImageCI8Scaled` (last stack argument loaded before
  `width`) did not change with K&R definitions or local copies.

## Identification pass (data)

- `gFont0`/`gFontDigits` 0x10 each (`Font` → `Font`), `gFontDigitsGlyphs` 0x460,
  `gGlyphWidths` 0x100. `Font.unk_4` (10 for font 0, 99 for the digits) is copied to `D_800B43C0`
  and never read.
- `gFontId` is declared once, in `draw2d.h` (`tu_272F0` resets it to -1).
- Statics named in the rename map: dissolve state `sDissolveStep/Image/Tlut/Dir/Speed`
  (`sDissolveStep..50`) and tile offsets `sDissolveOfsS/T` (`sDissolveOfsS/EA`); scrolls `sTileScrollS/T`
  (`sTileScrollS/58`, `DrawScrollingTile`), `sPanoramaScrollS/T` (`sPanoramaScrollS/F0`).

## Object views

`Draw3DSpriteTex32x32x32Max` reads its sprite through `vars.sprite` (`types/vars_effect.h`); the
word `frame` (0x3C) doubles as the distance divisor when scale x is -99 (no object found using it).

## Naming pass (remaining placeholders)

- `Text_SetColorRGBA` (tentative): byte-for-byte the same body as
  `Text_SetColorAlpha` (`gTextR/G/B` + `SetPrimColor(r, g, b, a)`). Callers: `fatal_error` (main),
  `RegionLockout_Draw` (save), `Hud_Update` and its element counts (game, black shadow then white
  text), `DrawI8Mask`. A duplicate function; the name only has to differ from its twin.
