# Non-matching functions: tiers, behaviour differences, fix recipes

Every function whose C is compiled only with `NON_MATCHING` (the ROM build uses its asm) is listed
in `research/nonmatching/tiers.csv` with a review tier, an equivalence verdict, cause tags and
whether a fix is known. The per-function evidence (ROM addresses, what differs, what was tried)
is in `research/nonmatching/reviews/<group>.json`. Matching patterns that were already known are in
`docs/compiler.md`; this file adds what the review found.

## Measuring

`compare_func.py` masks relocated fields (`%hi`/`%lo`, `jal` targets), so it reports MATCH when
loads or stores go to the wrong globals (two global stores swapped).
Check the symbol sequence against the asm file, or rely on the full build, before calling a
function matched.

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

### Permuter

```
tools/permuter_setup.py src/game/math/mathutil.c iatan us      # -> build/permuter/iatan-us/
timeout 600 python3 $PERMUTER_DIR/permuter.py build/permuter/iatan-us -j4 --best-only --stop-on-zero
```

`permuter_setup.py` preprocesses the TU with `-DNON_MATCHING -DPERMUTER` (which empties
`INCLUDE_ASM`), prunes it to the function and what it uses (`base.c`), assembles the ROM's
`asm/<ver>/nonmatchings/<tu>/<func>.s` as `target.o`, and writes a `compile.sh` running the build's
SN cc1n64 + modern-asn64 path. The score includes relocation symbols, so unlike `compare_func.py`
it sees wrong globals and the order of stores to different globals. Results go to
`output-<score>-<n>/` (`diff.txt` against `base.c`). Port a score-0 candidate back only if it does
what the original C does and reads like written code: no `volatile`, value-changing casts, dummy
statements or `if (1)`.

Both the permuter score and `compare_func.py` mask the target of a `j` inside the function, so a
score-0 candidate can jump to the wrong label (seen in `Save_ReadFile`); `make` catches it, or
`objdump -dr` both objects and compare. `cc1n64 -dl -dg` (in `compile.sh`, on `base.c`) writes
`.lreg`/`.greg` dumps with each pseudo's references, live length and allocation order: they tell
an `$s` swap from a local-vs-global allocation split (`PointInCone`: the `angle` copy lives in one
block and is allocated first) from a near-tie in priority (`Solid_Contact`: 0.4231 vs 0.4225).

`permuter.py --stack-diffs` also scores `$sp` offsets, so the permuter can search a frame-size
difference (`Mojo_LoadLevel`).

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

### Snapshot (2026-12-07, 0 functions)

| tier | count |
|---|---|
| T0 | 0 |
| A | 0 |
| B | 0 |
| C | 0 |
| D | 0 |
| E | 0 |

The review covered 167 functions; all of them now match.

Many existing `NON_MATCHING` comments were incomplete or wrong (`comment_accurate: false` in the
reviews); refresh them when the function is next touched.

## Behaviour differences found

These were bugs in our C, not codegen differences, real in every version. All are fixed.

