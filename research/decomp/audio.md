# src/game/core/audio — decompilation notes

## Summary

The game's audio front end over libmus 3.14: an audio thread that owns all libmus calls,
the bank/song loader, libmus scheduler callbacks for the game scheduler, sound-emitter game
objects, positional one-shot effects, and music/effect volume fades.

Evidence:
- **Audio thread + command queue**: `Audio_Init` creates `sAudioCmdQueue` (16 messages) and thread
  `sAudioThread` (id 4, priority 15, entry `Audio_ThreadMain`). Its stack is the 0x800 bytes after
  the `OSThread` (0x1B0); the stack top is the address of the command ring `sAudioCmdRing`.
  `Audio_SendCmd(cmd, arg)` writes `{cmd, arg}` into a 16-slot ring and posts it (called from
  7 other TUs).
- **Commands** (jump table `jtbl_80001690`, 23 entries, each case one libmus call):

  | cmd | action |
  |---|---|
  | 0 / 1 / 2 | `MusSetMasterVolume(MUSFLAG_SONGS / EFFECTS / both, arg)` |
  | 3 | play song `arg`: same song and still playing: nothing; same song ended: `MusStartSong` again; other song: stop, `Audio_LoadSong` (DMA into `sSongBuffer`), `MusStartSong`; then `MusHandleSetTempo(sSongTempo)` |
  | 4 | stop song (`MusHandleStop(h, 0)`), loaded song = -1, tempo = 0x80 |
  | 5 | effect bank 0, `MusStartEffect(arg)` |
  | 6 | `MusStartEffect2(arg, sSfxNextVolume, sSfxNextPan, 0, -1)` in the current bank, `MusHandleSetReverb(sSfxNextReverb)`, reverb reset |
  | 7 | bank 0, as 6 with volume `gSfxVolumes0[arg]` |
  | 8 / 9 | bank 0, `sSfxHandle = MusStartEffect(arg)` / stop it |
  | 10 / 11 / 12 | set volume / pan / reverb for the next 6 (7 uses the pan) |
  | 13 / 14 / 15 | song tempo (stored, applied) / volume / pan |
  | 16, 21, 22 | nothing |
  | 17 | sound emitter object (arg): start/restart/update its effect (bank by `+0x88`), volume `+0x50`, pan `+0x4C`, reverb `+0x44`, `MusHandleSetFreqOffset(+0x48 / 10)`; `+0x54 == -1` stops it |
  | 18 | sound emitter update only (volume, pan, reverb, freq) |
  | 19 | `MusSetMarkerCallback(arg)` |
  | 20 | select effect bank 0/1/2 (`MusFxBankSetSingle`) |

- **Banks** (`docs/rom_layout.md`): `Audio_InitMusic` DMAs bank1's pointer table to `sMusicPtrBank`
  and calls `MusInitialize` with a `musConfig` on the stack: 24 channels, sched = game scheduler
  `gSched`, thread priority 0x77, heap `sAudioHeap` (0x20020 bytes), ptr = `sMusicPtrBank`,
  wbk = bank1 wave (cart address), fifo 0x80, 0x200 updates, 22050 Hz, 0x1000 RSP commands,
  retrace count 1, 0x60 DMA buffers of 0x100; `diskrom_handle` (+0x40) left unset. Hercules'
  `MusInitialize` reads `+0x40` (the 3.14 `diskrom_handle` field), so the config is 0x44 bytes,
  as the 0x48-byte stack slot confirms. `Audio_LoadFxBanks` loads banks 2–4: pointer table to
  `sSfxPtrBank0`/`sSfxPtrBank1`/`sSfxPtrBank2`, effect table (`bankN_tbl`) to `sSfxBank0`/`sSfxBank1`/
  `sSfxBank2`, then `MusPtrBankInitialize`, `MusFxBankInitialize`, `MusFxBankSetPtrBank`.
  Effect banks 0/1/2 of the code = ROM banks 2/3/4. Every bss buffer is just larger than its
  ROM piece (`0x9420`→`0x9470`, `0x64A0`→`0x64C8`, `0xFC0`→`0xFD0`, ...).
