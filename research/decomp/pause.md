# src/game/ui/pause — pause screens (Vital Statistics, Inventory, Map) and the debug menu

us 0x77150–0x79F10 (`Pause_Update`–`Inventory_DrawCurrentMark`, 20 functions). All 20 are written as C:
19 match in all four versions, `Inventory_FillPage` is `NON_MATCHING` (2 instructions scheduled in
the other order).

## Summary

The pause object is the type-8 object created by `tu_0A450/Game_Start`, which stores
`Pause_Update` in its `unk_170` (run every frame before the updates), sets `unk_20 = 18` and
clears `gPauseScreen`. `Pause_Update` reads controller 0 (`gContPressed[0]`, `gContStickX/Y`,
`Obj_TickTimer` for key repeat) and switches on `gPauseScreen`, the screen shown:

| `gPauseScreen` | screen | opened by | per-frame draw (`update`, 0x16C) |
|---|---|---|---|
| 0 | none (game running) | `Pause_Close` | `Obj_NoOp` |
| 1 | debug menu "PAUSED" (`gPauseMenu`) | p2000 only, `Pause_Update` | `PauseMenu_Draw` |
| 2–4 | "LEVEL SELECT 1/2/3" (`gLevelSelect1`, `gLevelSelect2`, `gLevelSelect3`) | `Pause_LevelSelect1`/`Pause_LevelSelect2`/`Pause_LevelSelect3` | `PauseMenu_Draw` |
| 5 | Inventory | `Pause_OpenInventory` | `Pause_DrawInventory` |
| 6 | Map | `Pause_OpenMap` | `Pause_DrawMap` |
| 7 | Vital Statistics | `Pause_OpenStats` | `Pause_DrawStats` |

Evidence for the screens: the debug menu table `gPauseMenu` (us `.data`, count 6, title "PAUSED")
lists "Level Select 1/2/3" → `Pause_LevelSelect1`/`Pause_LevelSelect2`/`Pause_LevelSelect3`, "Inventory" →
`Pause_OpenInventory`, "Map" → `Pause_OpenMap`, "Vital Statistics" → `Pause_OpenStats`. The three level
select tables list areas by name ("Farm", "Forest Path", "Traycus", … "Room 25") with the area
number in each entry; the entries run `LevelSelect_Go`, which calls `Area_SelectPlayerType(area, -1)` and
`Area_Enter(area, 1)`. Menu layout (`PauseMenu`, 0x248 bytes): `s32 count; char title[0x14];
{ char name[0x14]; s32 arg; void (*func)(Object *); } items[20]`.

Retail opens the Vital Statistics screen on START (not in area 0x2C, not during a dialog/demo:
`gGameOver`, `gDemoPlaying`, `gDialogActive` all 0, and only while the player object's `unk_170` is
the function for its type `unk_10`: `Hercules_Update` for 1–2, `Iolaus_Update` for 3–4,
`Serena_Update` for 5). Retail never references `gPauseMenu`, so the debug menu is
unreachable there; p2000 opens it on START instead (and with L in area 0x2C).

Screen switching: R and Z cycle the three screens (Inventory: R → Map, Z → Stats; Map: R → Stats,
Z → Inventory; Stats: R → Inventory, Z → Map); START resumes. The input handler only sets
`obj->unk_7C` (2 resume, 3 Stats, 4 Inventory, 5 Map) and the fade step `sPauseFadeStep` (0x20 when
switching, 0x100 when opening/resuming) and `sPauseDrawBlack` (1: draw a black quad behind the screen
while switching). The draw function of the current screen fades `obj->unk_18` (alpha) in to 255,
or out to 0 and then frees its resources (`Pause_FreeStats`/`Pause_FreeMap`/`Pause_FreeInventory`:
`Resource_FreeTag(3)` + `DelayLoop`) and opens the next screen. While held, R and Z show a
64×36 tab image (resource us 1540/1542).

