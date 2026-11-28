# `src/game/world/setup` (us 0x272F0-0x27750, 7 functions)

## Summary

A small grab-bag of setup helpers between `vecmath` and `fade`: frame start (font + fog
display list commands), resets of global level state, and creators of a few fixed object types.
6 of 7 functions match in all four versions; `Game_InitGlobals` is `NON_MATCHING` (see below).

Evidence for the fog globals: `Fog_Apply` emits exactly `gDPSetFogColor(r, g, b, 255)`
(`0xF8000000`, with `gFogR`, `gFogG`, `gFogB` as r/g/b, read as their low bytes,
which is why splat made labels at +3) and `gSPFogPosition(gFogNear, 1000)` (`0xDB080000`,
`128000 / (1000 - min)`, `(500 - min) * 256 / (1000 - min)`), only when `gFogEnabled == 1`.
`Game_InitGlobals` resets them to fog on, colour (0, 0, 0x40), start 992; `Level_SetupEnvironment`
also writes all four.

No `.data`/`.bss`; `.rodata` is the pooled `1.0f` of `Game_InitGlobals` (`D_80001870`, 4 bytes + pad).

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Game_Init` | `Memory_Init()` (memory), then `Game_CreateBaseObjects()` | `mainproc` | matching | — |
| `Game_CreateBaseObjects` | creates the objects of types 5, 6, 7 (`SaveMenu_Create`, `func_8000BE98`, `Camera_Create`) | `Game_Reinit` | matching | — |
| `Obj_CreateModel(slot)` | `Obj_Create(1)` drawing model slot `slot`: update `Obj_DrawModel`, `unk_17C = ModelSlot_GetDL(slot)` (model slot data), `unk_10 = slot`, `unk_A4 = -1`, `unk_14 = RenderState_Pack(0,1,0,2, fog on, 0,1,0)` flags; returns the object | 30 callers (`FrontEnd_Init`, `Level_SetupEnvironment`, `Mojo_LoadLevel`, …) | matching | `Obj_CreateModel` (tentative, weak) |
| `Obj_CreateGeneric` | `Obj_Create(0x47, 0, 0, 0)` | 19 callers (`FrontEnd_Init`, `Mojo_LoadLevel`, `StoryPicture_Init`, …) | matching | — |
| `Fog_Apply` | `Text_SetFont(0)`; fog colour + position commands when fog is on; `TexState_Reset()` | `mainproc`, `Frame_Advance`, `fatal_error` | matching | `Fog_Apply` (tentative) |
| `Game_ResetProgress` | `gPlayerHealthByType = 2000`, `gPlayerHealthByType+0x4 = gPlayerHealthByType+0x8 = 1500`; clears the 0x170-byte block `gDialogVars` (dialog bss), sets three of its words to -1 | `GameOver_Update`, `FrontEnd_MenuUpdate` | matching | — |
| `Game_InitGlobals` | resets fog and ~35 level globals, fills `gDialogFaceRsc` (0x74 bytes) with 0xFF, calls `Game_ResetProgress` | `mainproc` | NON_MATCHING: memset prototype + one store scheduled early | — |

## PAL difference (for `docs/version_diffs.md`)

- `Game_InitGlobals`: PAL also clears `gInteractIconReady` (last, after `gCameraPreset = 0`), a PAL-only
  word in `tu_0A450`'s `.bss` that PAL's `Dialog_LoadByName`/`DisplayDialog`/`Hud_Update` set
  and read (a dialog flag added with the PAL dialog changes).

Written as `#if defined(VERSION_PAL) gInteractIconReady = 0; #endif`; the NON_MATCHING C has the same
3 diffs in us and pal (the PAL store lands in the right place).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `gFogEnabled` | `gFogEnabled` | tentative | `Fog_Apply` emits fog commands only when 1; also passed as a flag to `RenderState_Pack` |
| `gFogNear` | `gFogNear` | tentative | `gSPFogPosition(min = gFogNear, max = 1000)` |
| `gFogR` | `gFogR` | tentative | `gDPSetFogColor` red |
| `gFogG` | `gFogG` | tentative | green |
| `gFogB` | `gFogB` | tentative | blue |
| `Fog_Apply` | `Fog_Apply` | tentative | see above (also selects font 0; weak, mixed purpose) |
| `Obj_CreateModel` | `Obj_CreateModel` | tentative | creates a type-1 object with model slot data and a draw callback (weak) |

## Proposed atlas changes

- Delete rows `D_800BDE5F`, `D_800BDE17`, `D_800BDE0F`: low bytes of the s32 fog colour words
  (byte loads of `x & 0xFF`), no references left.
- `memset` (`string.h` + `src/game/core/string.c`): `c` should be `s32`, not `char`. The ROM's
  callers pass -1 (`addiu $a1, $zero, -1`), which an unsigned-`char` prototype makes 0xFF;
  `memset` itself still matches with `s32 c` (checked with `compare_func`). With that change
  `Game_InitGlobals` is down to one scheduling difference.
