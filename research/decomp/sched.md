# `src/game/core/sched` (us 0x79F10-0x7A5D0, 10 functions + 2 nops of padding)

## Summary

The game's own RCP scheduler: three threads around one 0x680-byte state struct (`Sched`, the
instance is `gSched` in `tu_19450` bss, created by `mainproc`). All 10 functions are C and
byte-match in all four versions.

It is **not** a modified copy of SGI `sched.c` (`osCreateScheduler`/`__scMain`/... are linked
separately as `lib/libultra/src/sched/sched` and used only by libmus `aud_sched`). Its
structure is that of NuSystem's `nusched.c`, with a few SGI `sched.c`/`sched.h` traits:

- NuSystem-like: one event thread plus separate audio and graphics task threads; thread ids
  19/18/17 and priorities 120/110/100 (NuSystem `NU_SC_HANDLER_PRI`/`AUDIO_PRI`/`GRAPHICS_PRI`);
  0x2000-byte stacks (`NU_SC_STACK_SIZE`); 8-message queues; the struct field order
  (2-byte retrace/pre-NMI messages, audio queue, graphics queue, retrace, RSP, RDP and wait
  queues, three `OSThread`s, client list, current graphics/audio task, suspended graphics task),
  the audio thread's yield logic (yield flag 1 = restart the yielded graphics task, 2 = re-send
  the RSP done message), the graphics thread's "wait for audio task via waitQ", and the
  framebuffer wait loop (`osViGetCurrentFramebuffer`/`osViGetNextFramebuffer` + temporary
  client). Function order matches `nusched.c` too (create, get audio queue, get graphics queue,
  event handler, add client, remove client, broadcast, audio thread, graphics thread, wait).
- SGI-like: the scheduler pointer is the first argument of every function; `scAddClient` /
  `scRemoveClient` are SGI `osScAddClient` / `osScRemoveClient` line for line (3-argument
  add); the event messages are SGI `sched.c`'s private `VIDEO_MSG 666`, `RSP_DONE_MSG 667`,
  `RDP_DONE_MSG 668`, `PRE_NMI_MSG 669`; tasks have the `OSScTask` layout of a `_FINALROM`
  build (0x58 bytes) and the swap flag is `OS_SC_SWAPBUFFER` (0x40); clients have the
  `OSScClient` layout.
- Game-specific: client message values 1 (retrace) and 3 (pre-NMI); a retrace counter
  `gScRetraceCount` (incremented for every event message, before the switch); a "screen blanked"
  flag at 0x678 set at creation (`osViBlack(TRUE)`) and cleared, with `osViBlack(FALSE)`, after
  the first graphics task completes. No `OS_EVENT_PRENMI` is registered here, so the pre-NMI
  case is dead unless another TU registers it on `retraceQ` (none found in us).

Callers (one level): `mainproc` (`scCreate(&gSched, mode, 1)`, mode 0x1C if
`osTvType == 2` (MPAL) else 0), `audio/Audio_SchedInstall` (adds the audio client),
`audio/Audio_SchedDoTask` (builds an audio `ScTask` on the stack — confirms its 0x58 size — and sends
it to `scGetAudioTaskQ`), `tu_7A5D0/Gfx_InitClient` (adds a client, stores `scGetGfxTaskQ`'s queue in
`sGfxTaskQ`), `tu_7A5D0/Gfx_SendTask` (fills a graphics task: flags 0x40 swap, output buffer
`sRdpFifoBuffer..D_801785B0`, then sends it to `sGfxTaskQ`).

## Functions (ROM order)

