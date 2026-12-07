# src/game/ui/save — boot screens, Controller Pak menus and the save file

us 0x27F10–0x2ABE0 (`SaveMenu_Step`–`Save_ReadFile`, 36 functions; PAL adds 2 at the end).
All 36 us functions are written as C: 29 match in all four versions, 7 are `NON_MATCHING` (below). The PAL-only
`RegionLockout_Draw` and `RegionCheck_State` are C and match.

## Summary

One object (type 5, priority 15, created by `SaveMenu_Create` from `Game_CreateBaseObjects`) runs a state
machine over the table `sSaveMenuStates` (`.data`, NULL-terminated): `unk_30` = state index,
`unk_34` = table, `unk_38` = menu cursor, `unk_3C` = "state entered" flag; `SaveMenu_Step(obj, step)`
moves `step` entries on, sets the entered flag, clears the cursor and stores the state function in
`unk_170` (run every frame). Each state sets the object's `update` (0x16C) to the matching draw
function. Evidence for the screens: every draw function prints lines of `gSystemStrings`
(us resource 1954 + language, `docs/resources.md`), e.g. 6–10 "No Nintendo 64 controller present…",
11–13 "(c) 2000 Titus / All rights reserved / LICENSED BY NINTENDO", 14 "Developed by Player 1, Inc.",
15–17 "Game cannot be saved. / No Controller Pak present. / Press START to continue.",
24–27 "Controller Pak may be damaged…", 28–31 Rumble Pak prompt, 32/33 repair result, 34–36 "Controller
Pak is full. 1 note and 16 pages needed to save.", 38–47 the note manager ("Controller Pak menu",
"Note Name", "Ext", "Pages", "Pages Free", "Press A Button to delete note", "EMPTY NOTE", "EXIT"),
48 "Are you sure?", 49–51 "Retry Controller Pak / Continue without saving / Attempt to repair".

State table (us; PAL inserts `RegionCheck_State` at index 0, the steps are relative so nothing else
changes):

| # | state | draw | screen / transitions |
|---|---|---|---|
| 0 | `NoController_State` | `NoController_Draw` | loads the menu pictures; without controller 1 (`Cont_IsConnected(0)`) stays on "No controller", loads the English system strings once |
| 1 | `PakCheck_State` | `SaveMenu_DrawBackground` | Controller Pak check (`Pak_Identify`): no pak → +1 (9); pak: reads the save file (`Save_ReadFile`), damaged → +2 (3), full → +6 (7), START held at the first check (`sFirstPakCheck`) → +7 (8, note manager), else +8 (9). Sets music/effects volumes, loads system strings 1954 + language |
| 2 | `NoPak_State` | `NoPak_Draw` | "No Controller Pak": Retry (−1) / Continue without saving (+7) |
| 3 | `PakDamaged_State` | `PakDamaged_Draw` | "may be damaged": Retry (−2) / Attempt to repair (+1) / Continue (`Pak_ClearPlugged(0)`, +6) |
| 4 | `PakRepairAsk_State` | `PakRepairAsk_Draw` | "Are you sure?": Retry (−3) / repair `Pak_Repair(0)`: still bad → +2 (6), else +1 (5) / Continue (+5) |
| 5 | `PakRepairOk_State` | `PakRepairOk_Draw` | "Repair attempt succeeded": Manage (+3, 8) / Press START (−4, 1) |
| 6 | `PakRepairFailed_State` | `PakRepairFailed_Draw` | "Repair attempt failed": Retry (−5) / Continue (+3) |
| 7 | `PakFull_State` | `PakFull_Draw` | "Controller Pak is full": Retry (−6) / Manage (+1) / Continue (+2) |
| 8 | `NoteMenu_State` | `NoteMenu_Draw` | note manager; EXIT → −7 (1) |
| 9 | `PakNotice_State` | `PakNotice_Draw` | Rumble Pak / Controller Pak notice, START → +1 |
| 10 | `RumbleInsert_State` | `RumbleInsert_Draw` | "insert a Rumble Pak now": Don't use / Use (needs `Mempak_CheckRumble() == 14`) |
| 11 | `WaitButton_State` | — | pulsing red clear color until A/START; skipped when `D_800B4BBC` is 0, which nothing writes (rumble `.data`, 0): never shown |
| 12 | `Legal_State` | `Legal_Draw` | legal screen with picture 2116 (96×107), object type 1 drawing `ScrollingBackdrop_Draw` |
| 13 | `DevScreen_State` | `DevScreen_Draw` | developer screen with picture 1672 (96×162), then fade out (`Fade_Start(1, 1)`, waits for `gFadeState == 5`) |
| 14 | `SaveMenu_End` | `Obj_NoOp` | end: frees the 40 resource IDs (`Game_Start`) |

