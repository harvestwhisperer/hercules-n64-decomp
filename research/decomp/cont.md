# src/game/core/cont — controllers, rumble pak and Controller Pak

## Summary

The game's SI layer: controller init and reading, the rumble pak motor thread, and the Controller
Pak (save file) functions behind the mempak commands of `Mempak_RunCommand` (src/game/core/main).

- **Evidence**: only libultra SI calls — `osContInit`, `osContStartReadData`/`osContGetReadData`,
  `osSetEventMesg(OS_EVENT_SI)`, `osPfsIsPlug`, `osPfsInitPak`, `osPfsChecker`, `osPfsFindFile`,
  `osPfsAllocateFile`, `osPfsReadWriteFile`, `osPfsDeleteFile`, `osPfsFileState`,
  `osPfsNumFiles`, `osPfsFreeBlocks`, `osMotorInit`, `osMotorStart`, `osMotorStop`; strings
  `"file exists"`, `"HERCULES"` (the save file name), `"Bad KillPak command:%d\n"`; the
  Controller Pak character table `gPakCharTable` (`" 0123456789ABC…Z!\"#'*+,-./:=?@"`, codes 15..65).
- **Save file**: company code `0x3630` ("60"), game code `0x4E484345` "NHCE" (PAL `0x4E484350`
  "NHCP"), name "HERCULES" converted to pak characters, empty extension. `save`'s
  `Save_WriteSlot(slot)` writes the 0x520-byte checkpoint `gSaveFile[slot]` with
  `Pak_WriteFile("HERCULES", …, 0x520, slot)`; the file is allocated with room for 3 slots.
  `Save_ReadFile` reads it with `Pak_ReadFile`.
- **SI lock**: `sSiLockQueue` is a 4-message queue used as a mutex (one message = free):
  `SiLock_Init` creates it, `SiLock_Take` takes it, `SiLock_Release` releases it.
  `Pak_Lock`/`Pak_Unlock` wrap it with a "held" flag `sPakLockHeld` so pak functions can
  nest.
- **Motor thread** (id 8, priority 15, 0x2000-byte stack): `Rumble_MotorOn`/`Rumble_MotorOff`
  post the single command `sMotorCmd` (`MotorCmd {s16 start; s32 port}`) to `sMotorQueue`;
  `Rumble_MotorThread` runs `osMotorStart`/`osMotorStop` under the SI lock and sets
  `gRumbleMotorOn[port]` (motor running). `Rumble_MotorOn` re-probes the rumble pak at most every
  300 frames (`gFrameCount` frame counter, `sRumbleProbeFrame` last probe) and posts mempak command 101
  (`gDialogVars.unk_9C = 101` → `Rumble_Reinit(0)`) when it is gone.
- **Controller reading** (`Cont_Read`, once per frame from `Game_Update`): for controller 0
  stores held buttons `gContHeld`, pressed `gContPressed = (cur ^ prev) & cur` (prev in
  `sContPrevButtons`), stick `gContStickX`/`gContStickY`; sets `gZLatch` on Z.
- **Pak state flags** (`.data`): `sRumblePakFound[4]` rumble pak found per port, `gPakDamaged` pak
  damaged/inconsistent (`PFS_ERR_ID_FATAL` from InitPak, `PFS_ERR_INCONSISTENT` from FindFile),
  `gPakReady` pak initialised, `sPakChanged` pak changed (`PFS_ERR_NEW_PACK`), `sPakNoSaveFile` save
  file missing (`PFS_ERR_INVALID`), `sPakFilesUsed` files used, `gPakFreeBytes` free bytes,
  `sPakRepairTried` set after a repair / repaired pak OK.