- `gDialogVars` (dialog `.bss`): a 0x170-byte block; `gDialogVars+0x6C` (+0x6C), `gDialogVars+0xB8` (+0xB8),
  `gDialogVars+0xBC` (+0xBC), `gDialogVars+0xC0` (+0xC0), `gDialogVars+0xD8` (+0xD8) lie inside it (their `tu`
  column is blank; they belong to `src/game/ui/dialog`). `gDialogFaceRsc`: 0x74 bytes.
- `Object` (`types/object.h`): split pads (no layout change): `unk_08` (s32), `unk_14` (s32,
  flags from `RenderState_Pack`), `unk_A4` (s32), `unk_17C` (`void *`, model slot data from
  `ModelSlot_GetDL`).
- Headers touched: `tu_272F0.h` (new), `dialog.h` (new, data only), `save.h` (new:
  `SaveMenu_Create`), `tu_17620.h` (new: `RenderState_Pack`), `tu_23C40.h` (new: `TexState_Reset`),
  `tu_7A8B0.h` (new: `gSpellEffectCount`), `tu_13540.h` (new), `tu_1FCA0.h` (new), `resource.h`
  (`Resource_Load`, `ModelSlot_GetDL`), `tu_0A450.h` (`gCurrentArea`, `gPlayerHealthByType/454/458`,
  `gCameraRestorePending`, `gPlayerSwitchState`, `gDemoPlaying`, `gFrameCount`, `gFogEnabled`, `gMnemAimTarget`,
  `gWarpActive`, `func_8000BE98`, `Camera_Create`), `tu_19450.h`. Globals with a blank `tu`
  column are `extern` in `tu_272F0.c` (`gProjScale` is also declared, as projection scale, by
  another worker in `tu_0A450.h`).

## Toolchain / matching notes

- `gDPSetFogColor` with s32 variables reproduces the ROM's `lbu` of the low byte.
- Floats: `gWeatherDrift = gWeatherDrift+0x4 = gWeatherDrift+0x8 = 0.0f;` gives the ROM's `mtc1 $zero` +
  `swc1` (three separate `= 0.0f` become `sw $zero`).
- `Game_InitGlobals` blockers: (1) memset's `char c` (above); (2) the store of 1 to `gFogEnabled`:
  placing `gFogEnabled = 1;` right after `gFogB = 0x40;` gets the register allocation
  right (1 in `$v1`, -1 in `$v0`) but the scheduler then emits that store before the four zero
  stores (`gFrameCount`, `gSystemStringsLoaded`, `gFogR`, `gFogG`); in source order (after
  them) the two stores of 1 are hoisted together. Tried: every position of that statement and
  of each zero store, the fog group in all orders, chained assignments; best is 2 diffs
  (3 with the memset prototype).

## Identification pass

No TU name proposed: fog commands, global resets and three unrelated object creators share no
purpose a name could carry. `Obj_CreateModel` → `Obj_CreateModel`, `Fog_Apply` → `Fog_Apply`
(both tentative). `Obj_CreateGeneric` creates an empty type-0x47 object (callers fill it in).

## Naming pass (remaining placeholders)

- `Game_Init`: `Memory_Init()`, then `Game_CreateBaseObjects()`. Called once, by
  `mainproc`, after `Rsc_LoadIndex` and before `Game_InitGlobals`.
- `Game_CreateBaseObjects`: creates the objects every game needs: the save menu
  (type 5, `SaveMenu_Create`, which runs the boot screens), a type-6 object (`func_8000BE98`) and
  the camera (type 7, `Camera_Create`). Callers: `Game_Init` (boot) and `Game_Reinit` (after
  `Game_Reset` destroys all objects on a restart, with `ModelSlots_Clear`).
- `Obj_CreateGeneric`: `Obj_Create(0x47, 0, 0, 0)`. Type 0x47 is tested nowhere;
  its 21 callers (effects ×12, level ×5, game ×2, dialog, mojo ×2) set their own update/draw and
  position, and `GlowDisc_Create` resets `type` to 0x47 anyway. Name after `Obj_CreateModel`.
- `Game_ResetProgress`: per-type player health 2000/1500/1500
  (`gPlayerHealthByType`) and `gDialogVars` cleared (warp targets -1). Both are fields of a save slot
  (`SaveSlot.health`, the dialog block). Callers: `FrontEnd_MenuUpdate` state 7 when the chosen slot
  is empty (new game) and `GameOver_Update` before returning to the front end (area 0x2C).
- `Game_InitGlobals`: called once, by `mainproc`, at boot. Fog defaults (on, colour
  (0, 0, 0x40), near 992), far plane 25000, `gCurrentArea` 44, ~35 level/dialog/weather/demo
  globals, `gDialogFaceRsc` filled with -1, then `Game_ResetProgress`.
