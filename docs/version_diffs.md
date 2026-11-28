# Version differences

Function-level comparison from `tools/version_map.py`, data symbols from `tools/data_map.py`
(reports in `research/version_map/`). Names are atlas names (retail-based placeholders until
identified); every function and data label carries the same name in all four versions, so
`diff` of two versions' `asm/<ver>/game.s` (with the address comments stripped) shows only real
differences.

## Summary

| | functions | identical | immediates only | changed | added / dropped |
|---|---|---|---|---|---|
| p1999 vs us | 1480 / 1480 | 1464 | 16 | 0 | 0 / 0 |
| p2000 vs us | 1480 / 1480 | 1459 | 17 | 4 | 0 / 0 |
| pal vs us | 1480 / 1482 | 1400 | 57 | 22 | 2 / 0 (+1 moved) |

The prototypes add or drop nothing and keep the same order. PAL adds two functions and links
libultra's `spsetpc` at a different position (see below).

## Resource IDs (p1999, p2000 → us)

The same 16 functions load resource IDs that are 2 lower in both prototypes (e.g. `0x808` → `0x80A`),
matching the two extra entries in the retail resource archive: `Game_LoadSharedResources`, `Hud_LoadPictures`,
`Breakables_LoadModels`, `NoController_State`, `Level_SetupEnvironment`, `GrypLair_InitScripts`, `FrontEnd_MenuUpdate`,
`FrontEnd_Init`, `Mojo_LoadLevel`, `actor_type_load`, `Pause_OpenStats`, `LightningBolt_Create`,
`SpellGlow_Create`, `WarpFx_CreateLayer`, `Ripple_Create`, `WadeRipple_Show`.

## Data (p1999, p2000 → us)

- Songs table (`gSongTable` in us): 18 cart-address pairs that follow the audio region's ROM
  position (us = p1999 + 0x60).
- Level table near `D_800B54C6`: big-endian `u16` resource IDs ≥ 2006 bumped by 2.

## Resource archive (p1999 = p2000 → us)

Retail inserted two resources (type head `01030000`) at indices 2006–2007. Of the other
2,195 resources, 2,154 are unchanged, 36 differ only in embedded `u16` resource IDs ≥ 2006
(+2), and five have real edits: #555 (`MOJO`, 0x860 → 0x7C0 bytes), #556 (`MOJO`, 0x78C → 0x80C),
#614 (head `0027b802`, 247 halfwords), #1857 (`01030000`, 32 halfwords), #1942 (`MOJO`,
0xC84 → 0xCD4). Indices are p1999's; retail's are +2 from 2006 on. Reproduce with
`tools/rsc.py diff p1999 us`.

## Audio

The four libmus banks and 18 sequences are byte-identical in all versions. p1999 alone
carries `audio/p1999_extra` (nine further banks, 12.7 MB).

## Code present only in p2000

- `Iolaus_Jump`, `Hercules_Jump`, `Serena_Jump` (+20, +23, +20 insns): the same block in each —
  test bit `0x20` of a global flag word, clear it and set a global mode variable to 2; later, when
  that mode is 2, store a different float into field `0x10C` of the object. Retail stores one
  constant unconditionally. In each, L sets the flag, and a jump started with it gets vertical
  speed 7600 instead of 3800 (Hercules, Iolaus) or 2700 (Serena).
- `Pause_Update` (+12 insns): START (or L in area 0x2C, then without the player-state check)
  opens the debug menu "PAUSED" `gPauseMenu` as screen 1 (`priority` 13, `unk_84` = the table,
  `unk_48` = 0, `update` = `PauseMenu_Draw`); retail opens Vital Statistics (`Pause_OpenStats`) and
  also calls `Rumble_StopNow(0)` and clears `unk_48` and `sPauseDrawBlack`. Retail never opens the
  debug menu or its three level-select pages.

These four account for the +0x130 `.text` growth of p2000. The +0x10 `.rodata` growth: the three
flag-block functions each pool one extra float (`7600.0`, `D_p2000_80005124`, `D_p2000_800059FC`,
`D_p2000_80006468`), and object alignment pads the rest (8 zero bytes before the unreferenced
`DLHIND_*` strings at us `0x800063C0`). p2000's `Pause_Update` reads the first word (`6`) of
the pause-menu table `gPauseMenu` directly; retail does not.