| us | current name | what it does | status | proposed name |
|---|---|---|---|---|
| 80079310 | `scCreate` | init fields, create 6 queues, VI manager (pri 254), `osViSetMode(&osViModeTable[mode])`, black screen, VI/SP/DP events, start event/audio/graphics threads | matching | keep (tentative) |
| 80079500 | `scGetAudioTaskQ` | returns `&sc->audioTaskQ` (offset 4); only caller is the audio TU | matching | `scGetAudioTaskQ` (tentative; NuSystem `nuScGetAudioMQ`) |
| 80079508 | `scGetGfxTaskQ` | returns `&sc->gfxTaskQ` (offset 0x3C); caller `tu_7A5D0/Gfx_InitClient` | matching | `scGetGfxTaskQ` (tentative; `nuScGetGfxMQ`) |
| 80079510 | `scEventThread` | event thread: recv `retraceQ`, `gScRetraceCount++`, 666 → broadcast `&retraceMsg`, 669 → broadcast `&prenmiMsg` | matching | `scEventThread` (tentative; `nuScEventHandler`) |
| 800795B0 | `scAddClient` | push client on the list with interrupts masked | matching | keep |
| 8007960C | `scRemoveClient` | unlink client with interrupts masked | matching | keep |
| 800796A0 | `scBroadcast` | `osSendMesg(client->msgQ, msg, NOBLOCK)` for every client | matching | `scBroadcast` (tentative; `nuScEventBroadcast`) |
| 800796F0 | `scAudioThread` | audio thread: writeback D-cache, yield a running graphics task, run the audio task, wake a suspended graphics task, restart/re-signal the yielded one, reply | matching | `scAudioThread` (tentative; `nuScExecuteAudio`) |
| 80079830 | `scGfxThread` | graphics thread: wait for framebuffer, wait out an audio task, run, wait RSP + RDP done, first-frame unblank, swap if flag 0x40, reply | matching | `scGfxThread` (tentative; `nuScExecuteGraphics`) |
| 80079938 | `scWaitFramebuffer` | loops on retraces (temporary client on `waitQ`) while the task's framebuffer is current or next | matching | `scWaitFramebuffer` (tentative; `nuScWaitTaskReady`) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `scGetAudioTaskQ` | `scGetAudioTaskQ` | tentative | returns the queue the audio thread reads; only caller sends audio tasks |
| `scGetGfxTaskQ` | `scGetGfxTaskQ` | tentative | returns the queue the graphics thread reads; caller sends graphics tasks to it |
| `scEventThread` | `scEventThread` | tentative | thread entry; VI event loop + client broadcast |
| `scBroadcast` | `scBroadcast` | tentative | sends a message to every client |
| `scAudioThread` | `scAudioThread` | tentative | thread entry; runs tasks from the audio queue |
| `scGfxThread` | `scGfxThread` | tentative | thread entry; runs tasks from the graphics queue |
| `scWaitFramebuffer` | `scWaitFramebuffer` | tentative | waits while `task->framebuffer` is current/next VI framebuffer |
| `gScRetraceCount` | `scRetraceCount` | tentative | incremented on every scheduler event |
| `gSched` | `gSched` (or similar) | tentative | the one `Sched` instance passed to all sched functions |
| `osViModeTable` | `osViModeTable` | lib | indexed by VI mode with stride 0x50 (`OSViMode`) here and in libultra `osCreateScheduler` |
| TU note | "tentative: game scheduler; NuSystem nusched.c structure, SGI sched.c message values/client API; pad" | — | see Summary (it is not a modified SGI sched.c) |

## Proposed atlas changes

- New types (added): `include/types/sched.h` — `Sched` (0x680), `ScTask` (0x58),
  `ScClient` (0x8), message/flag constants. `Sched` size: `gSched`..`D_800F0A10` = 0x680
  (last field 0x678, `OSThread` 8-alignment). `ScTask` size from the audio task built on the
  stack in `audio/Audio_SchedDoTask` (task at sp+0x10, its message word at sp+0x68).
- `gSched` (tu_19450 bss): type `Sched`, size 0x680.
- `gScRetraceCount`: `u32` counter; the sched `.data` piece is 0x10 bytes (rest presumably padding /
  unreferenced).
- **sched `.bss` boundary looks wrong.** The labels are the *tops* of three 0x2000 stacks
  (`osCreateThread` gets the stack end): graphics stack 0x801525B0-0x801545B0 (label
  `sScAudioStack`), audio 0x801545B0-0x801565B0 (`sScEventStack`), event 0x801565B0-0x801585B0
  (`sRdpFifoBuffer`). So sched's `.bss` most likely starts at 0x801525B0 (pause's last label is
  `gPauseHeapReserve`, 4 bytes), i.e. the `pause` bss piece currently swallows the graphics stack, and
  sched's piece ends at 0x801585B0 (correct). `sRdpFifoBuffer` itself correctly belongs to
  `tu_7A5D0` (RDP output buffer, 0x20000, `OSTask.output_buff`..`output_buff_size`), which
  coincides with the event stack's top. Rows to consider: a `sScGfxStack` bss row
  (tu `src/game/core/sched`, size 0x2000, graphics stack); sizes 0x2000 for `sScAudioStack`
  (audio stack) and `sScEventStack` (event stack) — note each label then names the *next* stack.
  The C uses the existing labels as stack tops, so it does not depend on this.

## Toolchain / matching notes

- All functions matched with straightforward C. Two ordering details: in `scCreate` the
  `prenmiMsg` store is written last among the field inits (it lands in the first `jal`'s delay
  slot); in the audio thread `msg` is declared before `task` (zero-init store order).
- Thread entries are declared `void f(void *arg)` and cast to `Sched *` inside; no effect on code.

## Identification pass (data)

Stacks named by their `osCreateThread` use (tentative): `sScGfxStack` (`sScGfxStack`),
`sScAudioStack` (`sScAudioStack`), `sScEventStack` (`sScEventStack`). `gSched` sized 0x680.