- **Songs**: `gSongTable` = 18 × `{cart start, cart end, size}`; `Audio_InitMusic` fills `size`.
- **Scheduler callbacks**: `gMusSchedCallbacks` = `{Audio_SchedInstall, Audio_SchedWaitFrame, Audio_SchedDoTask}`, passed
  to `MusSetScheduler` (libmus `musSched`: install, waitframe, dotask). They are libmus's default
  `__OsSchedInstall/__OsSchedWaitFrame/__OsSchedDoTask` rewritten for the game scheduler
  (`scAddClient`, `scGetAudioTaskQ`) with static queues instead of libmus heap memory; the task omits
  `flags = OS_SC_NEEDS_RSP` and uses a 0x58-byte task (no timing fields) and a 4-byte reply.
- **Effect volume tables** `gSfxVolumes0` (0x92 entries), `gSfxVolumes1` (0x95), `gSfxVolumes2` (0x5E):
  one per effect bank, entry counts = `number_of_effects` of bank2/3/4 (`docs/resources.md`).
- **Sound emitters**: `SoundEmitter_Create` creates a game object (type 0x5B, `Obj_Create`) with
  per-frame `SoundEmitter_Update` and removal `SoundEmitter_Remove`; level/mojo/npc code creates them
  (`Mojo_LoadLevel` 4×, `GrypLair_InitScripts` 6×). Volume and reverb fall off linearly from 500 units
  to `range`, pan from `sins` of the angle between the view angle `gSfxListenerAngles[2]` and the
  direction (`atan2s`) to `gSfxListener`'s position.
- **Volume fades**: music volume `gMusicVolume` / ceiling `gMusicVolumeMax` / step `gMusicFadeStep`;
  effects `gSfxVolume` / `gSfxVolumeMax` / `gSfxFadeStep`. Per-frame updaters are called by
  `Game_Update`; `prenmi_proc` calls `Audio_MuteSfxNow` and `Audio_StopSongNow` (mute/stop at once,
  bypassing the thread, before reset).
- `D_80103A70`, `D_801044C4`, `D_801044C8`: unreferenced / written only.
- No differences between versions in this TU's `.text` (all four identical up to addresses).