Save file: `gSaveFile`, 3 slots of 0x520 bytes (0xF60, read whole by `Pak_ReadFile("HERCULES", …)`
in `Save_ReadFile`, one slot written by `Pak_WriteFile("HERCULES", &slot, 0x520, slot)` in
`Save_WriteSlot`). A slot starts with the 16-byte magic `"hercdatafile44"`, then the checkpoint that
`Checkpoint_Restore` (main) reads as `gSaveFile+0x10[slot]`. An empty slot (area ≤ 0) gets `13`/`7` in
words +0x3C/+0x40 and language 0; the language (`gLanguage`) is stored in each slot (+0x4EC) and
taken from the last non-empty slot when the file is read.

Other data: `gMenuResIds` (tu_0A450 `.bss`) is an array of 40 resource IDs (freed in a loop by
`Game_Start`, cleared by `SaveMenu_Create`); this TU uses [0]/[1] (menu background 875 + TLUT 874),
[20]/[21] (legal picture + TLUT 874), [22]/[23] (developer picture + TLUT 874).
`sMenuTextColor[4]` is the menu text color (0x4A, 0x23, 0x0F, 0xC8, the credits shadow color).

Controller/Pak globals used (tu_1DEA0): `gContHeld` held buttons, `gContPressed` pressed buttons,
`gContStickX`/`gContStickY` stick x/y (all written by `Cont_Read` from `osContGetReadData`),
`gPakNoteErr[16]` note in use (0) and `gPakNotes` `OSPfsState[16]` (file_size >> 8 = pages,
`ext_name`, `game_name`), `gPakFreeBytes` free bytes.