- **Mempak commands** (results stored by `Mempak_RunCommand` in `gDialogVars.unk_A0`, read by
  `src/game/ui/save`): 1 `Mempak_CheckPak`, 3 `Mempak_SaveCheckpoint`, 5 `Mempak_CheckSave`, 7 `Mempak_CheckRumble`,
  9 `Mempak_Repair`, 15 `Mempak_ClearDamaged`, 16 `Mempak_ClearFlags`, 20 `Mempak_KillPak` ("KillPak"),
  101 `Rumble_Reinit`. Results seen: 2 no pak, 3 save file found, 4 rumble pak, 5 Controller Pak
  (not yet initialised / OK after repair), 6 no rumble pak, 8 save failed or pak damaged,
  10 damaged and repair attempted, 11 pak changed, 12 no save file (room to create one),
  13 no save file and no room (< 16 pages free or 16 notes used), 14 rumble pak / acknowledged,
  17 checkpoint saved.
- Data owned: `.data` `D_800AE000..D_800AE08F`, `.bss` `sMotorMesgBuf..0x80103940`, `.rodata`
  `0x800014C0..0x800014FF` (`""`, the three strings, and 12 bytes of zero padding up to the next
  object's 16-byte alignment — reproduced by the linker once the strings are C literals).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `SiLock_Init` | create the SI lock queue (free) | `SiLock_Take` | matching | `SiLock_Init` (tentative) |
| `SiLock_Take` | take the SI lock, creating it on first use | D364, D5E4, DBD4, E33C | matching | `SiLock_Take` (tentative) |
| `SiLock_Release` | release the SI lock | D364, D5E4, DC0C, E33C | matching | `SiLock_Release` (tentative) |
| `Rumble_MotorThread` | motor thread: start/stop command per port | `Cont_Init` (thread entry) | matching | `Rumble_MotorThread` (tentative) |
| `Rumble_MotorOn` | post motor start; periodic rumble pak re-probe, mempak command 101 when missing | `Rumble_ThreadMain` | matching | (keep) |
| `Rumble_MotorOff` | post motor stop | `Rumble_ThreadMain`, D7B4, D99C, E718 | matching | (keep) |
| `Rumble_StopNow` | `osMotorInit` + `osMotorStop` directly | `prenmi_proc`, tu_0A450 `Area_Enter`, pause `Pause_Update` | matching | `Rumble_StopNow` (tentative) |
| `Cont_Read` | read controllers, update controller-0 globals; returns connected bits | `Game_Update` | matching | `Cont_Read` (tentative) |
| `Cont_Init` | SI queue + event, motor queue/thread, `osContInit`, `osPfsIsPlug`, identify pak | `mainproc` | matching | `Cont_Init` (tentative) |
| `Pak_Identify` | identify the pak in port 0: 0 none, 1 Controller Pak, 2 rumble pak, 3 damaged | D6D4, save `PakCheck_State`/`NoteMenu_Draw`, level `FrontEnd_MenuUpdate` | matching | `Pak_Identify` (tentative) |
| `Pak_GetFilesUsed` | rescan (`Pak_Scan(init)`, its own `$a0` passed through), return files used | save `PakCheck_State` | matching | `Pak_GetFilesUsed` (tentative) |
| `Cont_IsConnected` | controller connected bit of a port | save `NoController_State` | matching | `Cont_IsConnected` (tentative) |
| `Pak_IsPlugged` | pak plugged bit of a port | D94C, E378, save `Save_WriteSlot`/`Save_ReadFile` | matching | `Pak_IsPlugged` (tentative) |
| `Rumble_IsPresent` | rumble pak found in a port | D99C, E378 | matching | `Rumble_IsPresent` (tentative) |
| `Pak_PollPlugged` | poll `osPfsIsPlug`, return plugged bit | E378, E454, save, level | matching | `Pak_PollPlugged` (tentative) |
| `Rumble_Probe` | poll + `osMotorInit` probe; sets `sRumblePakFound[port]` | `Rumble_MotorOn`, E378, E454, E5C8 | matching | `Rumble_Probe` (tentative) |
| `Pak_ClearPlugged` | clear the plugged bit of a port | E604, E6CC, save | matching | `Pak_ClearPlugged` (tentative) |
| `Rumble_MotorInit` | `osMotorInit` of a port | none (unused) | matching | — |
| `Pak_Check` | `osPfsChecker` under the lock | none (unused) | matching | `Pak_Check` (tentative) |
| `Pak_Repair` | `osPfsChecker`, rescan, look for the save file; returns still damaged | E604, save `PakRepairAsk_State` | matching | `Pak_Repair` (tentative) |
| `Pak_Lock` | take the SI lock unless held | many | matching | `Pak_Lock` (tentative) |
| `Pak_Unlock` | release the SI lock if held | many | matching | `Pak_Unlock` (tentative) |
| `Pak_WriteFile` | write slot `slot` of a file (create with 3 slots; `fatal_error("file exists")`) | save `Save_WriteSlot` | NON_MATCHING: register allocation of the first FindFile result / constant 5 (kept in `$s6`) | `Pak_WriteFile` (tentative) |
| `Pak_DeleteNote` | delete note `n`, refresh its state | save `NoteMenu_Draw` | matching | `Pak_DeleteNote` (tentative) |
| `Pak_ReadFile` | read a file (buffer pre-filled with `'*'`) | save `Save_ReadFile` | NON_MATCHING: result computed in `$s0` instead of `$v0` (3 insns) | `Pak_ReadFile` (tentative) |
| `Pak_FindSaveFile` | look for "HERCULES", set changed/missing/inconsistent flags | DB44, E3CC, E454 | matching | `Pak_FindSaveFile` (tentative) |
| `Pak_Scan` | rescan port 0 (InitPak if `init`), 16 note states, free bytes | many | matching | `Pak_Scan` (tentative) |
| `Pak_EncodeName` | ASCII → pak characters into `sPakNameBuf` | DC44, DEB0, DF84 | NON_MATCHING: loop layout (ROM re-tests the character after the store) | `Pak_EncodeName` (tentative) |
| `Pak_DecodeName` | pak characters → ASCII into `sPakNameBuf` | DDCC, save `NoteMenu_Draw` | NON_MATCHING: source pointer / counter register allocation | `Pak_DecodeName` (tentative) |
| `Pak_GetFreeBytes` | free bytes on the pak | save `NoteMenu_Draw` | matching | `Pak_GetFreeBytes` (tentative) |
| `Mempak_CheckPak` | mempak cmd 1: 4 rumble, 5 Controller Pak, 2 none | `Mempak_RunCommand` | matching | — |
| `Mempak_SaveCheckpoint` | mempak cmd 3: save checkpoint `gSaveSlot`, verify; 17 OK / 8 | `Mempak_RunCommand` | NON_MATCHING: last branch inverted (12 insns) | `Mempak_SaveCheckpoint` (tentative) |
| `Mempak_CheckSave` | mempak cmd 5: full pak / save file check | `Mempak_RunCommand` | matching | — |
| `Mempak_CheckRumble` | mempak cmd 7: 14 if rumble pak, else 6 | `Mempak_RunCommand`, save `RumbleInsert_State` | matching | — |
| `Mempak_Repair` | mempak cmd 9: repair | `Mempak_RunCommand` | matching | — |
| `Mempak_ClearDamaged` | mempak cmd 15: clear damaged flag, 5 | `Mempak_RunCommand`, save, level | matching | — |
| `Mempak_ClearFlags` | mempak cmd 16: clear flags, 14 | `Mempak_RunCommand` | matching | — |
| `Mempak_KillPak` | mempak cmd 20 "KillPak": clear plugged bit, 2 | `Mempak_RunCommand` | matching | `Mempak_KillPak` (named: own message) |
| `Rumble_Reinit` | mempak cmd 101: rumble pak init | `Mempak_RunCommand` | matching | `Rumble_Reinit` (tentative) |

34 of 39 match; 5 NON_MATCHING.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `SiLock_Init` | `SiLock_Init` | tentative | queue used as mutex around SI calls |
| `SiLock_Take` | `SiLock_Take` | tentative | as above |
| `SiLock_Release` | `SiLock_Release` | tentative | as above |
| `Rumble_MotorThread` | `Rumble_MotorThread` | tentative | thread loop around `osMotorStart`/`osMotorStop` |
| `Rumble_StopNow` | `Rumble_StopNow` | tentative | `osMotorStop`, called from `prenmi_proc` |
| `Cont_Read` | `Cont_Read` | tentative | `osContStartReadData`/`osContGetReadData` |
| `Cont_Init` | `Cont_Init` | tentative | `osContInit`, `osSetEventMesg(OS_EVENT_SI)` |
| `Pak_Identify` | `Pak_Identify` | tentative | `osPfsInitPak` / `osMotorInit` result codes |
| `Rumble_Probe` | `Rumble_Probe` | tentative | `osMotorInit` |
| `Pak_Repair` | `Pak_Repair` | tentative | `osPfsChecker` |
| `Pak_Lock` / `Pak_Unlock` | `Pak_Lock` / `Pak_Unlock` | tentative | nesting wrapper of the SI lock |
| `Pak_WriteFile` / `Pak_ReadFile` | `Pak_WriteFile` / `Pak_ReadFile` | tentative | `osPfsReadWriteFile` WRITE/READ |
| `Pak_DeleteNote` | `Pak_DeleteNote` | tentative | `osPfsDeleteFile` |
| `Pak_FindSaveFile` | `Pak_FindSaveFile` | tentative | `osPfsFindFile("HERCULES")` |
| `Pak_Scan` | `Pak_Scan` | tentative | `osPfsNumFiles`/`FileState`/`FreeBlocks` |
| `Pak_EncodeName` / `Pak_DecodeName` | `Pak_EncodeName` / `Pak_DecodeName` | tentative | pak character table |
| `Pak_GetFreeBytes` | `Pak_GetFreeBytes` | tentative | `osPfsFreeBlocks` |
| `Mempak_KillPak` | `Mempak_KillPak` | named | its own "Bad KillPak command:%d\n" |
| `gContHeld` / `gContPressed` | `gContHeld` / `gContPressed` | tentative | from `OSContPad.button` |
| `gContStickX` / `gContStickY` | `gContStickX` / `gContStickY` | tentative | `OSContPad.stick_x/y` |
| `gSiMesgQueue` | `gSiMesgQueue` | tentative | `osSetEventMesg(OS_EVENT_SI)` |
| `gPfs` | `gPfs` | tentative | `OSPfs[4]` |
| `gPakNotes` / `gPakNoteErr` | `gPakNotes` / `gPakNoteErr` | tentative | `osPfsFileState` output / result |
| `gPakCharTable` | `gPakCharTable` | tentative | character table string |

TU id: `src/game/core/cont` or `src/game/pak` (tentative; no file-name string).

## Proposed atlas changes

- `gPakFreeBytes+0x1` is not a symbol: `gPakCharTable[c - 15]` in `Pak_DecodeName` folds to
  `gPakCharTable - 15` = `0x800AE041`. `gPakFreeBytes` is an `s32` (free bytes, 4 bytes). Delete the row.
- Types/sizes: `sMotorMesgBuf` `OSMesg[1]` (+pad, 0x10); `sMotorThread` `OSThread` 0x1B0 (new row
  `sMotorStack` `u8[0x2000]` stack added); `sContStatus` `OSContStatus[4]`; `sSiLockMesgBuf`
  `OSMesg[4]`; `sPakPlugged`/`sContConnected` `u8`; `gSiMesgQueue`/`sSiLockQueue`/`sMotorQueue`
  `OSMesgQueue`; `sPakNameBuf` `char[0x100]`; `gPakNoteErr` `s32[16]`; `gPfs` `OSPfs[4]`;
  `gPakNotes` `OSPfsState[16]` (0x200: `gPakNotes+0x4`, `gPakNotes+0x8`, `gPakNotes+0xA`, `gPakNotes+0xE`
  are fields of entry 0 — `game_code`, `company_code`, `ext_name`, `game_name`); `sMotorCmd`
  `MotorCmd` (new type; `sMotorCmd+0x4` is `.port`); `sSiMesgBuf` `OSMesg`; `gRumbleMotorOn`
  `s32[4]`; `sContPads` `OSContPad[4]` (`sContPads+0x2`/`B` are `[0].stick_x/stick_y`).
- `gContHeld`, `sContPrevButtons`, `gContPressed`, `gContStickX`, `gContStickY` are 0x10 each: probably
  `s32[4]` per controller, only `[0]` used (kept as `s32` scalars in the header because other TUs
  use them that way).
- `.data`: `D_800AE000` unreferenced word; `D_800AE014[4]` only `[0]` cleared; `sRumbleProbeFrame`
  is followed by two unreferenced words (0, -1).
- New prototype in `save.h`: `s32 Save_WriteSlot(s32 slot)` (saves checkpoint `slot` to the pak).

## Version differences

Line for `docs/version_diffs.md` (PAL immediates): `Pak_WriteFile`, `Pak_ReadFile`,
`Pak_FindSaveFile` use the Controller Pak game code "NHCP" (`0x4E484350`) instead of "NHCE".

## Toolchain / matching notes

- `Pak_GetFilesUsed` sets no `$a0` before calling `Pak_Scan`: it takes an argument and passes it
  on unchanged (save's `PakCheck_State` calls it with 0), so it is `Pak_GetFilesUsed(s32 init)`.
- `Cont_Init` passes the thread stack top and `osContInit`'s status array separately even
  though both are `0x80103360`: two symbols (`sMotorStack + 0x2000` and `sContStatus`).
- `Cont_Read` needs `&sContPrevButtons` in a local pointer, taken after the button load.
- `Rumble_MotorThread`: `switch (start) { case 1: …; case 0: … }` gives the ROM's test order.
- `Pak_Identify` keeps `port = 0` in a register after the `PFS_ERR_ID_FATAL || PFS_ERR_DEVICE`
  join (cse forgets the constant there), so `1 << port` is computed at run time.
- `Pak_DeleteNote` indexes `gPakNotes[fileNo].field` each time (no `state` pointer).
- `Pak_Scan` / `Mempak_CheckSave`: a single `result` variable returned at the end.
- `Pak_Repair` and the `ret == 0 ? size : 0` pattern: see the NON_MATCHING notes above.

## Identification pass (data)

Names proposed (tentative): pak flags `gPakDamaged` (`gPakDamaged`), `gPakReady` (`gPakReady`),
`gPakFreeBytes` (`gPakFreeBytes`), `sPakChanged`, `sPakNoSaveFile`, `sPakFilesUsed`, `sPakLockHeld`,
`sPakRepairTried` (`sPakRepairTried`: the repair command sets it; a damaged pak then reports 10, not 8),
`sRumblePakFound`, `sRumbleProbeFrame`, `sSiLockCreated`; SI objects `sContStatus`, `sContPads`,
`sContConnected`, `sContPrevButtons`, `sPakPlugged`, `sPakNameBuf`, `sSiLockQueue`/`sSiLockMesgBuf`,
`sSiMesgBuf`; motor thread `sMotorThread`/`sMotorStack`/`sMotorQueue`/`sMotorMesgBuf`/`sMotorCmd`
(type `MotorCmd` → `MotorCmd`), `gRumbleMotorOn` (`gRumbleMotorOn`, read by rumble); `gZPressed`
(`gZLatch`: set on Z here, consumed by the hercules/iolaus/serena updates). Mempak command
functions: `Mempak_CheckPak` (1), `Mempak_CheckSave` (5), `Mempak_CheckRumble` (7), `Mempak_Repair`
(9), `Mempak_ClearDamaged` (15), `Mempak_ClearFlags` (16); `Rumble_MotorInit` (`Rumble_MotorInit`).
Atlas sizes filled for the threads, queues, `OSContStatus[4]`, `gPfs` (0x1A0), the name buffer.
`gContHeld` is still a scalar in `cont.h` although its block is 0x10 like `gContPressed[4]`.
