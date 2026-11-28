# Non-matching functions: tiers, behaviour differences, fix recipes

Every function whose C is compiled only with `NON_MATCHING` (the ROM build uses its asm) is listed
in `research/nonmatching/tiers.csv` with a review tier, an equivalence verdict, cause tags and
whether a fix is known. The per-function evidence (ROM addresses, what differs, what was tried)
is in `research/nonmatching/reviews/<group>.json`. Matching patterns that were already known are in
`docs/compiler.md`; this file adds what the review found.

## Measuring

```
tools/nm_inventory.py [-v us] [--json out.json] [src/game/actors/npc.c ...]
tools/compare_func.py -D NON_MATCHING src/game/actors/npc.c Cat_Create
```

`nm_inventory.py` compiles each TU with `-DNON_MATCHING` in every version and prints, per function,
its tier, a mechanical class, the instruction counts and the aligned edit distance. It then lists
functions that have no tier row, rows for functions no longer under `NON_MATCHING`, and functions
whose `.text` now matches. Mechanical classes:

| class | meaning |
|---|---|
| `match` | `.text` identical |
| `regalloc` | same instructions and immediates; only register names differ |
| `imm-diff` | same shape; an unrelocated immediate or branch offset differs |
| `reorder` | same instruction multiset, other order |
| `reorder+regalloc` | same multiset once registers are ignored |
| `other-samesize` | same size, other instructions |
| `size` | instruction count differs |

`compare_func.py` masks relocated fields, so a wrong global, a wrong field offset on a global, or a
wrong call target compares equal. `--json` adds the leads that catch these:

- `symrefs_ours_only` / `symrefs_rom_only`: `%lo` data refs (as absolute addresses, so
  `gDialogVars+152` and `D_80150788` are the same) and `jal` targets present on one side only.
- `consts_ours_only` / `consts_rom_only`: unrelocated immediates and non-stack field offsets present
  on one side only.

A count difference is often benign: cross-jumping merges or splits calls, and reloads change
counts. A value on one side only is a strong lead.

Statement-level probes for big functions are in `research/nonmatching/probes/`:

- `sem.py ROM.s ours.o FUNC` compares the stores, call arguments and branch conditions of each
  straight-line segment, with addresses and rodata values resolved.
- `m2c_ours.py` runs m2c on our object (from `compare_func.py --keep`).
- `ndiff.py` diffs two m2c outputs with temporaries and labels normalized.

## Tiers

| tier | meaning |
|---|---|
| `T0` | `.text` already matches; something else (shared rodata) keeps it under `NON_MATCHING` |
| `A` | equivalent; only register assignment and/or instruction order differ |
| `B` | equivalent; a few local codegen spots: an extra move, a reload, instruction selection, an inverted branch, delay-slot fill |
| `C` | equivalent or likely equivalent; the difference is widespread or structural: block layout, loop shape, cross-jumping, switch lowering |
| `D` | suspect; a possible behaviour difference that the review could not settle |
| `E` | behaviour differs from the ROM (confirmed) |

`equivalence` is `equivalent`, `likely-equivalent` (huge cascades, not every row checked),
`suspect` or `different`. `fix` is `match` (a C change gives a full `.text` match, tested on a
copy), `partial`, or `tool` (fixed in the toolchain emulation).

### Snapshot (2026-11-28, 118 functions)

| tier | count |
|---|---|
| T0 | 1 |
| A | 32 |
| B | 41 |
| C | 44 |
| D | 0 |
| E | 0 |

The review covered 167 functions. 49 of them now match with the fixes below, and the 8
behaviour differences are fixed in the C; those six functions that still don't match are tier C.

The most common tags are:

| tag | functions |
|---|---|
| `cascade` | 40 |
| `reg-s-perm` | 38 |
| `frame` | 30 |
| `cross-jump` | 24 |
| `block-order` | 22 |
| `reg-temp` | 22 |
| `sched-store-order` | 19 |
| `reg-extra-sreg` | 18 |
| `sched-other` | 17 |
| `reg-float` | 17 |

Many existing `NON_MATCHING` comments were incomplete or wrong (`comment_accurate: false` in the
reviews); refresh them when the function is next touched.

## Behaviour differences found

These were bugs in our C, not codegen differences, real in every version. All are fixed.