## Functions

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `SaveMenu_Step(obj, step)` | state += step; entered = 1; cursor = 0; `unk_170` = table[state] | all states, `SaveMenu_Create` | matching | `SaveMenu_Step` (tentative) |
| `ScrollingBackdrop_Draw(obj)` | update of the picture object: `DrawScrollingTile(obj->unk_1C, 0x400, 0x400, 0x7FFF)` | (pointer) `Legal_State`, `DevScreen_State` | matching | — |
| `NoController_State` | state 0 (above) | table | matching | `NoController_State` (tentative) |
| `PakNotice_State` | state 9 | table | matching (with `gContPressed[4]`) | `PakNotice_State` (tentative) |
| `RumbleInsert_State` | state 10 | table | matching | `RumbleInsert_State` (tentative) |
| `RumbleInsert_Draw` | draw: Rumble Pak prompt | update | matching | `RumbleInsert_Draw` (tentative) |
| `PakCheck_State` | state 1 | table | matching | `PakCheck_State` (tentative) |
| `NoPak_State` | state 2 | table | matching | `NoPak_State` (tentative) |
| `NoPak_Draw` | draw: no Controller Pak | update | matching | `NoPak_Draw` (tentative) |
| `PakDamaged_State` | state 3 | table | matching | `PakDamaged_State` (tentative) |
| `PakRepairAsk_State` | state 4 | table | matching | `PakRepairAsk_State` (tentative) |
| `PakRepairOk_State` | state 5 | table | matching (with `gContPressed[4]`) | `PakRepairOk_State` (tentative) |
| `PakRepairFailed_State` | state 6 | table | matching | `PakRepairFailed_State` (tentative) |
| `PakDamaged_Draw` | draw: Pak damaged | update | matching | `PakDamaged_Draw` (tentative) |
| `PakRepairAsk_Draw` | draw: "Are you sure?" | update | matching | `PakRepairAsk_Draw` (tentative) |
| `PakRepairOk_Draw` | draw: repair succeeded | update | matching | `PakRepairOk_Draw` (tentative) |
| `PakRepairFailed_Draw` | draw: repair failed | update | matching | `PakRepairFailed_Draw` (tentative) |
| `PakFull_State` | state 7 | table | matching | `PakFull_State` (tentative) |
| `PakFull_Draw` | draw: Pak full | update | matching | `PakFull_Draw` (tentative) |
| `SaveMenu_DrawBackground` | draw: background only | update | matching | `SaveMenu_DrawBackground` (tentative) |
| `Strings_Get(table, n)` | n-th NUL-terminated string | `FrontEnd_Draw`, `Items_LoadNames`, `Story_Command`, this TU | matching | (keep) |
| `NoteMenu_State` | state 8 | table | matching (with `gContPressed[4]`) | `NoteMenu_State` (tentative) |
| `WaitButton_State` | state 11 (never reached) | table | matching | — |
| `SaveMenu_End` | state 14 | table | matching | `SaveMenu_End` (tentative) |
| `Legal_State` | state 12 | table | matching (all versions; PAL `#if`) | `Legal_State` (tentative) |
| `DevScreen_State` | state 13 | table | matching | `DevScreen_State` (tentative) |
| `SaveMenu_Create` | creates the object, clears `gMenuResIds` | `Game_CreateBaseObjects` | matching | `SaveMenu_Create` (tentative) |
| `NoController_Draw` | draw: no controller | update | matching | `NoController_Draw` (tentative) |
| `Legal_Draw` | draw: legal screen | update | matching | `Legal_Draw` (tentative) |
| `DevScreen_Draw` | draw: developer screen | update | matching | `DevScreen_Draw` (tentative) |
| `Menu_MoveCursor(obj, count)` | cursor up/down (D-pad or stick ±30) with wrap, sound 0x2B, 25-tick repeat; centred stick allows the next move at once | menu states, `NoteMenu_Draw` | matching (with `gContPressed[4]`) | `Menu_MoveCursor` (tentative) |
| `Menu_SetItemColor(obj, item)` | text color red (175,0,0) if selected, else grey (80,80,80) (`Text_SetColor`) | draw functions | matching | `Menu_SetItemColor` (tentative) |
| `PakNotice_Draw` | draw: Rumble/Controller Pak notice | update | matching | `PakNotice_Draw` (tentative) |
| `NoteMenu_Draw` | note manager: draws the 16 notes (number, name, ext, pages), pages free; A asks to delete a used note, B confirms (`Pak_DeleteNote`) | update | matching (all versions), through the `gPakNoteErrRecs` alias | `NoteMenu_Draw` (tentative) |
| `Save_WriteSlot(slot)` | fills save slot `slot` (magic, area, player type/state, position, item words of `gItems`, `gDialogVars`, `gSavedCamera`, 13 more globals, language) and writes it if a pak is in | `FrontEnd_MenuUpdate`, `Mempak_SaveCheckpoint` | matching (all versions) | `Save_WriteSlot` (tentative) |
| `Save_ReadFile` | reads the save file (or clears it), fixes empty slots, takes the language | `PakCheck_State` | NON_MATCHING: return copy scheduled earlier | `Save_ReadFile` (tentative) |
| `RegionLockout_Draw` (PAL) | "This game is not designed / for use on this system." | update | matching | (keep) |
| `RegionCheck_State` (PAL) | state 0: clears the fog color; non-PAL TV (`osTvType != OS_TV_PAL`) → lockout screen, else +1 | table | matching | (keep) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `SaveMenu_Step` | `SaveMenu_Step` | tentative | state-table stepping (above) |
| `SaveMenu_Create` | `SaveMenu_Create` | tentative | creates the type-5 object with `sSaveMenuStates` |
| `SaveMenu_DrawBackground` | `SaveMenu_DrawBackground` | tentative | only the 328×240 background |
| `Menu_MoveCursor` | `Menu_MoveCursor` | tentative | behaviour |
| `Menu_SetItemColor` | `Menu_SetItemColor` | tentative | behaviour |
| `NoteMenu_Draw` | `NoteMenu_Draw` | tentative | strings 38–47 ("Controller Pak menu") |
| `Save_WriteSlot` | `Save_WriteSlot` | tentative | magic "hercdatafile44", `Pak_WriteFile` |
| `Save_ReadFile` | `Save_ReadFile` | tentative | `Pak_ReadFile("HERCULES", gSaveFile, 0xF60)` |
| `Legal_Draw` / `Legal_State` | `Legal_Draw` / `Legal_State` | tentative | strings 1–5, 11–13 |
| `DevScreen_Draw` / `DevScreen_State` | `DevScreen_Draw` / `DevScreen_State` | tentative | string 14 |
| `NoController_Draw` / `NoController_State` | `NoController_Draw` / `NoController_State` | tentative | strings 6–10 |
| other draw/state pairs | see the table | tentative | their strings |
| `sMenuTextColor` | `sMenuTextColor` | tentative | `SetPrimColor` rgba of every menu |
| `gSystemStringsId` | `gSystemStringsId` | tentative | resource ID of `gSystemStrings` |
| `sSaveFileRead` | `sSaveFileRead` | tentative | set by `Save_ReadFile` |
| `sFirstPakCheck` | `sFirstPakCheck` | tentative | START held at the first check opens the note manager |
| `sNoteDeleteAsked` / `sNoteToDelete` | `sNoteDeleteAsked` / `sNoteToDelete` | tentative | note manager |
| `gSaveFile` | `gSaveFile` | tentative | read/written whole as the pak file |
| `gMenuResIds` | `gMenuResIds` | tentative | 40 resource IDs freed by `Game_Start` |
| `gLanguage` | `gLanguage` | tentative | `1954 + gLanguage` system strings, 7 languages (`docs/resources.md`), saved per slot |

