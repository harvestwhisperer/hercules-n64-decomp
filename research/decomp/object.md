# src/game/world/object — object pool

## Summary

The game's object pool: a fixed array of 300 objects of 0x198 bytes, slot allocation
(`find_hole`, `find_hole_after`), creation with defaults, the two per-frame passes over all
live objects (`update` at +0x170, then `draw` at +0x16C by priority 0..15), destroy-by-type
helpers and searches by type. 15 functions, identical code in all four versions.

Evidence:
- Strings (`.rodata` 0x80000FE0..): `"last object used.\n"` (debug print via `DebugPrintf`),
  `"find_hole:no more OBJECTS\n"`, `"find_hole_after:no more OBJECTS\n"` (via `fatal_error`).
- `.bss` (all only referenced here): `sObjPool` (0x1DC88) + `sObjPool+0x1DC88` (0x198) = 0x1DE20 =
  300 × 0x198: the pool. `sObjAltFirst` and `sObjAltEnd` (4 bytes each) sit just before/after it;
  nothing ever writes them, so they stay NULL.
- `.data` (0x800A8890..0x800A88A3, five words):
  | label | init | use |
  |---|---|---|
  | `sObjPoolLimit` | `&sObjPool+0x1DC88` (slot 299) | limit: `fatal_error` once the high-water mark reaches it |
  | `gObjCount` | 0 | objects in use (also read by tu_56610 `Arrow_Destroy`) |
  | `gObjPoolStart` | `&sObjPool` (slot 0) | first slot (also tu_6BA50, tu_7A8B0) |
  | `gObjPoolEnd` | `&sObjPool` | high-water mark: one past the last slot ever used (also tu_6BA50, tu_7A8B0) |
  | `sObjPoolLast` | `&sObjPool+0x1DC88` (slot 299) | cap for the high-water mark ("last object used") |
- Slot free ⇔ `type == 0`. Type 999999 (0xF423F) is a wildcard in the searches.
- Callbacks per object: +0x16C `draw` (by priority), +0x170 `update` (runs before the draws;
  while paused, `gPauseScreen != 0`, only for type 8), +0x174 `destroy` (default `Obj_Free`,
  which frees the slot). Default for `draw`/`update` is the empty `Obj_NoOp`.
- Main loop `Game_Update` (tu_19450) calls `Obj_RunUpdates` then `Obj_DrawAll` each frame; the
  reset path `Game_Reset` calls `Obj_DestroyAll` then `Obj_ResetPool`.
- The struct is the same as `Unk_8001751C` (matrix.c): `scale[3]` at 0x154 with 256 = 1.0
  (`Obj_Create` sets exactly that), `pos[3]` at 0x148, `mtx` at 0x184.

## Functions (ROM order)

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| Obj_NoOp | empty callback; default +0x16C/+0x170 | stored by ~50 functions in 20 TUs, Obj_Create, Obj_Free | matching | obj_null_func (tentative) |
| Obj_First | range start: `gObjPoolStart`, or `sObjAltFirst` (NULL) for -1 | tu_6BA50, tu_304C0, tu_72FD0, tu_66C50, geometry (all pass 0) | matching | obj_first (tentative) |
| Obj_End | range end: `gObjPoolEnd`, or `sObjAltEnd` (NULL) for -1 | same 5 | matching | obj_end (tentative) |
| Obj_ResetPool | clears type of every slot up to the mark, count = 0, mark = start | tu_19450 Game_Reset | matching | obj_reset_pool (tentative) |
| find_hole | first free slot; past the mark raises it (capped at `sObjPoolLast`, prints "last object used."); fatal if mark ≥ limit; count++ | Obj_Create | matching | (named already) |
| find_hole_after | the same, starting at the given slot, no debug print | none in code (unused) | matching | (named already) |
| Obj_Create | create: find_hole, memset 0x198, type (+0x10 copy), position (+0xFC, from ints), priority 2, scale 256, default callbacks, misc defaults | save, tu_3E260, tu_0A450, tu_272F0, audio (12 sites) | NON_MATCHING: ROM stores +0x16C twice (0x170,0x16C,0x16C) and holds Obj_NoOp in $a0; cc1n64 drops the duplicate or orders 0x16C,0x170,0x16C; store scheduling differs | obj_create (tentative) |
| Obj_DrawAll | draw pass: priorities 0..15, live objects of that priority call `draw` (+0x16C) (type 9 skipped while paused); then, unless paused or `gDialogActive`, `Shadow_Draw(&o->unk_FC, o->unk_130, 0)` for `gPlayer` (if `unk_18 == 0xFF`) and for each of the `gShadowCount` objects in `gShadowObjects` (if `unk_18 > 0x40`, and `gGameOver == 0`); clears `gShadowCount` | tu_19450 Game_Update | matching | obj_update_all (tentative) |
| Obj_RunUpdates | per-frame pass: paused → `update` (+0x170) of type 8 only; else for live objects `update`, `unk_DC` countdown, clear `unk_BC` once `unk_CC ≥ 3`, `unk_CC++` | tu_19450 Game_Update | matching | — |
| Obj_DestroyType | destroy all objects of a type (+0x174, then type = 0) | save, tu_0A450 | matching | obj_destroy_type (tentative) |
| Obj_DestroyOutsideRange | call +0x174 on every slot whose type is outside [lo, hi] (free slots too when lo > 0) | level Level_DestroyObjects | matching | obj_destroy_outside (tentative) |
| Obj_DestroyAll | destroy all live objects | tu_19450 Game_Reset | matching | obj_destroy_all (tentative) |
| Obj_Free | default destroy: if live, callbacks back to defaults and count--; type = 0 | stored by Obj_Create; called directly by tu_56610, audio, tu_3E260, tu_0A450, tu_7A8B0, tu_19450 | matching | obj_free (tentative) |
| Obj_FindType | next object after `prev` (or from the start) whose type equals `type` (999999 = any slot) | tu_0A450, camera | matching | obj_find_type (tentative) |
| Obj_FindTypeRange | next object after `prev` with lo ≤ type < hi (999999 in either = any); types 0x14..0x20 also need `unk_18 > 0 && unk_4E < 2`; with `flag`, types 0x1F..0x23 skipped | tu_304C0 (3), tu_72FD0 | NON_MATCHING: ROM duplicates the type tests per `flag` branch and bases the loop pointer for 0x18/0x4E at obj+0x4C | obj_find_range (tentative) |

