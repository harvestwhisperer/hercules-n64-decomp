# `src/game/core/main` (us 0x19450-0x1B7A0, 26 functions + 3 nops of padding)

## Summary

The game's startup, main loop and frame (display list / graphics task) management. All 26
functions are C; all match in us, p1999 and p2000; in PAL all match except `mainproc`, which
stays `INCLUDE_ASM` for PAL only (readable PAL C under `NON_MATCHING`).

- **Threads** (libultra calls): `boot` (after the SN startup stub) runs `osInitialize` and starts
  the idle thread (id 1); `idle` starts the PI manager (`OS_PRIORITY_PIMGR`, 8 messages), the
  main thread (id 3, priority 14, `mainproc`) and the pre-NMI thread (id 25, `prenmi_proc`,
  `OS_EVENT_PRENMI` with message 669 = SGI `PRE_NMI_MSG`), then drops to priority 0 and spins.
  The .bss holds idle thread + 0x1000 stack, main thread + 0x2000 stack, PI messages/queue,
  pre-NMI thread + 0x400 stack, its queue (new stack rows `sIdleStack`, `sMainStack`, `sPreNmiStack`).
- **mainproc**: resource init (`SetAllocTag(0x10)`), framebuffers 0x80200000 / 0x80225800
  (`gFramebuffers`), saves NTSC LPN1 xScale/yScale, creates `gSched` with `OS_VI_MPAL_LPN1` on MPAL,
  `OS_VI_NTSC_LPN1` on NTSC, else **black screen forever (region lock)**; gamma off, dither
  filter on, `Audio_Init`, gfx client (`Gfx_InitClient`), `Rumble_Init`, then
  `"CODE TOO BIG"` if `main_BSS_END` > 0x801DA800 (the Z buffer address used by the frame start).
  Main loop: `Game_Update` per frame until `sRestartRequested` (restart), then
  `Game_Reset` (destroy objects, free level resources) + `Game_Reinit`.
- **Frame**: `Game_Update` (one game frame) ends with `Frame_Advance`: `Gfx_EndFrame` ends the
  display list (`gDPFullSync`/`gSPEndDisplayList`), writes back the cache, waits for the previous
  task (`Gfx_WaitFrame`, from the 2nd frame) and sends `ScTask sGfxTasks[fb]` with
  `SC_SWAPBUFFER`; `Gfx_BeginFrame` starts the next list (segments 0/1, pipeline mode, viewport,
  two static DLs `sRdpInitDL`/`sRspInitDL`, 2 lights + ambient, clip ratio, scissor 320x240,
  Z-buffer geometry mode, 256-colour TLUT `sFrameTlut`, Z clear of 0x801DA800, colour clear
  with `GPACK_RGBA5551` of the clear colour set by `SetClearColor`); `Gfx_LoadProjection` loads
  perspective (`guPerspective`, aspect -4/3, near/far from `gNearPlane`/`gFarPlane`) and the
  view matrix. Timing via `osGetTime` (`Time_ElapsedMs`: ms since the last call, or absolute ms):
  `sFrameMs` ms per frame, `gDeltaTime` seconds clamped to 0.01..0.2 (26 users), FPS in
  `sFps`, `gDeltaTicks` in 10 ms units (max 10), `gFrameCount` frame counter.
- **View**: `Gfx_SetupView` builds `guPerspective` + `guLookAtHilite` (light 1 direction, 32x32
  highlight) or `guLookAtReflect` (eye `gReflectEye[3]`, at `gReflectAt[3]`, up `gReflectUp[3]`)
  into the double-buffered block `sViewMatrices` (`ViewMatrices`), `Gfx_SetHiliteTile` emits
  `gDPSetHilite1Tile`.
- **fatal_error**: formats `%c %C %s %d %x` (unknown specifiers skip an argument; newlines become
  spaces) into a 256-byte buffer, passes it to the no-op debug print `DebugPrintf("\n\n%s\n\n")`,
  then draws it three frames in a cleared box (20,10)-(300,60) with the text functions of
  `tu_1FCA0` and hangs.
- **Mempak commands** (`Mempak_RunCommand`): string `"bad mempak command id:%d\n"`; pending command
  `gDialogVars.unk_9C` (label `gDialogVars+0x9C`), result `.unk_A0` (`gDialogVars+0xA0`); commands 1,3,5,7,9,
  15,16,20 call `tu_1DEA0` functions, 100 restores a checkpoint (`Checkpoint_Restore`), 101
  `Rumble_Reinit(0)`.
