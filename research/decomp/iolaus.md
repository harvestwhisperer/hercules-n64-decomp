# src/game/player/iolaus — Iolaus (player types 3 and 4, model slots 3 and 4)

## Summary

The playable character of player types 3 and 4 and his idle (NPC) form. Proposed TU name:
**`src/game/player/iolaus`** (tentative). Evidence:

- **Name table**: `Dialog_LayoutText` expands `%CURRNAME` from `gPlayerNames[language * 5 + player->unk_10]`;
  entries 3 and 4 of every language are "Iolaus" (`Iolaus`, `Iolao`, `Iola\x83s`, `Iolus`,
  `KaIolaus`), 1–2 Hercules, 5 Serena. `unk_10` is the model slot = player type, and this TU's
  creators use slots 3/4 (`Iolaus_LoadPlayer`/`Iolaus_LoadModel` load model 0x5AB into slot 3 or 0x5AC
  into slot 4).
- **Models**: resources 0x5AB (1451) and 0x5AC (1452) both carry `io*` textures (`ioface`,
  `iohair`, `iobutt`, `iobootfr`, `iohndthm`, ...; 0x5AB adds `iobacklf`, `iochstlf`) and the
  nodes `!Bip01 Hair0..2`, `!Bip01 L/R Locks01/02`.
- **Dialogs**: the TU's only strings are `"DLIOLAS_THRACE"`, `"DLIOLAS_VINES"`, `"DLIOLAS_NOVINES"`;
  the `.data` table `gIolausDialogs` (dialog of the idle form per area, like `gSerenaDialogs`) points at
  them (area 0: NOVINES, 1: VINES, 2–6: NOVINES, 7: THRACE). In area 0x2E the idle form picks VINES when
  `gDialogVars+0x6C == 3`, else NOVINES.
- **Player type 3–4 update**: `Pause_Update` accepts START only while the player's `unk_170` is
  `Iolaus_Update` (types 3–4), `Hercules_Update` (1–2) or `Serena_Update` (5).

Structure (ROM order), the same as `src/game/player/serena` with Iolaus-specific parts: trail cleanup and
destroy handler; resource loading (player animations + model, model only); idle form (create /
convert / update); player form (create / convert, each with three trail effects); death; the
animation-driven movement; combo continuation; attack input; actions; jump; main update; sector
change; collision scan; hit taken; the locked-control update; walk path and its setup; footsteps.

Iolaus fights with a staff: a three-hit combo B → B → B (`0x85`→`0x86`→`0x87`→`0x88`, action
states 1–7, next hit accepted in a frame window), a spin attack on C-left (`0x89`), a jump attack
for 130 health with B while jumping (`0x8A`), and the A attack `0x93` (A while moving into an
enemy, or at a type 0x23 object). Each attack swings one of
three trail effects (`TrailEffect_Create` along exported model node 28, `gIolausStaffMtx`): `unk_78`
(0..2500 high), `unk_84` (0..5000), `unk_7C` (2500..5000). C-down guards (`0x8D`, `unk_50 = 1`,
hits cost 10 health) and with the stick dodges backward/left/right (`0x8E`–`0x90`, recover
`0x91`). A at a vine (object type 0x22) grabs it: climbing (`unk_48 = -1`, `unk_5C` height up to
`unk_60`, animations `0x7F` hold, `0x80` up, `0x81` down, `0x82` over the top). He swims
(`0x8B`/`0x8C`). Knocked down `0x76`/`0x77`, getting up `0x83`/`0x84`, stagger `0x78`, death
`0x74`/`0x77`.

Animations (slots of `Iolaus_LoadPlayer`/`Iolaus_LoadModel`): 0x73 idle, 0x74 death, 0x75 fall/jump
loop, 0x76/0x77 knocked down, 0x78 stagger, 0x79 jog, 0x7A jump, 0x7B land, 0x7C run, 0x7D walk,
0x7E (shared), 0x7F–0x82 vine, 0x83/0x84 get up, 0x85–0x88 combo, 0x89 spin, 0x8A jump attack,
0x8B/0x8C swim, 0x8D guard, 0x8E–0x90 dodge, 0x91 recover, 0x92 NPC idle, 0x93 dash attack.