## Functions (ROM order)

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Audio_Init` | creates the command queue, starts the audio thread | `mainproc` | matching | keep |
| `Audio_SendCmd` | posts `{cmd, arg}` to the thread | level, pause, save, minotaur, tu_0A450, tu_46700, tu_4A0E0 | matching | keep |
| `Audio_ThreadMain` | thread: `Audio_InitMusic`, `Audio_LoadFxBanks`, command loop (table above) | (thread entry) | matching | keep |
| `Audio_PlaySfxAt` | positional one-shot effect `(fx, bank, range, pos, reverb)`: sends 12, 10, 11, 20, 6 | ~76 sites in 18 TUs | matching | `Audio_PlaySfxAt` (tentative) |
| `SoundEmitter_Remove` | emitter removal: cmd 17 with `+0x54 = -1`, `Obj_Free` | object `+0x174` | matching | `SoundEmitter_Remove` (tentative) |
| `SoundEmitter_Update` | emitter per-frame: start delay `+0x8C`, distance/pan, cmd 17; out of range: repeat delay `+0x20 = (+0x30 + rand % +0x60 + 1) * 100`, stop | object `+0x170` | matching (needs an unused `s32[2]` local for the frame size) | `SoundEmitter_Update` (tentative) |
| `SoundEmitter_Create` | creates an emitter `(fx, bank, range)`, returns it | mojo, level, npc, tu_0A450, tu_46700, tu_7A8B0 | matching | `SoundEmitter_Create` (tentative) |
| `Audio_PlayAreaSong` | area (0–63) → song (cmd 3); 14 areas keep the current song | minotaur, tu_0A450, tu_46700, tu_4A0E0 | matching | `Audio_PlayAreaSong` (tentative; "area" is the index's meaning in the callers, not verified) |
| `PiDmaRead` | PI DMA read in 0x2000-byte pieces on `gDmaMesgQueue`, pri 1 = high | tu_1DB90 (2), this TU | matching | keep |
| `Audio_LoadSong` | DMA song `n` into a buffer, waiting for PI idle before and after | `Audio_ThreadMain` | matching | `Audio_LoadSong` (tentative) |
| `Audio_InitMusic` | song sizes, bank1 pointer table, `MusSetScheduler`, `MusInitialize` | `Audio_ThreadMain` | matching | `Audio_InitMusic` (tentative) |
| `Audio_LoadFxBanks` | loads effect banks (ROM banks 2–4) | `Audio_ThreadMain` | matching | `Audio_LoadFxBanks` (tentative) |
| `Audio_SchedInstall` | musSched install | via `gMusSchedCallbacks` | matching | `Audio_SchedInstall` (tentative) |
| `Audio_SchedWaitFrame` | musSched waitframe (`OS_SC_RETRACE_MSG`) | via `gMusSchedCallbacks` | matching | `Audio_SchedWaitFrame` (tentative) |
| `Audio_SchedDoTask` | musSched dotask (`M_AUDTASK`, rspboot, `scGetAudioTaskQ`) | via `gMusSchedCallbacks` | matching | `Audio_SchedDoTask` (tentative) |
| `Audio_FadeOut` | fade music and effects out over n frames | fade (3×) | matching | `Audio_FadeOut` (tentative) |
| `Audio_SetMusicFade` | start music fade (step ≥ ceiling stops the song first) | 14 sites | matching | `Audio_SetMusicFade` (tentative) |
| `Audio_UpdateMusicFade` | per-frame music fade; below 16 stops the song | `Game_Update`, `Audio_SetMusicFade` | matching | `Audio_UpdateMusicFade` (tentative) |
| `Audio_SetSfxFade` | start effects fade | 8 sites | matching | `Audio_SetSfxFade` (tentative) |
| `Audio_UpdateSfxFade` | per-frame effects fade | `Game_Update`, `Audio_SetSfxFade` | matching | `Audio_UpdateSfxFade` (tentative) |
| `Audio_MuteSfxNow` | `MusSetMasterVolume(EFFECTS, 0)` directly | `prenmi_proc` (3), tu_0A450 | matching | `Audio_MuteSfxNow` (tentative) |
| `Audio_RestoreSfxVolumeNow` | `MusSetMasterVolume(EFFECTS, gSfxVolumeMax)` directly | tu_0A450 | matching | `Audio_RestoreSfxVolumeNow` (tentative) |
| `Audio_StopSongNow` | stop the song directly | `prenmi_proc` (3) | matching | `Audio_StopSongNow` (tentative) |
| `Audio_GetSfxVolume` | get effect volume `(bank, fx)` | level (5 functions) | matching | `Audio_GetSfxVolume` (tentative) |
| `Audio_SetSfxVolume` | set effect volume `(bank, fx, vol)` | level (5 functions) | matching | `Audio_SetSfxVolume` (tentative) |

All 25 functions match.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Audio_PlaySfxAt` | `Audio_PlaySfxAt` | tentative | cmds 10/11/12/20/6 (volume, pan, reverb, bank, `MusStartEffect2`) from distance to a position |
| `SoundEmitter_Remove` | `SoundEmitter_Remove` | tentative | object `+0x174` callback; stops effect, frees object |
| `SoundEmitter_Update` | `SoundEmitter_Update` | tentative | object `+0x170` callback; cmd 17 |
| `SoundEmitter_Create` | `SoundEmitter_Create` | tentative | `Obj_Create(0x5B)`, installs both callbacks |
| `Audio_PlayAreaSong` | `Audio_PlayAreaSong` | tentative | index → cmd 3 (play song) |
| `Audio_LoadSong` | `Audio_LoadSong` | tentative | `PiDmaRead` of a `gSongTable` entry |
| `Audio_InitMusic` | `Audio_InitMusic` | tentative | `MusSetScheduler`, `MusInitialize` |
| `Audio_LoadFxBanks` | `Audio_LoadFxBanks` | tentative | `MusPtrBankInitialize`/`MusFxBankInitialize`/`MusFxBankSetPtrBank` ×3 |
| `Audio_SchedInstall` | `Audio_SchedInstall` | tentative | `musSched.install` slot of `gMusSchedCallbacks` |
| `Audio_SchedWaitFrame` | `Audio_SchedWaitFrame` | tentative | `musSched.waitframe` slot |
| `Audio_SchedDoTask` | `Audio_SchedDoTask` | tentative | `musSched.dotask` slot |
| `Audio_FadeOut` | `Audio_FadeOut` | tentative | negative steps volume/frames |
| `Audio_SetMusicFade` / `Audio_UpdateMusicFade` | `Audio_SetMusicFade` / `Audio_UpdateMusicFade` | tentative | cmd 0 with a stepped volume |
| `Audio_SetSfxFade` / `Audio_UpdateSfxFade` | `Audio_SetSfxFade` / `Audio_UpdateSfxFade` | tentative | cmd 1 with a stepped volume |
| `Audio_MuteSfxNow` / `Audio_RestoreSfxVolumeNow` / `Audio_StopSongNow` | `Audio_MuteSfxNow` / `Audio_RestoreSfxVolumeNow` / `Audio_StopSongNow` | tentative | direct libmus calls from `prenmi_proc` |
| `Audio_GetSfxVolume` / `Audio_SetSfxVolume` | `Audio_GetSfxVolume` / `Audio_SetSfxVolume` | tentative | per-bank volume table read/write |
| `gSfxVolumes0` / `gSfxVolumes1` / `gSfxVolumes2` | `gSfxVolumes0/1/2` | tentative | volume argument of `MusStartEffect2`; sizes = bank effect counts |
| `gSongTable` | `gSongTable` | tentative | `{start, end, size}` ×18, DMA source of songs |
| `gMusSchedCallbacks` | `gAudioSched` | tentative | `MusSetScheduler` argument |
| `sSongHandle` / `sCurSong` / `sSongTempo` | `sSongHandle` / `gSongLoaded` / `sSongTempo` | tentative | cmds 3/4/13 |
| `sAudioThread` | `sAudioThread` | tentative | `osCreateThread` |
| `sAudioCmdQueue` / `sAudioCmdRing` | `sAudioCmdQueue` / `sAudioCmdRing` | tentative | `Audio_SendCmd` |
| `sAudioHeap` | `sAudioHeap` | tentative | `musConfig.heap`, length 0x20020 = bss size |
| `sSongBuffer` | `sSongBuffer` | tentative | `MusStartSong` argument |
| `sMusicPtrBank` | `sMusicPtrBank` | tentative | `musConfig.ptr` (bank1 pointer table) |

