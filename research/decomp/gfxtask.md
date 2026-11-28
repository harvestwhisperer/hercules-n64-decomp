# `src/game/core/gfxtask` (us 0x7A5D0-0x7A8B0, 4 functions)

## Summary

The game's graphics task sender: a scheduler client that builds the frame's graphics `ScTask`
and waits for frames to be shown. All 4 functions are C and match in all four versions (PAL's
`Gfx_WaitFrame` included, with `#if defined(VERSION_PAL)`).

Evidence: `scAddClient` / `scGetGfxTaskQ` / `osSendMesg` to that queue (`src/game/core/sched`);
`Gfx_SendTask` fills an `OSTask` exactly like the SDK examples: `M_GFXTASK`,
`OS_TASK_DP_WAIT | OS_TASK_LOADABLE`, `rspbootTextStart..End`, ucode/ucode_data from the table
`gGfxUcodes` (one entry: `gspF3DEX2_fifoTextStart` / `gspF3DEX2_fifoDataStart`),
`SP_UCODE_DATA_SIZE`, DRAM stack `gDramStack` (`SP_DRAM_STACK_SIZE8`), FIFO output buffer
`gRdpFifoBuffer` (0x20000 bytes, end pointer as `output_buff_size`), yield buffer `gYieldBuffer`
(`OS_YIELD_DATA_SIZE` 0xC00).

Data owned: `.data` `gGfxUcodes` (ucode table, 8 bytes), `sSwapParity` (toggled per swap, not read
anywhere), `D_800B814C` (set to -1 at init, not read anywhere; 0x14-byte label);
`.bss` `gRdpFifoBuffer` (RDP FIFO buffer), `sGfxClient` (`ScClient`), `sGfxDoneMsg` (`s16[2]`),
`sGfxClientMsgs` (`OSMesg[8]`), `gGfxTaskQ` (`OSMesgQueue *`), `sGfxSwapDoneMsg` (`s16[2]`),
`sGfxTaskCount` (task counter mod 8), `gGfxClientQ` (`OSMesgQueue`); PAL adds `gPreNmi`.

Client messages on `gGfxClientQ`: 1 = retrace, 3 = pre-NMI (both from the scheduler,
`SC_CLIENT_*`), 2 = a graphics task with `SC_SWAPBUFFER` finished, 4 = one without it (each task's
`msg` points at `sGfxSwapDoneMsg[fb]` or `sGfxDoneMsg[fb]`, which hold those values).