## Not a code difference

- `host_exc_handler` (libsn, hand-written asm) embeds a jump table in `.text`; its absolute entries
  differ only by the +0x10 layout shift.

## PAL (pal vs us)

Reproduce with `tools/version_map.py pal` (`research/version_map/us_pal.tsv`) and
`tools/rsc.py diff us pal`.

- PAL-only: `RegionLockout_Draw` (prints "This game is not designed / for use on this system.",
  a region-lockout screen) and `RegionCheck_State`. Both are appended to the end of `src/game/ui/save`
  (no padding before the first; it is not 16-aligned), so PAL adds code to an existing TU.
- Changed (22): boot path `boot`, `idle`, `prenmi_proc`, `mainproc`;
  `Hud_Update`, `Game_InitGlobals`, `Legal_State`, `FrontEnd_Update`, `FrontEnd_Draw`,
  `FrontEnd_MenuUpdate`, `Hephaestus_Talk`, `Dialog_LoadByName`, `DisplayDialog`, `Dialog_CanStart`,
  `Hercules_ScanContacts`; a cluster `Pause_OpenMap`–`Gfx_WaitFrame` (7 functions, mostly larger in PAL).
  Characterized so far (written as `#if defined(VERSION_PAL)` in C):
  - Pause screens `Pause_OpenMap` (Map), `Pause_OpenInventory` (Inventory), `Pause_OpenStats` (Vital
    Statistics): besides renumbered resources, each loads a localized 128×17 CI8 title (by
    `gLanguage` 1–5, none for 0) into `gIconTable[78..79]`, which moves every later icon slot
    up by 2; their screen updates `Pause_DrawInventory`, `Pause_DrawStats`, `Pause_DrawMap` draw it at
    (95, 16) when `gLanguage != 0` (map: (99, 206)). `Pause_Close` (immediates only) allocates
    0x208B0 bytes for the screen's pictures (us 0x1D9C0).
  - `boot` drops the 16-word read of cart `0xFFB000` and instead calls the delay loop
    `DelayLoop` five times before `osInitialize`; idle thread priority 10 (us 0).
  - `idle` creates the pre-NMI thread first (priority 127, us 125), then the PI manager and the
    main thread.
  - `mainproc` has no region check (us shows a black screen forever on a PAL console): it always
    uses `OS_VI_PAL_LPN1`, with vStart `0x003B0258` and yScale `0x380` in both fields, stretching
    the 240-line framebuffer over the PAL picture. PAL's `mainproc` is still asm (`NON_MATCHING`).
  - `prenmi_proc` restores the VI mode and blanks the screen first, sets `gPreNmi`, stops the
    rumble motors, mutes effects and stops the song once (us: three times each), and ends with
    `__osSpSetPc(0)`.
  - `Gfx_WaitFrame` spins forever on the scheduler's pre-NMI message, and after each wait also
    while `gPreNmi` is set: PAL sends no graphics task once reset is pressed.
  - `Game_InitGlobals` also clears `gInteractIconReady`, a PAL-only dialog flag in `tu_0A450`'s `.bss`
    that PAL's `Dialog_LoadByName`, `DisplayDialog` and `Hud_Update` set and read.
  - `Legal_State` shows the legal screen for 300 ticks and then waits for A/START; us shows it
    for 500 ticks, goes on by itself, and accepts A/START after the first 100 ticks.
  - `RegionCheck_State` (PAL-only) is state 0 of the save menu, before `NoController_State`: it
    clears the fog colour and, on a non-PAL TV, shows `RegionLockout_Draw` forever (the region check
    us does in `mainproc`).
  - `Dialog_CanStart(s32 delay)` takes a frame delay subtracted from the time since the last
    dialog (`Dialog_LoadByName` and `Hephaestus_Talk` pass 0, the PAL-only call in `Hud_Update`
    passes -2); us has no argument. `Dialog_LoadByName` sets and `DisplayDialog` clears
    `gInteractIconReady`.
  - `Hud_Update` sets `gInteractIconReady` when `Dialog_CanStart(-2)` and draws the current-item
    icon only while it is set.
  - `FrontEnd_Update` state 3 starts the language menu (flag 4) instead of the main menu;
    `FrontEnd_Draw` draws language entry 4 128 wide at (103, 149); `FrontEnd_MenuUpdate` state
    100 does not fade the music in and also frees the language menu's resources
    (`gMenuResIds[24..37]`); `FrontEnd_LanguageMenuUpdate` language IDs +2.
  - `Hercules_ScanContacts`: the push icon for a type-0x20 object checks `gThrownObject` (a
    type-0x20 object of the same `unk_30` group) instead of `gBreakableActors+0x20[unk_30]` / `gBreakableActors+0x1C`
    having `update == Obj_NoOp`.
