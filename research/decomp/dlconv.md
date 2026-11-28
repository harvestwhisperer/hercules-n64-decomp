# src/game/gfx/dlconv — unused command-stream → F3DEX2 display-list converters

## Summary

Five functions, all matching in every version (identical code in us, p1999, p2000, PAL;
`research/version_map/us_*.tsv` kind `same`). Each one translates a stream of 16-bit commands
(`0x7000 + n`, operands are signed halfwords) into an F3DEX2 display list and returns the end of
the list. The m2c guess is confirmed; decoded with the SDK GBI macros (`-DF3DEX_GBI_2`), every
function compiles to the ROM bytes:

| Command | Operands | Output |
|---|---|---|
| `0x7000` | — | `gSPEndDisplayList`, return |
| `0x7003` | a b c | `gSP1Triangle(a, b, c, flag a)`; in 3 of 5 functions a directly following `0x7003` d e f is merged into one `gSP2Triangles` |
| `0x7004` | a b c d | `gSP1Quadrangle(a, b, c, d, flag a)` (G_QUAD) |
| `0x7012` | i | per function: light color, texture load, or skipped (below) |
| `0x7013` | n | `gSPVertex(&vtx[next], n, 0)`, then sets the alpha byte (`v.cn[3]`) of those n vertices, and advances `next` by n |
| other | — | ignored (jump-table entries 1, 2, 5..17 go back to the loop) |

Triangle indices are used as-is (no base offset; each `0x7013` reloads the vertex cache at 0).
The flag of every triangle is its first vertex, the same convention as `Model_Convert`
(`gSP1Triangle(dl++, a, b, c, a)`).