| function | our C had | ROM |
|---|---|---|
| `ModelActor_Draw` (model.c) | `gHercSheathMtxLocal` exported from node 1 | node 0 (`nodes[count * dli + 0]`) |
| `ModelActor_Draw` (model.c) | translucent render mode `G_RM_ZB_XLU_SURF` (0x504A50) | `G_RM_ZB_CLD_SURF` (0x504B50) |
| `Cyclops_Collide` (cyclops.c) | `fabsf` implicitly declared: passes a double, reads an int from `$v0` | float in, `$f0` out (`vecmath.h` was not included) |
| `Cat_Update` (npc.c) | `gCatTarget`, `sCatHome` declared `f32[3]` | `s32[3]`: the data is ints, stores use `trunc.w.s`, loads `cvt.s.w` |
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
| `Warrior_Collide` | `goto hit` from the defeated path; knock-back `angle = 0x4000 - ABS(angle); downTimer = ABS(angle) >> 11;` (no temporary); the parameter renamed `pushArg` and copied into a local `pushOther` declared last; locals declared `push, result, canHurt, inHitFrames, shielded, isAres` |
| `Warrior_ChooseAttack` | one if/else-if chain with a single `return circling;` (no early returns); case 3 as `if (!IN_RANGE(...)) SPECIAL1 else SWING2` like case 2; `if (!(guRandom() & 1)) LUNGE1 else LUNGE3`; `attack = guRandom() % 5; switch (attack)` |
| `Warrior_Fight` | `move = 1` set inside each arm of case 0; each lunge arm sets `animSpeed`; `timer` declared before `move`; block-local `{ s32 fwd = speed * K; ... }` in 9 places; one `AngleApproach` call per arm after `heading = obj->rotY & 0xFFFF;` |
| `ParticleGen_UpdateShots` | `rnd = RandRange(...); size = rnd + 3.0f;` in both case-7 arms, `rnd` a function-scope float |
| `ParticleGen_UpdateRise` | the `pos[1]` update written first, then `pos[0]`, `pos[2]` |
| `Weather_Draw`, `Ambient_Draw` | the per-vertex fill (below); `s16` coordinate locals with corner-major quad stores; image `texels`/`depth` read into locals before `gDPPipeSync`; `width << 6` written in the loop; `baseY = 0.0f`; a separate counter `j` for the corner loop; the setup order `vtx` before `p` (Ambient) |
| `Cyclops_Wander` | `do { x = obj->worldPos[0]; hx = homeX; } while (0); dx = x - hx;` |
| `Cyclops_Collide` | the stack argument copied into a local `pushOther` declared last; the range returns split; the knock-back chain written in both arms of `other != NULL`, ending `d >>= 13; downTimer = d;` |
| `DrawScrollingPanorama` | `step = 1 << 10;` passed as both texrect steps |
| `Dissolve_Update` | `step = 1 << 10;` just before the row loop; a block-local `color` in each TLUT loop; texrect y written `(row * height) << 2`, no `y0`/`y1` |
| `Obj_DrawModelScroll` | one mask variable per axis (`maskS`, `maskT`) instead of a shared `mask` |
| `Draw3DSprite` | the colour bytes extracted with the shift and `&= 0xFF` as separate statements; `sMax`/`tMax` = 0x7C0 as two variables set before the depth test; an unused `f32 d[3]` for the ROM's frame; one `LoadSpriteTex32` call per depth arm, through a 4-argument function-pointer cast (the ROM passes `$a3 = 0`) |
| `MnemWater_Update` | one call per condition pair; the second switch with a body per case (see Switches) |
| `FrontEnd_MenuUpdate` | `case 999: break;` (compare tree); each arm of the volume test stores both globals; the stick and `L_JPAD` tests as one `\|\|`; one `state =` per case, after its if/else |
| `Camera_SetMode` | the mode 9 and 13 tests as `switch (mode)` with `case 2: case 7: default:`; the mode 9 stores as one chain written innermost-first (`wantedDist = gCameraDist3 = ... = gCameraDist0 = ...`) |
| `sprintf` | `fmt` declared `char *`, not `const char *`; `if (*fmt == '%') { fmt++; switch (*fmt) ... } else *p++ = *fmt++;`; each `%Nd` case `width = N; fmt++; goto print_d;`; `(u32)strlen(p) <= width` |
| `Dialog_LayoutText` | `char *tmp = gDialogTextTmp;` declared after `tok`, `tok = token;` just before the loop |
| `Audio_ThreadMain` | case 3 with a `MusStartSong`/`MusHandleSetTempo` call in each arm (keeps `&sSongBuffer` in the case); cases 17 and 18 with their own volume/pan and stop code (no shared `set_volume`/`stop` labels); an unused `s32 unused[2]` in a block on `AUDIO_CMD_EMITTER_PLAY` for the frame |
| `Sector_Load` | `if (i == 0) ... else if (i == 1)` instead of a two-case `switch`; `if (!found) fatal_error(...); else found = FALSE;` |
| `Thief_Contact` | the knock-back `angle = 0x4000 - ABS(angle); downTimer = ABS(angle) >> 11;` with no temporary |
| `atanf` | one if/else-if chain ending in a single `return r;`, each branch computing the series into `r` and applying its identity in place (`r = sPi / 2.0f - r;`) |
| `Hercules_ScanContacts` | `range[0..2]` stored before `reach` in each attack case; the readable branch as two arms (`if (anyAngle) {...} else if (Obj_InView(...)) {...}`); a `bonus` variable (0, or 100 in the chest arm) added in both tests; the Warrior icon case after the Minotaur/Thief/Satyr case with its `damageTaken == -5` test repeated |
| `Serena_Update` | the `WrapAngleS16` result in a temp; the pitch int→float→int through a float local; `Arrow_CreatePlayer` as two calls; the `actionState` tests as switches (`case 7: ... case 0: default:`); `ABS(stickY)` first; three `AngleApproach` calls; `stickSpeed * 16 + stickSpeed * 3`; `vel[0] = vel[2] = 0.0f`; `s32 unused[4]` for the frame; one float `x` reused for the stick speed and the boss dx; plus the `modern-asn64.py` hazard count fix (`docs/compiler.md`) |
| `Geom_BuildModelTris` | the `goto` loop behind an early-return guard (see Loops); `u8 op`, `u16 packed` |
| `Obj_BumpActors` | `fabsf(a - b) > box` comparisons; `first = Obj_First(0)` as its own variable; the box-size switch wrapped in `do { } while (0)` with `goto next` for the default case; `radius = dist; radius += 200;`; no return value on odd frames (the ROM returns what `$v0` holds) |
| `NoteMenu_Draw` | the note states read as `gPakNoteErrRecs[i].err`, an atlas alias of `gPakNoteErr` typed as 4-byte records (cont.c's `Pak_Scan` needs the `s32` elements); the empty-name case as `if (name[0] == '\0') Text_Puts("********"); else Text_Puts(name);`; `y = i * 10 + 40` |
| `Satyr_Collide` | each `if (damage == 0 \|\| fabsf(d) > range[i]) return result;` split into two returns; the limits' if/else tests `obj->update == Actor_SpellHitUpdate \|\| obj->spellHit != 0` (see "Reading the priorities off the dumps") |
| `Minotaur_Collide` | `pushOther` is a local copy of the parameter, declared after `shielded`; the rush case clears it in both arms of its `gPlayerInvulnTimer` test and ends with its own limits and `break` (see "A stack argument loaded at its first use") |
| `DrawGourBall`, `Obj_DrawDisc` | the loop angle is a new value each pass, `a = (prev + step) & 0xFFFF;`, copied back with `prev = a;` after the two calls; `prev = 0;` before `step` is computed; `Obj_DrawDisc` adds the buffer offset in place (`v = vtxBuf; v += ...;`) (see "A saved register taken through a copy") |
| `Pickup_Bounce` | the result is a local copied from `bounce` after `Obj_MoveAndLand` (`ret = bounce;`, then `ret = ret * 0.75;`, `return ret;`); no `dx`/`dz` locals: `worldPos[0]` is updated right after `vel[1]`, before the `gFloorY` store, and `worldPos[2]` last (found by the permuter) |
| `Ares_Split` | each copy's fields in the order `rotY`, `update`, `health`, `maxHealth`, `weight`, `phase`, the three copied stats, `range`, `dropItem`, `split`, then `sAresCopyN = copy;` (see "A load above a store through another pointer") |
| `Level_SetupEnvironment` | the `default:` case stores `gSceneLights[0]` before `[2]`/`[8]`; the default lights grouped `[0..2]`, `[6..8]`, `[12..14]`, then `[3..5]`, `[9..11]`; per-area store orders found by brute force (see "Array stores through cse's path into another block") |
| `mainproc` (PAL) | `tvType = OS_TV_PAL;`, an `if (tvType != OS_TV_PAL)` black-screen loop before the mode edits, and the edits plus `scCreate` in `if (tvType == OS_TV_PAL) { ... } else { black-screen loop }` (see "Loop-end notes that split cse's blocks") |
| `Camera_UpdateFollow` | both turn rates converted through one float local, `rate = turnRate; tYaw = rate / 32768.0f; rate = gCameraModes[...].turnRate; tPitch = rate / 32768.0f;` (see "One float local for two conversions") |
| `Harpy_Create`, `Witch_Create` | the Create store order, `shadowSize` before `priority`, and the slot store written `gModelSlotObj[0x22]` / `[0x21]` |
| `Hercules_Create`, `Serena_Create`, `Iolaus_Create` | `priority = 1; anim = -1;` right after the `gDialogCamTargets[]` store; Iolaus writes each trail into its field and reads it back (`obj->vars.iolaus.trailX = TrailEffect_Create(...); obj->vars.iolaus.trailX->priority = 8;`), no temporary |
| `Iolaus_Init` | the same trail form, no temporary |
| `Hercules_CreateNpc`, `Serena_CreateNpc`, `Serena_InitNpc` | `floorY = y` right after `worldPos[2] = z` |
| `Iolaus_CreateNpc`, `Iolaus_InitNpc` | `worldPos[0..2]` and `floorY` right after `renderState` |
| `EarthSpell_Create` | both loops store `kind, priority, alpha, update, floorY` in that order |
| `iatan`, `Hercules_Footsteps`, `Cyclops_Footsteps`, `AstrFire_Update` | one block wrapped in `do { ... } while (0);` (permuter, `nm_wrapscan.py`): the search after the sign flip; `step2 = 30.0f; bank = 2;` in `case 0x176`; the second-step `if` body; `riseTimer--` |
| `Warrior_Wander` | `do { anim = obj->anim; walkTimer--; } while (0);`, the heading fields read before the timers, `MulSin/MulCos(speed * 120.0f, ...)` passed directly in the sector branch |
| `Satyr_KnockedDown` | `s16 speed = 0;` (permuter; the values are 0..1700) |
| `Bird_Update` | the `% 4` result through a temporary: `pick = (...) % 4; next = pick; switch (next)` |
| `Serena_WalkPath`, `Iolaus_WalkPath`, `Hercules_WalkPath` | the path point read into `px`/`pz` before `dx = worldPos[0] - px`; `gSectorCamera = NULL;` before `obj->update = ...` (the object's store order is the ROM's) |
| `Iolaus_Attack` | no final `return TRUE;`: `$v0` keeps the 1 of the `groundState == 1` test, as `Hercules_Attack` |
| `Cyclops_Fight` | the else branch computes `dx`/`dz` into the run branch's locals before `atan2s(dx, dz)` |
| `ModelActor_AnimSetFraction`, `ModelActor_AnimSetRange` | `frame = last; frame *= t;` (the ROM's second `cvt.s.w`); the clamp as `value = (value < lo) ? lo : (value > hi) ? hi : value;` |
| `Weather_Create` | each branch sets its own `b` and `scale[0..2]` (the compiler merges the tails as the ROM); `kind` right after `fadeStep` |
| `ParticleGen_Draw` | `vtx = vtxBuf; vtx += count * (gFrameCount & 1) * 4;`; the no-rotation corners stored x then y per corner |
| `ParticleGen_Update` | separate `particles`/`vtx` variables instead of reusing `buf`; early `state = 2; break;` exits |
| `Obj_FindNearestInCone` | tail `if (orBehind) { return best != NULL ? best : bestBehind; } return best;` |
| `Solid_Contact` | `if (damage) { if (dist <= maxDist) push = FALSE; else return result; } else return result;` |
| `Mnem_Update` | rock setup stores in the order floorY, radius, height, collision, weight, kind |
| `Pak_ReadFile` | `ret = osPfsFindFile(...); if (ret == PFS_ERR_INVALID)` instead of the call in the test |
| `Mempak_SaveCheckpoint` | `if (gPakDamaged) return 8;` first; then `if (sPakChanged \|\| sPakNoSaveFile \|\| gPakDamaged) return 8; return 17;` |
| `Pak_DecodeName` | `i = 0` before the memset, `for (p = src, dst = gPakNameBuf; i < len; i++) { c = *p++; ...`, a `char ch` temporary |
| `Inventory_FillPage` | the clear loop counts up |
| `Game_InitGlobals` | `gFrameCount`, `gSystemStringsLoaded`, the fog globals and `gFogEnabled = 1` first (stores to different globals: only the permuter and `make` see this) |
| `Save_ReadFile` | success path `goto end;` to the `return ok;`; `"HERCULES"` as a string literal, also used by `Save_WriteSlot` (cc1n64 emits one copy, at its first use; a `static const` array would be emitted after `Save_WriteSlot`'s jump table) |
| `RotMat_LoadObjF` | `sx = obj->scale[0]; sx /= 256.0;` per axis |
| `PointInCone` | a fresh `diff` for the `WrapAngleS16` result and `return ABS(diff) <= (range >> 1);` (the `Obj_CanHit` shape) |
| `Obj_InView` | early `return 0` for the health guard instead of wrapping the body; `target->viewAngle = ABS(angle); if (target->viewAngle > fov >> 1) return 0;` |
| `Warrior_SpellHit` | `diff = 0x4000 - ABS(angle); downTimer = ABS(diff) >> 11;`; the anim argument written `animBase + 0xD7 + guRandom() % 2` |
| `Chiron_Wander` | `do { walkTimer--; } while (0);` and `do { turnTimer = 0; } while (0);` (the first lifts walkTimer over heading, the second keeps turnTimer above walkTimer) |
| `Collision_SegmentBlocked` | the `switch (pass)` inside two nested `do { } while (0)` (each adds a loop depth to `pass`'s references: 19 → 23 weighted refs against `&hit`'s 20) |
| `MovingTrap_Update` | `moved += ABS((s32)(prev - *pos));` in both movement states, no `moved` local |
| `Obj_Create` | stores `update`, `draw`, `destroy`, `draw` after `worldPos`: the `destroy` store between the two `draw` stores keeps cse from dropping the second (the ROM stores `draw` twice) |
| `Area_MakeDialogNames` | `n` assigned in both arms of an if/else instead of a default overridden by the if |
| `FrontEnd_Init` | the logo position as an if/else on `gFrontEndSkipIntro` with all three stores in each arm (cross-jumping merges the tails) instead of a ternary |
| `OlympusBlockWarp_Update` | `open = TRUE; if (b1 != 2) open = FALSE; ...` for the three blocks (jump.c makes the ROM's branch-free `& -(...)`), then `if (!open) {...} else {...}` |
| `Heap_Coalesce` | `size = run[0] & ~1; size += (word & ~1) + 8; run[0] = size \| 1; block = run; word = size;` |
| `Pak_WriteFile` | the second `osPfsFindFile` result through `ret`; `offset = slot * size` as a new local instead of `slot *= size` |
| `Player_FindAimTarget` | `gAimTarget.obj = NULL; aim = &gAimTarget;`; nested ifs for `dist < bestDist` / `depth <= bestDepth`; `aim->dist` stored right after `aim->obj`; `return gAimTarget.obj;` |
| `DrawScreenGourQuad` | early `if (base == -1) { DebugPrintf(...); return FALSE; }`, then the body and `return TRUE;`, no `ret` |
| `ParticleGen_UpdateDust` | `pos[1]` stored after `pos[2]` when spawning; `scaleY += 0.4f` after `scaleX`; `do { if (--liveCount == 0 && dustCount == count) return 2; } while (0);` |
| `Sky_Draw` | `RotMat_LoadObj` in each branch (no `rot` local); `if (!(<first 8 tests>)) restored = 0; else restored = sTintB >= 255;`; `flash` as a ternary |
| `Warrior_TryBlock` | per branch `if (guRandom() % 3 == 0) blocked = TRUE; else blocked = FALSE;` (and `& 3`), no `roll` local |
| `Serena_AimPitch` | the type test as a nested `switch (target->type) { default: head = 230; break; case OBJ_TYPE_MNEM_TARGET: case OBJ_TYPE_MNEM_SPOUT: head = 0; break; }` |
| `IceSpell_Update` | `effect = gSpellEffects[count++] = IceBeam_Create(...)` (no copy of the result); the closing `switch` cases in `LightningSpell_Update`'s order (beam, pgen, glow, block); the glow and pgen lines in one `do { } while (0)` (`count` 26 → 32 weighted refs, above `i`) |
| `Shadow_Draw` | `top = rel.y + 5.7` before the `gSPMatrix` display-list store, not after it (a store through `gDisplayListHead` may alias the stack `rel`, so `rel.y` was reloaded) |
| `AmbientParticle_Fall` | `dir` first holds the integer phase, `amp = p->unk_3C` before the `sinf` call, `sway = amp * sinf(...); sway = sway * gDeltaTicks / 100.0f;` |
| `Witch_Contact`, `Harpy_Contact`, `Wolf_Contact` | range limits assigned on every path into the range tests (see "Constants assigned on every path" below); `s32 pushOther = push;` modified instead of the parameter; `if (damage != 0) { if (dist > maxDist) return result; inRange = FALSE; } else return result;`; the hit tests' if/else in the ROM's block order. Harpy: an always-TRUE `canHit` in the final test, `result |= 2` in `do { } while (0)` |
| `Iolaus_ScanContacts` | the readable branch as `if (anyAngle != 0) { best = dist; sel = o; } else if (Obj_InView(...)) { best = dist; sel = o; }` (see "Jumps to a new label are never cross-jumped" below); a `default: sel = NULL; break;` after the last case (see "An output reload at the end of a block" below) |
| `Obj_FindTypeRange` | both `flag` branches end `if (t < 20) goto ret; if (t <= 32) ...`: the flag branch `goto check; goto ret;`, the else branch `{ check: if (alpha <= 0) continue; ...; if (count >= 2) continue; } ret: return obj;` (see "Returns moved out of a loop" below) |
| `Thief_Approach`, `Wolf_Fight` | `anim` set only where it differs: the run anim first inside `if (Obj_TakeAttackSlot(obj))`, the stand anim in the inner `else` next to `speed = 256` (see "Delay slots, loop notes and reorg" below) |
| `Cat_Update` | the cases that set an anim end with `break` to the common `obj->vars.cat.state = state;` instead of storing the state and returning; case 0's then/else as if/else; `sCatHomeHeading` stored before the `sCatHome[]` stores and both `sCatHomeToTarget[]` after them; case 3's `state = 0;` after its `ModelActor_SetAnim` call (see "Store-and-return copies of the code after a switch" below) |
| `Hercules_Actions` | declared `s32` with bare `return;` (see "Empty delay slots before a return" below); one flag for both `switch`es (carry anim, then grab anim); `step + ANIM_...` passed straight to the anim call and stored again in `gLiftAnim`, no `anim` temp; the throw sfx and the walk/wade anim as two calls in an if/else, not a selected variable; the `gThrownObject` test as `if (A && B) blocked = TRUE; else if (C && D) blocked = TRUE;` (the ROM reloads `kind` and `gThrownObject` for the second test); `actionState = 0; return;` at the end of the moving branch; push-block stores requested, heading, delay; climb `groundState = -1` after `climb.top` |
| `Serena_Actions` | declared `s32` with bare `return;`; `Player_ChooseAttack` and `Arrow_CreatePlayer` as two calls, `if (lockTarget != NULL) f(obj, lockTarget); else f(obj, NULL);` (see "A select that is two calls" below); `gAimTarget.` directly, no `aim` pointer; the no-target sfx as the `else` of `if (target != NULL) {...}`; the harpy/braxis/default damage tests as `switch`es; the effect test as `target->type < 30 ? target->type < 28 : TRUE` with the type-6 call first and its last argument through a local (`arg11 = 0xF;`); health-bar stores target, health, maxHealth, timer; `IN_RANGE` / `!IN_RANGE` for the strafe tests; `actionState = 0; return;` closing the lock-on and the moving branches |
| `Area_SelectPlayerType` | both globals stored in every case (`gPlayerType = gDialogVars.playerType = K;`), no `type` variable and no `else return;` (see "Jumps to a new label are never cross-jumped" below) |
| `CollapsingHut_Update` | `done = ModelActor_AnimOnce(obj);` in the else branch too (see "A variable that outlives its block" below); the piece's stores in the order rotX, rotY, rotZ, alpha |
| `Spawner_Contact` | one function-scope `model`, set after `if (obj->vars.breakable.damageModel != NULL)` in the first branch instead of inside the test (see "A variable that outlives its block" below) |
| `SpellGlow_Create` | the image as two calls, `if (kind == OBJ_TYPE_LIGHTNING_BOLT) gSpellGlowImage = Resource_Load(A); else gSpellGlowImage = Resource_Load(B);`, and the alpha stored in both arms, no `id`/`alpha` locals (see "An if/else that ends cse's block" below) |
| `Arrow_Update` | after a hit, `gAimGaugePitch = 0.0f; gAimPitch = -0x2000;` before the velocity clear, and the field stores in the order `stuck`, `targetRotY`, `rotYAtHit`, `fireFrame` (see "A float zero stored from `$zero`" below) |
| `Satyr_Stranded` | the out-of-range arm faces the player and returns 11 itself; the other arms reach the same closing `obj->rotY = atan2s(...)` (see "Identical arms that jump2 merges" below) |
| `Dummy_Init` | `type`, the three zero stores (`throwHeading`, `hold.w`, `attachMtx = NULL`), `health = maxHealth = 100`, then `collision`, `priority`, `alpha`, `knockdownDamage`, `weight = 100` (as `PushBlock_Init`) |
| `Heap_Shrink` | the parameter stepped back to the header in place, `void *ptr = block; block = (s32 *)block - 2;`, and `ptr` returned (see "A pointer stepped back in place" below) |
| `DrawImageCI8`, `DrawImageCI8Scaled` | the `width` parameter renamed `w` and copied to a local, `s32 width = w;` (see "A stack argument loaded last" below) |
| `Fire_Create` | the scale and hurt-zone stores in each arm of `if (big)` with the constants written in (`fw / 15.0f * 80.0f`, `fh / 12.0f * 150.0f`), and the `cullRange` select as an if/else of stores (see "Identical arms that jump2 merges" below) |
| `ska_decode_key` | the `SKA_READ` macro's `left`/`shift` as function-scope locals of the caller instead of block locals of each expansion (see "Temporaries of a repeated macro at function scope") |
| `Player_ChooseAttack` | the type test negated with its arms swapped, `if (!(IN_RANGE(type, 31, 36) \|\| type == OBJ_TYPE_DUMMY)) inReach = TRUE; else inReach = Obj_InView(...);` (see "A test written the other way round for a plain branch") |
| `Player_Switch` | `sSwitchOldType = player->vid;` read after the other `sSwitch*` stores and before the `gTriggers` store, no `oldType` local (see "A global store between two reads keeps the reload") |
| `ModelActor_Draw`, `ModelActor_DrawAttached` | each node export `copy; index = rot_num; row = gRotMats[rot_num]; rot_num++;` with `row` never read; `ModelActor_DrawAttached` uses `EXPORT_NODE` too (see "A dead address computation that moves a symbol load") |
| `Dialog_Update` | `playerFace = 28;` set before the box drawing calls and tested as `dlg->face == playerFace` inside `IN_RANGE(dlg->face, 0, 29)` (see "A constant in an `$s` register set before calls") |
| `Save_WriteSlot` | the `dialogVars` and `camera` copies as `__builtin_memcpy(&gSaveFile[slot].x, &src, sizeof(src))`; tail `if (!Pak_IsPlugged(CONTROLLER_1)) return 0; return Pak_WriteFile("HERCULES", ...);`; `"HERCULES"` a literal in both save functions (see "Struct copies through `__builtin_memcpy`") |
| `Model_Convert`, `Model_ConvertMode2` | `s32 unused[8]` before `min` for the frame; per-case pointer copies set in one case (`args`, `stCmd`, `triCmd`) for the negative-offset reads; the chained triangle unpack; case 2/3 bytes in shared `b0..b3`, case 2's `cmd += 6` after `gSPModifyVertex`; case 6 `flags = cmd[4]` (s32), `texels += 8` and `palCount += 3; palCount &= 0xFFFC;` in place, `func_80042004` before `cmd += 8`; the parameter `rsp` copied into a local `model` after `dl` (research/decomp/model.md, "codegen notes") |
| `DrawTrailEffect` | each clear branch loads `points = obj->vars.trail.points;` before its `memset` (see "Raising a variable's priority with references in other blocks") |
| `Dummy_Hit` | the hit code inside `if (group != 94 \|\| gTriggers[gTrigChironPoint8].done != 0) { if (...) {...} return hit; }` with no return after it (see "A missing final return") |
| `Obj_Distance` | none needed: `modern-asn64.py` now puts a `nop` between a mul and a `mul.s` hoisted out of the next branch's delay slot, as asn64 does |
| `Mojo_LoadLevel` | `actorType` declared right after `tmpl`; a never-assigned `u8 unset` declared last and read as `gSpawnAsDialogTarget = unset >> 8;` gives the ROM's unused ninth spill slot ("An unused 8-byte stack slot") |

`FrontEnd_LanguageMenuUpdate` and `FrontEnd_MenuUpdate` share a pooled `{255,255,255,255}`
initializer, so they left `NON_MATCHING` together; cc1n64 then emits it once, before the
string that follows it. `Iolaus_ScanContacts` has the same `bonus = 100` scheduling leftover as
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
5. A constant shared by several stores and loaded into `$v1` at the top was stored early in the
   source: its register then lives across the other constants'. `Dummy_Init`: the 100 of
   `health = maxHealth = 100` goes to `$v1` only when that line comes right after `type` and the
   three zero stores; its stores still land in source order, after the zero stores.

**A float zero stored from `$zero`.** After `a = b = c = 0.0f;` the chain's zero register is in
cse's table, so a later `g = 0.0f;` in the same block becomes `swc1 $fN` instead of
`sw $zero`. When the ROM stores `$zero` for `g` after such a chain, the source assigned `g`
before the chain. sched1 is free to move a store to a global below stores through a struct
pointer, so in the ROM `g`'s store can still land after them. In `Arrow_Update` (9 rows → match)
the two aim globals go before the velocity clear. The field stores after it also had to be
reordered: the ROM loads `target->rotY` before storing `rotYAtHit`, which needs `targetRotY`
assigned first (`stuck`, `targetRotY`, `rotYAtHit`, `fireFrame`). That order was found by trying
all 24, after the permuter showed that an early `target->rotY` load fixed the schedule. cse1 has
no 1000-insn table flush in this compiler: 1100 dead statements between the chain and the store
change nothing.

**`do { ... } while (0)` around one statement or block.** The permuter's most frequent score-0
change, and the first thing to try on an `$s` swap: it matched `iatan`, `Hercules_Footsteps`,
`Cyclops_Footsteps`, `Warrior_Wander`, `Chiron_Wander` (two wraps), `ParticleGen_UpdateDust` and
`Collision_SegmentBlocked` (two nested wraps) and `IceSpell_Update`, and `Cyclops_Wander` (`do { x = obj->worldPos[0]; hx = homeX; } while (0); dx = x - hx;`: the
wrap gives `homeX` a loop-weighted extra reference, and the load first keeps the `cvt`'s register).
gcc 2.7's global allocation ranks pseudos by `floor_log2(refs) * refs / live_length` and counts
a reference inside a loop at loop-depth weight, so the variable used inside the (one-iteration)
loop wins the lower register; each nested wrap adds one more level. The original code likely
had macros of this shape. `tools/nm_wrapscan.py <file.c> <func>` tries the wrap around every
statement and pair of statements and lists the variants that lower the diff.

**Assign, then modify.** `v = load; v /= k;` or `frame = last; frame *= t;` instead of one
expression: the second form keeps the ROM's float registers (`RotMat_LoadObjF`) and stops the
CSE of a repeated `cvt.s.w` (`ModelActor_AnimSetFraction`/`Range`). Reading a global or array
operand into a local before the `sub.s` fixed swapped `sub.s` operands in the three `*_WalkPath`.

**A call result tested inline.** `ret = f(); if (ret == X)` against `if (f() == X)`, and several
early-return tests joined into one `if (a || b || c)`, matched two Controller Pak functions.

**One variable per value.** A variable that holds two values, or a pointer offset after it is set,
changes `$s` choice: split it (`ParticleGen_Update`) or initialize in two steps
(`ParticleGen_Draw`). Grouping of a test's early returns (nesting vs `||`) changes the RTL
instruction count and with it `$s` choice and `bnel` (`Solid_Contact`, `Obj_FindNearestInCone`).

**`$s` register swaps.** Give the variable that should get the lower-numbered register one more
reference: a chained assignment (`obj->rotY = angle = f()`) or an assignment inside a condition
(`(done = f()) == 1`). This fixed four satyr functions and `Obj_FindNearestInCone`'s order.
Reordering declarations did not change `$s` assignment (`Chiron_Wander`: 96 orderings tried), but
declaration order does decide spill-slot order (`ParticleGen_UpdateShots`).

**Reading the priorities off the dumps.** The `.lreg` dump prints each pseudo as `Register N
used R times across L insns`; global-alloc hands out saved registers in descending
`floor_log2(R) * R / L` order (truncated to an integer after `* 10000`). `L` counts the insns
where the pseudo is live, and only those: a return path where it is dead adds nothing. flow
counts it after combine, then sched1 recounts it in its own order and writes that back, so
moving a statement only matters if sched1 keeps the move. sched1 sinks an insn that sets a
register set nowhere else to its first use (`state = ...` loaded first in `Cyclops_Wander`
adds one insn, not seven), and, scheduling backward with latencies, places a 1-cycle
predecessor (`cvt.s.w`) next to its consumer and a load further up. That leaves levers that
change no output instruction:
- Each `return v;` is a reference. Splitting `if (a || b) return result;` into
  `if (a) return result; if (b) return result;` gives `result` one more reference per split.
- A value assigned later in the same block lives one insn less (`sizeZ` set after `minDist`).
- Insns that a later pass deletes still count. The test of an if/else whose identical arms
  jump2 merges disappears from the ROM, so its condition is unknown, and a condition with
  more RTL lengthens everything live across it.

`Satyr_Collide` (32 rows → match) used all three: split returns for `result` (9 → 12 refs, above
`push`), and for `sizeZ` against `range` a two-part condition, `obj->update ==
Actor_SpellHitUpdate || obj->spellHit != 0` (the test `Cyclops_Collide` uses), whose extra insns
lengthen `range` and not `sizeZ`. Reordering `sizeZ` in both arms also fixes the allocation,
but sched1 then emits it after `minDist` (equal-priority insns keep source order).

**Early constant returns.** The ROM returns a constant straight from an early test, and a
fall-through without a `return` hands back whatever is in `$v0` (TakeHit family). Mirror the
early `return`, and leave a path without a return where the ROM has none.

**Guard with an early return instead of wrapping the body.** When the ROM's last block is the
`return 1` falling into the epilogue and every `return 0` is a `j` to the epilogue with `v0 = 0`
in its delay slot, the guard was an early return: `if (!(...)) return 0; ...; return 1;`. Wrapping
the body in `if (...) { ...; return 1; } return 0;` puts a shared `v0 = 0` block at the end
instead (`Obj_InView`).

**Early return instead of a result variable.** The "no more vtxs" draw helpers return `FALSE` early
after the `DebugPrintf`; a `ret` set in both branches leaves the value in `$a0` and adds a copy
(`DrawScreenGourQuad`).

**`&&` chains and nested ifs.** `x = a && ... && z` ends in a store-flag; when the ROM sets the
zero in each test's delay slot, write `if (!(a && ... && y)) x = 0; else x = z;` (`Sky_Draw`).
When the ROM branches where ours computes a store-flag `and`, split `if (a && b)` into nested ifs
(`Player_FindAimTarget`). Nested ifs also avoid gcc folding two tests of one operand into an
unsigned range check (`Obj_FindTypeRange`). `x = TRUE; if (c1) x = FALSE; if (c2) x = FALSE;`
compiles to the branch-free `& -(...)` form (`OlympusBlockWarp_Update`).

**A comparison stored as if/else, not as a value.** `b = x % 3 == 0;` hands `b` to the `%`
expansion as its target, so quotient and remainder reuse `b`'s pseudo (11 references instead of
4), and `b` takes `$s0` from `obj`. With `r = x % 3; b = r == 0;` the quotient reuses `r` and `r`
cannot get `$v0`. `if (x % 3 == 0) b = TRUE; else b = FALSE;` expands the `%` into fresh
temporaries and jump.c turns the if/else into the store-flag `sltiu` straight into `b`, as the ROM
has it (`Warrior_TryBlock`).

**A two-value range as a nested `switch`.** Two `slti` tests on one field, with the zero
assignment in the second branch's delay slot, came from `switch (t) { default: x = 230; break;
case 28: case 29: x = 0; break; }`. Listing `default:` first matters (with it last: 11 rows).
`if (28 <= t && t < 30) x = 0; else x = 230;` and its variants become the branch-free
`slti`/`negu`/`andi`, and `x = 0` before the second test keeps `x` live across it
(`Serena_AimPitch`).

**A half-word read as a cast word.** A loop pointer at the word's address with `lhu 2(...)`
(ROM obj+0x4C, ours obj+0x4E) means the source read the whole word and truncated it:
`(u16)hold.w`, not `hold.h[1]`. loop.c builds the giv from the word address, and combine narrows
the load afterwards (`Obj_FindTypeRange`).

**Float locals reused for intermediates.** When saved `$f` registers are shared in turn by an
intermediate and a later value (a temporary and a literal, or the amplitude and the result), the
source reused its locals. `AmbientParticle_Fall`: `dir = (gFrameCount + p->unk_40) << p->unk_42;`
(the integer phase in the float that later holds the angle), `amp = p->unk_3C;` before the call
(gcc expands a call inside an expression first, so `p->unk_3C * sinf(...)` converts after it), then
`sway = amp * sinf(dir * ...); sway = sway * gDeltaTicks / 100.0f;` in two statements, and
`sway * cosf(dir)` (not `cosf(dir) * sway`). Each piece changes the allocation priorities, so try
them together: 22 → 21 → 6 → 3 → match.

**If/else arms instead of a default.** An if/else that assigns in both arms, in place of a
default overridden by an `if` (`Area_MakeDialogNames`), and identical stores written in both arms
so that cross-jumping merges them (`FrontEnd_Init`, where a ternary gave a select).

**Duplicate stores.** A store repeated in the ROM (`draw` twice in `Obj_Create`) survives cse when
a store to another field sits between the two.

**A global's address taken after a store through it.** `g.x = 0; p = &g;` gives the ROM's
address built in `$v0` and copied to an `$s` register (`Player_FindAimTarget`).

**`ABS()` where the value is used, not `x = ABS(x)`.** `x = ABS(x)` copies the call result to
another register before the `bgez`/`negu`; the ROM negates in place in `$v0` with
`bltzl`/`negu`. Write the macro in the store or the comparison: `target->viewAngle = ABS(angle);
if (target->viewAngle > fov >> 1)` (`Obj_InView`), `return ABS(diff) <= (range >> 1);` with a
fresh `diff` instead of reassigning the parameter (`PointInCone`, the same shape as `Obj_CanHit`),
`moved += ABS((s32)(prev - *pos))` (`MovingTrap_Update`), `ABS(diff) >> 11` (`Warrior_SpellHit`).

**Delay slots, loop notes and reorg.** Notes on the `Obj_TakeAttackSlot` delay slot
(`Thief_Approach`, `Wolf_Fight`), from the `-dS -dR -dd` dumps and gcc 2.8.1's `reorg.c`:

- The scheduler moves an insn that sets a call-saved register freely within a block, across calls
  too, and sinks constant loads with no consumer to the bottom of the block (next to the `jal`).
- The first insn after a `NOTE_INSN_LOOP_BEG/END` (from a `do { } while (0)`) depends on everything
  before it. So the insn just after the loop stays at the top of its block, as does the one just
  inside it.
- `reorg` fills a `jal` slot from the insn just before it, else from the insns after the call up to
  the next jump. It fills a conditional branch's slot backward first, then (`fill_eager`) from
  the first eligible insns of the fall-through thread when they are dead at the branch target.
- The ROM's pattern is `jal; nop; beqz; li s2, anim` with `li s1, speed` in the next `jal`'s slot.
  The source sets `anim` only on the paths where it differs: `anim = RUN; speed = X;` first inside
  `if (Obj_TakeAttackSlot(obj))`, and in the else branch `if (viewAngle >= 0xA80) {...} else
  { anim = STAND; speed = 256; }` with no `anim = STAND;` before the test. Both `li`s sink to the
  `atan2s` call, which takes the `li s1`, and reorg's eager pass moves `li s2` into the `beqz`
  slot. With a default `anim = STAND;` before the inner test (where it lands in that test's slot),
  the `beqz` slot stays empty (`Thief_Approach`, `Wolf_Fight`: match).

**A variable where our C has a literal or folded value.** The ROM keeps a value in a register
that our C lets the compiler fold. Signs of this are an extra `addu` copy, an add against a
register holding zero, or a constant in an `$s` register that later serves as a loop counter.
Examples:

- `Credits_Draw`: `i = 168; y = i - count * 5`.
- `Weather_Draw`: `f32 baseY = 0.0f`, as `Ambient_Draw` already has (657 → 590 rows; the float
  instructions then match; matched with "A per-vertex fill" below).
- `DrawGourBall`: `k = n` after a loop.
- `Obj_DrawDisc`: `vtx = v` just before the stores.

**A variable that outlives its block.** When the ROM tests a value in one register and uses a
copy in another (`lw $v0; beqz $v0; addu $v1, $v0, $zero`), or stores a variable where ours stores
the register of the constant it was just compared with, the variable was cse's canonical
register. cse gives registers with the same value (a copy, or `x == 1` against the register
holding 1) one canonical register and rewrites the uses to it. A new member takes over only if it
is used outside the current extended block and its last use comes later in the function. So a
variable whose uses all sit in one block loses to the value it copies, or to a constant register
that lives on into a later branch. Setting the variable again in a later branch moves its last
use past the other register's. The extra set is dead, and flow deletes it.

- `CollapsingHut_Update` (51 rows → match): `done = ModelActor_AnimOnce(obj);` in the else branch
  too (its result is unused there). The `collision` store after `if (done == 1)` then keeps
  `done` (`$v1`) instead of the `$s1` that holds 1 for the else branch's `started = 1`.
- `Spawner_Contact` (59 rows → match): one function-scope `Object *model;` set in both branches,
  and in the first `if (obj->vars.breakable.damageModel != NULL) { model = obj->vars.breakable.damageModel; ...`.
  With `if ((model = ...) != NULL)` the load goes straight into `model` and there is no copy.

**A pointer stepped back in place.** When the ROM loads through `-8($ptr)` but stores through a
separate register set to `ptr - 8`, the source modified the parameter itself. With
`block = (s32 *)ptr - 2` (or `block = ptr; block -= 2;`), cse records `block` as `ptr - 8`. Every
address through `block` then becomes an offset from `ptr` (`find_best_addr` prefers the
`plus` form at equal address cost), and `block + n` can fold into `ptr + size`. When the
parameter is the register being changed, `block = (s32 *)block - 2` has its own old value as
the source, so cse records nothing for the new value. Stores keep `block`, and a copy taken
before the change (`void *ptr = block;`) is what gets returned. `Heap_Shrink` (13 rows → match):
`void *Heap_Shrink(void *block, u32 size) { void *ptr = block; ... block = (s32 *)block - 2;`. The
reverse, a local copy that is stepped back while the parameter is returned, still folds: the
parameter stays the canonical register (see "A variable that outlives its block" above).

**A stack argument loaded last.** Each stack argument's load is emitted at the function's
entry, in parameter order, and sched1 keeps that order. When the ROM loads one argument after a
later one (`lw $s4, 0x6C($sp)` before `lw $s0, 0x64($sp)`), the source copied that argument
into a local: rename the parameter and declare `s32 width = w;`. The copy comes after all the
argument loads, and combine merges the load into it, so the argument is loaded last.
`DrawImageCI8` and `DrawImageCI8Scaled` (4 rows each → match). Its sibling `DrawImageCI8Plain`
has no argument after `width` and needs no copy.

**A stack argument loaded at its first use.** sched1 gives an insn that sets a register set
nowhere else the top priority, which moves a stack argument's load down to the block's first use
of it. An argument the source assigns somewhere keeps its load at the top of the block (ours:
`lw $s7, 0x78($sp)` before every save). When the ROM loads such an argument late, the source
assigned a local copy instead: `s32 pushOther = pushOtherArg;`. The copy's place among the
declarations' initializers is where combine puts the load: `Minotaur_Collide` (31 rows → match)
needs it after `push`, `result` and `shielded` are set. Its `$s` order came from
`pushOther`'s references ("Reading the priorities off the dumps" above): the rush case clears it
on both paths of its own test, three sets that stay live, instead of falling through to the
group's single set.

**A saved register taken through a copy.** global-alloc's priority order is not the whole
story: before it hands out registers, each pseudo collects the hard registers it is copied to or
from (`set_preference`), where a pseudo that local-alloc already placed counts as its hard
register. A pseudo then avoids any register that a conflicting, lower-priority pseudo prefers.
So a variable can take a lower `$s` register than a higher-priority one when it is copied from a
block-local value that local-alloc put there. `DrawGourBall` and `Obj_DrawDisc` (15 and 56 rows
→ match) needed the loop angle in `$s0` and the vertex offset (19 references over 21 insns,
priority six times the angle's) in `$s1`. Written as `a = (prev + step) & 0xFFFF;` with
`prev = a;` after the `MulSin`/`MulCos` calls, `a` is local to the loop body, crosses the calls
and gets `$s0` from local-alloc, which also ties the sum to it (the ROM's in-place
`addu $s0, $s0, $s4; andi $s0, $s0, 0xFFFF`). The copy gives `prev` a preference for `$s0`, the
offset steps aside to `$s1`, and the copy itself disappears. Because `a` is set only once, sched1
also sinks its `andi` below the `li $a0, 50` as in the ROM. Signs: a loop variable updated in
place in the same `$s` register that a block-local value held just before the loop.
The same works for a parameter: `Pickup_Bounce` (40 rows → 20) needed `bounce` in `$s0` below
`obj` (18 references against 6). With the result in a local copied from `bounce` before the
`if (landed)`, the parameter dies in the first block, local-alloc gives it `$s0`, `obj` (live
across that block) cannot take `$s0`, and the result takes it through the copy.

**A load above a store through another pointer.** gcc does not move a load of a struct field
through one pointer above a store to a struct field through another (they may alias). So when the ROM loads `obj->x` before it
stores to `copy->y`, the source assigned `x` first: its `lw`/`sw` pair was split by the
scheduler, and the next statement's store (a constant, or an already-loaded value) went into
the load's delay. `Ares_Split` (36 rows → match) copied the fields as `rotY` before `update`,
`weight` before `phase`, `range` before `dropItem`/`split`. The new order also fixed which `$s`
registers the constants 0x16, -1 and 40 get, because sched1's order sets their local-alloc
priorities.

**One float local for two conversions.** When two `x / k` with converted ints come out in source
order around an unrelated chain, with `k` in `$f0` and both conversions in one higher register
(`$f4`) that nothing else nearby uses, the source converted both into one float local set twice.
A pseudo set twice is not birthing, so sched1 has no reason to sink the first division, and the
second conversion cannot rise above the first division (it overwrites the operand). local-alloc
skips the twice-set local, so the constant takes `$f0` and global-alloc places the local.
`Camera_UpdateFollow` (17 rows → match): with each division its own expression, the set-once
`tYaw` division sank to the end of the block (`tPitch` is set twice, by the `gCameraHold` copy),
and the conversions took `$f0` ahead of the constant. A ternary for the slerp's pitch fraction
(so that `tPitch` is set once) fixed only the order (7 rows).

**Array stores through cse's path into another block.** Constant-index stores to a global
array (`gSceneLights[k] = v;`) each expand to an address pseudo `sym+k`; cse rewrites them as
`base + k` from the first one. A pseudo survives cse1 only if a later store reuses it, and cse
follows the switch's out-of-range branch into the `default:` case, so the default case's stores
decide which first-block addresses stay base-relative: cse2 then turns `base + k` with no
surviving pseudo into an absolute `%hi/%lo` store. `Level_SetupEnvironment` (1734 rows and 4
extra insns → match) needed the default case to store `[0]` before `[2]` and `[8]` (with `[2]`
first, the default case computed `[2]` and `[8]` from the base instead of reusing the
first block's pseudos). Within each case the remaining differences were where sched1 left
constant loads; a 0.5-second compare makes brute force over a case's statement orders cheap
(720 orders of six stores in six minutes): the fog colours before the draw range in two cases,
`sky->priority`/`spin` before the fog stores in a third, and the ROM's `$s0` placement followed.
Stores through the object pointer move relative to stores to globals, so the ROM's order of a
case is not its source order.

**Loop-end notes that split cse's blocks.** cse1 ends its block at a code label and also at a
`NOTE_INSN_LOOP_END` (before loop.c runs), and with them its table: values computed before are
no longer shared after it, and constant addresses are no longer rewritten from an earlier base.
A branch that cse itself folds leaves no trace in the ROM but still splits cse1's blocks, as
long as the jump pass before cse cannot remove it: a test of a local set to a constant
(`tv = OS_TV_PAL; if (tv != OS_TV_PAL) { while (TRUE) { ... } }`) qualifies, a test of a
literal constant or a `switch` on one does not (their labels are gone before cse). Signs: the
ROM loads an address twice where ours keeps it in an `$s` register across calls, or it builds a
fresh base register for a group of constant addresses that ours addresses from an earlier one.
PAL `mainproc` (63 rows → match) needed both: the infinite black-screen loop before the mode
edits gives `fldRegs[0].vStart` its own base (the load and the store share it), and the edits
inside `if (tvType == OS_TV_PAL) { ... } else { while (TRUE) ... }` end with a join after which
`&gSched` is built again for `Gfx_InitClient` instead of living in `$s0`. A `do { } while (0)`
also leaves the notes but lets loop.c hoist out of it, which changes more than it fixes.

**An if/else that ends cse's block.** cse follows a path past an `if` without `else` (it skips
the block) and into an `else` arm, but stops at the label where an if/else joins, and its
table starts empty after it. So a constant the ROM loads again after an `if` (`li $v0, 1` where
ours keeps an earlier 1 in a saved register across calls) points to an if/else in the source.
An if/else whose arms only set one register does not help: jump1 turns it back into
`x = b; if (c) x = a;`. The arms must store or call, and jump2 then merges their identical tails
into one store or call, with the value selected in a delay slot (`bne` over `li $a0`, or
`li $v0, 0x50; beql; li $v0, 0x80`).
`SpellGlow_Create` (74 rows → match):
`if (kind == OBJ_TYPE_LIGHTNING_BOLT) gSpellGlowImage = Resource_Load(A); else gSpellGlowImage = Resource_Load(B);`
and `if (kind == ...) obj->alpha = 0x80; else obj->alpha = 0x50;`. The first join stops the
`kind == 0x50` constant from reaching the second test. The second stops the `RenderState_Pack`
stack argument's 1 from reaching the `frameCount = 1` store. With the alpha in a variable, the
return-value copy also took over the alpha store's base register.

**Identical arms that jump2 merges.** When one arm of an if/else ends in `j` into the middle of
the other arm's code, and the stores after that point are not mixed with the following
statements, the source repeated the tail in both arms and jump2 cross-jumped it. In
`Fire_Create` the ROM's `if (big)` sets `fw`/`fh` and two divisors, then `j` into a shared
`div`, two `mul`, and the scale and hurt-zone stores. With the tail after the if/else, sched1
moved the hurt-zone stores below the colour and position stores that follow. Each arm keeps
its own block until jump2, so writing the tail in both arms keeps its stores in source
order. Locals set in both arms (`a = fw / 15.0f; b = 12.0f;` declared at function scope) are
global registers that land in `$f6`/`$f0`. Constants written into the expressions (or locals
declared inside each arm) are block-local, and local-alloc gives each quotient its dying
divisor's register (`$f4`, `$f2`), as in the ROM. The `cullRange` select that follows then
needed the if/else-of-stores form ("An if/else that ends cse's block" above), which had failed
while the stores before it were scheduled differently. 78 rows → match.

The same holds for a statement that ends a function after an if/else chain. In
`Satyr_Stranded` (2 rows → match) the closing `obj->rotY = atan2s(gPlayer->worldPos[0] - ...)`
loaded `gPlayer->worldPos[2]` into `$f2` where the ROM reuses `$f0`. The ROM has a copy of that
statement (and `return 11`) at the end of the out-of-range arm as well; jump2 merged it with the
shared one, so the code shows one copy, now with the ROM's registers. Any one arm with its own
copy matches, and so does a copy in every arm.

**Chained stores to avoid an aliasing reload.** `a = b = x` loads `x` once, where two statements
reload it after the first store. Used in `Player_Switch` and `Player_Slide`.

**Inverted if/else.** When the ROM puts the else block last and keeps a value live into the then
block, invert the condition (`Player_Slide`).

**Cross-jumping, both ways.**

- The ROM keeps blocks apart that our C shares through `goto` or identical case bodies:
  `ModelActor_Draw` (a second inlined player block; solved with per-case macro copies, see below),
  `Mojo_LoadLevel` (about 50 per-case `sMojoObjectSlot` stores; solved by moving the case whose
  tail fell into the shared store so that it ends with its own stack store), `MnemWater_Update` (matched: a
  call per condition pair, `if (A) { call; growing = 1; } else if (B) { call; growing = 1; }`).
  Write the bodies out per case, and set per-case values at the end of each case so the tails
  differ.
- The ROM merges tails that ours keeps apart: `Thief_Contact`, `Minotaur_Collide`,
  `Warrior_ChooseAttack` (matched: early `return 0`s turned into one if/else chain with a single
  `return`, so jump2 shares the tails across all exits).
  Write the identical tail in both branches. For a call whose argument differs by branch, write
  the call once per branch (`docs/compiler.md`); `Sky_Draw` went from 46 to 11 rows.

**Jumps to a new label are never cross-jumped with each other.** jump2 compares an unconditional
jump's tail with the code that falls into its label, then with the other jumps to that label, but
the second search uses the jump chains built when the pass starts, so it skips a label that
cross-jumping created (`get_label_before` reuses a label only if one is already there). When the
ROM has two branches that share a tail through a `j` into one of them, and both also jump into a
third branch's code, a label must already stand at that point in the third branch.
`Iolaus_ScanContacts` (115 rows → match): its climbable and default branches end in the same
range test and `Obj_InView` call as the readable branch. With
`if (anyAngle != 0 || Obj_InView(...)) {...}` both jump to a new label before the readable
branch's call and keep their own range tests. With
`if (anyAngle != 0) {...} else if (Obj_InView(...)) {...}`, the `else` label stands before the
call, so the default branch's test is merged into the climbable branch's.
`Area_SelectPlayerType` (44 rows → match): each case stores both globals
(`gPlayerType = gDialogVars.playerType = K;`). jump2 merges every store pair into the last one
behind a new label, so the cases keep their own `li $v0, K; j end` blocks even where `K` repeats,
and only the case equal to the code that falls into that label (`li $v0, 3`) joins it. With one
store pair after both `switch`es, the label is the if/else's own, and the cases with equal
constants merge.

**An output reload at the end of a block.** A spilled variable set to a constant other than 0
becomes `li $t0, k` with the store `sw $t0, slot` emitted after it by reload, which does not
update the block's end. When that set is the last instruction of its block, sched2 never sees the
store, and the other instructions of the block stay before the `li`. When the ROM has the store
after other stores of the block (`li $t0, -1; sw $zero, knockDown; sw $t0, arg8` against our
`sw $zero, knockDown; li $t0, -1; sw $t0, arg8`), the block ended with a jump when flow ran: the
`break` of a `switch` case followed by another case whose body flow deletes, so jump2 removes the
jump only after the block ends were recorded. `Iolaus_ScanContacts`: a `default: sel = NULL;
break;` (dead: `sel` is set again after the switch) after the spin-attack case, the last one.

**Returns moved out of a loop.** loop.c's `find_and_verify_loops` moves a `return x;` block that a
conditional jump skips over to before the loop, where jump2 merges it with other identical return
blocks and cross-jumps the code that leads to them. A return block with a label in front (the
target of another jump) stays where it is. So when the ROM returns from inside a loop through a
conditional branch with `move $v0, x` in its delay slot (the slot filled from the return block),
or keeps an inline `j epilogue` after a test, the source sent its tests to one labelled
`return`. `Obj_FindTypeRange` (39 rows → match): each `flag` branch ends
`if (t < 20) goto ret;`; the flag branch then `if (t <= 32) goto check; goto ret;`; the else branch
`if (t <= 32) { check: if (alpha <= 0) continue; ...; if (count >= 2) continue; } ret: return obj;`.
Written as `return obj;` at each test, the hold check's return leaves the loop and jump2 merges
the else branch's 20/32 tests into the flag branch's.

**Store-and-return copies of the code after a switch.** When a `switch` is followed only by a
store of a variable the cases set (`obj->vars.cat.state = state;`), a case written
`state = K; ...; obj->vars.cat.state = state; return;` lets cse store the constant
(`sw $zero`), so that case's tail differs from the others and jump2 merges the wrong tails. With
`break` instead, every such case ends `...; call; j end` and keeps `state` in its register (the
ROM's `addu $s1, $zero, $zero`). jump2 then compares a jump with the other jumps to the same
label newest first, so the earlier cases merge into the last case's tail, as in the ROM. A
`return;` that the ROM shows as `j epilogue` with the store in its delay slot is reorg's doing
(it takes the store from the target and jumps past it), not a `return` in the source.
`Cat_Update` (195 rows → match); its case 3 also sets `state = 0;` after the `ModelActor_SetAnim`
call: sched2 moves the `$s1` set across the call, to where the ROM has it.

**Empty delay slots before a return.** When the ROM leaves a `nop` in the slot of a branch to the
epilogue where ours puts an insn that sets `$v0`, the function was declared non-void and returns
no value. reorg counts the return-value register as live at the end of a function that has one
(`end_of_function_needs`), so a `$v0` set from the fall-through path cannot go into that slot.
`Hercules_Actions` is `s32` with bare `return;`, as `Hercules_Attack` falls off
its end.

**A select that is two calls.** When the ROM loads a field into `$a1`, then
`bnez $a1, call` over `a0 = obj; a1 = 0`, the source called the function twice:
`if (p != NULL) f(obj, p); else f(obj, NULL);`. jump2 merges the `jal`s, and cse deletes the taken
path's `a0 = obj` because `$a0` still holds the argument. Neither `p ? p : NULL` nor `p ?: NULL`
works (fold turns both into `p`), and `x = NULL; if (p) x = p;` or an if/else assigning a variable
becomes jump.c's branch-free `sltu/negu/and`. The branch also ends cse's path, so constants set
before it (`$s5 = 1`, `force = 0`) are no longer known further down, and the ROM sets them again
(`Serena_Actions`).

**Range tests that stay two branches.** `IN_RANGE(x, lo, hi)` is `x >= lo ? x < hi : FALSE`, which
fold does not merge into one unsigned compare; write `!IN_RANGE(...)` for the `x < lo || x >= hi`
form. `lo <= x && x < hi` and its `||` form are always merged.

**A constant argument stored late.** When the ROM loads a constant stack argument into its own
register at the top of the call setup and stores it last, the source passed a variable
(`arg11 = 0xF; f(..., arg11, ...)`): cse cannot put a constant into a store, so the pseudo lives
from its assignment and gets a register of its own (`Serena_Actions`). The same `arg11 = 15;` before
each `ParticleGen_Create` hit effect is the `$v1` load right after `Audio_PlaySfxAt` in
`Thief_Contact`, `Minotaur_Collide` and `Warrior_Collide` (90 → 10, 97 → 31 and 249 → 32 rows).

**An in-place `abs`.** The ROM's `bltzl $v0; negu $v0` is `abssi2` with the same input and output
register: `absAngle = ABS(angle); angle = 0x4000 - absAngle; angle = ABS(angle);` after
`angle = WrapAngleS16(...)` gives `$v0` in place, then `$v1` for the difference and its abs. Two
`if (x < 0) x = -x;` split the block, and `ABS()` into one variable gives `bgez`/`move`/`negu` into
another register. Written without the temporary,
`angle = 0x4000 - ABS(angle); y = ABS(angle) >> 11;`, the chain stays one block and the scheduler
puts the next call's `$a0`-`$a3` setup before it, as in the ROM (`Warrior_Collide`,
`Thief_Contact`, `Dummy_Hit`).

**An `||` of two `&&` tests and an `else if`.** `if ((A && B) || (C && D))` lets cse follow the
jump from `A` into the `C` test (its label has one use), so values loaded for `A`/`B` are reused.
`if (A && B) x = 1; else if (C && D) x = 1;` gives the else label two jumps and the ROM's reloads
(`Hercules_Actions`).

**Switch lowering.**

- An empty `case 999: break;` for a sentinel value turns a 101-entry jump table into the ROM's
  compare tree (`FrontEnd_MenuUpdate`, matched).
- A `== 7, < 8, == N` tree is a three-node switch with 7 in the middle: `case N:` and
  `case X: case 7: default:` sharing one body, with any X below 7. `balance_case_nodes` puts 7 at
  the root, and the `== X` test, which jumps to the default label, is deleted by jump.c. A bare
  `case 7:` next to `default:` gives only `== 7, == N` (`Camera_SetMode`, matched).
- `== 7, < 8, == N` trees come from a `switch`, and an if-chain can be one (`DazeFx_Spawn`).
- The ROM keeps even an empty `switch` as a jump table (`MnemWater_Update`, matched): each case
  has its own body setting the same locals used after the switch (`maxScale = 26880.0f;
  growStep = 1024.0f;`). Consecutive cases with identical bodies are grouped into one range at
  expand time and become a compare tree; cases that only `break` have their table turned into a
  `j` by jump.c (all entries equal); separate bodies that jump2 merges keep the `jr` with every
  entry at the same address.

**Loops.**

- `do { c = *src++; if (!c) break; ... } while (c);` gives the ROM's redundant bottom test
  (`Pak_EncodeName`).
- A loop entered by `lbu x; j <bottom compare>`, with the reload just above the compare and
  nothing hoisted, is a `goto` loop behind an early-exit guard:
  `x = *p; if (x == END) return; top: ...; x = *p; if (x != END) goto top;`. Without loop notes
  loop.c leaves it alone (no hoisted jump-table base, no extra induction pointer), and jump2
  cross-jumps the guard into the `j`. `goto test; loop: ... test:` loses the preload to
  cross-jumping, and `while`/`for`/`do` loops are rotated (`Geom_BuildModelTris`).
- Loop depth weights global-alloc's reference counts: when the ROM gives `$s` registers to values
  used in one block (a `switch`) and spills a pointer used everywhere, the block was wrapped in
  `do { } while (0)`, with `goto` for its `continue`s (`Obj_BumpActors`).

**Macros that evaluate a call twice.** `ABS(WrapAngleS16(...))` emits the call three times; the
ROM calls it once. Put the result in a temp first (`Serena_Update`).

**A frame bigger than ours.** A local that copies an argument (`s32 doPush = pushOther;`) gives
the ROM's stack copy (`Wolf_Contact`, 333 → 275 rows), and `s32 unused[4]` gives the
`Cat_Update` frame. Before falling back to an unused array, check that no ROM instruction
touches the gap (`Model_Convert`: sp+0x10..0x2F, `s32 unused[8]` before `min`). Spilled locals'
stack slots follow declaration order: reorder declarations to fix swapped slots.

**Signedness of bit-packing code.** Where the ROM uses `sra` and keeps `& 0xFF` / `& 0xFE00` masks,
the source used `int` temporaries; `u32`/`u8` lets gcc use `srl` and drop the masks
(`Model_Convert`, `Model_ConvertMode2`). A byte shifted directly (`cmd[4] >> 2`) is narrowed by
the front end to `srl`; load it into an `s32` first (`flags = cmd[4]; cmt = (flags >> 2) & 3;`).

**Constants assigned on every path.** When the ROM keeps several equal constants (the Contact
family's 200/200/200 range limits) in separate saved registers, sets them together in one block
and also copies the first set into the delay slots of every jump to that block, the source
assigned them on each path into the block. Assigned once, cse2 (which ignores loop notes, so a
`do { } while (0)` does not help) makes each equal-valued variable an alias of the one that
lives longest, and a single-assignment constant that gets no register is rematerialized from
`.rodata` instead of spilled. With an assignment in each case and branch, cse sees each copy in
its own block, the variables are set more than once (a spilled one gets a stack slot, as in
`Satyr_Collide`), and jump2 cross-jumps the identical copies into the single block the ROM
shows. Witch_Contact: the attack case, a `default:` that the move case falls into, and the
`else` of `if (obj->update != Actor_SpellHitUpdate)`. `Satyr_Collide` has no attack case left,
only `if (obj->update == Actor_SpellHitUpdate || obj->spellHit != 0) { limits } else { limits }`
(the condition is chosen by its RTL length, see "Reading the priorities off the dumps"): jump2 merges the two
identical arms, the test then jumps to the next instruction and is deleted with its loads, so the
ROM shows no trace of it, except that cse (which stops at the join label) no longer knows that
`result` is still 0 and the returns read `$s3` instead of loading 0.

**`result |= 1; return result;` after a join label.** When the ROM ends with
`ori $s5, $s5, 1; addu $v0, $s5, $zero` and some paths jump to the `addu` with the `ori` in
the delay slot, the source ends `if (...) { ...; result |= 1; } return result;`: the label
keeps combine from fusing the two into `v0 = result | 1`. Written as an early
`return result | 1;` instead, all such tails become identical and jump2 merges whole branches
(`Cyclops_Collide`, `Thief_Contact`).

**A block-local variable wins an `$s` register against a constant.** local-alloc assigns
pseudos used in one block before global-alloc. A constant that cse keeps in a call-saved register
(0x8000 used by both `MulSin` and `MulCos`) takes `$s0` ahead of a function-scope variable;
declaring the variable inside a `{ }` block around its uses makes it local, and it wins
(`Warrior_Fight`: `{ s32 fwd = speed * K; vel[0] = MulSin(...); vel[2] = MulCos(...); }`).

**A float converted to int in a shared tail.** A float variable live across blocks into an
`(s32)` conversion never gets `$f0`: `fix_truncsfsi2`'s scratch clobber is allocated first. When
the ROM has `trunc.w.s $f2, $f0` in a shared tail, the source converted in each arm (one call per
arm) and cross-jumping merged them (`Warrior_Fight`'s `AngleApproach`).

**A conversion through a variable set in two arms.** When the ROM's `x = (f32)call() + K` gives
the literal `K` the lower `$f` register and the conversion the higher one, the call result went
through a function-scope float set in both arms (`rnd = RandRange(0, 7); size = rnd + 3.0f;`).
It is then a global pseudo, and local-alloc gives the constant its register first
(`ParticleGen_UpdateShots`).

**A per-vertex fill.** When the vertex pointer advances by 16 per vertex, a copy
(`move $a2, vtx`) is made just before the first increment for `gSPVertex`, and a second
induction pointer sits at the offset of the last field stored (+0xA is `tc[1]`), the source was
`start = vtx;` then four blocks of `vtx->v.ob[..]`, `vtx->v.cn[..]`, `vtx->v.tc[..]`, `vtx++;`,
then `gSPVertex(..., start, 4, 0)`. Vertex and corner coordinates in `s16` locals keep a
truncated value in one register and its negation in another (`Weather_Draw` 285 → 0 rows from
that alone), and image fields loaded above the display-list stores were read into locals first
(`Weather_Draw`, `Ambient_Draw`).

**A select whose value is used in place.** When the ROM's two arms each call (here
`WrapAngleS16(x->rotY - obj->rotY)`, loading both fields per arm), jump2 merges them, and the
result is then used in place in `$v0`, the source repeated the whole following chain in each arm,
not just the call: repeating only the call makes the variable a two-set global copied to `$v1`.
To keep the chain on one register, shift in place (`d >>= 13; downTimer = d;`): a separate
result pseudo gets `$v0` from local-alloc and becomes the variable's preferred register
(`Cyclops_Collide`, which also split its `if (damage == 0 || fabsf(d) > range) return result;`
tests into two returns: the extra references let `result` win `$s5` over `pushOther`).

**A constant hoisted out of a loop through a variable.** When the ROM keeps a constant such as
the texrect step word 0x04000400 in a register outside a loop and ours rebuilds it inside, the
source passed a variable set in the block just before the loop (`step = 1 << 10;` and
`gSPTextureRectangle(..., step, step)`), not at the top of the function. `move_movables` rejects
a lone constant load as not worth hoisting (`cc1n64 -dL`: "not desirable"); `(step << 16) | step`
is a chain of invariant operations that loop.c hoists and cse2 folds in the preheader
(`DrawScrollingPanorama`, `Dissolve_Update`). Induction registers initialised after the hoisted
constant come from strength reduction of `row * height`, not from hand-written `y0 += height`.
A temporary used in several separate loops was block-local in each (`Dissolve_Update`).

**A byte extracted from a loaded word.** When the ROM shifts and masks a loaded word
(`sra`/`andi`) where ours emits one `lbu` per byte, combine is folding the load into each
`(x >> n) & 0xFF`; the source shifted and masked in separate statements on a variable
(`Draw3DSprite`).

**One variable per use.** A variable reused for two independent computations can tie a value to
its input: in `Obj_DrawModelScroll` a shared `mask` gave `speed` its register, so `ABS` ran in
place and jump2 merged the two scroll adds that the ROM keeps apart (`maskS`, `maskT` match).

**A constant reloaded at each use.** `li $t1, 0x7C0` at each use while another copy sits in `$fp`
is a variable that got no hard register: reload rematerializes it from its constant
(`Draw3DSprite`'s `tMax`). A frame 8 bytes short with the right spills can be an unused local
array that sibling functions also have (`f32 d[3]` in `Draw3DSprite`).

**A constant argument in a branch delay slot.** `li $a0, K` in a delay slot followed by a `beql`
that sets `$a0` to another value comes from one call per branch, merged by jump2
(`Draw3DSprite`).

**`u8` locals are not widened.** This compiler keeps them in QImode: an add needs no `andi`, the
mask appears at each use, and a spilled one gets a byte stack slot (`sb`/`lbu`).

**A parameter copied to `$s` at its first use.** When the ROM copies an argument to a saved
register only in a later block, the source assigned the parameter to a local there
(`target = targetArg;` just before the lock-on test, `Player_ChooseAttack`).

**One variable per switch case for a call result.** A local reused across cases is global to the
allocator and is copied out of `$v0`; per-case locals (`herc`, `iolaus`, `serena`) stay in `$v0`,
and jump2 merges the identical tails (`Player_Switch`).

**One variable for two values.** Two values in the same saved register across a call (a
texture data offset, then a bank index) were one source variable; separate variables push one
to a caller-saved register and shift every `$s` assignment (`Model_Convert`).

**Bit-field unpacking that keeps the GBI masks.** The masks survive only when each operand is
set twice (`b = x >> 5; b &= 0x1F;`), and a mix of `srl`/`sra` comes from `(u32)c >> 5` next to
an in-place `c >>= 10` (`Model_Convert`). The ROM's copy of the packed value before an in-place
shift is a chain, `a = b = c = x; b = (u32)b >> 5; c >>= 10; a &= 0x1F; ...`: gcc then knows `a`
fits in 5 bits and drops its later `0xFE00` mask while `b` and `c` keep theirs. Which variable
keeps the value is decided by which one is used last (cse's `make_regs_eqv`), so test the form
in the real function, not only in a small test file.

**A parse pointer copied, then advanced.** `args = cmd; cmd += n;` then `args[k]` reproduces a
copy of the old pointer with reads relative to it; per-case reloads of a field mean it was read
inside each case (`Model_Convert`, `Model_ConvertMode2`). Negative-offset reads after `cmd += n`
need a copy set in exactly one place (`stCmd = cmd; cmd += 6; ... stCmd[1]`): a pointer shared
with another case keeps its reads on the copy. An increment placed before a GBI macro can make
two cases' ends identical so jump2 merges them (`Model_Convert` cases 2 and 3: the ROM size).

**A global reloaded right after its store.** `sw $v0, A; sw $v0, B; lw $a1, A` comes from
assigning the globals in each arm of an if/else (`A = K; B = K;` / `A = x; B = x;`): jump2
merges the identical store tails, and the use after the join starts a new cse block and
reloads `A`. A shared temporary never reloads (`FrontEnd_MenuUpdate`).

**A state assignment once after the if/else.** With `state = N;` in each arm, cse turns an equal
constant into `state`'s register (an extra `$s`/`$fp`), and sched1 moves the store above the
others; the ROM has it in the `j` delay slot after all the stores (`FrontEnd_MenuUpdate`).

**`const` on a pointer read through.** It marks the reads unchanging, so cse keeps a loaded
char across a store to the pointer's own stack slot (address taken by `va_start`) and sched
hoists the load above it. When the ROM re-reads after the store, the pointer was not `const`
(`sprintf`).

**Chained stores go innermost first.** `a = b = c = d = x;` stores `d`, `c`, `b`, `a` in that
order (`Camera_SetMode`).

**A `mult` or `addu` with a constant in a register.** The source used locals initialised in
another block (function-scope `s32 baseY = 145; s32 lineH = 10;`): cse folds constants only within
a block, so `mult`/`addu` keep a register, which reload rematerializes into `$t0`. Loops written
`baseY + i * lineH` still strength-reduce into the ROM's row registers (`Dialog_Update`).

**`x *= -1` on an `s16` field.** It gives the ROM's `lh`; `x = -x` narrows the negate to HImode
and gives `lhu` (`Dialog_Update`).

**A loop-hoisted global address in the wrong prologue order.** Two set-once `$s` values come out
in source order, except that loop.c inserts a hoisted global address at the end of the entry
block. Routing the global through a local (`char *tmp = gDialogTextTmp;`) makes it an ordinary
set-once variable (`Dialog_LayoutText`).

**`beql` with a store in its delay slot.** When the ROM has `beql x, $zero, L; sw ...` and ours
`bnez; nop; j L; sw`, write `if (x != 0) { other code } else { store; }`: the other code falls
through and reorg turns the else arm into the `beql` (`Audio_ThreadMain`, `Sector_Load`).

**Shared code in another variable's register.** When code that ours shares through a `goto`
uses one variable's register and the ROM's uses another's (cse substitutes `val` for
`obj = (Object *)val` inside each case), the source had a copy per path, merged by jump2
(`Audio_ThreadMain`).

**A block-scope array's stack slot.** An unused array declared in a block gets its slot when the
block is expanded, an addressed scalar (`&msg`) only at its first `&`. When the ROM puts the
scalar lower, declare the array in a block opened after that use (`Audio_ThreadMain`).

**A two-case `switch` or an if/else-if.** They lay out differently, down to a loop's pointer
registers (`Sector_Load`).

**The order of constant assignments decides `$s` registers.** When two pseudos tie for
`$s7`/`$fp`, reordering the assignment statements can fix it where shuffling the declarations
does not (`Dummy_Hit`: `radiusY = 500; radiusZ = 150; radiusX = 150;`).

**Which `return` stub cross-jumping keeps.** jump2 merges identical `return X` stubs into the
latest one, and deletes an earlier stub only if it follows a code label
(`find_cross_jump(insn, target, 2, ...)` in jump.c). An else-branch `return` is mergeable; an
inline `if (c) return X;` after a conditional branch is not, though it can be the one kept.

**A float result in `$f0` across branches.** Compute into one function-scope variable, apply the
last step in place (`r = K - r;`) and return once: the variable is then a global pseudo set by
the last operation of each branch and gets `$f0`, and a constant used in the step stays
block-local. Returning from each branch, or keeping a constant in the variable across the
computation, moves it to `$f2` (`atanf`).

**Per-axis results in scalars.** gcc 2.7 never keeps a local array in registers: `s32 v[3]` adds
stack loads and stores where the ROM has registers (`ska_decode_key`: about 1300 rows).

**A variable-width bit reader with a jump table.** A macro with `switch (n)` and a constant mask
per case folds to one case for a constant width and gives a jump table, inline at each use, for
a variable one (`ska_decode_key`'s nine tables).

**cse substitutes a variable for an equal constant.** After `reach = 300;`, stores of 300 use
`reach`'s register and add references that can win it a saved register. Writing the stores first
keeps them on their own constant; a sign is the ROM loading the same constant into two registers
(`Hercules_ScanContacts`).

**A float variable used in another block.** When the ROM's operation writes a register different
from its dying input (`sub.s $f4, $f2, $f0` where ours ties into `$f2`), the source variable was
global: reusing a function-scope float from elsewhere stops local-alloc tying it (`Serena_Update`).

**`x * 19` as `(x << 4) + ((x << 1) + x)`** is the source `x * 16 + x * 3` (`Serena_Update`).

**Per-case copies that jump2 merges behind a new label.** When the ROM keeps identical per-case
tails apart but shares one block among them, put the shared code inline in each case (a macro
such as `QUEUE_SHADOW()`): jump2 merges the copies behind a new label, and jumps to a new label
are not cross-jumped with each other, so the code before them stays one per case
(`ModelActor_Draw`). The case order in the source follows the ROM's block order.

**A loop the ROM does not rotate.** When nothing follows the loop, the source was
`for (;;) { if (end) return; ... }`: a `break` (or a `while` condition) is a loop exit that
stmt.c rolls to the bottom and jump.c copies in front of the loop; a `return` is not
(`Mojo_LoadLevel`).

**One `$s` register for unrelated values.** A camera distance, a fade distance and a loop counter
in the same `$s0` were one source variable (`ModelActor_Draw`'s `i`).

**A constant rematerialized inside a loop.** `addiu $t1, $zero, K; addu $a0, $t1, $sN` in a loop
is a local set to `K` before the loop: cse does not carry it in, the pseudo gets no register, and
reload rematerializes it (`Mojo_LoadLevel`'s `slotBase`). A second `$s` register holding a copy
of a pointer, used only after some joins, is a `p = ptr;` copy at the start of the case.

**A parameter loaded late in the prologue.** When the ROM loads a stack argument after the first
body load, the source copied it into a local declared last (`s32 pushOther = pushArg;`,
`Warrior_Collide`).

**A parameter copied to a stack slot at entry.** `lw $t0, <incoming arg>; sw $t0, <slot>` in
the prologue is a local initialised from the parameter (`s32 pushOther = push;`) and modified
later. A modified parameter itself stays in its incoming slot.

**Temporaries of a repeated macro at function scope.** A macro expanded many times that declares
its own block locals (a bit count, a shift) gives each expansion its own pseudo with a modest
global-alloc priority. Declared once in the caller, the expansions share one pseudo: the refs add
up, `floor_log2(refs)` jumps, and the variable is allocated ahead of long-lived values such as a
stream pointer. `ska_decode_key`: `left`/`shift` of `SKA_READ`, 360 refs over 1062 insns (2.71)
against 40 over 118 (1.69) per copy; both must be function-scope (only `shift`: 218 rows). Sign:
every expansion's temporary sits in the same register in the ROM.

**A test written the other way round for a plain branch.** reorg fills a branch's delay slot from
the fall-through without annulling, and from the branch target with an annulled (`...l`)
branch. When the ROM has `bne`/`beq` with a useful slot insn where ours has `bnel`/`beql`, negate
the test and swap the arms, so the slot insn comes from the fall-through; reorg then also turns
`beq` + `j` into the ROM's `bne` (`Player_ChooseAttack`).

**A global store between two reads keeps the reload.** In this compiler's cse any store to memory
invalidates every varying-address memory entry, so a store to a global scalar between two reads
of `p->f` keeps a second `lw`. sched does not order a fixed-address scalar store against an
in-struct load, so the store still sinks to its ROM place (`Player_Switch`: the `sSwitch*` stores
before `sSwitchOldType = player->vid`).

**A dead address computation that moves a symbol load.** When a global array's address
(`lui`/`addiu`) and an `x + 1` that feeds both a store and the next index swap `$a` registers,
and ours loads the array address right after the add, assign a pointer from the array
(`row = arr[x];`, never read) before the increment. cse reuses that address register for the
next access, flow deletes the rest of the dead statement, and the address is born earlier, so
local-alloc ranks it lower. A bare unused `p = arr;` is deleted by the first jump pass and does
nothing. Single-statement forms cannot do it: a struct copy's left side evaluates the index's
side effects first and loads the array address last (`ModelActor_Draw`,
`ModelActor_DrawAttached`, `EXPORT_NODE`).

**A constant in an `$s` register set before calls.** When the ROM keeps a compare constant in an
`$s` register set just before its test (often in a delay slot), assign it to a local before the
calls of the same block. Flow counts the calls it crosses, so global-alloc gives it a callee-saved
register, and sched1 moves the dependence-free `li` down to the test. Assigned at the test it
gets an `$a`/`$v` register; a declaration initialiser leaves the `li` at entry or gets it
rematerialized (`Dialog_Update`: `playerFace = 28;`).

**Struct copies through `__builtin_memcpy`.** `__builtin_memcpy(&dst, &src, sizeof(src))`
instead of `dst = src` computes the destination as a value: the constant part is loaded before an
index product, and a `sym+off` left in a register after the copy loop serves cse's related-value
rewrite of a later `&array[i]` (`addiu $aX, $sY, -off`). Worth trying wherever the TU already
needs `__builtin_memcpy` (`Save_WriteSlot`: both copies needed; the camera one alone leaves 12
rows).

**An unused 8-byte stack slot: an orphan pseudo.** A frame 8 bytes larger than ours with one
untouched slot after the used spill slots is a pseudo that kept its reference count after combine
deleted all its insns. regclass sees no costs and prints "ST_REGS or none" in the `-dl` dump,
global cannot allocate it, and reload gives it a slot; slots go in pseudo order, so it lands
after the used ones. combine leaves one when a 3-insn combine re-emits its first insn as
`newi2pat` (the refs are only zeroed when i2 is eliminated, `combine.c` ~2306), when a dead
note finds no home and becomes `(use (reg P))`, or when it deletes the last read of a register
that is live at the function's start (read before any set): it never zeroes the refs of those
(`combine.c` ~2311). Producers seen on this compiler:
- a `for (i = 0; i < n; i++)` with a variable `n`: the copied entry test, `i = 0` and the branch
  fold into `blez n`, and the `slt` temp is orphaned;
- partial assignment of a 2-byte union (a `Swap16` byte swap): unions keep HImode where
  `u16`/`s16` locals are promoted to SImode, and the extension temps are orphaned;
- an `(s16)` view of a halfword load whose register is reused (also turns `lhu` into `lh`);
- two indexed stores to one array symbol in a block (the symbol register gets the USE);
- a never-assigned narrow local read once in a value combine proves constant: `u8 unset;` ...
  `x = unset >> 8;` (`Mojo_LoadLevel`). Declare it after the spilled locals so its slot comes
  last. A plain uninitialised read also gives the frame but loads the slot; `u & 0` folds before
  flow and does nothing.

**String literals and `.rodata` order.** cc1n64 emits a literal used by two functions once, at
its first use; a `static const char[]` is emitted at its definition, after any jump table of an
earlier function (`Save_ReadFile`/`Save_WriteSlot`: "HERCULES" then the jump table).

**Bytes loaded apart from their shifts.** When the ROM loads packed bytes into their own
registers and shifts them into others, the bytes were variables used in more than one block
(here shared by two switch cases). local-alloc ties an output only to a dying input that is local
to one block, and loads into pseudos set more than once lose sched's birthing priority, so they
stay in statement order (`Model_Convert`, `Model_ConvertMode2`: `b0..b3`).

**A parameter copied late in the prologue.** When the ROM copies a later parameter into its `$s`
register before an earlier one, the earlier one is a local initialised from the parameter
(`ModelHeader *model = rsp;`) after the other's initializer: sched2 breaks the prologue's
priority ties by LUID (`Model_Convert`, `Model_ConvertMode2`).

**A value rounded in its own register.** `addiu $a1, $a1, 3; andi $a1, $a1, 0xFFFC` is
`v += 3; v &= 0xFFFC;` on the variable; `v = (v + 3) & 0xFFFC` computes into a temporary
(`Model_Convert`).

**A `$s` swap moved by a third variable.** global-alloc takes pseudos in priority order, so
shortening another variable's live range can change which of two swapped variables is placed
first (`Model_ConvertMode2`: `stCmd` two insns shorter fixed `arg`/`args`).

**Raising a variable's priority with references in other blocks.** global-alloc's priority is
`floor_log2(refs) * refs / live_length`, so crossing a power of two in refs can flip an order the
live lengths cannot. References in blocks where the pseudo is otherwise dead (a branch that sets
the variable and uses it at once) add refs and almost no live length (`DrawTrailEffect`: the two
clear branches load `points` for their `memset`, 9 refs over 140 insns against `step`'s 4 over
43; one branch alone gives 7 refs and no change).

**A missing final return.** When a path branches straight to the epilogue with a `nop` in the
slot and `$v0` holds a value just loaded and tested against 0, the original fell off the end of
the function there. No C `return` gives that: cse folds the tested value to the constant, and
jump2 merges the result with another `return 0` stub (`Dummy_Hit`, like `Serena_TakeHit` and
`Obj_BumpActors`). Document the path in the function comment.

**local-alloc with three quantities in a block.** The sort for exactly three quantities compares
quantity numbers instead of sorted positions (`qty_compare (1, 2)`), so adding or removing one
block-local pseudo can swap a `$v0`/`$v1` choice that two quantities would settle by priority
(`Dummy_Hit`).

## Open problems

These are recurring differences without a recipe yet. They are the most valuable targets,
because one solution would apply to several functions.

- **Float register reuse.** The ROM reuses a dead literal's `$f` register. In `AmbientParticle_Fall` this came from reused local variables
  (see "Float locals reused for intermediates" above); in `Fire_Create` from a quotient computed
  into a block-local register, and in `Satyr_Stranded` from a copy of the closing statement in
  one arm (both in "Identical arms that jump2 merges" above).
- **Saved-register limits in the Contact/Collide family.** Solved ("Constants assigned on
  every path" above): `Witch_Contact`, `Harpy_Contact`, `Wolf_Contact`, `Satyr_Collide` and
  `Minotaur_Collide` match, and `Cyclops_Collide` with the two recipes below.
  ParticleGen's argument 15 in `$v1` is solved ("A constant argument stored late"), and so is
  the knock-back `abs()` ("An in-place `abs`"): `Thief_Contact`, `Warrior_Collide` and
  `Cyclops_Collide` match.
- **Strength reduction.** Ours makes pointer induction variables where the ROM indexes with
  `i*4` / `i*0x20`. Solved for `NoteMenu_Draw`: a scalar global array indexed by a variable expands as `*(&a + i*4)`, so the symbol is
  hoisted and `&a[i]` becomes a pointer register; a struct field of an element (`a[i].f`) goes
  through `get_inner_reference` and keeps `%lo(sym)` with `i*4` as an offset register
  (`lui $at; addu $at, $at, $s3; lw %lo(sym)($at)`). An offset register that ours recomputes was
  computed twice in the source behind a label cse does not cross (an if/else join), and the two
  copies combine. A ROM `addiu $aX, $sY, -N` deriving a symbol from `sym+N` is cse's related-value
  rewrite: some access in the block put `sym+N` in a register (an address taken through a member
  at +N), where direct `a[i].f` stores fold the constant; `Save_WriteSlot` got it from
  `__builtin_memcpy` ("Struct copies through `__builtin_memcpy`").