Player object fields used here (in addition to Serena's list): `unk_40` action state (1–6 combo,
7 busy, 9 dodge/vine, 10 hold pose, 11 no animation step), `unk_48` −1 climbing, `unk_50` guarding,
`unk_58` combo blocked, `unk_5C`/`unk_60` vine height / top, `unk_78`/`unk_7C`/`unk_84` trail
objects, `unk_88` raw stick magnitude (0..82), `unk_90` 2 (Serena 1), `unk_9C` fell/vine flag,
`unk_D8`/`unk_DC` sound cooldowns, health 1500, knock-down at 175 accumulated damage (Serena 300).

Data owned: `.rodata` the three `DLIOLAS_*` strings, float pools, jump tables, `"DLOBJ_%s_%d"`,
`"Camera index: %d referes to invalid path.\n"`, the walk-path points of areas 0x2E
(`D_80005564`..`D_80005594`, 5 points) and 0x3C (`sIolausDemo2Path`, 14 points); `.data`
`gIolausDialogs` (dialog per area), `sIolausStepAPlayed`/`sIolausStepBPlayed` (footstep flags); `.bss` `gIolausPaths`
(three walk paths, `WalkPath[3]`).

## Object views (ObjectVars)

`include/types/vars_player.h`: `vars.iolaus` (`IolausVars`, the player form) and `vars.iolausNpc`
(`IolausNpcVars`, type 0x2A). Old → new: `unk_2C` attackChoice, `unk_30` flashStep, `unk_34`
interactIcon, `unk_3C` magicMode (only cleared), `unk_40` actionState (the `(s32)` casts are gone),
`unk_44` stickSpeed, `unk_48` groundState, `unk_50` guarding (`PlayerVars.busy`), `unk_54`
lockTarget, `unk_58` comboBlocked, `unk_5C` move.climb.height or move.path, `unk_60`
move.climb.top, `unk_68` knockdownDamage, `unk_70` knockedDown, `unk_78`/`unk_7C`/`unk_84`
trailBase/trailTip/trailFull, `unk_80` sector, `unk_88` stickMag, `unk_8C` pathPoint, `unk_90`
attackerSlots, `unk_9C` landing.fell / landing.climbSurface. NPC form: `unk_54` range, `unk_6C`
trigger, `unk_80` landed. Evidence: the field list in the summary above and the code. Other
objects: trails `vars.trail.command`, push block `vars.pushBlock` (`pushRequested`, `pushDelay`,
`pushHeading`), climbable `vars.climbable` (`height`, `surface`), readables `vars.readable`, GENOBJ
cameras `vars.genObjCamera`, floor surface `vars.surface.color[]`, Cyclops `vars.cyclops.wakeState`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Iolaus_DestroyTrails` | destroys the three trail objects (`unk_78`, `unk_7C`, `unk_84`) | `Iolaus_Destroy`, `Iolaus_InitNpc` | matching | `Iolaus_DestroyTrails` (tentative) |
| `Iolaus_Destroy` | destroy handler: trails, then `ModelActor_Destroy` | `destroy` of the player form | matching | `Iolaus_Destroy` (tentative) |
| `Iolaus_LoadPlayer` | alloc tag 7: 30 player animations, then as `Iolaus_LoadModel` | `tu_0A450/Area_Enter`, `Player_Switch` | matching (us, PAL `RES()`) | `Iolaus_LoadPlayer` (tentative) |
| `Iolaus_LoadModel` | alloc tag 1: model 0x5AB (slot 3) or 0x5AC (slot 4), animations 0x73, 0x92, 0x7E | `level/Cave_InitScripts`, `Thrace_InitScripts` | matching (us, PAL) | `Iolaus_LoadModel` (tentative) |
| `Iolaus_CreateNpc` | create the idle form (type 0x2A) in slot `slot` with the area's dialog trigger; dialog camera `gDialogCamTargets[1]` | `level/Cave_InitScripts`, `Thrace_InitScripts` | NON_MATCHING: int→float conversions (actor-creator issue) | `Iolaus_CreateNpc` (tentative) |
| `Iolaus_InitNpc` | the same on an existing object (trails destroyed first) | `tu_0A450/Player_Switch` | NON_MATCHING: same | `Iolaus_InitNpc` (tentative) |
| `Iolaus_NpcUpdate` | idle update: distance cull, land once, face the player, animation 0x92 | `unk_170` of the two above | matching | `Iolaus_NpcUpdate` (tentative) |
| `Iolaus_Create` | create the player form (type 0xD, `unk_170 = Iolaus_Update`, health 1500, trails, paths) | `tu_0A450/Area_Enter` | NON_MATCHING: −1 constant / slot stores scheduled differently (as `Serena_Create`) | `Iolaus_Create` (tentative) |
| `Iolaus_Init` | the same on an existing object | `tu_0A450/Player_Switch` | NON_MATCHING: one float load scheduled earlier (3 insns) | `Iolaus_Init` (tentative) |
| `Iolaus_Die` | death: animation 0x74/0x77, fall, fade sfx/music/model, free tag 7, trails, `GameOver_Update` | `Iolaus_Update` | matching | `Iolaus_Die` (tentative) |
| `Iolaus_AnimMove` | movement driven by animation frame: combo steps/turn/hop, ledge climb, vine climb by stick, dodges | `Iolaus_Update` | matching | `Iolaus_AnimMove` (tentative) |
| `Iolaus_ComboNext` | combo continuation (state 2/4/6 → next hit, face nearest enemy) | `Iolaus_Update` | matching | `Iolaus_ComboNext` (tentative) |
| `Iolaus_Attack` | attack input (spin, dash, jump attack, first combo hit); returns busy | `Iolaus_Actions` | NON_MATCHING: final `unk_48 != 1` test (11 insns) | `Iolaus_Attack` (tentative) |
| `Iolaus_Actions` | actions: guard/dodge, attacks, grab vine / use type 0x23, lock-on mark, movement animations | `Iolaus_Update`, `tu_0A450/Player_Land` | matching | `Iolaus_Actions` (tentative) |
| `Iolaus_Jump` | jump: R, vel 3800, gravity 11500 − 475 while jumping, none climbing; p2000 L high jump 7600 | `Iolaus_Update`, `tu_0A450/Player_Slide` | matching (us, p2000) | `Iolaus_Jump` (tentative) |
| `Iolaus_Update` | main player update (see the code comment) | `unk_170` (Create/Init/WalkPath); `tu_0A450/Player_GiveControl`, `Player_Slide`; tested by `Pause_Update` | matching | `Iolaus_Update` (tentative) |
| `Iolaus_UpdateSector` | sector change (as `Serena_UpdateSector`; `ModifyCamera(0)`) | `Iolaus_Update` | matching | `Iolaus_UpdateSector` (tentative) |
| `Iolaus_ScanContacts` | collision scan: staff hit boxes per attack frame window, contact handlers, guard, interaction icon (0x10/0x11 vine/0x12/0x15) | `Iolaus_Update` | NON_MATCHING: 2 constant loads + 2 range tests not cross-jumped | `Iolaus_ScanContacts` (tentative) |
| `Iolaus_TakeHit` | hit taken: stagger 0x78 / knocked down at 175 (0x76/0x77) | `Iolaus_ScanContacts`, `tu_56610/Arrow_Update`, `tu_0A450/Obj_HitPlayerInRange`, `tu_7A8B0/ParticleGen_UpdateShots` | matching | `Iolaus_TakeHit` (tentative) |
| `Iolaus_LockedUpdate` | update with the controls locked (trails fade, idle, floor) | `tu_0A450/Player_TakeControl` (as `unk_170`) | matching | — |
| `Iolaus_WalkPath` | walk the scripted path (anim 0x7C, speed 0x668) | `Iolaus_UpdateSector`, `Iolaus_InitPath`; `tu_0A450/Area_Enter`, `Player_WarpTo`, `Player_GiveControl`, `Warp_Update` | NON_MATCHING: float regs, camera-call arg order (as `Serena_WalkPath`) | `Iolaus_WalkPath` (tentative) |
| `Iolaus_InitPath` | walk paths per area (0x2E: 3 paths; 0x3C: 14 points, starts walking) | `Iolaus_Create`, `Iolaus_Init` | matching | `Iolaus_InitPath` (tentative) |
| `Iolaus_Footsteps` | footsteps by surface and animation (5000), vine (0x24/0x31), swim splashes | `Iolaus_Update`, `Iolaus_WalkPath` | C matches; kept `INCLUDE_ASM` (see the .rodata boundary below) | `Iolaus_Footsteps` (tentative) |

Totals: 23 functions, 15 matching, 8 under `NON_MATCHING` (one of them, `Iolaus_Footsteps`, matches
but cannot be enabled until the `.rodata` boundary moves). Readable C for all.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/player/iolaus` | `src/game/player/iolaus` | tentative | `%CURRNAME` table types 3–4 = Iolaus; `io*` textures of models 0x5AB/0x5AC; `DLIOLAS_*` dialogs |
| `Iolaus_DestroyTrails` | `Iolaus_DestroyTrails` | tentative | destroys `unk_78/7C/84` (trail objects from `TrailEffect_Create`) |
| `Iolaus_Destroy` | `Iolaus_Destroy` | tentative | player form's `destroy` |
| `Iolaus_LoadPlayer` | `Iolaus_LoadPlayer` | tentative | as `Serena_LoadPlayer` |
| `Iolaus_LoadModel` | `Iolaus_LoadModel` | tentative | as `Serena_LoadModel` |
| `Iolaus_CreateNpc` | `Iolaus_CreateNpc` | tentative | type 0x2A, dialog trigger |
| `Iolaus_InitNpc` | `Iolaus_InitNpc` | tentative | same on an existing object |
| `Iolaus_NpcUpdate` | `Iolaus_NpcUpdate` | tentative | its `unk_170` |
| `Iolaus_Create` | `Iolaus_Create` | tentative | type 0xD player object |
| `Iolaus_Init` | `Iolaus_Init` | tentative | same on an existing object |
| `Iolaus_Die` | `Iolaus_Die` | tentative | death update |
| `Iolaus_AnimMove` | `Iolaus_AnimMove` | tentative | velocity per animation frame |
| `Iolaus_ComboNext` | `Iolaus_ComboNext` | tentative | states 2/4/6 → next combo hit |
| `Iolaus_Attack` | `Iolaus_Attack` | tentative | attack buttons |
| `Iolaus_Actions` | `Iolaus_Actions` | tentative | as `Serena_Actions` |
| `Iolaus_Jump` | `Iolaus_Jump` | tentative | as `Serena_Jump` |
| `Iolaus_Update` | `Iolaus_Update` | tentative | player `unk_170` for types 3–4 |
| `Iolaus_UpdateSector` | `Iolaus_UpdateSector` | tentative | as `Serena_UpdateSector` |
| `Iolaus_ScanContacts` | `Iolaus_ScanContacts` | tentative | as `Serena_ScanContacts` |
| `Iolaus_TakeHit` | `Iolaus_TakeHit` | tentative | as `Serena_TakeHit` |
| `Iolaus_WalkPath` | `Iolaus_WalkPath` | tentative | as `Serena_WalkPath` |
| `Iolaus_InitPath` | `Iolaus_InitPath` | tentative | as `Serena_InitPath` |
| `Iolaus_Footsteps` | `Iolaus_Footsteps` | tentative | as `Serena_Footsteps` |
| `gIolausDialogs` | `gIolausDialogs` | tentative | per-area `DLIOLAS_*` names (as `gSerenaDialogs`) |
| `gIolausPaths` | `gIolausPaths` | tentative | walked by `Iolaus_WalkPath` |
| `D_80005564`..`D_80005594` / `sIolausDemo2Path` | `sIolausPath2E_*` / `sIolausPath3C` | tentative | path points of areas 0x2E / 0x3C |