**No callers in any version.** No `jal` to any of the five functions, no `%hi/%lo` reference, and
no word in any of the four ROMs equals one of their addresses (or `sDlConvLightColors`), so this is dead code
that was linked in. Its only external links are two resource helpers that are themselves used only
from here: `TexList_GetData(i)` (`rsc_get_data(gTexList[i][0])`, the texture) and
`TexList_GetRenderClass(i)` (`gTexList[i][1] & 7`, the texture's render class); `gTexList` holds a
single zero entry in the ROM (`research/decomp/resource.md`). It looks like an earlier
model/terrain path that the `0x103` RSP model format and `Model_Convert` replaced
(`src/game/gfx/model`), but nothing in the ROM confirms that.

Per function:

- `DlConv_LightColor(cmd, vtx, dl)`: alpha 0x80, triangle pairing, `0x7012 i` = `gDPPipeSync`,
  lights 3 and 2 black (`gSPLightColor`, `G_MW_LIGHTCOL` offsets 0x30/0x34/0x18/0x1C), light 1 =
  `sDlConvLightColors[i & 3]` packed as `r << 24 | g << 16 | b << 8`.
- `DlConv_TexRGBA32(cmd, vtx, dl, texBase)`: alpha 0xA0, no pairing, `0x7012 i` = `gDPPipeSync` +
  `gDPLoadTextureBlock(TexList_GetData(i + texBase), RGBA, 32b, 32, 32, wrap, masks 5/5)`.
- `DlConv_TexRGBA16(cmd, vtx, dl, texBase)`: alpha 0x80, pairing, `0x7012 i` = the same load with
  `(i & 0x3F) + texBase` as RGBA16 32x32.
- `DlConv_TexRenderMode(cmd, vtx, dl, texBase)`: starts with `gDPSetRenderMode(G_RM_AA_ZB_OPA_SURF,
  G_RM_AA_ZB_OPA_SURF2)`; pairing; `0x7012 i` = RGBA16 32x32 load of `i + texBase`, then
  `TexList_GetRenderClass(i + texBase)` picks the render mode (0 `AA_ZB_OPA_SURF`, 1 `AA_ZB_TEX_EDGE`,
  2 `AA_ZB_XLU_SURF`), emitted only when it changes.
- `DlConv_Plain(cmd, vtx, dl)`: alpha 0x80, no pairing, `0x7012` operand skipped.

**Triangle-pairing quirk.** `DlConv_LightColor` and `DlConv_TexRGBA16` emit
`gSP2Triangles(dl++, a, b, c, d, e, f, a, d)`: the first triangle gets flag `d` and the second is
`(e, f, a)` with flag `d`, i.e. the arguments are passed as if the macro were `(v00, v01, v02, v10,
v11, v12, flag0, flag1)`. `DlConv_TexRenderMode` has the correct `gSP2Triangles(dl++, a, b, c, a, d, e,
f, d)`. Both are what the ROM computes (the flag tests in the generated code fold to the
argument that equals the flag).

## Data

- `.rodata`: only the five jump tables `jtbl_80000C90 .. jtbl_80000DD0` (20 words each, 0x190
  bytes = the TU's whole `.rodata` piece). They live in the functions' asm files, so there were no
  `INCLUDE_RODATA` stubs to remove; the C object's `.rodata` was checked word by word against the
  ROM (`0x1890..0x1A20`, identical after relocation).
- `.data` (`0x800A86F0..0x800A8790`, kept as the generated piece):
  - `D_800A86F0`: `{0xFF, 0xFFFFFFFF}`, unreferenced.
  - `sDlConvLightColors`: `s32[4][3]` light colors, all four entries `{200, 0, 0}` (red). Declared
    `extern s32 sDlConvLightColors[4][3]` in the `.c`; the split labels `sDlConvLightColors+0x4` and `sDlConvLightColors+0x8` are
    its elements `[0][1]` and `[0][2]` and are no longer referenced.
  - `0x800A8728..0x800A8790` (inside the `sDlConvLightColors+0x8` label today): unreferenced words, among them
    `gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE)` and `gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, ...)`
    pairs and `0x00220005`. Whether they belong to this object or to `src/game/gfx/renderstate` (whose
    data starts at `0x800A8790` with 8 unreferenced zero bytes) is not settled.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `DlConv_LightColor` | command stream → DL, light-color command | none | matching (all versions) | — |
| `DlConv_TexRGBA32` | command stream → DL, RGBA32 texture command, alpha 0xA0 | none | matching (all versions) | — |
| `DlConv_TexRGBA16` | command stream → DL, RGBA16 texture command (index & 0x3F) | none | matching (all versions) | — |
| `DlConv_TexRenderMode` | command stream → DL, RGBA16 texture command + render-mode switching | none | matching (all versions) | — |
| `DlConv_Plain` | command stream → DL, no texture/light command | none | matching (all versions) | — |

## Proposed renames

None. The behaviour is clear but nothing (strings, callers, another project) gives these
functions or the TU an original name; a descriptive TU name such as `src/game/gfx/dlconv` would be
purely invented. If a name is wanted later, all five share one purpose ("command stream to
display list") and differ only in the `0x7012` command.

## Proposed atlas changes

- `sDlConvLightColors`: size `0x30`, type `s32[4][3]` (light 1 colors, scope static).
- `sDlConvLightColors+0x4`, `sDlConvLightColors+0x8`: delete (elements of `sDlConvLightColors`); add a label at `0x800A8728`
  (size `0x68`) for the unreferenced rest of the object's `.data`, or move it to
  `src/game/gfx/renderstate` if that object turns out to own it.
- `TexList_GetData`, `TexList_GetRenderClass` (`src/game/core/resource`): their only callers are these unused
  functions, so they are dead too.
- No `docs/version_diffs.md` line (no version differences).

## Toolchain / matching notes

- **Loop-invariant constants (GCC 2.7 `loop.c`)**: writing the vertex alpha as a literal
  (`v.cn[3] = 0x80`) makes the inner loop hoist it, and when the outer loop hoists it again the
  `moved_once` rule doubles `insn_count` for every later candidate, so the constant `2` of the
  quadrangle flag test stayed un-hoisted (`addiu $v0, $zero, 2` instead of `$s2`). With a
  function-level `s32 alpha = 0x80;` the constant is an ordinary variable (`$s3`), the outer loop
  hoists `2`, and the functions match. In the functions that call out, the same variable gets no
  register and is rematerialised inside the loop (`addiu $t1, $zero, 0xA0` before the `sb`),
  which is also what the ROM has.
- Three loads into named locals (`red`, `green`, `blue`) and then `(blue << 8) | (green << 16) |
  (red << 24)` give the ROM's load order `[0] [1] [2]` with the OR order `[2] [1] [0]`.
- A separate index variable for `0x7012` (`idx = *cmd++ & 3`) keeps it in `$v1`; reusing the loop
  counter `i` moves it to `$a1`.
- `DlConv_TexRGBA16` compares the next command with `lhu` (`(u16)*cmd == 0x7003`), the other two
  pairing functions with `lh` (`*cmd == 0x7003`).
- `if (type == 1) { if (mode != type) ... }` gives the ROM's branches; `type == 1 && mode != 1`
  becomes `xori/sltiu/and` set-on-condition code. The `mode = n` store comes after the
  `gDPSetRenderMode`.
- `DlConv_TexRenderMode`: `vtxIndex = 0` after the first `gDPSetRenderMode` reproduces the prologue order.

## Identification pass

- TU named `dlconv` from behaviour (no string, caller or sibling evidence for these dead converters).
- `sDlConvLightColors` keeps no `size`: a 0x30 size makes splat's PAL auto label `D_800A8D48` collide
  with the us-named `D_800A8D48` of `src/game/core/main`.

## Naming pass (remaining placeholders)

Naming pass: the five converters get `DlConv_` names (the TU's tentative id) after the one
thing that tells them apart, the handling of command `0x7012`. All tentative: no caller, string or
other project names them.

- `DlConv_LightColor`: `0x7012 i` = `gDPPipeSync`, lights 3 and 2 black, light 1 =
  `sDlConvLightColors[i & 3]`; vertex alpha 0x80; pairs triangles. No callers.
- `DlConv_TexRGBA32`: `0x7012 i` = 32x32 RGBA32 load of `TexList_GetData(i + texBase)`;
  vertex alpha 0xA0; no pairing. No callers.
- `DlConv_TexRGBA16`: `0x7012 i` = 32x32 RGBA16 load of `(i & 0x3F) + texBase`;
  alpha 0x80; pairing. No callers.
- `DlConv_TexRenderMode`: as `DlConv_TexRGBA16` (index unmasked), plus a render-mode
  switch by the texture's class (`TexList_GetRenderClass`: opaque / texture edge / translucent) when it
  changes. No callers.
- `DlConv_Plain`: `0x7012` operand skipped (no texture, no light); alpha 0x80; no
  pairing. No callers.
