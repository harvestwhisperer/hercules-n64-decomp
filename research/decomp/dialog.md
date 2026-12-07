# src/game/ui/dialog — dialog system and item table

## Summary

The in-game dialog box: dialog files from the resource archive (`docs/resources.md` "dialog"),
a per-frame interpreter that shows pages of text with a speaker face, asks questions with
choices, changes the dialog variables and item counts, plays animations / a sound / camera cuts,
and branches on conditions ("dialogif"). Also the item table (names, counts).

Evidence: strings `ChainDialog() idx out of range`, `Unknown DisplayDialog state`, `Unknown dialog
prefix`, `Unknown dialog`, `Currdialog out of range`, `dialogtrigger1/dialoginventory1`,
`dialogtrigger/dialoginventory out of range`, `Uknown player->vid for face`, `Bad token`,
`Bad dialog string`, `Must shorten text`, `Too many choices`, `dialogif trigger/inventory/operation
... out of range`, `Unknown dialogif itemtype`; the tokens `%CURRINV` / `%CURRNAME`; the prefix
table terminator `POOPY`.

- **Dialog object** `gDialogObj` (in `tu_0A450`'s `.bss`): created by `Dialog_CreateObject` (type 10,
  priority 13, `update = Obj_NoOp`, `unk_170 = DisplayDialog`), called once by
  `tu_0A450/Game_Start`. Fields: `unk_2C` state (0 idle, 1 run, 2 close), `unk_30` current
  dialog index (-1 none), `unk_34` camera target saved by a dialog camera cut, `unk_38` camera mode
  to restore, `unk_20` choice-input repeat timer (`Obj_TickTimer`), `unk_7C` frame (`gFrameCount`)
  when the last dialog closed.
- **Starting**: `Dialog_LoadByName(name)` (12 callers: triggers `tu_66480`, `braxis`, `ares`,
  `minotaur`, `npc`, `level/StoryPicture_Update`, ...) refuses while `Dialog_CanStart()` is false (a
  dialog file is loaded, or less than `60 / gDeltaFrames` frames since the last one closed), loads the
  three marker images (tag 12), finds the name's prefix in `gDialogPrefixes` (`DialogPrefix`, 33 entries
  + "POOPY"), loads resource `rscBase + gLanguage` (language), relocates it (`Dialog_Relocate`),
  sets `gDialogActive = 1` and opens the dialog of that name (`unk_2C = 1`, `unk_30 = index`).
- **Running**: `DisplayDialog` (object `unk_170`) turns state 1 into `update = Dialog_Update`, and
  state 2 into close: free the file, the faces (`gDialogFaceRsc`/`gDialogFaceTlutRsc`, 29 each), tags 11/12,
  `gDialogBoxLoaded = -1`, `gDialogBoxShown = 0`, `unk_7C = gFrameCount`, `SwitchObj_RemovePressed()`, back to state 0.
- **`Dialog_Update`** (the dialog `update`): returns while `gDialogPaused` (pause) is set; FOV 45;
  tests the dialog's conditions (`Dialog_EvalIf`, may switch dialog); a dialog with no pages applies
  its `next` and its variable/item changes at once; draws the box (256x83 image + TLUT loaded once
  per `unk_4 + 28` into `gDialogBoxLoaded`, tag 11) and the face (left at x 52 / text x 184, or right at
  x 225 / text x 136; face 28 = the player's, by `gPlayer->unk_10`: 1-2 → 0, 3-4 → 2, 5 → 15);
  does the first camera cut (`gDialogCamTargets[obj]`, `Camera_SetMode`); on a dialog change chains to it;
  else stops the player (`Player_TakeControl`), plays the sound once, runs the animations
  (`gModelSlotObj[obj]`, `ModelActor_SetAnim`/`ModelActor_AnimOnce`/`ModelActor_RestartAnim`), then either
  - shows the current page, typed out one character per frame (`gDialogTypeLine` line, `gDialogTypeChars`
    characters; A (bit 0x8000 of `gContPressed`) shows it all, then advances), with a "more" or
    "end" marker; after the last page chains to `next` or closes (state 2) and applies the
    changes; or
  - shows the question (green) and, once typed out, the choices (selected yellow); stick
    (`gContStickY` ±31) / D-pad (0x800 up, 0x400 down) move the selection; A applies the choice's
    changes and conditions and chains to its `next` or closes.
  State 2 calls `Dialog_End` (restore camera target `unk_34`, camera mode `unk_38` or the
  `gSectorCamera` mode-10 cut, player visible, `Player_GiveControl(player)` unless `gDialogVars.unk_B4`,
  re-target `gModelSlotObj[gPlayerType]` via `Player_Switch` when `gPlayerType` changed).
- **Dialog variables**: `gDialogVars` is indexed as `s32[0x5C]` ("dialogtrigger"): `var = var * mul
  + add`. A dialog's own changes are applied once (`mul` lowered by 5000, below -998 = applied;
  `Dialog_Rearm` restores it when the dialog is left). Known words: `unk_68` (0x1A),
  `unk_B4` (0x2D) pending story command, `unk_C8` (0x32) current item (`%CURRINV`).