- **Areas / checkpoints**: `Area_ChangeStep` changes area over three steps (fade out; load with
  `Area_Enter`, camera reset for areas 0x18..0x2B / 0x37..0x3B; fade in), `Area_Load`
  loads directly, `Checkpoint_Restore` restores a 0x520-byte checkpoint `gSaveFile[gSaveSlot]` (save slot, `SaveSlot`)
  (player state, 91 words of `gItems`, the 0x170-byte progress block `gDialogVars`, a full
  `Object` copy into `gSavedCamera`, misc globals).
- **Screen shake**: `ScreenShake` jitters the viewport translation by ±amplitude and sends
  worker commands (3,0),(2,2),(4,0); `ScreenShake_End` (every frame) resets it and keeps the
  amplitude in `sLastShakeAmplitude` (`ScreenShake_GetLast`). The second viewport `sViewports[1]` gets a ±6
  jitter every frame in `Gfx_BeginFrame`.

Callers into the TU (one level): `fatal_error` from many TUs (matrix, heap, object, ...);
`SetClearColor` (clear colour) from level/save/tu_0A450, `ScreenShake` (shake) from four
TUs, `Gfx_SetupView` from tu_13540, `Area_Load` from level; the frame functions only from here.

## Functions (ROM order)

| us | name | what it does | callers | status | proposed name |
|---|---|---|---|---|---|
| 80018850 | `boot` | osInitialize, (us) reads 16 words of cart 0xFFB000 into an unused buffer, starts idle thread | entry stub | matching (all 4) | keep |
| 800188EC | `idle` | PI manager, main thread, pre-NMI thread, idle | thread | matching (all 4) | keep |
| 800189EC | `ViMode_RestorePal` | writes `sPalVStart0..A8` back into PAL LPN1 vStart/yScale | prenmi_proc | matching | `ViMode_RestorePal` (tentative) |
| 80018A34 | `prenmi_proc` | on PRE_NMI: stop audio, restore VI mode, yscale 1, black | thread | matching (all 4) | keep |
| 80018ADC | `mainproc` | init + main loop (above) | thread | matching us/p1999/p2000; PAL `INCLUDE_ASM` (NON_MATCHING C) | keep |
| 80018C98 | `Game_Update` | one game frame: camera mode button (`gContPressed[0] & 1`) cycles `gCamera->unk_28`, perspective scale `gProjScale = 120/tan(fov)`, pending camera/mempak/story/dialog commands, area change, objects, frame end | mainproc | matching | `Game_Update` (tentative) |
| 80018F80 | `Mempak_RunCommand` | mempak command dispatcher | Game_Update | matching | `Mempak_RunCommand` (named: own error string) |
| 800190BC | `Checkpoint_Restore` | restores checkpoint `gSaveFile[gSaveSlot]`, fades in | Mempak_RunCommand | matching | `Checkpoint_Restore` (tentative) |
| 80019598 | `Area_Load` | loads area (state from `.unk_B8` if set), fades in | level | matching | `Area_Load` (tentative) |
| 80019684 | `Area_ChangeStep` | 3-step area change (state `sAreaChangeStep`) | Game_Update | matching | `Area_ChangeStep` (tentative) |
| 80019910 | `Frame_Advance` | end frame, start next, timing | Game_Update | matching | `Frame_Advance` (tentative) |
| 80019B0C | `SetClearColor` | set clear colour r,g,b | mainproc, Game_Reset, fatal_error; level, save, tu_0A450 | matching | `SetClearColor` (tentative) |
| 80019B2C | `Gfx_BeginFrame` | begin display list (arg: only clear the message box) | mainproc, Frame_Advance, fatal_error | matching | `Gfx_BeginFrame` (tentative) |
| 8001A0F8 | `Gfx_EndFrame` | end display list, send task, frame times | Frame_Advance, fatal_error | matching | `Gfx_EndFrame` (tentative) |
| 8001A23C | `Gfx_LoadProjection` | perspective + view matrix load | Frame_Advance, fatal_error | matching | `Gfx_LoadProjection` (tentative) |
| 8001A340 | `Time_ElapsedMs` | ms since `*last` (updates it, ns) or absolute ms | Gfx_EndFrame, Frame_Advance | matching | `Time_ElapsedMs` (tentative) |
| 8001A3FC | `DebugPrintf` | variadic no-op (debug print) | fatal_error; tu_13540, tu_1FCA0, tu_3E260 | matching | `DebugPrintf` (tentative) |
| 8001A414 | `fatal_error` | format, show on screen, hang | many | matching | keep |
| 8001A64C | `Gfx_SetupView` | build view matrices (hilite / reflection) + projection | tu_13540 | matching | `Gfx_SetupView` (tentative) |
| 8001A978 | `Gfx_SetHiliteTile` | `gDPSetHilite1Tile` for tile 0 | tu_17620 | matching | `Gfx_SetHiliteTile` (tentative) |
| 8001A9F0 | `Game_Reset` | restart: destroy objects, reset pool, free resources, black | mainproc | matching | — |
| 8001AA30 | `Game_Reinit` | `ModelSlots_Clear` + `Game_CreateBaseObjects` | mainproc | matching | — |
| 8001AA58 | `Viewport_Reset` | reset viewport 320x240; arg: NTSC LPN1 mode + features | mainproc | matching | `Viewport_Reset` (tentative) |
| 8001AAC0 | `ScreenShake` | screen shake by ±amplitude + worker commands | tu_0A450, tu_46700, tu_4A0E0, tu_7A8B0 | matching | `ScreenShake` (tentative) |
| 8001AB4C | `ScreenShake_End` | end shake (per frame) | Game_Update | matching | `ScreenShake_End` (tentative) |
| 8001AB84 | `ScreenShake_GetLast` | returns last shake amplitude | tu_66C50, tu_6BA50 | matching | — |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Mempak_RunCommand` | `Mempak_RunCommand` | named | its own `"bad mempak command id:%d\n"` |
| `Game_Update` | `Game_Update` | tentative | only call of the main loop |
| `Checkpoint_Restore` | `Checkpoint_Restore` | tentative | copies a 0x520-byte slot back into game state |
| `Frame_Advance` | `Frame_Advance` | tentative | end/begin display list, frame timing |
| `SetClearColor` | `SetClearColor` | tentative | fill colour of the clear |
| `Gfx_BeginFrame` | `Gfx_BeginFrame` | tentative | starts the display list |
| `Gfx_EndFrame` | `Gfx_EndFrame` | tentative | ends the list, sends the task |
| `Time_ElapsedMs` | `Time_ElapsedMs` | tentative | osGetTime / 46875, ns delta / 1e6 |
| `DebugPrintf` | `DebugPrintf` | tentative | variadic no-op called with `"\n\n%s\n\n"` |
| `ScreenShake` | `ScreenShake` | tentative | random viewport offset |
| `gDisplayListHead` | `gDisplayListHead` | tentative | Gfx write pointer everywhere (43 files) |
| `gDisplayListStart` | `gDisplayListStart` | tentative | start of the frame's list |
| `gFramebuffers` | `gFramebuffers` | tentative | 0x80200000/0x80225800, colour image |
| `gFramebufferIndex` | `gFramebufferIndex` | tentative | indexes framebuffers/tasks; toggled by Gfx_SendTask on swap |
| `gDisplayListIndex` | `gDisplayListIndex` | tentative | toggled when a list starts; indexes lights, matrices |
| `gDeltaTime` | `gDeltaTime` | tentative | frame time in s, clamped 0.01..0.2 |
| `sRestartRequested` | `gRestartRequested` | tentative | main loop restarts on it |
| `sIdleStack`/`sMainStack`/`sPreNmiStack` | `sIdleStack`/`sMainStack`/`sPreNmiStack` | tentative | thread stacks |
| TU `src/game/core/main` | `src/game/core/main` | tentative | boot/idle/main threads and main loop; no file-name string |

## Proposed atlas changes

- `types/object.h`: pads split into `unk_4`, `unk_8`, `unk_C`, `unk_28` (s32), `unk_64` (s32;
  set from `(s32)unk_FC[1]`) — done here (offsets and SIZE_ASSERT unchanged).
- `include/types/gfx.h` (new): `ViewMatrices` (0x2E0 camera matrices), `Unk_80150870` (0x520
  checkpoint; since merged into the save slot `SaveSlot`), `DialogVars` (0x170 progress block: the labels `gDialogVars+0x4`..`D_80150858` are its
  fields — proven by the 0x170 struct copy and by the base-register address CSE the ROM uses for
  them), `Unk_800BCCE4` (camera state, fields 0x0/0x28), `CameraMode` (0x34 camera table entry).
- `dialog.h` (new): `gDialogVars` is `DialogVars`; `gDialogVars+0x68`/`gDialogVars+0xB4` are its fields
  (`unk_68`/`unk_B4`), as are `gDialogVars+0x8C`, `gDialogVars+0x90`, `gDialogVars+0x9C`, `gDialogVars+0xA0`,
  `gDialogVars+0xAC`, `gDialogVars+0xB8`..`gDialogVars+0xC0` (tu blank in the atlas; should be `src/game/ui/dialog`).
- `tu_0A450.h`: `gPlayerHealthByType` is `s32[3]` (gPlayerHealthByType+0x4/458 are elements); unknown-owner
  `gSavedCameraHoldPos` is `f32[3]`, `gReflectEye`, `gReflectAt`, `gReflectUp` are `f32[3]` (evidence:
  unhoisted load/store order and `lw` loads for the float args).
- `memory.h`: the comments of `gDisplayListLimits`/`gDisplayListBuffers` are swapped: `gDisplayListBuffers[i]` is the
  malloc'd 0x18000 buffer (the display list start), `gDisplayListLimits[i]` its end less 1000 (limit,
  copied to `sDisplayListLimit`).
- Data of this TU (still generated pieces): `sViewports` is `Vp[2]` (`sViewports+0x2`, `sViewports+0x8`,
  `sViewports+0xA`, `sViewports+0x18`, `sViewports+0x1A` are fields); `gLight1`/`gLight2` are `Light[2]`
  (`gLight1+0x1`.. are byte fields); `sRspInitDL`/`sRdpInitDL` are `Gfx[]`; `sFrameTlut` is
  `u16[256]` palette; `sGfxTasks` is `ScTask[2]`; `sViewMatrices` is `ViewMatrices`.
- libultra data labels `D_800BB060`, `D_800BB06C`, `D_800BB4CC`, `D_800BB4D0`, `D_800BB4E0`,
  `D_800BB4E4` are `osViModeTable[0].comRegs.xScale`, `[0].fldRegs[0].yScale`,
  `[14].fldRegs[0].yScale/.vStart`, `[14].fldRegs[1].yScale/.vStart`.
- Signatures added from evidence in new headers: `camera.h`, `dialog.h`, `fade.h`, `level.h`,
  `tu_1DB90.h`, `tu_1DEA0.h`, `tu_1FCA0.h`, `tu_26130.h`, `tu_272F0.h`, `tu_7A5D0.h`,
  `lib/libultra/src/io/pirawread.h` (`osPiRawReadIo` is not in the 2.0I public headers);
  additions to `resource.h`, `tu_0A450.h`. `Text_SetColorRGBA` takes 4 args (callers pass r,g,b,a;
  body uses 3); `Player_Switch` takes 4 (the 4th is `gPlayerSwitchState`).

## Version differences (line for `docs/version_diffs.md`, PAL section)

- PAL boot path: `boot` drops the 16-word read of cart 0xFFB000 and instead calls the delay loop
  `DelayLoop` (100000 `isqrt` calls) five times before `osInitialize`; idle thread priority
  10 (us 0). `idle` creates the pre-NMI thread first (priority 127, us 125), waits twice, then
  starts the PI manager and main thread. `mainproc` has no region check: it always uses
  `OS_VI_PAL_LPN1`, after saving that mode's vStart/yScale and setting vStart 0x003B0258 and
  yScale 0x380 in both fields (a vertical stretch of the 240-line framebuffer over 271 PAL
  lines). `prenmi_proc` restores the mode and blanks the screen first, sets `gPreNmi`
  (which makes `Gfx_WaitFrame` hang, so no further graphics task is sent), stops the four
  `Rumble_StopNow` channels, mutes effects and stops the song once (us: three times each), waits,
  and sets the RSP PC to 0 (`__osSpSetPc(0)`). In us/p1999/p2000 `ViMode_RestorePal` writes the
  never-saved (zero) `sPalVStart0..A8` into the unused PAL mode.

## Toolchain / matching notes

- **`&&` range tests**: cc1n64 folds `x >= a && x < b` into one `addiu/sltiu`; the ROM never has
  that. `(x >= a ? x < b : FALSE)` keeps the two `slti`s in ROM order (`IN_RANGE` macro here);
  it matched 4 functions (also the `blez`/`slti` pair for `x > 0 && x < 5`). Likely applies to
  `object.c` `Obj_FindTypeRange`.
- **`const char *fmt`** makes `*fmt` loads "unchanging" (movable across stores and CSE'd with
  earlier loads); the ROM's `fatal_error` takes a plain `char *` (it reloads `*fmt` after storing
  `fmt`). Worth trying for `sprintf` (NON_MATCHING). The ROM's argument walk is `ap += 4` per
  argument with a char at `ap[3]`, and unknown specifiers also step `ap`; the shared
  `include/stdarg.h` `va_arg` (aligning) does not reproduce it.
- **Global read, call, then write** with the address in `$s0`/`$s1` (`lui/addiu` + `0($sN)`)
  means a struct member / array element (`gDialogVars.unk_B8`); plain scalars get `lui/%lo` each
  time. Loads not hoisted above stores to other globals likewise mean the stored global is an
  array/struct member (`gPlayerHealthByType[3]`, `gSavedCameraHoldPos[3]`), and float arguments loaded with `lw`
  (not `lwc1`+`mfc1`) came from `f32[3]` arrays.
- Struct copy out of an indexed array: `*&gSaveFile[slot].unk_1B0` gives the ROM's
  base-address-first order; `gSaveFile[slot].unk_1B0` computes the index first.
- Thread functions whose prologue saves come before the first call's argument setup need a label
  right after the prologue: `prenmi_proc` is an outer `while (TRUE)` loop.
- `Gfx_LoadProjection`/`Gfx_SetupView` have 0x28 unused frame bytes (`s32 unused[10]`).
- `if (a) {...} else {...}` with one return value (not early return) matched `Time_ElapsedMs`;
  `if (!x) { if (y) A; } else B;` matched the clear-rectangle order in `Gfx_BeginFrame`; the
  if/else with two `Fade_Start` calls (not `?:` in the argument) matched `Area_ChangeStep`.
- PAL `mainproc` (open): ROM addresses `osViModeTable[14].fldRegs[0].vStart` through a register
  (load and store) and recomputes `&gSched` after `scCreate`; ours addresses all four fields
  directly and keeps `&gSched` in `$s0`. Wrapping the PAL block in a dummy `if (TRUE) {} else`
  fixes `&gSched` (a block boundary) but not the vStart addressing.
- `compare_func.py` masks relocations, so a swapped store order to different globals (a chained
  `a = b = c = 0xFF`) passes it; the full build caught it.

## Identification pass (data)

Names proposed in the coordinator's map (all tentative, from the code here): threads/stacks/queues
`sIdleThread`/`sIdleStack`, `sMainThread`/`sMainStack`, `sPiMesgBuf`/`sPiMesgQueue`,
`sPreNmiThread`/`sPreNmiStack`/`sPreNmiQueue`; frame timing `sFrameMs` (`sFrameMs`), `gDeltaTicks`
(`gDeltaTicks`, 10 ms units, 12 TUs), `gTimeTicks` (`gTimeTicks`, running sum, colour pulses),
`gDeltaFrames` (`gDeltaFrames`, 16 ms units); `gClearFramebuffer` (`gClearFramebuffer`), clear colour
`sClearRed/Green/Blue`, `sViewports` (`Vp[2]`), `gLight1`/`gLight2` (`Light[2]`), `gAmbientColor`,
`sRspInitDL`/`sRdpInitDL` (`sRspInitDL`/`sRdpInitDL`: G_GEOMETRYMODE/MoveMem resp. othermode/scissor
lists, the SGI `rspinit_dl`/`rdpinit_dl` pattern), `sGfxTasks` (`ScTask[2]`), `gDisplayListStart`,
`gDmaMesgQueue` (`gDmaMesgQueue`, PiDmaRead), `sViewMatrices` (`sViewMatrices`; type `ViewMatrices` →
`ViewMatrices`), `gSaveSlot` (`gSaveSlot`), `gSavedCamera` (`gSavedCamera`, Camera_Save copy).
Functions: `ViMode_RestorePal`, `Area_Load`, `Area_ChangeStep`, `Gfx_LoadProjection`,
`Gfx_SetupView`, `Gfx_SetHiliteTile`, `Game_Reset`, `Viewport_Reset`, `ScreenShake_End`,
`ScreenShake_GetLast`. Atlas sizes filled for the threads, queues, `gSched` (0x680), the matrix
block (0x2E0), `ScTask[2]` (0xB0), the two static display lists and the TLUT (0x200).
Unexplained: `D_800F0A10`, `D_800F1DB8`, `D_800F1EC8` (set to 0xFF each frame, never read here),
the 0x1020 bytes after `sPreNmiMesgBuf`, `ViewMatrices.pad_100` (0xC0, room for three `Mtx`, unused).

## Object views

Game_Update uses `player.groundState`; the player's 0x3C is `hercules.magicMode` (under the vid
test) and 0x64 `player.unk_64` (set to worldPos[1] on a save load, never read); `gSavedCamera` uses
`vars.camera`.

## Naming pass (remaining placeholders)

- `Game_Reinit` (tentative): `ModelSlots_Clear()` + `Game_CreateBaseObjects()` (setup:
  `SaveMenu_Create`, `func_8000BE98` = `Obj_Create(6)`, `Camera_Create`). Only caller `mainproc`,
  right after `Game_Reset` when `sRestartRequested` is set: `Game_Reset` destroys the objects and
  frees the resources, this clears the model slots and re-creates the persistent objects (the
  start-up path does the same through `Game_Init` = `Memory_Init` + `Game_CreateBaseObjects`).
