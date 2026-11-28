# src/game/cont — controllers, rumble pak and Controller Pak

## Summary

The game's SI layer: controller init and reading, the rumble pak motor thread, and the Controller
Pak (save file) functions behind the mempak commands of `Mempak_RunCommand` (src/game/main).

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
- **SI lock**: `D_80103518` is a 4-message queue used as a mutex (one message = free):
  `SiLock_Init` creates it, `SiLock_Take` takes it, `SiLock_Release` releases it.
  `Pak_Lock`/`Pak_Unlock` wrap it with a "held" flag `D_800AE04C` so pak functions can
  nest.
- **Motor thread** (id 8, priority 15, 0x2000-byte stack): `Rumble_MotorOn`/`Rumble_MotorOff`
  post the single command `D_801038F0` (`Unk_801038F0 {s16 start; s32 port}`) to `D_80103900`;
  `Rumble_MotorThread` runs `osMotorStart`/`osMotorStop` under the SI lock and sets
  `D_80103918[port]` (motor running). `Rumble_MotorOn` re-probes the rumble pak at most every
  300 frames (`D_800BDE08` frame counter, `D_800AE030` last probe) and posts mempak command 101
  (`gDialogVars.unk_9C = 101` → `Rumble_Reinit(0)`) when it is gone.
- **Controller reading** (`Cont_Read`, once per frame from `Game_Update`): for controller 0
  stores held buttons `gContHeld`, pressed `gContPressed = (cur ^ prev) & cur` (prev in
  `D_801033B0`), stick `gContStickX`/`gContStickY`; sets `D_80146064` on Z.
- **Pak state flags** (`.data`): `D_800AE004[4]` rumble pak found per port, `D_800AE024` pak
  damaged/inconsistent (`PFS_ERR_ID_FATAL` from InitPak, `PFS_ERR_INCONSISTENT` from FindFile),
  `D_800AE028` pak initialised, `D_800AE044` pak changed (`PFS_ERR_NEW_PACK`), `D_800AE048` save
  file missing (`PFS_ERR_INVALID`), `D_800AE03C` files used, `D_800AE040` free bytes,
  `D_800AE084` set after a repair / repaired pak OK.
- **Mempak commands** (results stored by `Mempak_RunCommand` in `gDialogVars.unk_A0`, read by
  `src/game/save`): 1 `func_8001E378`, 3 `Mempak_SaveCheckpoint`, 5 `func_8001E454`, 7 `func_8001E5C8`,
  9 `func_8001E604`, 15 `func_8001E6A4`, 16 `func_8001E6B4`, 20 `Mempak_KillPak` ("KillPak"),
  101 `Rumble_Reinit`. Results seen: 2 no pak, 3 save file found, 4 rumble pak, 5 Controller Pak
  (not yet initialised / OK after repair), 6 no rumble pak, 8 save failed or pak damaged,
  10 damaged and repair attempted, 11 pak changed, 12 no save file (room to create one),
  13 no save file and no room (< 16 pages free or 16 notes used), 14 rumble pak / acknowledged,
  17 checkpoint saved.
- Data owned: `.data` `D_800AE000..D_800AE08F`, `.bss` `D_801011A0..0x80103940`, `.rodata`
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
| `Rumble_Probe` | poll + `osMotorInit` probe; sets `D_800AE004[port]` | `Rumble_MotorOn`, E378, E454, E5C8 | matching | `Rumble_Probe` (tentative) |
| `Pak_ClearPlugged` | clear the plugged bit of a port | E604, E6CC, save | matching | `Pak_ClearPlugged` (tentative) |
| `func_8001DAA4` | `osMotorInit` of a port | none (unused) | matching | — |
| `Pak_Check` | `osPfsChecker` under the lock | none (unused) | matching | `Pak_Check` (tentative) |
| `Pak_Repair` | `osPfsChecker`, rescan, look for the save file; returns still damaged | E604, save `PakRepairAsk_State` | matching | `Pak_Repair` (tentative) |
| `Pak_Lock` | take the SI lock unless held | many | matching | `Pak_Lock` (tentative) |
| `Pak_Unlock` | release the SI lock if held | many | matching | `Pak_Unlock` (tentative) |
| `Pak_WriteFile` | write slot `slot` of a file (create with 3 slots; `fatal_error("file exists")`) | save `Save_WriteSlot` | NON_MATCHING: register allocation of the first FindFile result / constant 5 (kept in `$s6`) | `Pak_WriteFile` (tentative) |
| `Pak_DeleteNote` | delete note `n`, refresh its state | save `NoteMenu_Draw` | matching | `Pak_DeleteNote` (tentative) |
| `Pak_ReadFile` | read a file (buffer pre-filled with `'*'`) | save `Save_ReadFile` | NON_MATCHING: result computed in `$s0` instead of `$v0` (3 insns) | `Pak_ReadFile` (tentative) |
| `Pak_FindSaveFile` | look for "HERCULES", set changed/missing/inconsistent flags | DB44, E3CC, E454 | matching | `Pak_FindSaveFile` (tentative) |
| `Pak_Scan` | rescan port 0 (InitPak if `init`), 16 note states, free bytes | many | matching | `Pak_Scan` (tentative) |
| `Pak_EncodeName` | ASCII → pak characters into `D_801033D0` | DC44, DEB0, DF84 | NON_MATCHING: loop layout (ROM re-tests the character after the store) | `Pak_EncodeName` (tentative) |
| `Pak_DecodeName` | pak characters → ASCII into `D_801033D0` | DDCC, save `NoteMenu_Draw` | NON_MATCHING: source pointer / counter register allocation | `Pak_DecodeName` (tentative) |
| `Pak_GetFreeBytes` | free bytes on the pak | save `NoteMenu_Draw` | matching | `Pak_GetFreeBytes` (tentative) |
| `func_8001E378` | mempak cmd 1: 4 rumble, 5 Controller Pak, 2 none | `Mempak_RunCommand` | matching | — |
| `Mempak_SaveCheckpoint` | mempak cmd 3: save checkpoint `D_800C8190`, verify; 17 OK / 8 | `Mempak_RunCommand` | NON_MATCHING: last branch inverted (12 insns) | `Mempak_SaveCheckpoint` (tentative) |
| `func_8001E454` | mempak cmd 5: full pak / save file check | `Mempak_RunCommand` | matching | — |
| `func_8001E5C8` | mempak cmd 7: 14 if rumble pak, else 6 | `Mempak_RunCommand`, save `RumbleInsert_State` | matching | — |
| `func_8001E604` | mempak cmd 9: repair | `Mempak_RunCommand` | matching | — |
| `func_8001E6A4` | mempak cmd 15: clear damaged flag, 5 | `Mempak_RunCommand`, save, level | matching | — |
| `func_8001E6B4` | mempak cmd 16: clear flags, 14 | `Mempak_RunCommand` | matching | — |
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