- **Items**: `gItems[91]`, 0x18 bytes: `[0]` count, `[1]` nonzero = a rise calls
  `Item_ShowPickup`, `[2]` nonzero = count may change, `[4]` name (`gItems+0x10` is this word; set by
  `Items_LoadNames` from strings resource `1322 + language`), `[5]` icon (per atlas note). Item 2 is
  not counted: changes go to the player's `unk_B4`. A count dropping to -1 for the current item
  clears `gIconTable+0x34` and `unk_C8`. `Items_Reset` resets all counts, then item 0 = 1,
  item 1 = 100.
- **Text layout**: `Dialog_LayoutText` expands `%CURRINV%` (current item name) and `%CURRNAME%`
  (`gPlayerNames[language * 5 + player type]`; the label is 4 bytes before the table because player
  types are 1..5: its first word is `gDialogFaceTlutIds[29]`) into `gDialogText`, then word-wraps
  into `DialogLine gDialogLines[10]` (`text[0x50]`, `s16 x`) at 26 characters, aligned by mode
  (1 right of x, 2 centred, 4 left). `Dialog_LayoutChoices` lays out the choices the same way (27 chars).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Items_LoadNames` | item names from strings rsc 1322 + language (PAL 1292) | `level/Level_SetupEnvironment` | matching (all) | keep (tentative) |
| `Dialog_CreateObject` | create the dialog object, return it | `tu_0A450/Game_Start` (→ `gDialogObj`) | matching | `Dialog_CreateObject` (tentative) |
| `Dialog_LoadFace` | load face i + TLUT (alpha except index 0xFF) if not loaded | `Dialog_Update` | matching | keep |
| `Dialog_LoadByName` | start a dialog by name (above) | 12 call sites | matching (us, PAL) | keep |
| `ChainDialog` | switch to dialog idx of the file | `Dialog_Update` | matching | named (string) |
| `DisplayDialog` | dialog object state machine (start / close) | object `unk_170` | matching (us, PAL) | named (string) |
| `Dialog_End` | restore camera/player when a dialog closes | `Dialog_Update` | matching | `Dialog_End` (tentative) |
| `Dialog_Update` | per-frame dialog interpreter (above) | object `update` | matching (all): the player-face 28 is a local `playerFace` set before the box is drawn (sched moves its `li` past the calls; it crosses them, so `$s0`), the range test is `IN_RANGE` | `Dialog_Update` (tentative) |
| `Dialog_LayoutText` | expand tokens, word-wrap into lines | `Dialog_Update` | matching (all) | `Dialog_LayoutText` (tentative) |
| `Dialog_LayoutChoices` | lay out the choices | `Dialog_Update` | matching | `Dialog_LayoutChoices` (tentative) |
| `Dialog_EvalIf` | evaluate a "dialogif" condition → next dialog or -1 | `Dialog_Update` | matching | `Dialog_EvalIf` (tentative) |
| `Dialog_Rearm` | re-arm a dialog's one-shot parts | `Dialog_Update` | matching | `Dialog_Rearm` (tentative) |
| `Dialog_Relocate` | offsets → addresses in a dialog file | `Dialog_LoadByName` | matching | keep |
| `Items_Reset` | reset item counts | `level/FrontEnd_MenuUpdate`, `tu_0A450/Game_Start`, `tu_0A450/GameOver_Update` | matching | `Items_Reset` (tentative) |
| `Dialog_CanStart` | whether a dialog may start | `Dialog_LoadByName`, `npc/Hephaestus_Talk` (PAL also `tu_0A450/Hud_Update` with -2) | matching (us, PAL) | `Dialog_CanStart` (tentative) |

Totals: 15 functions, 14 matching, 1 NON_MATCHING. p1999/p2000 are identical to us.

Quirks kept as in the ROM:
- `Dialog_EvalIf`: a right-hand "trigger" reference takes `ref & 0x4000` as the index (always
  0x4000, so always "dialogif trigger idx out of range"); an "inventory" reference compares with
  the item index itself, not its count.
- `Dialog_Update`: only the first camera entry is ever used (`for (i = 0; i < 1; i++)`), and the
  camera mode is read from entry 0.
- The typed-out line is copied with `strncpy` into an uninitialised 80-byte buffer (no NUL).

Matching notes:
- `Dialog_LayoutText`: `gDialogTextTmp` goes through a local (`tmp`) declared after `tok`, and `tok = token`
  is assigned after `out = gDialogText`: the two set-once registers then come out in the ROM's order.
- `Dialog_Update`: the text rows are at `baseY + i * lineH` (function-scope `baseY = 145`, `lineH = 10`;
  strength reduction makes the ROM's row registers, and the choice `y = baseY + lineH * (i + 1)` keeps
  the ROM's `mult` by a register); one block-local `DialogOp *op` per loop; `x *= -1` for the
  one-shot negations (`lh`, not `lhu`); the camera target read before `restoreCamMode = 2`;
  `gContPressed[0]` used directly (no pointer local); the choice test `(pressed & A) && showChoices`.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Dialog_CreateObject` | `Dialog_CreateObject` | tentative | sets `unk_170 = DisplayDialog`, result stored in `gDialogObj` |
