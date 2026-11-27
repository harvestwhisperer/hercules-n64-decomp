# `src/game/main` (us 0x19450-0x1B7A0, 26 functions + 3 nops of padding)

## Summary

The game's startup, main loop and frame (display list / graphics task) management. All 26
functions are C; all match in us, p1999 and p2000; in PAL all match except `mainproc`, which
stays `INCLUDE_ASM` for PAL only (readable PAL C under `NON_MATCHING`).

- **Threads** (libultra calls): `boot` (after the SN startup stub) runs `osInitialize` and starts
  the idle thread (id 1); `idle` starts the PI manager (`OS_PRIORITY_PIMGR`, 8 messages), the
  main thread (id 3, priority 14, `mainproc`) and the pre-NMI thread (id 25, `prenmi_proc`,
  `OS_EVENT_PRENMI` with message 669 = SGI `PRE_NMI_MSG`), then drops to priority 0 and spins.
  The .bss holds idle thread + 0x1000 stack, main thread + 0x2000 stack, PI messages/queue,
  pre-NMI thread + 0x400 stack, its queue (new stack rows `D_800EBBB0`, `D_800ECD60`, `D_800EEF50`).
- **mainproc**: resource init (`SetAllocTag(0x10)`), framebuffers 0x80200000 / 0x80225800
  (`gFramebuffers`), saves NTSC LPN1 xScale/yScale, creates `gSched` with `OS_VI_MPAL_LPN1` on MPAL,
  `OS_VI_NTSC_LPN1` on NTSC, else **black screen forever (region lock)**; gamma off, dither
  filter on, `Audio_Init`, gfx client (`Gfx_InitClient`), `Rumble_Init`, then
  `"CODE TOO BIG"` if `main_BSS_END` > 0x801DA800 (the Z buffer address used by the frame start).
  Main loop: `Game_Update` per frame until `D_800A9544` (restart), then
  `func_8001A9F0` (destroy objects, free level resources) + `func_8001AA30`.
- **Frame**: `Game_Update` (one game frame) ends with `Frame_Advance`: `Gfx_EndFrame` ends the
  display list (`gDPFullSync`/`gSPEndDisplayList`), writes back the cache, waits for the previous
  task (`Gfx_WaitFrame`, from the 2nd frame) and sends `ScTask D_800F1DC0[fb]` with
  `SC_SWAPBUFFER`; `Gfx_BeginFrame` starts the next list (segments 0/1, pipeline mode, viewport,
  two static DLs `D_800A9240`/`D_800A9200`, 2 lights + ambient, clip ratio, scissor 320x240,
  Z-buffer geometry mode, 256-colour TLUT `D_800A9314`, Z clear of 0x801DA800, colour clear
  with `GPACK_RGBA5551` of the clear colour set by `SetClearColor`); `func_8001A23C` loads
  perspective (`guPerspective`, aspect -4/3, near/far from `D_800BCCB0`/`D_800C8178`) and the
  view matrix. Timing via `osGetTime` (`Time_ElapsedMs`: ms since the last call, or absolute ms):
  `D_800A9518` ms per frame, `gDeltaTime` seconds clamped to 0.01..0.2 (26 users), FPS in
  `D_800F1EB0`, `D_800A9528` in 10 ms units (max 10), `D_800BDE08` frame counter.
- **View**: `func_8001A64C` builds `guPerspective` + `guLookAtHilite` (light 1 direction, 32x32
  highlight) or `guLookAtReflect` (eye `D_800BD470[3]`, at `D_800BCCC0[3]`, up `D_800BCCD8[3]`)
  into the double-buffered block `D_800F1A98` (`Unk_800F1A98`), `func_8001A978` emits
  `gDPSetHilite1Tile`.
- **fatal_error**: formats `%c %C %s %d %x` (unknown specifiers skip an argument; newlines become
  spaces) into a 256-byte buffer, passes it to the no-op debug print `DebugPrintf("\n\n%s\n\n")`,
  then draws it three frames in a cleared box (20,10)-(300,60) with the text functions of
  `tu_1FCA0` and hangs.
- **Mempak commands** (`Mempak_RunCommand`): string `"bad mempak command id:%d\n"`; pending command
  `gDialogVars.unk_9C` (label `D_8015078C`), result `.unk_A0` (`D_80150790`); commands 1,3,5,7,9,
  15,16,20 call `tu_1DEA0` functions, 100 restores a checkpoint (`Checkpoint_Restore`), 101
  `Rumble_Reinit(0)`.