Callers: `mainproc` (`Gfx_InitClient(&gSched)`), `tu_19450/Gfx_EndFrame` (end of frame: after
`Fade_Update` draws the fade it waits with `Gfx_WaitFrame` — except the first frame — then
sends the frame with `Gfx_SendTask(task, dl, size, 0, SC_SWAPBUFFER)`).

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Gfx_InitTaskMsgs(arg0)` | sets the task-done message values (2, 4), `D_800B814C = -1`, counter 0; `arg0` unused (callers pass 0) | `Gfx_InitClient` | matching | — |
| `Gfx_InitClient(sc)` | init: message queue `gGfxClientQ` (8), `scAddClient`, keeps `scGetGfxTaskQ(sc)` | `mainproc` | matching | `Gfx_InitClient` (tentative) |
| `Gfx_WaitFrame` | waits for a "swap task done" message, then the next retrace | `Gfx_EndFrame` | matching (us, pal, p1999, p2000) | `Gfx_WaitFrame` (tentative) |
| `Gfx_SendTask(task, dl, size, ucode, flags)` | fills and sends a graphics task; on `SC_SWAPBUFFER` flips `gFramebufferIndex` (frame buffer of the next task) and `sSwapParity` | `Gfx_EndFrame` | matching | `Gfx_SendTask` (tentative) |

## PAL difference (for `docs/version_diffs.md`)

- `Gfx_WaitFrame`: PAL handles the scheduler's pre-NMI client message (3) by spinning forever,
  and after the wait spins while `gPreNmi` is set (loaded once, so it hangs);
  `prenmi_proc` sets that flag after `osViBlack(1)`. After reset is pressed the game thread
  stops sending graphics tasks. (us/p1999/p2000 ignore message 3.)

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Gfx_InitClient` | `Gfx_InitClient` | tentative | `scAddClient` + `scGetGfxTaskQ` |
| `Gfx_WaitFrame` | `Gfx_WaitFrame` | tentative | waits for swap-task-done then retrace |
| `Gfx_SendTask` | `Gfx_SendTask` | tentative | builds `M_GFXTASK` `OSTask`, sends to the graphics task queue |
| `gRdpFifoBuffer` | `gRdpFifoBuffer` | tentative | `output_buff` of every graphics task, 0x20000 bytes |
| `gDramStack` | `gDramStack` | tentative | `dram_stack`, `SP_DRAM_STACK_SIZE8` |
| `gYieldBuffer` | `gYieldBuffer` | tentative | `yield_data_ptr`, `OS_YIELD_DATA_SIZE` |
| `gGfxUcodes` | `gGfxUcodes` | tentative | {text, data} of F3DEX2 fifo, indexed by the `ucode` argument |
| `gGfxClientQ` | `gGfxClientQ` | tentative | client queue of the scheduler (retrace/pre-NMI) and task-done messages |
| `gGfxTaskQ` | `gGfxTaskQ` | tentative | `scGetGfxTaskQ` result |
| `gPreNmi` | `gPreNmi` | tentative | set by `prenmi_proc`, blocks `Gfx_WaitFrame` |

## Proposed atlas changes

- Sizes/types: `gGfxUcodes` `GfxUcode[1]` (new type in `include/types/gfx.h`: `{u64 *text;
  u64 *data;}`, size 8); `sGfxSwapDoneMsg`, `sGfxDoneMsg` `s16[2]` (size 4); `sGfxClient`
  `ScClient` (8); `sGfxClientMsgs` `OSMesg[8]` (0x20); `gGfxTaskQ` `OSMesgQueue *` (4);
  `gGfxClientQ` `OSMesgQueue` (0x18); `sGfxTaskCount` s32; `gRdpFifoBuffer` `u64[0x4000]`.
- Rows no longer referenced by any code: `D_8017865E`, `D_801785FA` (second elements of the
  `s16[2]` arrays), `D_800B8144` (data field of the ucode entry), `D_801785B0` (end of
  `gRdpFifoBuffer`, now written `gRdpFifoBuffer + ARRAY_COUNT(gRdpFifoBuffer)`; the 0x40 bytes after the
  buffer are unreferenced). Candidates for deletion.
- `gPreNmi`: s32 (the label runs 0x21C0 to the next object); declared global in
  `tu_7A5D0.h` under `VERSION_PAL` (written by `tu_19450/prenmi_proc`).
- Headers touched: `tu_7A5D0.h` (new), `include/types/gfx.h` (`GfxUcode`), `tu_19450.h`
  (`gFramebufferIndex`, `gFramebuffers` frame buffers).

## Toolchain / matching notes

- Store order in `Gfx_SendTask` follows the ROM (data_ptr/size before ucode_boot, msgQ before
  flags); the `?:` for `msg` is an `if/else`.
- PAL's trailing spin is `do { } while (gPreNmi);` (the ROM has no guard branch);
  `while (flag) {}` adds a `beqz`.

## Identification pass (data)

- Statics named in the rename map: `sGfxClient`, `sGfxClientMsgs`, `sGfxDoneMsg`,
  `sGfxSwapDoneMsg`, `sGfxTaskCount`; `Gfx_InitTaskMsgs` → `Gfx_InitTaskMsgs`. Sizes filled.
- TU name proposed: `src/game/core/gfxtask`.
