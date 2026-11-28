# src/game/core/rumble — rumble pulse thread

## Summary

A thread (id 5, priority 15) woken by a repeating 25 ms timer (`osSetTimer` with
`OS_USEC_TO_CYCLES(25000)` = `0x11E1A3`, both countdown and interval) and by commands. On each tick
it drives the controller rumble motor: continuous, or pulsed on/off with per-strength on/off times,
for a number of ticks.

- Evidence that it is rumble: the only effects are `Rumble_MotorOn(port)` and `Rumble_MotorOff(port)`
  (tu_1DEA0). Both post a message with a start flag (1 / 0) and the port to a queue whose consumer in
  tu_1DEA0 calls `osMotorStart` / `osMotorStop` (`osMotorInit` also used there). `gRumbleMotorOn[port]`
  (tu_1DEA0 `.bss`) is read as "motor running". The port (`sRumblePort`) is always 0: it is cleared
  after every received message.
- Same design as `src/game/core/audio` (`Audio_Init` / `Audio_SendCmd` / `Audio_ThreadMain`): `OSThread`
  followed by its 0x800-byte stack, a command ring (here 4 `{cmd, arg}` entries) whose address is the
  stack top, a ring index, and a second, unused-looking counter (`D_80145DA4`, like audio's
  `D_801044C4`) that is only cleared. The ring uses the audio command type `ThreadCmd`.
- Commands (`Rumble_SendCmd(cmd, arg)`):
  - 0: timer tick (the timer message `sRumbleTickMsg` is `{0, 0}`);
  - 1: pulse strength `arg` (0..9): off/on tick counts from `gRumblePulseTimes[0][arg]` / `[1][arg]`
    (off: 11 5 3 0 1 0 1 1 0 0; on: 0 0 0 0 0 1 1 5 15 19, i.e. 0 = weakest, 9 = strongest);
  - 2: duration in ticks; 3: pulsed (otherwise continuous); 4: start; 5: stop (motor off, all
    cleared); 6: nothing (has its own jump-table slot).
  - Typical caller sequence: `(3, 0)`, `(2, n)`, `(4, ...)`; `(5, 0)` to stop.
- Tick: when running, counts the duration down; at 0 clears everything and stops the motor.
  Otherwise, pulsed: when the phase countdown `sRumblePhaseTicks` reaches 0, toggles the motor and reloads
  the countdown with the off/on time; continuous: starts the motor if it is not running.
- Callers: `Rumble_Init` from `mainproc` (tu_19450); `Rumble_SendCmd` from 12 functions
  (`Dialog_LoadByName`, pause `Pause_Update`, tu_0A450 `Area_Enter`/`GameOver_Update`, tu_19450
  `ScreenShake`, tu_304C0 `Obj_TakeDamage`, tu_66C50 `Iolaus_Update`, tu_6BA50
  `Hercules_AnimMove`/`Hercules_Update`, tu_72FD0 `Serena_Update`/`Serena_Actions`, tu_7A8B0 `HitEffect_Create`).
- Data owned: `.data` `sRumbleOffTicks..sRumblePulsed` (state, strength tables); the piece also holds
  `0x800B4BA8..0x800B4BBF` (`0,0,0,0,1` and `D_800B4BBC`, read by `WaitButton_State` in src/game/ui/save):
  probably the next object's data, not checked. `.bss` `0x801453D0..0x80145E00`: thread + stack
  (0x9B0), ring, index, counter, timer message, port, `OSMesg[4]`, `OSTimer`, `OSMesgQueue`
  (`gRumbleQueue` is sized 0x58 by splat; the queue is 0x18, the rest is padding up to `fade`'s
  `.bss` at `0x80145E40`). `.rodata`: the jump table `jtbl_80001800` (emitted by the C).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Rumble_Init` | clear ring state, create queue, start thread, start the 25 ms timer | `mainproc` | matching | `Rumble_Init` (tentative) |
| `Rumble_SendCmd` | post `{cmd, arg}` through the 4-entry ring (blocking) | 12 functions | matching | `Rumble_SendCmd` (tentative) |
| `Rumble_ThreadMain` | command loop, rumble on/off per tick | `Rumble_Init` (thread entry) | matching | `Rumble_ThreadMain` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/core/rumble` | `src/game/core/rumble` | tentative | only effect is motor on/off through tu_1DEA0 (`osMotorStart`/`osMotorStop`) |
| `Rumble_Init` | `Rumble_Init` | tentative | as above |
| `Rumble_SendCmd` | `Rumble_SendCmd` | tentative | as above |
| `Rumble_ThreadMain` | `Rumble_ThreadMain` | tentative | as above |
| `Rumble_MotorOn` | `Rumble_MotorOn` | tentative | posts start=1 to the motor queue (tu_1DEA0; not analysed further) |
| `Rumble_MotorOff` | `Rumble_MotorOff` | tentative | posts start=0 to the motor queue |
| `gRumblePulseTimes` | `gRumblePulseTimes` | tentative | `[2][10]` off/on ticks per strength |
| `gRumbleQueue` | `gRumbleQueue` | tentative | commands and ticks |

## Proposed atlas changes

- Sizes/types: `gRumblePulseTimes` `s32[2][10]` (0x50); `sRumbleThread` `OSThread` + `u8[0x800]` stack (0x9B0,
  as splat has it; the stack has no label); `sRumbleCmdRing` `ThreadCmd[4]` (0x20; `sRumbleCmdRing+0x4` is
  `sRumbleCmdRing[0].arg`); `sRumbleTickMsg` `ThreadCmd` (0x8; `sRumbleTickMsg+0x4` is its `.arg`);
  `sRumbleMesgBuf` `OSMesg[4]`; `sRumbleTimer` `OSTimer`; `gRumbleQueue` `OSMesgQueue` (0x18).
- `ThreadCmd` (`include/types/audio.h`, "Audio thread command") is now also the rumble command:
  its comment could say so, or it could get a shared name (`{cmd, arg}` thread command).
- New header `src/game/core/cont.h`: `gRumbleMotorOn[]`, `Rumble_MotorOn(s32 port)`,
  `Rumble_MotorOff(s32 port)` (both `void`; return values unused here).

## Toolchain / matching notes

- `osSetTimer`'s countdown and interval are both `OS_USEC_TO_CYCLES(25000)` (64-bit constants
  appear as `addiu $a2, $zero, 0` + `lui/ori` pairs).
- The tick code tests `--remaining != 0` first (the stop path is the `else`), and keeps the explicit
  `case 6:` so the jump table has 7 entries.

## Identification pass (data)

Names proposed (tentative): `sRumbleOffTicks`/`sRumbleOnTicks` (`sRumbleOffTicks`/`44`),
`sRumblePhaseTicks`, `sRumbleActive`, `sRumbleTicksLeft`, `sRumblePulsed`, `sRumbleThread`
(`sRumbleThread`, now sized 0x1B0) + `sRumbleStack` (new row `sRumbleStack`, 0x800), `sRumbleCmdRing`,
`sRumbleCmdNext`, `sRumbleTickMsg`, `sRumblePort`, `sRumbleMesgBuf`, `sRumbleTimer`.