TU id: keep `src/game/ui/save` (it also holds the boot legal/developer screens; no file-name string).

## Proposed atlas changes

- Applied at merge: `gContPressed` is `s32[4]` and every user reads `[0]`; `Unk_80150870` is gone and `Checkpoint_Restore` uses `gSaveFile[slot]`.
- **`gContPressed` (tu_1DEA0) is an array**: `extern s32 gContPressed[4];` (pressed buttons; probably per
  controller, with `gContHeld`/`sContPrevButtons` the same shape: `sPakPlugged`, the 0x18-byte queue
  `gSiMesgQueue` and `sPakNameBuf` fit between them). With that declaration and `gContPressed[0]` in
  this file, `PakNotice_State`, `PakRepairOk_State`, `NoteMenu_State` and `Menu_MoveCursor` match (tested:
  the ROM keeps the address in `$s1` across a call and does not move the load above stores through
  object pointers). `main.c` uses `gContPressed & 1` and would need `[0]`.
- **Save slot struct**: new `SaveSlot` (`include/types/save.h`, 0x520, header + all fields) is the
  slot as the code addresses it (`Save_WriteSlot`'s file pointer is `gSaveFile + 0x320` − 0x320 + `slot * 0x520`, from cse),
  so all accesses use one base symbol (`gSaveFile`). `Unk_80150870` (`gSaveFile+0x10[slot]`, main's
  `Checkpoint_Restore`) is the same data seen from +0x10 and its last 0x10 bytes are the next slot's
  magic. Proposal: drop `Unk_80150870`, use `SaveSlot gSaveFile[3]` in main.c
  (`gSaveFile+0x10[slot].unk_X` → `gSaveFile[slot].unk_(X+0x10)`), and remove/alias the `gSaveFile+0x10`
  label. Sizes: `gSaveFile` 0xF60.
- `Object.unk_1C` split out of `pad_1C` (s32: resource ID drawn by `ScrollingBackdrop_Draw`).
- For this object type, `Object.unk_30/34/38/3C` are state index / state table (pointer stored in
  the `s32 unk_34`) / cursor / entered flag; the C uses local `#define`s and a cast. A union or
  pointer type for `unk_34` would remove the cast.
- `gMenuResIds` should be `s32[40]` in tu_0A450 (size 0xA0); declared locally here.
- `gPakNotes` is `OSPfsState[16]` (size 0x200), `gPakNoteErr` `s32[16]` (0x40), `sMenuTextColor` `u8[4]`.
- `Pak_GetFilesUsed(s32)`: callers pass 0 although the function ignores it.
- `sSaveMenuStates` is declared `void *[]` (lint rejects a function-pointer array extern in `src/`).

Headers touched outside this TU: `tu_1DEA0.h` (14 prototypes), `tu_1FCA0.h` (8 prototypes),
`tu_0A450.h` (`Game_Start`), `types/object.h` (`unk_1C`), `include/types/save.h` (`SaveSlot`).

## Version differences (for `docs/version_diffs.md`)

- `NoController_State`: resource IDs — PAL background 845/TLUT 844 (us 875/874), legal picture 2084
  (us 2116; p1999/p2000 2114), developer picture 1641 (us 1672), system strings 1923 (us 1954).
- `PakCheck_State`: PAL system strings `1923 + language` (us 1954).
- `NoteMenu_Draw`: PAL draws "Pages Free" at x = 150 (us 180).
- `Legal_State`: PAL shows the legal screen for 300 ticks (us 500) and then waits for A/START; us
  goes on by itself when the time is up and accepts A/START after the first 100 ticks.
- PAL-only `RegionCheck_State` is state 0 of the save menu (before `NoController_State`): it clears the fog
  color and, on a non-PAL TV, shows `RegionLockout_Draw` forever (the region check that us does in
  `mainproc`).

## Toolchain / matching notes

- `Strings_Get`: `if (n > 0) do { … } while (--n != 0);` gives the ROM's `blez` + `bnez` loop.
- Switch on 0/1/2/3 where 1–3 do the same thing (`SaveMenu_Create`): the ROM tests 1, 2, 3 one by one;
  a switch or `||` chain becomes a range test, an `if / else if` chain matches.
- The 15-byte magic copy (`lw ×3, lh, lb`) is `__builtin_memcpy(&slot, "hercdatafile44", 15)` with a
  4-byte-aligned destination type (game code is `-fno-builtin`, so the original probably used an
  explicit builtin or a macro; strcpy would be the same with `__builtin_strcpy`).
- `gMenuResIds` must be an array here (loads stay after the stores through object pointers); with
  scalar externs the scheduler moves them up.
- In `Legal_State`/`DevScreen_State` the resource ID is assigned right after `type`, before the
  `update`/`priority` stores.
- `Save_ReadFile` has a 0x100-byte unused local (frame 0x120).

## Identification pass (data)

`SaveSlot` → proposed `SaveSlot`: +0x10 area, +0x14 player type, +0x18 health per player type,
+0x24 position, +0x30..0x38 player `unk_4/unk_8/unk_C` (+0x34 heading), +0x3C/+0x40 effects/music
volume bars (13/7 by default, `FrontEnd_MenuUpdate`), +0x44 `gItems[i][0]` for 91 items, +0x1B0
`gDialogVars`, +0x320 the camera object copy `gSavedCamera`, +0x4B8..0x4E8 the camera checkpoint
globals of camera.c, +0x4EC language, 0x30 bytes unused.

## Object view

`saveMenu` (SaveMenuVars, `include/types/vars_world.h`) replaces the `state`/`states`/`cursor`/
`entered` macros; `cursorTime` is 0x4C. 0x50, 0x54 and 0x7C are `unk_50`/`unk_54`/`unk_7C` (written only).

## Naming pass (remaining placeholders)

- `ScrollingBackdrop_Draw`: `DrawScrollingTile(obj->image, 0x400, 0x400,
  0x7FFF)`, i.e. the whole screen tiled with a 32x32 image that scrolls every frame. It is the
  `draw` of the type-1 object `Legal_State` and `DevScreen_State` create (`image` = picture
  2116/1672, priority -1, `gClearFramebuffer = FALSE`: it covers the screen behind the text).
- `WaitButton_State`: state 11 of `sSaveMenuStates`. Skipped at once unless
  `D_800B4BBC` is set (nothing writes it, `.data` 0: never shown); otherwise pulses the clear colour
  red (`MulCos(64, gTimeTicks * 800) + 128`) and goes on at A/START (`SFX_SELECT`). Draws nothing
  itself; purpose unknown (a debug pause?), so the name only states the behaviour.

## Matching notes: NoteMenu_Draw and Save_WriteSlot

### NoteMenu_Draw: matches with gPakNoteErr read as an array of 4-byte structs

Applied: save.c reads the array through `gPakNoteErrRecs` (`PakNoteErrRec[16]`, save.h), an atlas
`alias` row at `gPakNoteErr`'s address in every version, while cont.c keeps `s32 gPakNoteErr[16]`.
The loop matches in all four versions with:

```c
    for (i = 0; i < 16; i++) {
        y = i * 10 + 40;
        Menu_SetItemColor(obj, i);
        Text_SetPos(33, y);
        Text_PutInt(i + 1);
        if (gPakNoteErr[i].err == 0) {          /* element type struct { s32 err; } */
            Text_SetPos(50, y);
            name = Pak_DecodeName(gPakNotes[i].game_name, 16);
            if (name[0] == '\0') {
                Text_Puts("********");
            } else {
                Text_Puts(name);
            }
            Text_SetPos(230, y);
            Text_Puts(Pak_DecodeName(gPakNotes[i].ext_name, 1));
            Text_SetPos(245, y);
            Text_PutInt(gPakNotes[i].file_size >> 8);
        } else {
            Text_SetPos(50, y);
            Text_Puts(Strings_Get(gSystemStrings, 46)); /* EMPTY NOTE */
        }
    }
```

and `gPakNoteErr[obj->vars.saveMenu.cursor].err == 0` in the A-button test (the scalar form matches
there too). Three pieces, each needed:

- **`gPakNoteErr` element is a struct (or `s32 [16][1]`).** A scalar global array indexed by a
  variable expands through `*(&array + i * 4)`: the symbol is loaded into its own pseudo, loop.c
  hoists it and reduces `&gPakNoteErr[i]` to a pointer register. A struct field of an array element
  (`a[i].f`, or `a[i][0]`) expands through `get_inner_reference` to `(mem (plus (reg i*4)
  (symbol_ref)))`; that address giv combines with the `i * 4` giv (`express_from`), which then has
  enough benefit to be reduced as an offset register, and the symbol stays in the address
  (`lui at / addu at, at, $s3 / lw %lo(gPakNoteErr)(at)`). `gPakNotes[i].file_size` already
  takes this path, which is why it matched. A cast (`((T *)gPakNoteErr)->e[i]`) or a struct
  wrapping an `s32 e[16]` (`s.e[i]`) does not help: the outer ARRAY_REF with a variable index
  takes the pointer path again.
- **The name printed by if/else (two `Text_Puts` calls, merged by cross-jumping).** With
  `if (name[0] == '\0') name = "********";` cse carries `i << 5` and `gPakNotes + 0xE` past the
  test into the ext_name address (`gPakNotes + 0xA` derived as `-4`), the `+0xE` constant is
  hoisted and the `i * 32` giv is not worth reducing. The if/else's join label stops cse, so
  `i << 5` is computed twice; the two identical givs combine and `i * 32` is reduced to an offset
  register, and the `la gPakNotes+0xE` / `+0xA` loads stay in the loop.
- **`y = i * 10 + 40` (a giv of `i`), not a second counter.** A hand-written `y += 10` puts
  `y = 40` and its increment in the wrong places among the reduced givs (2 rows).

Conflict: `Pak_Scan` (cont.c, matching) stores `gPakNoteErr[i] = osPfsFileState(...)` through a
pointer giv, which needs the scalar declaration: with the struct element type it gets the offset
form (34 rows; a temporary for the call result does not change it). `Pak_DeleteNote` matches with
either type. So the original save.c probably declared `gPakNoteErr` with its own (different)
extern; making the match needs a project decision (a second view of the same address, or
`Pak_Scan` rewritten).

### Save_WriteSlot: matches (all versions) with memcpy for the two struct copies

- The item loop: `for (i = 0; i < 91; i++)` after the area block (not `i = 0` in both paths), so
  jump.c drops the loop pre-test and the givs start from constants.
- The `dialogVars` and `camera` copies are `__builtin_memcpy(&gSaveFile[slot].dialogVars,
  &gDialogVars, sizeof(gDialogVars))` and the same for `gSavedCamera`, like the magic copy (the
  original probably used memcpy with the builtin enabled). The memcpy expands the destination
  address as a value, so `gSaveFile + 0x1B0` is loaded before `slot * 0x520` (a struct assignment
  computes the product first), and the camera copy leaves `gSaveFile + 0x320` in a register in the
  block after the copy loop: cse rewrites the `gSaveFile` of `&gSaveFile[slot]` (Pak_WriteFile's
  buffer) as that register − 0x320 (`$s2`, `addiu a1, s2, -0x320`). Both copies are needed: with
  only the camera memcpy 12 rows remain, with only the dialogVars memcpy 258.
- The tail is `if (!Pak_IsPlugged(0)) return 0; return Pak_WriteFile(...);` (`== 0`, if/else
  with the negated test, and `if (plugged) ret = write; else ret = 0; return ret;` also match;
  `if (plugged) return write; return 0;`, ternaries and `ret = 0; if (plugged) ret = write;` do
  not).
- `"HERCULES"` is a string literal in this function and in `Save_ReadFile` (gcc emits one copy, at
  the first use): the ROM's `.rodata` order is "hercdatafile44", "HERCULES", then this function's
  jump table, which a `static const` array defined after the function cannot give.
- Ruled out before: `*&gSaveFile[slot].dialogVars = gDialogVars` fixes the 0x1B0 load order but
  not the rest; one store through `(&gSaveFile[slot].camera)->field` (with a camera-save struct)
  gives the `$s2` register but combine then leaves a `(use (reg))` after the copy loop's label for
  the dead pointer, which gets a stack slot nobody uses (frame 0x28 instead of 0x20) and an
  `$s1`/`$s2` swap.