- **Areas / checkpoints**: `func_80019684` changes area over three steps (fade out; load with
  `func_80009F54`, camera reset for areas 0x18..0x2B / 0x37..0x3B; fade in), `func_80019598`
  loads directly, `Checkpoint_Restore` restores a 0x520-byte checkpoint `gSaveFile[D_800C8190]` (save slot, `Unk_80150860`)
  (player state, 91 words of `gItems`, the 0x170-byte progress block `gDialogVars`, a full
  `Object` copy into `D_800BDB38`, misc globals).
- **Screen shake**: `ScreenShake` jitters the viewport translation by ±amplitude and sends
  worker commands (3,0),(2,2),(4,0); `func_8001AB4C` (every frame) resets it and keeps the
  amplitude in `D_800F2EE8` (`func_8001AB84`). The second viewport `D_800A9568[1]` gets a ±6
  jitter every frame in `Gfx_BeginFrame`.

Callers into the TU (one level): `fatal_error` from many TUs (matrix, heap, object, ...);
`SetClearColor` (clear colour) from level/save/tu_0A450, `ScreenShake` (shake) from four
TUs, `func_8001A64C` from tu_13540, `func_80019598` from level; the frame functions only from here.

## Functions (ROM order)

| us | name | what it does | callers | status | proposed name |
|---|---|---|---|---|---|
| 80018850 | `boot` | osInitialize, (us) reads 16 words of cart 0xFFB000 into an unused buffer, starts idle thread | entry stub | matching (all 4) | keep |
| 800188EC | `idle` | PI manager, main thread, pre-NMI thread, idle | thread | matching (all 4) | keep |
| 800189EC | `func_800189EC` | writes `D_800F1E9C..A8` back into PAL LPN1 vStart/yScale | prenmi_proc | matching | `ViMode_RestorePal` (tentative) |
| 80018A34 | `prenmi_proc` | on PRE_NMI: stop audio, restore VI mode, yscale 1, black | thread | matching (all 4) | keep |
| 80018ADC | `mainproc` | init + main loop (above) | thread | matching us/p1999/p2000; PAL `INCLUDE_ASM` (NON_MATCHING C) | keep |
| 80018C98 | `Game_Update` | one game frame: camera mode button (`gContPressed[0] & 1`) cycles `D_800BCCE4->unk_28`, perspective scale `D_800BCCF0 = 120/tan(fov)`, pending camera/mempak/story/dialog commands, area change, objects, frame end | mainproc | matching | `Game_Update` (tentative) |
| 80018F80 | `Mempak_RunCommand` | mempak command dispatcher | Game_Update | matching | `Mempak_RunCommand` (named: own error string) |
| 800190BC | `Checkpoint_Restore` | restores checkpoint `gSaveFile[D_800C8190]`, fades in | Mempak_RunCommand | matching | `Checkpoint_Restore` (tentative) |
| 80019598 | `func_80019598` | loads area (state from `.unk_B8` if set), fades in | level | matching | `Area_Load` (tentative) |
| 80019684 | `func_80019684` | 3-step area change (state `D_800A954C`) | Game_Update | matching | `Area_ChangeStep` (tentative) |
| 80019910 | `Frame_Advance` | end frame, start next, timing | Game_Update | matching | `Frame_Advance` (tentative) |
| 80019B0C | `SetClearColor` | set clear colour r,g,b | mainproc, func_8001A9F0, fatal_error; level, save, tu_0A450 | matching | `SetClearColor` (tentative) |
| 80019B2C | `Gfx_BeginFrame` | begin display list (arg: only clear the message box) | mainproc, Frame_Advance, fatal_error | matching | `Gfx_BeginFrame` (tentative) |
| 8001A0F8 | `Gfx_EndFrame` | end display list, send task, frame times | Frame_Advance, fatal_error | matching | `Gfx_EndFrame` (tentative) |
| 8001A23C | `func_8001A23C` | perspective + view matrix load | Frame_Advance, fatal_error | matching | `Gfx_LoadProjection` (tentative) |
| 8001A340 | `Time_ElapsedMs` | ms since `*last` (updates it, ns) or absolute ms | Gfx_EndFrame, Frame_Advance | matching | `Time_ElapsedMs` (tentative) |
| 8001A3FC | `DebugPrintf` | variadic no-op (debug print) | fatal_error; tu_13540, tu_1FCA0, tu_3E260 | matching | `DebugPrintf` (tentative) |
| 8001A414 | `fatal_error` | format, show on screen, hang | many | matching | keep |
| 8001A64C | `func_8001A64C` | build view matrices (hilite / reflection) + projection | tu_13540 | matching | `Gfx_SetupView` (tentative) |
| 8001A978 | `func_8001A978` | `gDPSetHilite1Tile` for tile 0 | tu_17620 | matching | `Gfx_SetHiliteTile` (tentative) |
| 8001A9F0 | `func_8001A9F0` | restart: destroy objects, reset pool, free resources, black | mainproc | matching | — |
| 8001AA30 | `func_8001AA30` | `ModelSlots_Clear` + `func_80026718` | mainproc | matching | — |
| 8001AA58 | `func_8001AA58` | reset viewport 320x240; arg: NTSC LPN1 mode + features | mainproc | matching | `Viewport_Reset` (tentative) |
| 8001AAC0 | `ScreenShake` | screen shake by ±amplitude + worker commands | tu_0A450, tu_46700, tu_4A0E0, tu_7A8B0 | matching | `ScreenShake` (tentative) |
| 8001AB4C | `func_8001AB4C` | end shake (per frame) | Game_Update | matching | `ScreenShake_End` (tentative) |
| 8001AB84 | `func_8001AB84` | returns last shake amplitude | tu_66C50, tu_6BA50 | matching | — |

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
| `D_800F1D84` | `gDisplayListStart` | tentative | start of the frame's list |
| `gFramebuffers` | `gFramebuffers` | tentative | 0x80200000/0x80225800, colour image |
| `gFramebufferIndex` | `gFramebufferIndex` | tentative | indexes framebuffers/tasks; toggled by Gfx_SendTask on swap |
| `gDisplayListIndex` | `gDisplayListIndex` | tentative | toggled when a list starts; indexes lights, matrices |
| `gDeltaTime` | `gDeltaTime` | tentative | frame time in s, clamped 0.01..0.2 |
| `D_800A9544` | `gRestartRequested` | tentative | main loop restarts on it |
| `D_800EBBB0`/`D_800ECD60`/`D_800EEF50` | `sIdleStack`/`sMainStack`/`sPreNmiStack` | tentative | thread stacks |
| TU `src/game/main` | `src/game/main` | tentative | boot/idle/main threads and main loop; no file-name string |

