# src/game/world/trigger — decompilation notes

## Summary

Event triggers for level scripts, plus the clear of a block of level-state globals.

- A table of 25 triggers `gTriggers` (`Trigger`, 0x3C bytes each) with count
  `gTriggerCount`. `Trigger_Add` appends one (`obj, kind, repeat, range, unused, dialog name,
  callback`) and returns its index; level code (`MnemLair_InitScripts`, `npc`, `ares`, `mojo`,
  `tu_66C50`, `tu_6BA50`) adds them and pokes fields directly (`gTriggers+0xC[idx] = 1`).
- `Trigger_Update(kind)` tests every not-yet-fired trigger of that kind (0 = all) against the
  player `gPlayer`; a fired trigger starts its dialog (`Dialog_LoadByName`, and clears bit
  0x8000 of `gContPressed`, the A button, so the press is consumed) and calls `callback(obj)`.
- Kinds: 1 fires while `unk_C` is set; 2 when `gInteractPressed` is set; 3 within `range`
  (`Obj_Distance`) and facing it (`Obj_InView`, 0x5000); 4/5 when `Obj_DistanceXZ` /
  `Obj_DistanceTo` of the stored parameters is within `range`; 6 `gInteractPressed` + facing + within
  range (distance mode 0 for a type-0x18 object with `unk_130 == 0`); 7 `gInteractPressed` + within range
  + `Obj_FacingEachOther`. 6/7 set `unk_C` when they fire. 3-7 never fire for player characters 1/2
  (`unk_10`) while `unk_4C` or `unk_50` is set.
- `Story_ClearObjects` zeroes 58 bss words (`gGosPedestal0`..`gGosPedestal4`), most used by other
  TUs (level, npc, ...); called from `Area_ResetState` (`tu_0A450`), i.e. level state reset.

`gInteractPressed` is probably an "action pressed" flag (kinds 2/6/7 need it); not proven.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Trigger_Update` | test triggers of a kind (above) | `tu_66C50/Iolaus_Update`, `tu_6BA50/Hercules_LockedUpdate` (kind 1), `Hercules_Update`, `tu_72FD0/Serena_Update` | matching | `Trigger_Update` (tentative) |
| `Trigger_Add` | add a trigger, return its index | 46 call sites in `npc`, `level`, `ares`, `mojo/Mojo_LoadLevel`, `tu_66C50`, `tu_6BA50` | matching | `Trigger_Add` (tentative) |
| `Story_ClearObjects` | zero the level-state globals | `tu_0A450/Area_ResetState` | matching | — |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Trigger_Update` | `Trigger_Update` | tentative | tests trigger table, fires dialog + callback |
| `Trigger_Add` | `Trigger_Add` | tentative | appends to the table, returns index |
| `gTriggerCount` | `gTriggerCount` | tentative | count used by both |
| `gTriggers` | `gTriggers` | tentative | the table |
| `Trigger` (type) | `Trigger` | tentative | |
| `gContPressed` | `gButtonsPressed` (or similar) | tentative | masks 0x8000 (A) / 0x9000 (A+START) in `save`; cleared here after a dialog starts |

## Proposed atlas changes

- New type `Trigger` (0x3C) in `include/types/dialog.h`; `gTriggers` is `Trigger[25]`,
  size 0x5DC. The labels `gTriggers+0x4`..`gTriggers+0x38` are fields of element 0 (other TUs index them
  with `idx * 0x3C`); they can go once those TUs use the struct.
- `.rodata`: `D_80004FB0` is only `""` (then 15 bytes of object padding). The string at
  0x80004FC0, `"DLIOLAS_THRACE"`, is referenced only from `tu_66C50`'s `.data`
  (`0x800B68DC`), so `tu_66C50`'s `.rodata` piece should start at ROM 0x5BC0 (us; config line
  `[0x5BD0, .rodata, src/game/player/iolaus]` → `0x5BC0`), with a `D_80004FC0` label; then `D_80004FB0`
  gets size 0x1 / type `char[]`. Not changed here (config). Check other versions likewise.
- Header `tu_66480.h` exports the level-state words used by other TUs (all `s32` for now;
  `gOlympusBlock1/EF8/EFC` are `Object *`: compared with an object in `PushBlock_Update`).

## Toolchain / matching notes

- `return gTriggerCount++;` explains the new count in `$v1` (callers use the old value as index).
- The kind-6 distance call is an `if/else` with two calls (cross-jumped into one), not a
  ternary argument.
- `gContPressed &= ~0x8000` only matches through a pointer local (`s32 *buttons = &gContPressed;
  *buttons &= ~0x8000;`): the ROM computes the address into a register once.
- `D_80004FB0[0]` is read from `.rodata` (`lbu`) for an empty name: the original copied the first
  byte of `""`; kept the `INCLUDE_RODATA` stub (it also carries `tu_66C50`'s string).

## Identification pass (data)

- The globals cleared by `Story_ClearObjects` and the other words in us 0x801517C4..0x80151F38 are
  story-script object slots (`Object *`), trigger indices and the dummy counters; all are declared
  in `tu_66480.h` now with the right types (`gSeapathObjects` `Object *[5]`, `gAresLairObjects` `Object *[4]`).
- Slots: `Mojo_LoadLevel` stores MOJO objects of kind 0x5A by (area, p1), kind 0x55 by p3 (area
  0xB) and kind 0x53 WARPs by p9 0x5C..0x63. A MOJO parse of all us levels gives each slot's object
  name (GOSPDSTL, MILL1/2, FOKEYHOL, RDLEVRUP, FODOR*, TRCGATE0-3, TRWHEEL, ALGONG0-2, ALFIRE,
  ALDETH, GRSTATUE, GRLAVA*, GRDETH, GRPLAT, GRHURT1-4, OLBLOCK, OLPED1/2, OLKEY1, OLWARP1;
  per-slot list in the header comments and atlas notes). Area 5 ("chasm", `gChasmEndObject`,
  `gChasmTiltObject`) has no level in us (`gLevelTable[4]` mojo id -1).
- Trigger indices: the dialog name passed to `Trigger_Add` (`Farm_InitScripts`: DLCHER_*; mnemlair
  DLHIND_MNEMLAIR_READ). `Trigger.unk_C`: scripts set it to fire a kind-1 trigger; kinds 6/7 set it.
- TU name proposal: `src/game/world/trigger` (tentative: `Trigger_Add`, `Trigger_Update`, `gTriggers`).
  `Story_ClearObjects` → `Story_ClearObjects` (tentative).

## Object views

Trigger_Update reads `player.hold.carried` and `player.busy`.