| function | our C had | ROM |
|---|---|---|
| `ModelActor_Draw` (model.c) | translucent render mode `G_RM_ZB_XLU_SURF` (0x504A50) | `G_RM_ZB_CLD_SURF` (0x504B50) |
| `Cyclops_Collide` (cyclops.c) | `fabsf` implicitly declared: passes a double, reads an int from `$v0` | float in, `$f0` out (`vecmath.h` was not included) |
| `Cat_Update` (npc.c) | `gCatTarget`, `gCatHome` declared `f32[3]` | `s32[3]`: the data is ints, stores use `trunc.w.s`, loads `cvt.s.w` |
| `Harpy_Contact`, `Witch_Contact` | `Obj_PushOut` cast to a 3-argument call, `$a3` left over from `Obj_Distance` | passes `dist` in `$a3` (the callee divides by it) |
| `Hercules_ScanContacts`, `Serena_ScanContacts` | `readable.dialog > 0` on a `u32` field: `beqz` | signed `blez` (the field is now `s32`) |
| `Serena_TakeHit` | returns an unset `$v1` when `health <= 0` | no return on that path: `$v0 = obj->health` |

Checks that find this kind of bug:

- symref and constant diffs (`nm_inventory.py --json`): this is how the render mode and the
  `Cat_Update` call difference surfaced.
- `cc1n64 -Wimplicit -Wreturn-type` over every TU, with and without `NON_MATCHING`. It now flags
  only `Obj_MoveAndLand`, which has no prototype in hercules.c/serena.c (both functions match).
- a comparison `> 0` / `< 0` on an unsigned field compiles to `!= 0` / never-true without a warning.
- casting a function pointer to drop arguments.
- a global whose type disagrees with its data: look at the ROM's `cvt`/`trunc` around its loads
  and stores.

## Fixes applied

| function(s) | change |
|---|---|
| 17 npc.c `*_Create` (Salmoneus, Chiron, Aphrodite, Scribe, Cat, LittleGirl, Mayor, Hephaestus, Baker, Zeus, Farmer, Tailor, Bird, Frog, Critter, `func_800597B4`, `func_8005A608`) | after the `gModelSlotObj`/`gDialogCamTargets` stores: `priority`, `alpha`, `worldPos[0..2]`, `floorY = y`, then the rest; a home position that copies x/y/z is chained: `obj->worldPos[0] = obj->vars.chiron.homeX = x;` |
| `Npc_PushOut` | `if (ABS((s32)(other->worldPos[i] - npc->worldPos[i])) > rangeN) return;` per axis, no local `d` |
| `Satyr_Charge`, `Satyr_ChargeBlocked` | `obj->rotY = angle = atan2s(...);` |
| `Satyr_Shoot`, `Satyr_ShootClose` | `(done = ModelActor_AnimOnce(obj)) == 1` in the else-if |
| `DazeFx_Spawn` | the type test as a `switch` (`case 0x15: case 0x16:`, `case 0x1E:`, `default:`) |
| `Splash_Create` | the `bottomOrigin = 1` store directly after the `color[2]` store |
| `Credits_Draw` | `i = 168; y = i - count * 5;` |
| `Hud_DrawAimGauge` | no `left`/`right` locals: `x + 2` / `x + 9` written in both calls |
| `Player_Slide` | `worldPos[0]` updated before `worldPos[1]`; `if (landed \|\| gFloorObject != NULL) {...} else {zero normals}` |
| `Hercules_TakeHit`, `Serena_TakeHit` | `if (knockedDown != 0) return 1;` first; `ret = 1` after the flag stores; Serena returns inside the `health > 0` block and has no final return |
| `Serena_ScanContacts` | signed readable test, `IN_RANGE` for both type ranges, Iolaus' declaration order with a `first` variable, `bonus = 100` before the `Obj_Distance` call |
| `Pak_EncodeName` | `do { c = *src++; if (c == 0) break; ... } while (c != 0);`, the output code stored through `p` |
| `Warrior_Create`, `Braxis_Create`, `Satyr_Create`, `Wolf_Create`, `Thief_Create` | the Create store order (below); `floorY` placed to give each converted value the ROM's `$f` register |
| `Harpy_Create`, `Witch_Create` | the Create store order, `shadowSize` before `priority`, and the slot store written `gModelSlotObj[0x22]` / `[0x21]` |
| `Hercules_Create`, `Serena_Create`, `Iolaus_Create` | `priority = 1; anim = -1;` right after the `gDialogCamTargets[]` store; Iolaus writes each trail into its field and reads it back (`obj->vars.iolaus.trailX = TrailEffect_Create(...); obj->vars.iolaus.trailX->priority = 8;`), no temporary |
| `Iolaus_Init` | the same trail form, no temporary |
| `Hercules_CreateNpc`, `Serena_CreateNpc`, `Serena_InitNpc` | `floorY = y` right after `worldPos[2] = z` |
| `Iolaus_CreateNpc`, `Iolaus_InitNpc` | `worldPos[0..2]` and `floorY` right after `renderState` |
| `EarthSpell_Create` | both loops store `kind, priority, alpha, update, floorY` in that order |
| `Obj_Distance` | none needed: `modern-asn64.py` now puts a `nop` between a mul and a `mul.s` hoisted out of the next branch's delay slot, as asn64 does |