## Proposed atlas changes

- **`.rodata` boundary tu_66C50 / tu_6BA50**: this object's `.rodata` ends after `27.0f` at
  `D_800056D0` (us/p1999 0x800056D4, p2000 0x800056DC, PAL 0x80005704); the `DLHERC_*` strings from
  0x800056E0 (p2000 0x800056E0, PAL 0x80005710) are referenced only by tu_6BA50's `.data`
  (`0x800B6A18` → 0x800056EC, `0x800B6A88` → 0x800056E0) and start 16-aligned (12 bytes of pad in
  us, 4 in p2000: an object boundary). Proposed: new label `D_800056E0` (owner `src/game/player/hercules`;
  us/p1999 800056E0, p2000 800056E0, PAL 80005710), tu_6BA50's `.rodata` cut there, `D_800056D0`
  size 4. Then remove the `NON_MATCHING` guard of `Iolaus_Footsteps` (its C matches; its `27.0f`
  literal replaces the stub).
- `D_80004FE0` size 0x10 (done by `gen_c --typed`).
- `gIolausDialogs`: `char *[]`, 0x104 bytes up to `sIolausStepAPlayed` (65 entries, or 64 + an unused word).
- `gIolausPaths`: `WalkPath[3]` (0x150); labels `gIolausPaths+0x4`..`gIolausPaths+0xFC` are inside it.
  Area 0x3C's 14 points run from path 0 into path 1 (inside the array, harmless).
