# src/game/gfx/lights — scene lights setter

## Summary

One function that copies a 15-word lighting block into the two scene lights and the ambient
color used by `Gfx_BeginFrame` (src/game/core/main): `gSPLight(&gLight1[buf], 1)`,
`gSPLight(&gLight2[buf], 2)`, `gSPLightColor(LIGHT_3, gAmbientColor)`.

- Layout of the block (`s32[15]`, the callers pass `gSceneLights`): `[0..2]` ambient r, g, b
  (packed into `gAmbientColor` as `r << 24 | g << 16 | b << 8`), `[3..5]` light 1 direction,
  `[6..8]` light 1 color, `[9..11]` light 2 direction, `[12..14]` light 2 color. Both display list
  buffers of each light are written; `col` and `colc` get the same color.
- Callers: `Level_SetupEnvironment` (level, after filling `gSceneLights` per area) and
  `Sky_Draw` (tu_13540).
- No data of its own; the TU is one function plus padding (`.text` 0x27150–0x272F0).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Lights_Set` | set lights 1/2 and the ambient color from a 15-word block | `Level_SetupEnvironment`, `Sky_Draw` | matching | `Lights_Set` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Lights_Set` | `Lights_Set` | tentative | writes the `Light` globals drawn by `Gfx_BeginFrame` |
| `gSceneLights` | `gSceneLights` | tentative | `s32[15]` block passed here |

## Proposed atlas changes

- The labels `gLight1+0x1`…`gLight2+0x1A` (bytes of `gLight1[2]`/`gLight2[2]`, `Light`) are
  field addresses, not symbols; their `tu` column is blank.
- New header `src/game/gfx/lights.h`.

## Toolchain / matching notes

- The two directions are loaded into locals before the stores (the ROM loads them once per
  light and stores them twice); the colors are re-read for every buffer, so they stay
  `params[i]`. `colc = col = value` gives the ROM's store order (col first).

## Identification pass

TU name proposed: `src/game/gfx/lights` (its only function is `Lights_Set`).