| `Dialog_End` | `Dialog_End` | tentative | called on state 2 only; restores camera target/mode |
| `Dialog_Update` | `Dialog_Update` | tentative | object update set by `DisplayDialog` state 1 |
| `Dialog_LayoutText` | `Dialog_LayoutText` | tentative | "Bad dialog string", "Must shorten text", tokens |
| `Dialog_LayoutChoices` | `Dialog_LayoutChoices` | tentative | "Too many choices" |
| `Dialog_EvalIf` | `Dialog_EvalIf` | tentative | "dialogif ..." strings |
| `Dialog_Rearm` | `Dialog_Rearm` | tentative | undoes the "applied" marks |
| `Items_Reset` | `Items_Reset` | tentative | clears item counts |
| `Dialog_CanStart` | `Dialog_CanStart` | tentative | gate of `Dialog_LoadByName` |
| `gDialogObj` | `gDialogObj` | tentative | dialog object |
| `gDialogFile` | `gDialogFile` | tentative | loaded `DialogFile` |
| `gDialogs` | `gDialogs` | tentative | its dialog array |
| `gDialogFileRsc` | `gDialogFileRsc` | tentative | resource ID, -1 = none |
| `gDialogPrefixes` | `gDialogPrefixes` | tentative | "Unknown dialog prefix" |
| `gDialogFaceRsc` / `gDialogFaceTlutRsc` | `gDialogFaceRsc` / `gDialogFaceTlutRsc` | tentative | loaded by `Dialog_LoadFace` |
| `gDialogLines` | `gDialogLines` | tentative | laid-out lines |
| `gDialogText` | `gDialogText` | tentative | expanded text |
| `gDialogTypeChars` / `gDialogTypeLine` | `gDialogTypeChars` / `gDialogTypeLine` | tentative | typewriter state |
| `gPlayerNames` | `gPlayerNames` (label = table − 4) | tentative | `%CURRNAME` |
| `gLanguage` | `gLanguage` | tentative | + resource IDs of items/dialogs, × 5 names |
| `gDialogVars` | `gDialogVars` | tentative | "dialogtrigger" index 0..0x5B |
| `gItems` | `gItems` | tentative | counts, names (`gItems+0x10` = word 4) |
| `gDialogBoxShown` | `gDialogBoxShown` | tentative | set while a box is drawn, cleared on close |
| `gContStickY` | `gStickY` | tentative | ±31 moves the choice |