`Shadow_Draw` (ska) draws something at a position with a float size (its arg1 arrives in a GPR
and is moved to an FPR; it writes the display list), probably the object shadow; not named here.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| src/game/world/object (TU) | src/game/world/object | tentative | "find_hole:no more OBJECTS" strings; whole TU is the object pool (alloc/create/update/destroy/search); `.text` and `.data`/`.bss` all pool |
| Obj_NoOp | obj_null_func | tentative | empty; default +0x16C/+0x170 callback |
| Obj_First | obj_first | tentative | returns the pool start for the iteration loops |
| Obj_End | obj_end | tentative | returns the high-water mark for the iteration loops |
| Obj_ResetPool | obj_reset_pool | tentative | clears all slots, count, mark |
| Obj_Create | obj_create | tentative | find_hole + defaults |
| Obj_DrawAll | obj_update_all | tentative | calls `draw` (+0x16C) by priority every frame |
| Obj_DestroyType | obj_destroy_type | tentative | behaviour |
| Obj_DestroyOutsideRange | obj_destroy_outside | tentative | behaviour |
| Obj_DestroyAll | obj_destroy_all | tentative | behaviour |
| Obj_Free | obj_free | tentative | default +0x174, frees the slot |
| Obj_FindType | obj_find_type | tentative | behaviour |
| Obj_FindTypeRange | obj_find_range | tentative | behaviour |
| sObjPool | obj_pool | tentative | 300 × 0x198 slots |
| gObjPoolStart | obj_pool_start | tentative | |
| gObjPoolEnd | obj_pool_end | tentative | high-water mark |
| gObjCount | obj_count | tentative | ++ in find_hole, -- in Obj_Free |
| sObjPoolLimit | obj_pool_limit | tentative | fatal "no more OBJECTS" bound |
| sObjPoolLast | obj_pool_last | tentative | cap, "last object used." |

(Name style follows the TU's own `find_hole`; adjust to the project's convention.)

## Proposed atlas changes

- **Struct**: `Unk_800CDBD8` (new, `include/types/`, size 0x198 asserted) is the same type as
  `Unk_8001751C` (pos 0x148, scale 0x154 with 256 = 1.0, mtx 0x184; `Unk_8001751C` is only the
  first 0x188 bytes). Merge: make `Unk_8001751C`'s users (matrix.h/.c) use one definition
  (keep whichever name; `Unk_800CDBD8` is named after the pool global). Not done here because it
  changes an existing struct.
- `gPlayer` (tu_0A450, the player object per earlier review notes) is typed
  `Unk_800CDBD8 *` in `tu_0A450.h`: it is tested with the same fields as pool objects.
- `gShadowObjects` (owner blank/conflict): array of `Unk_800CDBD8 *`, `gShadowCount` entries;
  declared file-local `extern` in object.c for now; belongs in its owner's header.
- `.bss` sizes/scope: `sObjAltFirst` size 0x4 static, `sObjAltEnd` size 0x4 static,
  `sObjPool` size 0x1DE20 (whole pool; `sObjPool+0x1DC88` is slot 299, labelled only because `.data`
  points at it) static.
