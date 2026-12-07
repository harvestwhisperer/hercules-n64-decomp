# `src/game/gfx/fade` (us 0x27750-0x27EE0, 6 functions)

## Summary

Screen fades. One state variable `gFadeState` (`.data`, 0..8) and one level `sFadeLevel`
(`.bss`, 0 = clear .. 255 = opaque). All 6 functions are C and byte-match in all four versions.

Three kinds of fade, started by `Fade_Start(out, kind)` and advanced/drawn once per frame by
`Fade_Update` (called from `tu_19450/Gfx_EndFrame`, the end-of-frame routine, just before the
display list is closed):

| state | meaning | per frame |
|---|---|---|
| 0 | none | level = 0 |
| 1 / 2 / 3 | to black / black / from black (kind 0) | level += or -= 4 * step (`gDeltaFrames`, max 17) |
| 4 / 5 | dissolve running / finished (kind 1) | `Dissolve_Update(0,0,0,0, 0)` steps, `(...,2)` draws |
| 6 / 7 / 8 | out / held / in with a full-screen quad (kind 2) | as 1-3, then `DrawScreenGourQuad(0,0,320,240, black with alpha = level)` |

For states 1-3 the level is drawn by `Fade_DrawBlack` (a black `gDPFillRectangle(0,0,319,239)`
with primitive alpha = level, `G_RM_CLD_SURF`, `G_CC_PRIMITIVE`) when it is below 10 or 255, or
at 246 and above (forced to 255 while drawing); in between, `Fade_DrawEmblem` draws resource 1489
(us), a 64x64 I8 image of a letter "H" (the Hercules emblem; checked by rendering the extracted
texels), scaled with the level, through `DrawI8Mask`. So a fade to black closes in through an
"H"-shaped mask.

The dissolve (kind 1) uses resources 1676 (64x32 CI8 "fade dissolve pattern") and 1675 (its
TLUT) through `Dissolve_Update` (`tu_1FCA0`), which switches the TLUT alpha bits one colour per
step; kind 1 also fades the music (`Audio_SetMusicFade(-(music volume / 14 or / 23))`, or
`Audio_FadeOut(23)` when `gDemoPlaying && gDemoEnded`) and plays effect 0x85. Kinds 0 and 2 call
`Audio_FadeOut(23)` when fading out.

Data owned: `gFadeState` (`.data` 0x800B4BC0, label 0xC bytes, only the first word used here),
`sFadeEmblemAngle` (f32, set to 0 and fed to 8 unused `sinf`/`cosf` calls), `sFadeLevel` (`.bss`,
0x40-byte piece, one s32 used). `.rodata`: the 4-byte zero initializer of `Fade_Update`'s
`u8 color[4]` (+4 pad) and its jump table; both now emitted by the compiler.

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Fade_Start(out, kind)` | starts/ends a fade of kind 0/1/2 (table above) | `Demo_Update`, `StoryPicture_Update`, `Story_Command`, `Warp_Update`, `Checkpoint_Restore`, `Area_Load`, `Area_ChangeStep`, `DevScreen_State`, `FrontEnd_MenuUpdate` | matching | `Fade_Start` (tentative) |
| `Fade_ResetDissolve` | resets the dissolve (`Dissolve_Update(pattern, tlut, 1, 48, 3)`), state 0 | `FrontEnd_LogoUpdate` | matching | `Fade_ResetDissolve` (tentative) |
| `Fade_DrawBlack` | black full-screen rectangle at the fade level | `Fade_Update` | matching | `Fade_DrawBlack` (tentative) |
| `Fade_Stop` | level 0, state 0 | `fatal_error` | matching | `Fade_Stop` (tentative) |
| `Fade_Update` | per-frame fade update and draw | `Gfx_EndFrame` | matching | `Fade_Update` (tentative) |
| `Fade_DrawEmblem` | draws the "H" emblem mask scaled by the level | `Fade_Update` | matching | `Fade_DrawEmblem` (tentative) |

## PAL differences (for `docs/version_diffs.md`)

All three are resource IDs, not timings or screen size: PAL's archive is shifted by -0x1F at
these entries (fewer dialog/strings entries before them, `tools/rsc.py diff us pal`); the
resources themselves are identical (same type and size in `research/assets/pal_rsc_types.tsv`).

- `Fade_Start`: dissolve resources 0x68C/0x68B (us) → 0x66D/0x66C (PAL) (pattern, TLUT).
- `Fade_ResetDissolve`: same resources, 0x68C/0x68B → 0x66D/0x66C.
- `Fade_DrawEmblem`: "H" emblem I8 image 0x5D1 → 0x5B2.

In C: one `#if defined(VERSION_PAL)` block of `RES_FADE_*` defines at the top of `fade.c`.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Fade_Start` | `Fade_Start` | tentative | sets `gFadeState` 1/3/4/6/8 by kind; starts dissolve/music fade |
| `Fade_ResetDissolve` | `Fade_ResetDissolve` | tentative | `Dissolve_Update` command 3, state 0 |
| `Fade_DrawBlack` | `Fade_DrawBlack` | tentative | black fill rectangle, alpha = level |
| `Fade_Stop` | `Fade_Stop` | tentative | level 0, state 0 (called by `fatal_error`) |
| `Fade_Update` | `Fade_Update` | tentative | state machine above, once per frame |
| `Fade_DrawEmblem` | `Fade_DrawEmblem` | tentative | draws the 64x64 "H" image |
| `sFadeLevel` | `sFadeLevel` | tentative | 0..255, alpha of every fade draw (scope: only fade uses it) |
| `sFadeEmblemAngle` | `sFadeEmblemAngle` | tentative | sin/cos argument, only fade uses it |