## Proposed atlas changes

- New types (added, `include/types/dialog.h`): `DialogPrefix`, `DialogOp`, `DialogCond`, `DialogAnim`,
  `DialogCam`, `DialogChoice`, `Dialog`, `DialogFile`, `DialogLine` (names from the strings;
  tentative). Split pads: `DialogVars.unk_C8` (current item), `Object.unk_80` (camera second
  object, `Camera_SetMode` mode 10), `Object.unk_A0` (set while a dialog animates it).
- `DialogVars` is the dialog variable array: `s32[0x5C]` (dialog code indexes all of it). Suggest
  a union with `s32 vars[0x5C]` (dialog.c uses `((s32 *)&gDialogVars)[i]` meanwhile).
- `Obj_CreateGeneric` (`tu_272F0`) returns the object: `Object *Obj_CreateGeneric(void) { return
  Obj_Create(0x47, 0, 0, 0); }` (`Dialog_CreateObject` uses `$v0`); dialog.c casts until then.
- `Object.unk_170` callbacks return a value (`DisplayDialog` returns TRUE in `$v0`): type
  `s32 (*)(Object *)`? dialog.c casts.
- `strlen`: dialog compares its result unsigned (`sltu`/`sltiu`); the original prototype was
  probably `size_t`/unsigned. dialog.c casts to `u32`.
- `gItems`: struct `{s32 count; s32 unk_4; s32 unk_8; s32 unk_C; char *name; s32 icon;}` [91]
  (0x888); then `gItems+0x10` (0x800B6038) is a field label, as are `gItems+0x4`, `gItems+0x8`,
  `gItems+0x18` (= `[1].count`).
- Sizes: `gDialogFaceRsc`, `gDialogFaceTlutRsc` `s32[29]` (0x74); `gDialogLines` `DialogLine[10]` (0x334;
  `gDialogLines+0x50` is `[0].x`); `gDialogText`, `gDialogTextTmp` `char[0x100]`; `gDialogPrefixes`
  `DialogPrefix[34]` (0x198); `gDialogFaceTlutIds` has 30 entries (0x78; its last word is at
  `gPlayerNames`). `gDialogFaceRsc` header type changed from `u8[0x74]` to `s32[29]`.
- `gIconTable+0x7C` is kept in `$s0` across a call (array element or struct member?); `gIconTable+0x7C`,
  `gIconTable+0x88`, `gIconTable+0x94`, `gIconTable+0x98`, `gIconTable+0x9C` are dialog UI resource IDs (box TLUT,
  box image, "more", "end", choice markers).
- Prototypes added to other headers: `tu_1FCA0.h` (`SetPrimColor`, `Text_GetWidth`,
  `Tlut_ClearAlphaAt`, `DrawImageCI8Plain`, `DrawImagePlain`), `save.h` (`Strings_Get`), `tu_3E260.h`
  (`ModelActor_RestartAnim`), `level.h` (`SwitchObj_RemovePressed`), `tu_0A450.h` (`Item_ShowPickup`).

## Version differences (line for `docs/version_diffs.md`)

- PAL: `Dialog_CanStart(s32 delay)` subtracts a frame delay from the time since the last dialog
  (`Dialog_LoadByName` and `npc/Hephaestus_Talk` pass 0, PAL-only call in `Hud_Update` passes -2);
  `Dialog_LoadByName` sets and `DisplayDialog` clears `gInteractIconReady`; dialog UI resources
  0x7C5–0x7CA → 0x7A5–0x7AA (`Dialog_LoadByName`, `Dialog_Update`); item names 1322 → 1292
  (`Items_LoadNames`).

## Toolchain / matching notes

- `Dialog_CanStart`: `waited & (gDialogFileRsc >> 31)` with both in locals gives the ROM's `sra`/`and`;
  `&&` branches and `x < 0` gives `srl`.