## Proposed atlas changes

- `sAudioThread` (`0x9B0`) is `OSThread` (0x1B0) + the 0x800-byte stack: add a `sAudioStack` stack
  label (size 0x800) and size `sAudioThread` 0x1B0.
- `sAudioCmdRing+0x4` is the `arg` field of the ring `sAudioCmdRing` (16 × 8 = 0x80; give `sAudioCmdRing`
  size 0x80); `gSongTable+0x4`/`gSongTable+0x8` are fields of `gSongTable` (size 0xD8). Rows for the
  field labels could go once the data is in C.
- Sizes: `gSfxVolumes0` 0x248, `gSfxVolumes1` 0x254, `gSfxVolumes2` 0x178, `gMusSchedCallbacks` 0xC,
  `sSfxNextReverb` 4 (`D_800B4B3C` padding), `sAudioSchedClient` 8 (`OSScClient`), `sAudioRetraceQueue`/`sAudioTaskDoneQueue`
  0x18 (`OSMesgQueue`), `sAudioRetraceMesgBuf`/`sAudioTaskDoneMesgBuf` 0x10, `sAudioCmdQueue` 0x18, `sAudioCmdMesgBuf` 0x40
  (16 `OSMesg`; the remaining 0x18 of the bss piece are unexplained).
- Owners: `gMusicVolume`, `gMusicFadeStep`, `gSfxVolume`, `gSfxFadeStep` have no `tu`; they are written
  here (fades) and elsewhere; owner not determined.
- libmus API types and prototypes (`musConfig` with the 3.14 `diskrom_handle`, `musTask`,
  `musSched`, `musHandle`, `musBool`, `MUSFLAG_*`): the library's own `lib/libmus/src/libmus.h`;
  new types in `include/types/`:
  `Unk_8001813C` (the 0x198-byte game object, only the fields used here plus `pos` at 0xFC and
  the three callbacks at 0x16C–0x174), `ThreadCmd` (command), `SongEntry` (song entry),
  `Unk_80024A0C` (game scheduler task = `OSScTask` without timing fields, 0x58).
- `gSched` (game scheduler, `tu_19450` bss) is not `OSSched`: `scGetAudioTaskQ` returns `sc + 4`,
  `scAddClient` links at `+0x668`; declared as `u8 []` for now.
- `gSfxListener` is a pointer to a game object (`Unk_8001813C`, position at 0xFC); `gSfxListenerAngles`
  points to something whose word `[2]` is an angle (`sins` units).

## Toolchain / matching notes