## Proposed atlas changes

- `gFadeState` (`.data` 0x800B4BC0): only the first word is used by this TU; size 4 (the next
  two words are unreferenced zero words).
- `sFadeLevel`: s32, size 4 (`.bss` piece is 0x40).
- `sFadeEmblemAngle`: f32, scope static.
- Local macros in `fade.c`: `RES_FADE_*` (resource IDs per version), `DISSOLVE_*` (commands of
  `Dissolve_Update`'s 5th argument: 0 step, 1 start, 2 draw, 3 reset) and `FADE_*` state values.
- Headers touched: `fade.h` (new), `tu_13540.h` (new: `Obj_DrawModel`, `DrawScreenGourQuad`),
  `tu_1FCA0.h` (new: `Text_SetFont`, `Text_SetColorAlpha`, `DrawI8Mask`, `Dissolve_Update`),
  `resource.h` (`Resource_Load`), `tu_0A450.h` (`gMusicVolume` music volume, `gDemoPlaying`),
  `tu_19450.h` (`gDeltaFrames`).

## Toolchain / matching notes

- The inner `switch (gFadeState)` of kinds 0 and 2 needs an explicit `case 0: break;`: GCC's
  case tree then has a left child and emits `if (x > 2) goto right; if (x >= 1) goto A;` as the
  ROM does. The `case 3: gFadeState = 3;` stores the switch register (`sw $v1`): CSE knows
  `x == 3` there, and cross-jumping shares that store with kind 2's `case 8`.
- `Fade_Update`'s switch has `case 0:` together with `default:` (jump table from 0, 9 entries).
  The final check needs nested `if`s (`if (state < 4) { if (state > 0) ... }`, and
  `if (level != 255) { if (level >= 10) { ...; return; } } Fade_DrawBlack();`): with `&&`/`||`
  GCC builds branchless setcc/range tests.
- `Fade_DrawEmblem`: `level -= 32; lo = -level; hi = level + 64;` matches; `level += 64; hi = level;`
  lets local-alloc move the single-use `hi = (float)level` after the 8 calls (f20/f22 lost).
- `u8 color[4] = {0, 0, 0, 0}` is copied from `.rodata` with `lwl/lwr` (cc1n64 puts the automatic
  aggregate initializer in `.rodata`); the full build confirms the `.rodata` bytes.