- `D_80005564`, `D_80005570`, `D_8000557C`, `D_80005588`, `D_80005594`: `Vec3f` (size 0xC each,
  static); `sIolausDemo2Path`: `Vec3f[14]` (0xA8; labels `sIolausDemo2Path+0xC`..`sIolausDemo2Path+0x9C` inside it, no longer
  emitted).
- `Object`: `unk_40` is used signed here (`(s32)` casts for `> 0` / `< 11` / `> 0` tests that the ROM
  does with `slti`/`bgtz`/`blez`): proposed `s32` instead of `u32` (check the sound-emitter users).
  `unk_78`, `unk_7C`, `unk_84`: `Object *` (trails); `unk_88` player stick magnitude; `unk_5C`/`unk_60`
  vine height / top (s32).
- `gDialogCamTargets+0x4` is `gDialogCamTargets[1]` (Iolaus' dialog camera target), written as an array element.
- `gIolausWallObject` (`extern Object *`): wall object touched this frame (`= gWallObject`); passed to
  `HitEffect_Create`.
- `Iolaus_Actions` is declared `s32` though it returns nothing: only an int-returning declaration
  keeps `$v0` live at the exit and reproduces the ROM's unfilled delay slot (see below).

Prototypes added to other headers: `tu_304C0.h` `Object *Obj_FindNearestInCone(Object *obj, s32 lo, s32 hi,
s32 range, s32 angle, s32 anyAngle)` (nearest object of types lo..hi within range in the view
cone; `anyAngle` falls back to the nearest outside it); `tu_7A8B0.h` `void HitEffect_Create(Object *obj,
Object *target)` (attack swing effect).

## Version differences

- `Iolaus_Jump` (p2000 +20 insns) is the flag block of `docs/version_diffs.md`; proposed wording:
  "`Iolaus_Jump` (Iolaus' jump): L sets the flag; a jump started with it has vertical speed 7600
  instead of 3800". Written with `#if defined(VERSION_P2000)`; matching in us and p2000. (In us the
  `1.0f` is used before `3800.0f`, so the statement order differs between the two branches.)