## Proposed atlas changes

- `types/object.h`: pads split into `unk_4`, `unk_8`, `unk_C`, `unk_28` (s32), `unk_64` (s32;
  set from `(s32)unk_FC[1]`) — done here (offsets and SIZE_ASSERT unchanged).
- `types/unknown.h` (new): `Unk_800F1A98` (0x2E0 camera matrices), `Unk_80150870` (0x520
  checkpoint; since merged into the save slot `Unk_80150860`), `Unk_801506F0` (0x170 progress block: the labels `D_801506F4`..`D_80150858` are its
  fields — proven by the 0x170 struct copy and by the base-register address CSE the ROM uses for
  them), `Unk_800BCCE4` (camera state, fields 0x0/0x28), `Unk_800B4C40` (0x34 camera table entry).
- `dialog.h` (new): `gDialogVars` is `Unk_801506F0`; `D_80150758`/`D_801507A4` are its fields
  (`unk_68`/`unk_B4`), as are `D_8015077C`, `D_80150780`, `D_8015078C`, `D_80150790`,
  `D_8015079C`, `D_801507A8`..`D_801507B0` (tu blank in the atlas; should be `src/game/dialog`).
- `tu_0A450.h`: `D_800BD450` is `s32[3]` (D_800BD454/458 are elements); unknown-owner
  `D_800BDDB8` is `f32[3]`, `D_800BD470`, `D_800BCCC0`, `D_800BCCD8` are `f32[3]` (evidence:
  unhoisted load/store order and `lw` loads for the float args).
- `memory.h`: the comments of `D_800CC1D0`/`D_800CC1E0` are swapped: `D_800CC1E0[i]` is the
  malloc'd 0x18000 buffer (the display list start), `D_800CC1D0[i]` its end less 1000 (limit,
  copied to `D_800F0388`).