`FrontEnd_LanguageMenuUpdate` (T0) matches `.text`, but its `{255,255,255,255}` initializer is
rodata pooled with `FrontEnd_MenuUpdate` (still asm), so both must be C before either drops
`NON_MATCHING`. `Iolaus_ScanContacts` has the same `bonus = 100` scheduling leftover as
`Serena_ScanContacts` had.

## Recipes

These are new patterns, each with the functions it was seen in. Try them before the generic
permuting of statements.

**Store order in `*_Create` functions.** When the diff is `mtc1`/`cvt.s.w` placed around the first
field stores, the source order of the stores is wrong. This recipe matched 34 Create/Init
functions (npc, enemies, players). The `-dS`/`-dR` dumps show why:

- the first scheduling pass keeps field stores in source order and only hoists FP constants and
  loads, so register allocation sees source-order lifetimes;
- the second pass then moves stores mostly through register reuse: `$v0` for each int constant,
  `$f0`/`$f2` for the conversions;
- a float store stays at its source position, delayed only by its conversion's latency.

So:

1. Write the int stores in the ROM's order, usually `priority`, `alpha` (players: `priority`,
   `anim = -1` right after the global slot stores).
2. Put the position stores (`worldPos[0..2]`) right after the first constant store. A field that
   copies the position is chained: `obj->worldPos[0] = obj->vars.chiron.homeX = x;`.
3. Move `floorY` (or whichever store uses a converted value last) until each value gets the ROM's
   `$f` register. `floorY = y` right after `worldPos[2]` gives `(f32)y` the lower register ahead of
   a 16.0f constant (the `$f2`/`$f4` swap in the player `*_CreateNpc`). Satyr, Wolf, Thief and Harpy
   needed a small search here.
4. A temporary holding a call result changes the order of the next call's arguments against a
   float load. Store the result into its field and read it back from there (`Iolaus_Create`).

**`$s` register swaps.** Give the variable that should get the lower-numbered register one more
reference: a chained assignment (`obj->rotY = angle = f()`) or an assignment inside a condition
(`(done = f()) == 1`). This fixed four satyr functions and `Obj_FindNearestInCone`'s order.
Reordering declarations did not change `$s` assignment (`Chiron_Wander`: 96 orderings tried), but
declaration order does decide spill-slot order (`ParticleGen_UpdateShots`).

**Early constant returns.** The ROM returns a constant straight from an early test, and a
fall-through without a `return` hands back whatever is in `$v0` (TakeHit family). Mirror the
early `return`, and leave a path without a return where the ROM has none.

**A variable where our C has a literal or folded value.** The ROM keeps a value in a register
that our C lets the compiler fold. Signs of this are an extra `addu` copy, an add against a
register holding zero, or a constant in an `$s` register that later serves as a loop counter.
Examples:

- `Credits_Draw`: `i = 168; y = i - count * 5`.
- `Weather_Draw`: `f32 baseY = 0.0f`, as `Ambient_Draw` already has (657 → 590 rows; the float
  instructions then match).
- `DrawGourBall`: `k = n` after a loop.
- `Obj_DrawDisc`: `vtx = v` just before the stores.

**Chained stores to avoid an aliasing reload.** `a = b = x` loads `x` once, where two statements
reload it after the first store. Used in `Player_Switch` and `Player_Slide`.

**Inverted if/else.** When the ROM puts the else block last and keeps a value live into the then
block, invert the condition (`Player_Slide`).

**Cross-jumping, both ways.**