- `Iolaus_LoadPlayer`, `Iolaus_LoadModel`: PAL resource IDs (`RES(us, pal)`); animations −0x1E or −0x1F,
  models 0x5AB/0x5AC → 0x58C/0x58D.

## Toolchain / matching notes

- **A function that returns nothing but is declared `int`** (`Iolaus_Actions`): `$v0` stays live
  at the exit, so the scheduler does not put `li $v0, 0x91` into a branch delay slot (the ROM's
  `nop`). Declaring it `s32` without a return value matched the whole function.
- **Case tree with an out-of-line test** (`Iolaus_Update`, animation step): the ROM tests
  `unk_40 < 11`, then `> 0` (to the climbing code), and puts `== 11` before the climbing code.
  Only explicit gotos reproduced it: `if (x < 11) { if (x > 0) goto climb; goto loop; }
  animDone = FALSE; if (x == 11) goto animated; goto loop;` — the store before the test gives the
  ROM's `beq` with the store in its delay slot. A `switch` with `case 1 ... 10` / `case 11` puts
  the range node at the root (2-node lists are not rebalanced).
- `if (a == 0 && b == 0 && c == 0) { ... } else { x = 0; }` gives three `bnel` with the store in
  each delay slot; the `!=` / `||` forms end with `beqz` + `j`.
- `Object.unk_40` is `u32`: compares and switches on it need `(s32)` to get `slti`/`blez`/`bgtz`.
- Code repeated in each branch (the combo tail of `Iolaus_ComboNext`, the `AngleApproach` calls of the
  turn, the `ModelActor_SetAnim` calls of `Iolaus_TakeHit`) is cross-jumped by the compiler into one
  call; write it in each branch.
- `obj->unk_5C += gDeltaTime * 128.0f` per statement (no temporary) gives the ROM's float register
  order in `Iolaus_AnimMove`.
- Scan (`Iolaus_ScanContacts`): the stack layout matched after declaring `end, best, sel, health,
  knockDown, arg8, canBlock, bonus` first, a separate `first` for `Obj_First`, and the hit-box
  constants stored to `range[]` before `reach`. Writing the 0x22 / other range tests as one block
  with a `goto` into it (`limit` variable) gets to 8 instructions; kept the readable form.
- `Iolaus_InitPath`: the path points must be separate `static const Vec3f` objects (array elements
  of one table are not CSE'd the same way); they are emitted in definition order.