- Cartridge addresses (`lui 0xB0xx`) are written as `CART(<seg>_ROM_START)` with the splat
  segment symbols, so the C is version-independent (the auto `D_B0xxxxxx` names differ per
  version). Sizes must use the segment's own `_ROM_END`, not the next segment's `_ROM_START`:
  with the same symbol twice GCC keeps the address in a saved register (CSE) and the code
  differs; with two symbols it rematerialises it as the ROM does.
- `PiDmaRead`: the priority is two `osPiStartDma` calls under `if (pri)` (cross-jumped into one
  call with a branch); a `?:` argument gives `sltu`.
- `Audio_InitMusic`: `musConfig` stores only match in a particular source order (fifo before wbk,
  output rate before updates).
- `Audio_SchedDoTask`: task loads first (`data`, `data_size`, `ucode`, `ucode_data`), then the rest
  (found by a small order search).
- `Audio_PlaySfxAt`/`SoundEmitter_Update`: select the table value into its own variable, then multiply
  (`volume = base * scale`).
- `SoundEmitter_Update` and `Audio_ThreadMain` both have 8 more bytes of frame than the obvious C;
  an unused `s32[2]` local reproduces it. In `Audio_ThreadMain` the array must be allocated after
  `msg` (whose slot is assigned when `&msg` is expanded), so it sits in the `EMITTER_PLAY` case block.
- `Audio_ThreadMain` is a set of per-path copies that jump2 cross-jumps: case 3 calls
  `MusStartSong`/`MusHandleSetTempo` in both arms (one shared call after the if/else lets LICM hoist
  `sSongBuffer` into `s4`); case 17's `MusHandleAsk` arm and case 18's `handle == 0` arm repeat
  `SetVolume`/`SetPan` before `goto set_reverb`; case 17 has its own stop code, case 18 is
  `if (playFx != -1) {...} else if (handle != 0) {stop}` (code reached by a goto from both cases
  would use `obj`'s register `s0`; the ROM's copies use `val`'s `s1`, which cse substitutes inside
  each case). `if (sSfxHandle != 0) {...} else handle = 0;` gives the `beql`. The jump table needs
  explicit `case 21: case 22:` (23 entries).
- `.rodata` order (jump tables, per-function `1.0f`/`500.0f`) comes out right from C; all four
  versions build OK.

## Identification pass (data)

- `gSfxVolume` is only the effects volume (scalar, size 4). The enemy TUs' "array" at the same
  address is a separate object: kills per spawn group `gSpawnGroupKills[8]` (new row, 0x20), indexed
  `[unk_34 - 1]` for groups 1..8 (callers test `unk_34 > 0`; `tu_0A450` clears `[0..7]`). GCC folds
  the `- 1` into the address, which is why the ROM shows `0x800BDD5C` as the base. The old
  `D_800BDD7C` row was `&[7]` (the loop's start pointer) and is deleted. Enemy TUs, `tu_304C0` and
  `tu_0A450` now use `gSpawnGroupKills`; all four versions match.
- Names proposed (tentative): fade globals `gMusicVolume`/`gMusicVolumeMax`/`gMusicFadeStep`
  (`gMusicVolume`/`gMusicVolumeMax`/`gMusicFadeStep`), `gSfxVolume`/`gSfxVolumeMax`/`gSfxFadeStep`
  (`gSfxVolume`/`gSfxVolumeMax`/`gSfxFadeStep`), `gSpawnGroupKills` (`gSpawnGroupKills`); next-effect parameters
  `sSfxNextVolume`/`sSfxNextPan`/`sSfxNextReverb`, `sSfxHandle`; banks `sSfxBank0..2`,
  `sSfxPtrBank0..2`; thread/queue objects `sAudioStack` (new row `sAudioStack`, 0x800),
  `sAudioCmdNext`, `sAudioCmdMesgBuf`, `sAudioSchedClient`, `sAudioRetraceQueue`,
  `sAudioTaskDoneQueue` and their buffers; `Audio_PlayAreaSong` (`Audio_PlayAreaSong`, callers pass the
  area). Types: `ThreadCmd` → `ThreadCmd` (shared with rumble), `SongEntry` → `SongEntry`.

## Object views

Sound emitters (`SoundEmitter_Create`, type 0x5B) are `vars.soundEmitter`
(`types/vars_effect.h`), used by `SoundEmitter_Update`, `SoundEmitter_Remove` and the audio
thread's command 17. `randomRepeat` (0x5C) is only tested together with `randomRange` (0x60):
with 0x5C set and 0x60 zero, `guRandom() % randomRange` divides by zero.