Opening a screen (`Pause_OpenMap`, `Pause_OpenInventory`, `Pause_OpenStats`): `Resource_FreeTag(3)`,
`DelayLoop()`, `free(gPauseHeapReserve)`, saves the field of view `gCameraFov` (as an integer in
`sPauseSavedFov`) and sets it to 45, then loads the screen's images with alloc tag 3 into slots of
`gIconTable` (an image's resource ID, then its TLUT's; `Tlut_ClearAlphaAt`/`Tlut_SetAlphaAll` fix the
TLUT alpha). `Pause_Close` undoes it: `Hud_LoadPictures()` (reloads the common resources:
`gIconTable[0..]`), `gPauseHeapReserve = malloc(0x1D9C0)` (PAL 0x208B0), restores the field of view,
clears `gIconTable[13]` (the HUD's current-item icon, reloaded by `Hud_Update` when 0) and
sends audio command 0x16 (0x15 is sent on opening).

Screens:
- **Vital Statistics** (`Pause_DrawStats`): background (us 2157, 320×240), the player portrait by
  player type (us 1177/1450/1206 + TLUT, 128×82), health "%d / %d" (`gPlayer->unk_B4/unk_B8`)
  with the bar `Hud_DrawHealthBar(96, 146, health / max, 0, alpha)`, the count of item 1 ("%d"), and the
  icons of the items the player has: the six medallions (items 12–17, "Medallion of Athena" …
  "Zeus"), the six rings (36–41) and the four boss hearts (9–11 "Heart of Asterius/Gryphus/
  Mnemosyne", 55 "Heart of Gigantus"); names from item-name resource us 1322.
- **Map** (`Pause_DrawMap`): background (us 1500, 328×230); at full alpha the player marker
  (RGBA, by player type: us 1180/1448/1208) drawn with `DrawImage` at a position chosen by the
  area `gCurrentArea` (a 0x3C-entry switch), its alpha pulsing with `MulCos(0x7F,
  gTimeTicks * 0x300)`.
- **Inventory** (`Pause_DrawInventory`): background (us 1385, 320×240), a page of 12 slots (4×3,
  positions from `Inventory_SlotPos`) filled by `Inventory_FillPage` into `sInventoryPage[12]` (item numbers,
  -1 empty) from the items with `gItems[i][3] != 0` and `gItems[i][0] > 0`, skipping
  `obj->unk_94 * 4` of them (`unk_94` = first row shown, `unk_90` = items owned, counted by
  `Pause_OpenInventory`, which also loads every listed item's icon with `Item_LoadIcon(gItems[i][5], i)`).
  Arrows (us 414/413, TLUT 412) show more rows above/below. `obj->unk_78` = cursor slot; its
  item's name (`gItems+0x10[item][0]`) is printed under the grid, `Inventory_DrawCursor` draws the cursor
  (a frame in colors cycling with `gFrameCount`), `Inventory_DrawCurrentMark` a white frame on the current item
  `gDialogVars.unk_C8` (`gDialogVars+0xC8`, "%CURRINV"). A on a filled slot makes it the current item
  (sfx 0x86, and clears `gIconTable[13]` so the HUD reloads the icon); on an empty slot sfx 0x88.

`gIconTable` (tu_0A450 `.bss`, us 0x800BCE88) is one array: `Pause_DrawStats` addresses
`gIconTable[gItems[i][5]]` relative to the register holding `&gIconTable[43]` (CSE of a related
address, only possible within one object), `Pause_Update` only matches with `gIconTable+0x34` written
as an array element (`gIconTable[13]`: the store then keeps its place before the loads through
`obj`), and in PAL every slot from 78 on moves up by 2 because the PAL title takes 78–79.
`gItems[i][5]` is the item's icon slot (pairs: image, TLUT), `Item_LoadIcon(slot, item)` loads the
item's icon into it.

## Functions (ROM order)

| function | what it does | callers | status | proposed name |
|---|---|---|---|---|
| `Pause_Update` | per-frame input of the pause object (table above) | `unk_170` set by `Game_Start` | matching (all 4) | `Pause_Update` (tentative) |
| `Pause_Close` | leave the pause screens (restore FOV, malloc `gPauseHeapReserve`, priority -1) | draw functions (resume) | matching | `Pause_Close` (tentative) |
| `Pause_OpenMap` | open the Map screen | `gPauseMenu` "Map", stats/inventory draws | matching | `Pause_OpenMap` (named: menu string) |
| `Inventory_FillPage` | fill `sInventoryPage` with the inventory page | `Pause_Update`, `Pause_OpenInventory` | NON_MATCHING: `li $a1,-1` / `li $v1,11` before the first loop come out swapped | `Inventory_FillPage` (tentative) |
| `Pause_OpenInventory` | open the Inventory screen | `gPauseMenu` "Inventory", stats/map draws | matching | `Pause_OpenInventory` (named: menu string) |
| `Pause_OpenStats` | open the Vital Statistics screen | `Pause_Update`, `gPauseMenu` "Vital Statistics", map/inventory draws | matching | `Pause_OpenStats` (named: menu string) |
| `LevelSelect_Go` | level select entry: go to its area | level select tables | matching | `LevelSelect_Go` (tentative) |
| `Pause_LevelSelect1` | open "LEVEL SELECT 1" | `gPauseMenu` "Level Select 1" | matching | `Pause_LevelSelect1` (named) |
| `Pause_LevelSelect2` | open "LEVEL SELECT 2" | `gPauseMenu` "Level Select 2" | matching | `Pause_LevelSelect2` (named) |
| `Pause_LevelSelect3` | open "LEVEL SELECT 3" | `gPauseMenu` "Level Select 3" | matching | `Pause_LevelSelect3` (named) |
| `PauseMenu_Draw` | draw the debug menu `obj->unk_84`, entry `unk_48` highlighted | `update` of the debug menus | matching | `PauseMenu_Draw` (tentative) |
| `Pause_FreeStats` | free the Vital Statistics resources | `Pause_DrawStats` | matching | — |
| `Pause_DrawStats` | Vital Statistics draw + fade | `update` (state 7) | matching | `Pause_DrawStats` (tentative) |
| `Pause_FreeMap` | free the Map resources (no argument) | `Pause_DrawMap` | matching | — |
| `Pause_DrawMap` | Map draw + fade | `update` (state 6) | matching | `Pause_DrawMap` (tentative) |
| `Pause_FreeInventory` | free the Inventory resources | `Pause_DrawInventory` | matching | — |
| `Inventory_SlotPos` | screen position of inventory slot 0–11 | `Pause_DrawInventory` | matching | `Inventory_SlotPos` (tentative) |
| `Pause_DrawInventory` | Inventory draw + fade | `update` (state 5) | matching | `Pause_DrawInventory` (tentative) |
| `Inventory_DrawCursor` | inventory cursor frame, cycling colors | `Pause_DrawInventory` | matching | `Inventory_DrawCursor` (tentative) |
| `Inventory_DrawCurrentMark` | white frame around the current item | `Pause_DrawInventory` | matching | `Inventory_DrawCurrentMark` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Pause_Update` | `Pause_Update` | tentative | START handling, screen state machine |
| `Pause_Close` | `Pause_Close` | tentative | resume path of every screen |
| `Pause_OpenMap` | `Pause_OpenMap` | named | "Map" entry of `gPauseMenu` |
| `Pause_OpenInventory` | `Pause_OpenInventory` | named | "Inventory" entry |
| `Pause_OpenStats` | `Pause_OpenStats` | named | "Vital Statistics" entry |
| `Pause_LevelSelect1` / `Pause_LevelSelect2` / `Pause_LevelSelect3` | `Pause_LevelSelect1/2/3` | named | "Level Select 1/2/3" entries |
| `LevelSelect_Go` | `LevelSelect_Go` | tentative | entry function of the level select tables |
| `PauseMenu_Draw` | `PauseMenu_Draw` | tentative | draws title + entries of the menu table |
| `Pause_DrawStats` / `Pause_DrawMap` / `Pause_DrawInventory` | `Pause_DrawStats` / `Pause_DrawMap` / `Pause_DrawInventory` | tentative | per-screen `update` |
| `Inventory_SlotPos` | `Inventory_SlotPos` | tentative | 12 fixed positions, 4×3 |
| `Inventory_DrawCursor` | `Inventory_DrawCursor` | tentative | frame at the cursor slot |
| `Inventory_DrawCurrentMark` | `Inventory_DrawCurrentMark` | tentative | frame where item == `gDialogVars.unk_C8` |
| `gPauseMenu` | `gPauseMenu` | named | title "PAUSED" |
| `gLevelSelect1` / `gLevelSelect2` / `gLevelSelect3` | `gLevelSelect1/2/3` | named | titles "LEVEL SELECT 1/2/3" |
| `gPauseScreen` | `gPauseScreen` | tentative | screen state, tested by `Obj_DrawAll` etc. |
| `sInventoryPage` | `sInventoryPage` | tentative | 12 item numbers of the shown page |
| `sPauseSavedFov` | `sPauseSavedFov` | tentative | `gCameraFov` saved/restored |
| `Item_LoadIcon` | `Item_LoadIcon` | tentative | `(slot, item)`: loads item's icon pair into `gIconTable[slot]` |

## Proposed atlas changes

- `gIconTable`: an `s32` array (us 0x800BCE88; at least up to `[228]` in PAL). `gIconTable+0x4`,
  `gIconTable+0x34` (= `[13]`, the HUD current-item icon, 0 = reload), `gIconTable+0x38`, `gIconTable+0xA4`…
  `gIconTable+0x154`, `gIconTable+0x250`/`gIconTable+0x254`, `gIconTable+0x380`/`gIconTable+0x384`/`gIconTable+0x388` and PAL
  `D_pal_800BD5E0`/`D_pal_800BD5E4` (= PAL `[78]`/`[79]`) are elements; the C here addresses them
  only as `gIconTable[...]`. I declared `extern s32 gIconTable[];` in `tu_0A450.h`.
- `gPauseMenu` is the "PAUSED" menu table (0x248 bytes, type `PauseMenu`) and belongs to
  `src/game/ui/pause` `.data` (currently attributed to `tu_72FD0` by position); `D_800B7A50`
  ("object start before the first referenced label") is its last 8 bytes, not an object start, so
  pause's `.data` starts at `gPauseMenu`. Sizes: `gPauseMenu`, `gLevelSelect1`, `gLevelSelect2`,
  `gLevelSelect3` 0x248 each.
- `.bss`: `sInventoryPage` is `s32[12]` (size 0x30); `sInventoryPage+0x2C` is its element 11, not a symbol.
  `gPauseHeapReserve` (size 0xC in the bss piece) is a `void *` (the rest is padding).
- `gItems` (dialog.h): word 3 = listed in the inventory, word 5 = icon slot in `gIconTable`.
- Prototypes added: `Hud_DrawHealthBar(s32 x, s32 y, f32 fraction, s32 arg3, s32 alpha)` (health
  bar), `Hud_LoadPictures(void)`, `Item_LoadIcon(s32 slot, s32 item)` in `tu_0A450.h`;
  `DrawImageCI8` (signature from `docs/resources.md`) and `DrawImage(image, x, y, ?, ?, ?, ?, u8
  *color)` in `tu_1FCA0.h`; new headers `tu_66C50.h`, `tu_6BA50.h`, `tu_72FD0.h` with
  `Iolaus_Update`/`Hercules_Update`/`Serena_Update` (`void (Object *)`, the player's `unk_170`).
- PAL-only bss `D_pal_800BD5E0`/`D_pal_800BD5E4` have a blank `tu`: they are `gIconTable[78..79]`
  (tu_0A450).

## Version differences (lines for `docs/version_diffs.md`)

- `Pause_Update` (p2000): START (or L in area 0x2C, then without the player-state check) opens the
  debug menu "PAUSED" `gPauseMenu` as screen 1 (`priority` 13, `unk_84` = table, `unk_48` = 0,
  `update` = `PauseMenu_Draw`); retail opens Vital Statistics (`Pause_OpenStats`) and also calls
  `Rumble_StopNow(0)` and clears `unk_48` and `sPauseDrawBlack`.
- `Pause_OpenStats` (p1999, p2000): Vital Statistics background resources 0x86B/0x86A (us 0x86D/0x86C).
- `Pause_Close` (PAL): `gPauseHeapReserve` is malloc'd with 0x208B0 bytes (us 0x1D9C0).
- `Pause_OpenMap`, `Pause_OpenInventory`, `Pause_OpenStats` (PAL): renumbered resources, and a localized
  title of the screen (128×17 CI8 + TLUT, by `gLanguage` 1–5; none for 0) loaded into
  `gIconTable[78..79]`, which moves later slots (tabs, inventory, arrows, item 55's icon) up by 2.
- `Pause_DrawStats`, `Pause_DrawMap`, `Pause_DrawInventory` (PAL): draw that title when `gLanguage != 0`
  at (95, 16) (Map: (99, 206)); slots as above.

## Toolchain / matching notes

- A `switch` whose cases 1–4 share the `default` body still needs the case labels to get the
  ROM's jump table (`Pause_Update`).
- Cross-jumped tails: the inventory input repeats "`if (moved)` sfx; `unk_20 = 18`" in each
  direction branch; gcc merges them (and the `unk_78` stores before them) into one tail placed
  before the A-button code.
- A global stored before loads through a struct pointer stays first only when it is an array
  element (gcc's fixed-scalar vs varying-struct alias rule): `gIconTable[13] = 0`.
- Unused locals for the frame: `char unused[32]` in `Pause_DrawInventory`, `s32 unused[2]` in
  `Inventory_DrawCursor`.
- `Pause_FreeMap` takes no argument (its call has no `$a0` setup), unlike its two siblings.
- `sprintf` here is the libultra `int` one (`sprintf.h` conflicts with `ultra64.h`).
- `Inventory_FillPage` blocker: tried `do`/`while`, `--i`, pointer fill, separate loop variables in all
  declaration orders, index forms; the -1/11 constants stay in source order.

## Identification pass (data)

- `Pause_FreeStats` / `Pause_FreeMap` / `Pause_FreeInventory` free the resources of the stats, map and
  inventory screens. `PauseMenu` (gPauseMenu, level selects) → proposed `PauseMenu`.
- `gPauseMenu` belongs to this TU's `.data` but lies in serena's piece (see tu_0A450.md).

## Object view

`pause` (PauseVars, `include/types/vars_world.h`): `menuSel`, `invSel`, `next`, `menu`, `invCount`,
`invRow`.