TU id: `src/game/cont` or `src/game/pak` (tentative; no file-name string).

## Proposed atlas changes

- `D_800AE041` is not a symbol: `gPakCharTable[c - 15]` in `Pak_DecodeName` folds to
  `gPakCharTable - 15` = `0x800AE041`. `D_800AE040` is an `s32` (free bytes, 4 bytes). Delete the row.
- Types/sizes: `D_801011A0` `OSMesg[1]` (+pad, 0x10); `D_801011B0` `OSThread` 0x1B0 (new row
  `D_80101360` `u8[0x2000]` stack added); `D_80103360` `OSContStatus[4]`; `D_80103370`
  `OSMesg[4]`; `D_80103390`/`D_80103510` `u8`; `gSiMesgQueue`/`D_80103518`/`D_80103900`
  `OSMesgQueue`; `D_801033D0` `char[0x100]`; `gPakNoteErr` `s32[16]`; `gPfs` `OSPfs[4]`;
  `gPakNotes` `OSPfsState[16]` (0x200: `D_801036F4`, `D_801036F8`, `D_801036FA`, `D_801036FE`
  are fields of entry 0 — `game_code`, `company_code`, `ext_name`, `game_name`); `D_801038F0`
  `Unk_801038F0` (new type; `D_801038F4` is `.port`); `D_801038FC` `OSMesg`; `D_80103918`
  `s32[4]`; `D_80103928` `OSContPad[4]` (`D_8010392A`/`B` are `[0].stick_x/stick_y`).
- `gContHeld`, `D_801033B0`, `gContPressed`, `gContStickX`, `gContStickY` are 0x10 each: probably
  `s32[4]` per controller, only `[0]` used (kept as `s32` scalars in the header because other TUs
  use them that way).
- `.data`: `D_800AE000` unreferenced word; `D_800AE014[4]` only `[0]` cleared; `D_800AE030`
  is followed by two unreferenced words (0, -1).
- New prototype in `save.h`: `s32 Save_WriteSlot(s32 slot)` (saves checkpoint `slot` to the pak).

## Version differences

Line for `docs/version_diffs.md` (PAL immediates): `Pak_WriteFile`, `Pak_ReadFile`,
`Pak_FindSaveFile` use the Controller Pak game code "NHCP" (`0x4E484350`) instead of "NHCE".

## Toolchain / matching notes

- `Pak_GetFilesUsed` sets no `$a0` before calling `Pak_Scan`: it takes an argument and passes it
  on unchanged (save's `PakCheck_State` calls it with 0), so it is `Pak_GetFilesUsed(s32 init)`.
- `Cont_Init` passes the thread stack top and `osContInit`'s status array separately even
  though both are `0x80103360`: two symbols (`D_80101360 + 0x2000` and `D_80103360`).
- `Cont_Read` needs `&D_801033B0` in a local pointer, taken after the button load.
- `Rumble_MotorThread`: `switch (start) { case 1: …; case 0: … }` gives the ROM's test order.
- `Pak_Identify` keeps `port = 0` in a register after the `PFS_ERR_ID_FATAL || PFS_ERR_DEVICE`
  join (cse forgets the constant there), so `1 << port` is computed at run time.
- `Pak_DeleteNote` indexes `gPakNotes[fileNo].field` each time (no `state` pointer).
- `Pak_Scan` / `func_8001E454`: a single `result` variable returned at the end.
- `Pak_Repair` and the `ret == 0 ? size : 0` pattern: see the NON_MATCHING notes above.