- The ROM keeps blocks apart that our C shares through `goto` or identical case bodies:
  `ModelActor_Draw` (a second inlined player block), `Cyclops_Collide`, `Warrior_Collide`,
  `Mojo_LoadLevel` (about 50 per-case `gMojoObjectSlot` stores), `MnemWater_Update`.
  Write the bodies out per case, and set per-case values at the end of each case so the tails
  differ.
- The ROM merges tails that ours keeps apart: `Thief_Contact`, `Minotaur_Collide`,
  `Warrior_ChooseAttack`.
  Write the identical tail in both branches. For a call whose argument differs by branch, write
  the call once per branch (`docs/compiler.md`); `Sky_Draw` went from 46 to 11 rows.

**Switch lowering.**

- An empty `case 999: break;` for a sentinel value turns a 101-entry jump table into the ROM's
  compare tree (`FrontEnd_MenuUpdate`, 86 → 41 rows).
- An explicit `case 7:` next to `default:` reshapes trees (`Camera_SetMode`).
- `== 7, < 8, == N` trees come from a `switch`, and an if-chain can be one (`DazeFx_Spawn`).
- The ROM keeps even an empty `switch` as a jump table (`MnemWater_Update`).

**Loops.**

- `do { c = *src++; if (!c) break; ... } while (c);` gives the ROM's redundant bottom test
  (`Pak_EncodeName`).
- `goto test; loop: ... test: if (...) goto loop;` gives a test-at-bottom loop
  (`Geom_BuildModelTris`).

**Macros that evaluate a call twice.** `ABS(WrapAngleS16(...))` emits the call three times; the
ROM calls it once. Put the result in a temp first (`Serena_Update`).

**A frame bigger than ours.** A local that copies an argument (`s32 doPush = pushOther;`) gives
the ROM's stack copy (`Wolf_Contact`, 333 → 275 rows), and `s32 unused[4]` gives the
`Cat_Update` frame.

**Signedness of bit-packing code.** Where the ROM uses `sra` and keeps `& 0xFF` / `& 0xFE00` masks,
the source used `int` temporaries; `u32`/`u8` lets gcc use `srl` and drop the masks
(`Model_Convert`, `Model_ConvertMode2`).

## Open problems

These are recurring differences without a recipe yet. They are the most valuable targets,
because one solution would apply to several functions.

- **Float register reuse.** The ROM reuses a dead literal's `$f` register (`AmbientParticle_Fall`,
  `Fire_Create`, `ParticleGen_UpdateShots`).
- **A constant reloaded at each use.** The ROM loads 1 again at each use across an `if`, where ours
  keeps one register (`SpellGlow_Create`); `Dummy_Init` keeps 100 in `$v1` where ours reuses `$v0`.
- **Unmerged tails in `Iolaus_ScanContacts`.** gcc's jump pass cross-jumps both branches into the
  readable branch's `Obj_InView` call through a new label, and never compares jumps to that new
  label with each other. A `goto test;` variant that shares the range check gets to 10 rows.
- **Saved-register limits in the Contact/Collide family.** The ROM keeps the 200/500 size limits
  in `$s` registers and some flags in stack slots, where ours uses constants and `.rodata`
  (Satyr, Wolf, Thief, Harpy, Witch).
- **Delay-slot choice after `Obj_TakeAttackSlot`.** `Wolf_Fight` and `Thief_Approach` fill it
  with the `anim` store; the ROM uses the next branch's slot.
- **Strength reduction.** Ours makes pointer induction variables where the ROM indexes with
  `i*4` / `i*0x20` (`NoteMenu_Draw`, `Save_WriteSlot`, `Sector_Load`).
- **A `mult` by a constant held in a register** (`Dialog_Update`: `145 + (i+1)*10`). The
  multiplier was probably a variable.
- **Two vertex pointers per quad** (`vtx`, `vtx + 0xA`) in `Weather_Draw` and `Ambient_Draw`.
- **An unfoldable select:** the ROM passes the field at 0x54 through `x ? x : 0` (`Serena_Actions`,
  `Serena_Update`).
- **`ska_decode_key`:** the ROM's bit reader switches on the leftover bit count (1..7), with a
  constant mask per case, inlined 9 times. It probably needs the original macro.
- **The `Model_Convert` slot range test and frame size.**
- **`Draw3DSprite`:** the ROM calls the 3-parameter `LoadSpriteTex32` with a 4th argument
  (`a3 = 0`), so the original call had an extra argument.