- `.data` scope: `sObjPoolLimit`, `sObjPoolLast` static; `gObjCount`, `gObjPoolStart`, `gObjPoolEnd` global.
- **`.data` cut** (already argued in `research/tu/review/batch_B.md`): this TU's `.data` is only
  0x800A8890..0x800A88A3 + 12 bytes padding; the next object starts at `0x800A88B0`
  (`gsSPEndDisplayList`), followed by `gTexGenTexture`, `D_800A8D48`, `D_800A8DD0` (owner column
  blank, used by tu_17620 code and tu_19450 data). Add `D_800A88B0` as tu_19450's `.data`
  start and set those labels' `tu` to `src/game/core/main`; then `tu_owner.py --apply &&
  sect_split.py`. Currently the generated `object.data.s` piece runs to 0x800A8E50.

## Toolchain / matching notes

- `if (prev == NULL) prev = start; else prev++; for (obj = prev; ...)` matches; the ternary
  `obj = prev ? prev + 1 : start` does not.
- `if (a == -1) return X; else return Y;` reproduces the `beq` + `j` shape of Obj_First/ED4.
- Obj_DrawAll: access `gPlayer->...` directly each time (a local pointer goes to `$s0`).
- Obj_FindTypeRange: range tests written as one `&&`/`||` expression are folded into
  `addiu/sltiu` range checks; the ROM has separate `slti`s, so the source used nested ifs.
  `lhu` + `slti` for `unk_4E < 2` comes from first copying the `u16` into an `s32` local
  (a direct compare gives `sltiu`). The ROM's loop pointer is obj+0x4C with `lhu 2(...)`: the
  source reads the word, `count = (u16)obj->vars.actor.hold.w`. loop.c picks the giv from the
  SImode address and combine narrows the load to the low half afterwards (`hold.h[1]` gives
  obj+0x4E). With that, 39 differing instructions.
- Obj_FindTypeRange control flow: loop.c (`find_and_verify_loops`) moves each `return obj` block
  that a conditional jump skips to before the loop. The ROM keeps the hold check's return in
  place, and jump2 then cannot merge the two branches' 20/32 tests. A label in front of that
  return keeps it there. In the else branch, `if (t < 20) return obj; if (t <= 32) { if (alpha <= 0)
  continue; count = ...; if (count >= 2) continue; } return obj;` gives exactly the ROM's else
  branch and check. But the flag branch then jumps to the check after `if (t > 32) return`, where
  the ROM has `if (t <= 32) goto check; return`; that is 41 instructions. The same
  form in both branches is cross-jumped whole (43).
- Obj_Create: register order of the args (`type` in `$s1`) needs the `type` stores first in
  the source. The duplicate +0x16C store is the open problem: `draw = update = f; draw = f`
  drops the second store; `update = draw = f; draw = f` keeps three stores but in the order
  0x16C,0x170,0x16C.

## Identification pass (Object fields, pool data)

Field uses were collected by compiling every game C file with the members of `Object` renamed
(each error = one access); evidence per field is in the worker's `fields.tsv`. Summary:

- Generic fields (one meaning for every type): 0x4/0x8/0xC rotation x/y/z (draw callbacks rotate
  Y, X, Z), 0x10 "vid" (`fatal_error("Uknown player->vid for face")` prints the player's `unk_10`),
  0x14 render state, 0x18 alpha, 0x1C image resource, 0x20 timer, 0xA0 dialog-driven animation,
  0xA4/0xA8 current / last animation, 0xAC `s32 *` attach matrix index, 0xB0 last distance,
  0xB4/0xB8 health / max, 0xBC/0xCC hit window (Obj_TakeDamage, Obj_RunUpdates), 0xC0 collision
  mode, 0xC4 view angle, 0xD0 visible, 0xD4 alerted, 0xDC cooldown, 0xE0 spell hit, 0xF0..0xF8
  saved rotation, 0xFC world position, 0x120 scan reach, 0x124 animation time, 0x128 radius,
  0x12C height, 0x130 shadow size, 0x138 floor y, 0x13C floor normal, 0x148 view-space position,
  0x160 previous position, 0x178 ska state, 0x17C display list, 0x188 node matrices, 0x190 sound
  emitter (`Object *`, every use), 0x194 animation speed.
- 0x16C holds draw callbacks (ModelActor_Draw, `*_Draw`, Draw3DSprite; Obj_DrawAll runs them by
  priority = draw order, then the drop shadows); 0x170 holds the behaviour updates
  (Spawner_Update, PushBlock_Update, Warp_Update, ...) run first by Obj_RunUpdates.
- 0x2C..0x9C are per-type words (MOJO p0..p10 at 0x2C..0x54); some hold `Object *` for some
  types (0x2C camera target, 0x58 health-bar target, 0x5C ares weapon / level links, 0x64 arrow
  target, 0x80 camera eye, 0x84 Iolaus trail, 0x88 owner/child), so they stay `s32` (per-type
  unions would be needed to type them).
- 0x180 and 0x18C: no access in any game code (pads).
- Type changes made: `unk_190` → `Object *`, `unk_AC` → `s32 *`, `unk_17C` → `Gfx *`; casts
  removed in the users. `gWallObject` (tu_0A450.h) → `Object *`.
- `.bss`: `sObjPool` is the whole 300-slot pool (size 0x1DE20; `sObjPool+0x1DC88` = slot 299, kept as a
  label because `.data` points at it). `sObjAltFirst` / `sObjAltEnd` are never written (NULL).
- Globals: `gPlayer` is the player object (the "player->vid" string), `gShadowCount` the
  `gShadowObjects` count ("Too many shadows. Max %d"), `gShadowObjects` is `Object *[50]` (0xC8).

## Object vars views

Obj_FindTypeRange reads the hold state as `(u16)vars.actor.hold.w` (the low half, `h[1]`).
