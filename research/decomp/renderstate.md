# src/game/gfx/renderstate — render-state API (packed mode word → RDP/RSP state)

## Summary

A small render-state module: a packed mode word (built by `RenderState_Pack`) is decoded by
`RenderState_Set` into geometry mode, cycle type, color dither, texture generation, combine mode and
render mode, which `RenderState_Apply` emits into the display list (`gDisplayListHead`). Two helpers set
and restore the primitive-depth source. All 5 functions are C and match.

Evidence (all from the emitted F3DEX2 words; decoded with ultralib's `gbi.h`):

- `RenderState_Apply`: `gDPPipeSync`, `gSPClearGeometryMode` of every bit
  (`0xD940F9FA`), `gDPSetCycleType(state->cycleType)` (`0xE3000A01`), the two `Gfx` commands
  copied from the state (combine, render mode), `gSPSetGeometryMode(state->geometryMode)`
  (`0xD9FFFFFF`). It then resets `D_800A8818 = 0` and `D_800A8810/14`, `D_800A8870 = -1`
  (state caches; no other code references these labels directly).
- Mode word fields (`RenderState_Pack` packs, `RenderState_Set` unpacks):
  bit 0 lighting (`G_LIGHTING`), bit 1 smooth shading (`G_SHADING_SMOOTH`), bits 2–4 render-mode
  index, bits 5–7 combine index, bit 8 fog (`G_FOG` + `G_CYC_2CYCLE` and the fog tables), bits
  9–11 texture generation (1 = `G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR` with a 32×32 RGBA16 texture
  `gTexGenTexture`, `G_TP_PERSP`, `G_TF_BILERP`, `gSPTexture` scale `sTexGenScale` (0x7C0); 2 =
  `G_TEXTURE_GEN` with `Gfx_SetHiliteTile` (scrolling `gDPSetTileSize`), `gSPTexture(0x7C0)`,
  prim color `(0xAF,0,0xAF,0x12)`, the same buffer as a 32×32 I4 texture), bits 12–13 color
  dither (0 `G_CD_BAYER`, 1 `G_CD_MAGICSQ`, 2 `G_CD_NOISE`, 3 `G_CD_DISABLE`), bit 14 an eighth
  argument that `RenderState_Set` ignores. The base geometry mode is
  `G_ZBUFFER | G_SHADE | G_CULL_FRONT` (0x205).
- `.data` tables (kept as generated data):
  - `gCombineModes`: 7 `Gfx` 1-cycle combine modes: PRIMITIVE, SHADE, TEXEL0 (`G_CC_DECALRGBA`),
    TEXEL0×SHADE (`G_CC_MODULATERGBA`), (PRIM−SHADE)×TEXEL0+SHADE / TEXEL0 alpha, PRIM×TEXEL0,
    TEXEL0×PRIM.
  - `gCombineModesFog`: 8 `Gfx` 2-cycle (fog) combine modes: the same with `G_CC_PASS2` as cycle 2, one
    `G_SETOTHERMODE_L` word pair (`E200001C 00504240`, `G_RM_XLU_SURF`) in slot 5 and two
    1-cycle copies at 6/7. For render-mode index 2 with fog, the code uses
    `G_CC_MODULATEIDECALA, G_CC_PASS2` instead.
  - `gRenderModes`: 5 `Gfx` render modes, 1-cycle: `G_RM_AA_ZB_OPA_SURF`, `G_RM_ZB_XLU_SURF`,
    `G_RM_AA_ZB_TEX_EDGE`, a custom `0x0F0A0233`, `G_RM_ZB_CLD_SURF` (each with its `2` form).
  - `gRenderModesFog`: the fog versions: `G_RM_FOG_SHADE_A` + the cycle-2 forms of the same five
    (custom `0xCB020233` in slot 3).
  - `D_800A8790` (8 zero bytes before the first table) is unreferenced.
- Owned `.data` also holds `D_800A8810`, `D_800A8814`, `D_800A8818` (+4 pad), `D_800A8870`,
  `D_800A8874` (`s16`, 0), `sTexGenScale` (`u16` 0x7C0), then words up to the next TU.
- External data: `gTexGenMode` (`.data` of `src/game/core/memory`, set to the texture-gen mode 1 or 0),
  `gTexGenTexture` (`.data` of `src/game/core/main`, the texture buffer, also referenced from a display
  list at `0x800A8D0C`).
- Callers: `RenderState_Pack` from ~100 sites in ~25 TUs (npc, level, mojo, actors…; the result is
  stored for later `RenderState_Set` calls); `RenderState_Set`, `RenderState_SetPrimDepth` and `RenderState_ClearPrimDepth`
  from the draw code in `src/game/gfx/objdraw` (`Obj_SetDrawState`, `DrawScreenRect`) and
  `src/game/gfx/draw2d` (`DrawImage`, `DrawImageCI8`, `DrawGourBall`, `DrawScreenGourQuad`,
  `DrawScrollingPanorama`, `DrawTrailEffect`, `Text_PutChar`, …).

## Functions (ROM order)

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `RenderState_Apply` | emits a render state (`RenderState`), resets the state caches | `RenderState_Set` | matching | `RenderState_Apply` (tentative) |
| `RenderState_Pack` | packs 8 options into a mode word | ~100 sites | matching | `RenderState_Pack` (tentative) |
| `RenderState_Set` | decodes a mode word and emits it (texture setup, dither, combine, render mode) | tu_13540, tu_1FCA0 | matching | `RenderState_Set` (tentative) |
| `RenderState_SetPrimDepth` | `gDPSetPrimDepth(z, 0)` + `gDPSetDepthSource(G_ZS_PRIM)` | tu_13540, tu_1FCA0 | matching | `RenderState_SetPrimDepth` (tentative) |
| `RenderState_ClearPrimDepth` | `gDPPipeSync` + `gDPSetDepthSource(G_ZS_PIXEL)` | tu_13540, tu_1FCA0 | matching | `RenderState_ClearPrimDepth` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `RenderState_Apply` | `RenderState_Apply` | tentative | emits geometry/cycle/combine/render mode from a struct |
| `RenderState_Pack` | `RenderState_Pack` | tentative | bit packing mirrored by `RenderState_Set`'s unpacking |
| `RenderState_Set` | `RenderState_Set` | tentative | GBI words decoded above |
| `RenderState_SetPrimDepth` | `RenderState_SetPrimDepth` | tentative | `G_SETPRIMDEPTH`, `G_ZS_PRIM` |
| `RenderState_ClearPrimDepth` | `RenderState_ClearPrimDepth` | tentative | `G_ZS_PIXEL` |
| `gCombineModes` | `gCombineModes` | tentative | 1-cycle `G_SETCOMBINE` table |
| `gCombineModesFog` | `gCombineModesFog` | tentative | 2-cycle (fog) `G_SETCOMBINE` table |
| `gRenderModes` | `gRenderModes` | tentative | `G_SETOTHERMODE_L` render modes |
| `gRenderModesFog` | `gRenderModesFog` | tentative | fog render modes |
| `RenderState` | `RenderState` | tentative | `{combine, renderMode, geometryMode, cycleType}` |
| TU `src/game/gfx/renderstate` | `src/game/gfx/renderstate` | tentative | whole TU is this API (no file-name string) |

## Proposed atlas changes

- Delete the split labels `D_800A879C`, `D_800A87D4`, `D_800A8824`, `D_800A884C`: they are the
  second word (`w1`) of the tables above, accessed as `table + 4` (the C copies whole `Gfx`
  entries). Removing them changes the generated data files only.
- Sizes: `gCombineModes` 0x38 (7 `Gfx`), `gCombineModesFog` 0x40 (8 `Gfx`), `gRenderModes` 0x28,
  `gRenderModesFog` 0x28, `D_800A8810`/`D_800A8814`/`D_800A8870` 0x4, `D_800A8818` 0x4 (+4 pad),
  `sTexGenScale` 0x2.
- New struct `RenderState` in `include/types/gfx.h` (0x18 bytes, `SIZE_ASSERT`).
- Added `extern s32 gTexGenMode` to `memory.h`, `extern u8 gTexGenTexture[]` and
  `Gfx_SetHiliteTile(void)` to `tu_19450.h`.

## Toolchain / matching notes

- `RenderState_Set` needs an unused `s32[2]` (frame 0x48) and the render-mode/combine indices
  extracted into one pair of locals and copied to another pair right before the texture
  switch (`renderMode = renderModeBits; combine = combineBits;`): the ROM computes them into
  `t0`/`a3` and moves them to `s1`/`s2` in branch delay slots. Without the copies the
  function is 2 instructions short; placing the copies elsewhere changes the allocation.
- The GBI macros with `gDisplayListHead++` as `pkt` (`gDPLoadTextureBlock`, `gDPLoadTextureBlock_4b`,
  `gDPSetCombineMode(&state.combine, ...)`) reproduce the code exactly.
- No version differences (all four versions `same` in `research/version_map`).

## Identification pass (data)

- `sTexGenScale` → `sTexGenScale` (`gSPTexture` scale of texture-generation mode 1). `D_800A8810`,
  `D_800A8814`, `D_800A8818`, `D_800A8870` are only reset by `RenderState_Apply` and never read:
  no name.