- Data of this TU (still generated pieces): `D_800A9568` is `Vp[2]` (`D_800A956A`, `D_800A9570`,
  `D_800A9572`, `D_800A9580`, `D_800A9582` are fields); `D_800A9598`/`D_800A95B8` are `Light[2]`
  (`D_800A9599`.. are byte fields); `D_800A9200`/`D_800A9240` are `Gfx[]`; `D_800A9314` is
  `u16[256]` palette; `D_800F1DC0` is `ScTask[2]`; `D_800F1A98` is `Unk_800F1A98`.
- libultra data labels `D_800BB060`, `D_800BB06C`, `D_800BB4CC`, `D_800BB4D0`, `D_800BB4E0`,
  `D_800BB4E4` are `osViModeTable[0].comRegs.xScale`, `[0].fldRegs[0].yScale`,
  `[14].fldRegs[0].yScale/.vStart`, `[14].fldRegs[1].yScale/.vStart`.
- Signatures added from evidence in new headers: `camera.h`, `dialog.h`, `fade.h`, `level.h`,
  `tu_1DB90.h`, `tu_1DEA0.h`, `tu_1FCA0.h`, `tu_26130.h`, `tu_272F0.h`, `tu_7A5D0.h`,
  `lib/libultra/src/io/pirawread.h` (`osPiRawReadIo` is not in the 2.0I public headers);
  additions to `resource.h`, `tu_0A450.h`. `func_8001F28C` takes 4 args (callers pass r,g,b,a;
  body uses 3); `func_8000C1B4` takes 4 (the 4th is `D_800BDDC8`).

## Version differences (line for `docs/version_diffs.md`, PAL section)

- PAL boot path: `boot` drops the 16-word read of cart 0xFFB000 and instead calls the delay loop
  `func_80009850` (100000 `isqrt` calls) five times before `osInitialize`; idle thread priority
  10 (us 0). `idle` creates the pre-NMI thread first (priority 127, us 125), waits twice, then
  starts the PI manager and main thread. `mainproc` has no region check: it always uses
  `OS_VI_PAL_LPN1`, after saving that mode's vStart/yScale and setting vStart 0x003B0258 and
  yScale 0x380 in both fields (a vertical stretch of the 240-line framebuffer over 271 PAL
  lines). `prenmi_proc` restores the mode and blanks the screen first, sets `gPreNmi`
  (which makes `Gfx_WaitFrame` hang, so no further graphics task is sent), stops the four
  `Rumble_StopNow` channels, mutes effects and stops the song once (us: three times each), waits,
  and sets the RSP PC to 0 (`__osSpSetPc(0)`). In us/p1999/p2000 `func_800189EC` writes the
  never-saved (zero) `D_800F1E9C..A8` into the unused PAL mode.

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
  array/struct member (`D_800BD450[3]`, `D_800BDDB8[3]`), and float arguments loaded with `lw`
  (not `lwc1`+`mfc1`) came from `f32[3]` arrays.
- Struct copy out of an indexed array: `*&gSaveFile[slot].unk_1B0` gives the ROM's
  base-address-first order; `gSaveFile[slot].unk_1B0` computes the index first.
- Thread functions whose prologue saves come before the first call's argument setup need a label
  right after the prologue: `prenmi_proc` is an outer `while (TRUE)` loop.
- `func_8001A23C`/`func_8001A64C` have 0x28 unused frame bytes (`s32 unused[10]`).
- `if (a) {...} else {...}` with one return value (not early return) matched `Time_ElapsedMs`;
  `if (!x) { if (y) A; } else B;` matched the clear-rectangle order in `Gfx_BeginFrame`; the
  if/else with two `Fade_Start` calls (not `?:` in the argument) matched `func_80019684`.
- PAL `mainproc` (open): ROM addresses `osViModeTable[14].fldRegs[0].vStart` through a register
  (load and store) and recomputes `&gSched` after `scCreate`; ours addresses all four fields
  directly and keeps `&gSched` in `$s0`. Wrapping the PAL block in a dummy `if (TRUE) {} else`
  fixes `&gSched` (a block boundary) but not the vStart addressing.
- `compare_func.py` masks relocations, so a swapped store order to different globals (a chained
  `a = b = c = 0xFF`) passes it; the full build caught it.