- `Dialog_LoadByName`: unused `s32[2]` (frame 0x40); the dialog array read into a local before the
  stores.
- `DisplayDialog`: a `ret = TRUE` local (kept in `$s6`, also the `case 1` compare).
- `Dialog_LayoutChoices`: `((DialogChoice *)((u8 *)dlg->choices + (i << 5)))->text` gives the ROM's
  `base + index` operand order; `dlg->choices[i]` swaps the two registers.
- `Dialog_Relocate`: `p = (T *)((u32)x->p + base); x->p = p;` (not relocate-then-reload).
- `Dialog_EvalIf`: `IN_RANGE` for the constant range checks; `cond->ref` re-read in each branch.
- `Items_Reset`: an up-counting loop; GCC reverses it into the ROM's down-counting offset loop.
- `Dialog_LayoutText`: switch bodies in the order 1, 4, 2; `(cut = strchr(...)) == NULL || cut > end`
  (the side effect stops GCC merging the two tests); the wrap search is a `do/while` with
  `search = cut` at the top (lands in the `bnel` delay slot). Remaining: ROM computes
  `gDialogText` into `$v0` then copies to `$s4` (one instruction more).
- `Dialog_Update`: same size class (0x1460 vs 0x1470), frame 0x150 matches; remaining differences
  are register choices in the change loops, the box-resource stores (`gIconTable+0x7C` via `$s0`),
  the constant 28 in `$s0`, `lh` vs `lhu` around negations, and `gContPressed`'s address in `$a0`.

## Identification pass (data)

Evidence from the English dialog files (`tools/rsc.py extract`, every `DialogOp`/`DialogCond` on a
variable listed by dialog name) and from the C users:
- `DialogVars` (`gDialogVars`) = the 0x5C dialog variables (0x170 bytes, all of the struct).
  Pads split into words; per-word evidence is in the struct comments (`include/types/`). Proposed
  type `DialogVars` and field names (`chironPath`, `playerType`, `storyCommand`, `mempakCommand`,
  `warpArea`, `currentItem`, `olympusGems`, ...) are in the i7-script `fields.tsv`. Words with no
  dialog or code use: 0x19, 0x1C (only reset), 0x20, 0x29, 0x2A, 0x3D, 0x3F, 0x41, 0x42, 0x45-0x50,
  0x52, 0x54-0x5A.
- `gItems` is `Item[91]` (new type: count, showPickup, changeable, inInventory, name, icon); the
  old `gItems+0x10` label is `gItems[0].name`. Item 1 = dinars (thief steals 5), item 4 = Lucy the cat.
- `gIconTable+0x34`, `gIconTable+0x7C`, `gIconTable+0x88`, `gIconTable+0x94`, `gIconTable+0x98`, `gIconTable+0x9C` are
  `gIconTable[13/31/34/37/38/39]` (HUD item icon, box TLUT, box, "more", "end", choice marker);
  dialog.c now indexes `gIconTable` (Dialog_Update NON_MATCHING diff 1060 → 1052).
- `gDialogCamTargets` = `Object *[19]` dialog camera targets (DialogCam.obj/obj2 0..18), filled by the NPC
  and player creators; cyclops/tu_56610/ares store through interior labels `gDialogCamTargets+0x20` [8],
  `gDialogCamTargets+0x28` [10], `gDialogCamTargets+0x30` [12]. No atlas size: 0x4C makes p2000's auto label collide.
- `gDialogAnimObj` the object a `DialogAnim` animates; `gDialogTextTmp` char[0x100] scratch of
  `Dialog_LayoutText`; `gPlayerNames` `%CURRNAME` table (label 4 bytes early); `gDialogBoxLoaded` box loaded.

## Object view

`dialog` (DialogObjVars, `include/types/vars_world.h`) on gDialogObj: `state`, `current`,
`savedCamTarget`, `restoreCamMode`, `closedFrame`. Camera words use `vars.camera` (`eye`, `target`); `gDialogVars.cameraCut` selects a GENOBJ camera by
`vars.genObjCamera.id` (Camera_UseAreaCamera).