- Immediates only (57): mostly resource IDs that moved with the archive changes. Characterized:
  `Fade_Start` and `Fade_ResetDissolve` (dissolve pattern and TLUT `0x68C`/`0x68B` → `0x66D`/`0x66C`),
  `Fade_DrawEmblem` ("H" emblem `0x5D1` → `0x5B2`); the resources are identical, PAL's archive is
  0x1F entries shorter before them. Also: `NoController_State` (background 875/874 → 845/844,
  legal picture 2116 → 2084, developer picture 1672 → 1641, system strings 1954 → 1923),
  `PakCheck_State` (system strings `1954 + language` → `1923 + ...`), `Mnem_Create`
  (`0x6E8`/`0x6E9` → `0x6C9`/`0x6CA`), `Dialog_LoadByName`/`Dialog_Update` (dialog UI `0x7C5`–`0x7CA`
  → `0x7A5`–`0x7AA`), `Items_LoadNames` (item names 1322 → 1292). Not resource IDs:
  `Pak_WriteFile`, `Pak_ReadFile`, `Pak_FindSaveFile` use the Controller Pak game code "NHCP"
  (us "NHCE"); `NoteMenu_Draw` draws "Pages Free" at x = 150 (us 180).
- Also immediates only: `Mojo_LoadLevel` (11 resource IDs) and `actor_type_load` (all 226 model and
  ska IDs) use PAL archive IDs (+1/+2 up to 0x228, −0x1E/−0x1F/−0x20 from 0x31C on), as do
  `Serena_LoadPlayer` and the ares animation loaders `Warrior_LoadAnimSet2`, `Warrior_LoadAnimSet1` (30 lower);
  written once with `RES(us, pal)` / `SKA(id)` macros. `Text_SetFont` (draw2d) measures 109
  glyphs of font 0 (us 108).
- Also resource IDs (`RES(us, pal)`): the player TUs `hercules`, `iolaus` (loaders: animations
  and models −0x1E, slots −0x1F, images +2/−0x1E/−0x1F/−0x20); `level` (sky, cloud and gos
  models, area scripts, front end, story pictures); `tu_0A450` (`Game_LoadSharedResources`,
  `Item_ShowPickup`, `GameOver_Update`, `Item_LoadIcon`, ...; the game-over picture is
  `gIconTable[84]` in PAL, 82 elsewhere; `Area_Enter` allocates 0x208B0 for the pause screens,
  us 0x1D9C0); the effects TU `tu_7A8B0` (17 functions, including `ParticleGen_Create`,
  `Ambient_Create`, `MayorGlow_Create`; six of them also move `gIconTable` slots up by 2).
- Link order: libultra `spsetpc.o` sits before `sptask.o` (us: after `spsetstat.o`).
- Data: PAL-only strings `D_pal_800018EC`/`D_pal_80001908` (lockout message), jump tables and
  floats of the changed `0x80076CC8` cluster (`jtbl_pal_800068E8`…), bss `D_pal_800BD5E0`,
  `D_pal_800BD5E4`, `gInteractIconReady`, `gPreNmi` (0x21C0 bytes). Section shifts: `.rodata`
  +0 → +0x30 (from us `0x800018F0`, the lockout strings) → +0x80; `.data` +0x620; `.bss` +0x620,
  +0x628 between us `0x800BCFC0` and `0x800C81C0`.
- Resource archive: 2,165 resources vs 2,197; 1,977 identical in order, 108 replaced,
  9 removed (several with type heads `0xx6c02`), 1 inserted.
- Audio: the four banks and 18 sequences are byte-identical, at −0xE220.
