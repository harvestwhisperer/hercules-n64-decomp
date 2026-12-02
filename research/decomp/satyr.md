# src/game/actors/satyr — decompilation notes

## Summary

An archer enemy (object type 0x1B) driven by a small state machine, and the arrow projectile
(object type 0x4A) that both this enemy and the player's archer character (player type 5,
`tu_72FD0`) shoot. All 26 functions are in C; 17 match, 9 are `NON_MATCHING`.

Evidence:
- `mojo/actor_spawn` actor id 13 (`jtbl_800049E0[13]`) calls `Satyr_Create(x, y, z)`;
  `actor_type_load` case 13 loads model 1882 (0x75A) into slot 0x26 and the ska resources
  0x749–0x757 into ska slots 0x124–0x134 (the animations this TU plays: 0x124…0x134).
- Model 1882 (22 nodes, 26 textures): `Bip01 … HorseLink` bones (digitigrade legs), `!Bowstring`,
  `!Weapon`, and texture names `syfur`, `syhoof`, `syhoofbt`, `syhorn`, `sytail1/2`, `syface`,
  `syquiv`, `sybow`, `sybow2`, `bowstrng`, `Quivr3/4`: a horned, hoofed, furred archer with a tail,
  bow and quiver — most likely a satyr ("sy" prefix; inferred, no string names it).
- `"Unknown AI state:%d\n"` (`fatal_error`) in `Satyr_Update` for states outside 0..11.
- Arrow: `Arrow_Create` (enemy) and `Arrow_CreatePlayer` (player, called by `tu_72FD0`
  `Serena_Update`/`Serena_Actions` with aim -1/-2/-3 or 0) create type 0x4A objects from model
  slot 0x62 (`Obj_CreateModel(0x62)`); `Arrow_Update` is their update and dispatches a hit to the
  target type's collision handler: 0x15 `Minotaur_Collide`, 0x16 `Cyclops_Collide`, 0x18
  `Warrior_Collide` (ares), 0x19 `Thief_Contact`, 0x0F `Wolf_Contact` (tu_54760), 0x1E
  `Dummy_Hit`, 0x1B this TU's `Satyr_Collide`, 0x10 `Witch_Contact`, 0x11
  `Harpy_Contact`; the player (type 0x0D) takes `Obj_TakeDamage(arrow, player, 50)` and then the
  character's own hit reaction (`Hercules_TakeHit` types 1–2, `Iolaus_TakeHit` 3–4, `Serena_TakeHit` 5);
  types 0x1C/0x1D get `Obj_SubtractHealth(obj, 50)` and the enemy health bar `gEnemyHealthBar`.
- Sound effects (bank 0): 0x2D/0x2E bow creak during draw frames 20–24, 0x28/0x29 release
  (0x28 in camera mode 2 for the player), 0x2B/0x2C arrow impact; footsteps through
  `Satyr_Footsteps`.

State machine (`Satyr_Update`, state in `unk_3C`, each state returns the next):

| state | function | behaviour |
|---|---|---|
| 0 | `Satyr_Stand` | stand (0x12B) |
| 1 | `Satyr_Walk` | walk (0x134) along its heading at 350 while the player is far (class 1); leaving its sector (`unk_80`) it steps back and turns 90–180° (state 8 → 1), or state 11 |
| 2 | `Satyr_FacePlayer` | stand facing the player (class 2) |
| 3 | `Satyr_Charge` | run (0x131) at the player at 500 (class 3); off-sector → 6 or 11 |
| 4 | `Satyr_Shoot` | shoot (class 4): draw 0x126 at a random speed 0x80–0xC0, release 0x127 → `Arrow_Create` |
| 5 | `Satyr_BackOff` | too close (class 5): run along the player's heading; off-sector → turn around, 10, or 11 |
| 6 | `Satyr_ChargeBlocked` | as 3 with the standing animation |
| 7 | `Satyr_WalkInPlace` | walk on the spot |
| 8 | `Satyr_Turn` | turn to `unk_6C` (`AngleApproach` step 5), then state `unk_7C` |
| 9 | `Satyr_Freeze` | nothing |
| 10 | `Satyr_ShootClose` | shoot while class 5 |
| 11 | `Satyr_Stranded` | shoot while within 6000, else stand; never leaves (stranded off-sector) |

Distance classes (`Satyr_DistanceClass`, distance from `Obj_Distance(obj, player, 1, 1)`, a dead
player counts as 99999): < 1000 → 4, < 1700 → 5, < 5000 → 4, < 6000 → 3, < `sSatyrFaceRange` (6000,
so never) → 2, else 1. The limits are static `.bss` `sSatyrShootRange..sSatyrTooCloseRange`, set by
`Satyr_InitRanges` after every level load (`tu_0A450/Area_Enter`, which passes the area).

Object fields (archer): `unk_3C` state; `unk_6C`/`unk_7C` turn target and next state; `unk_58`
damage taken, -1/-2 sliding (knock-down away from / with the hitter's facing), -3 falling,
-4 getting up, -5 lying; `unk_68` frames; `unk_50` slide heading; `unk_70` knocked down by a
blow (`Satyr_Collide`'s `knockDown`); `unk_38` damage threshold for a knock-down; `unk_A0` set
by a dialog (skips one update); `unk_C8` index into `D_800BDA94` (1 dying, 2 dead); `unk_34`
counter index into `gSfxVolume`; health `unk_B4 = unk_B8 = 1` (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`). When `gSpawnAsDialogTarget > 0`
(set by `mojo/Mojo_SetProperty`, cleared by `Mojo_LoadLevel`) the creator stores the archer in
`D_800BCAD0` and `gDialogCamTargets+0x28` (no other users).

Arrow fields: `unk_64` target (NULL: nearest from `Obj_FindNearest(arrow, 14, 30, 1000, 1, 0)`
each frame, not `gBoss`); `unk_58` aim height above the target's origin (225 player types 1–4,
165 type 5, 0 types 0x1C/0x1D, else 230); `unk_68` hit radius (80, 250 for 0x1C/0x1D);
`unk_74` shooter; `unk_5C` stuck; `unk_60` frame fired (`gFrameCount`), 0 once stuck in a target;
`unk_6C`/`unk_70` target and arrow heading when it stuck (the arrow turns with the target);
`unk_78` trail effect (`ParticleGen_Create(12, …)`, player arrows only; `Arrow_Destroy` sets its
`unk_54` on destroy); `unk_8C` floor height (int). Gravity −550 only while untargeted. Hit test:
within 400 of the target, it takes the closest approach of this frame's step to the aim point
and hits within `unk_68`. Removed 60 frames after sticking in the ground or a wall (wall objects
of type 0x40 get `Spawner_Contact(wall, arrow, 50, 20, 1)`), 80 frames after firing, or when the
stuck-in target dies (`unk_B4 <= 0`, or player `unk_84` / `unk_70` set). A hit sets
`gAimGaugePitch = 0` (camera pitch) and `gAimPitch = -0x2000` (aiming pitch).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Satyr_InitRanges` | sets the distance-class limits (arg: area, unused) | `tu_0A450/Area_Enter` | matching | `Satyr_InitRanges` (tentative, low) |
| `Satyr_DistanceClass` | distance class of a distance (table above) | the state functions | matching | `Satyr_DistanceClass` (tentative) |
| `Satyr_Stand` | state 0 | `Satyr_Update` | matching | — |
| `Satyr_Walk` | state 1, walk/turn back | `Satyr_Update` | matching | — |
| `Satyr_FacePlayer` | state 2, face player | `Satyr_Update` | matching | — |
| `Satyr_Charge` | state 3, run at player | `Satyr_Update` | NON_MATCHING: class and heading swap `$s1`/`$s2` | — |
| `Satyr_Shoot` | state 4, shoot | `Satyr_Update` | NON_MATCHING: class and done flag swap `$s1`/`$s2` | `Satyr_Shoot` (tentative) |
| `Satyr_BackOff` | state 5, back off | `Satyr_Update` | matching | — |
| `Satyr_ShootClose` | state 10, shoot when close | `Satyr_Update` | NON_MATCHING: as `Satyr_Shoot` | — |
| `Satyr_ChargeBlocked` | state 6 | `Satyr_Update` | NON_MATCHING: as `Satyr_Charge` | — |
| `Satyr_Stranded` | state 11, shoot or stand | `Satyr_Update` | NON_MATCHING: one FP register in the atan2s arguments | — |
| `Satyr_WalkInPlace` | state 7 | `Satyr_Update` | matching | — |
| `Satyr_Turn` | state 8, turn | `Satyr_Update` | matching | — |
| `Satyr_Freeze` | state 9 | `Satyr_Update` | matching | — |
| `Satyr_Create` | create at (x, y, z): model slot 0x26, type 0x1B, priority 1, health 1, sizes 200/300/125, scale 16, `RenderState_Pack(1,1,0,3,0,0,1,0)`, state 1 | `mojo/actor_spawn` (id 13) | NON_MATCHING: int→float conversion scheduling (known creator issue) | `Satyr_Create` (tentative) |
| `Satyr_Update` | main update (`unk_170`): dialog/defeat checks, `Actor_OutOfRange` range check (dead player ≥ 6600), state dispatch, ground snap, `Obj_BumpActors(obj,100,100,100,100,0)`, footsteps | itself via `unk_170`; `tu_304C0` `Obj_Release`, `Carried_Update`, `Actor_SpellHitUpdate`; this TU | matching | `Satyr_Update` (tentative) |
| `Satyr_Defeated` | defeated: death animation (0x12D/0x12E if `Obj_CanMoveBack`/`Obj_CanMoveForward`, 7 in 8, else 0x124), thud (`Actor_PlayFootstep`) frames 18–23, fade, counters, destroy | `Satyr_Update`, `Satyr_KnockedDown`, `Satyr_Collide` | matching | `Satyr_Defeated` (tentative) |
| `Satyr_PlayHitSounds` | hit cry by player type (as `Minotaur_PlayHitSounds`) | `Satyr_Hurt`, `Satyr_KnockedDown`, `Satyr_Collide` | matching | `Satyr_PlayHitSounds` (tentative) |
| `Satyr_Hurt` | hurt (0x128) with hit effect, back to `Satyr_Update` | `Satyr_Collide` | matching | `Satyr_Hurt` (tentative) |
| `Satyr_KnockedDown` | knocked down: slide 0x12F/0x132 at 1200 (+500 vs player anim 0x14F), fall 0x12D/0x12E, get up 0x129/0x12A, lie 0x125 70 frames | `Satyr_Collide` | NON_MATCHING: obj and speed/done swap `$s0`/`$s1` | `Satyr_KnockedDown` (tentative) |
| `Satyr_Collide` | collision handler `(obj, other, range, maxDist, damage, arg5, pushOther, knockDown, arg8)`: push apart within 200/500/200 and 200 (`Vec3_Distance`), takes hits (`Obj_InHitArc(other, obj, arg8, 0x8000)`), dies / knock-down (`unk_58 >= unk_38` or `knockDown`) / hurt; returns 1 when hit | `tu_304C0` `Obj_BumpActors`, `Actor_SpellHitUpdate`; `Arrow_Update`; `tu_66C50/Iolaus_ScanContacts`, `tu_6BA50` `Hercules_ScanContacts`, `Hercules_Spells`, `tu_72FD0` `Serena_Actions`, `Serena_ScanContacts` | NON_MATCHING (6 edits, `$s` registers only): limits assigned in both arms of `if (obj->update != Actor_SpellHitUpdate)` (merged by jump2, the test deleted), declared first; nested distance test | `Satyr_Collide` (tentative) |
| `Arrow_Destroy` | arrow destroy callback: ends its trail, frees the slot like `Obj_Free` | `Arrow_CreatePlayer`, `Arrow_Create` (as `destroy`) | matching | `Arrow_Destroy` (tentative) |
| `Arrow_CreatePlayer` | player's arrow `(shooter, target, aim)` (returns it) | `tu_72FD0` `Serena_Update`, `Serena_Actions` | matching | `Arrow_CreatePlayer` (tentative) |
| `Arrow_Create` | enemy arrow `(shooter, target)` (returns it) | states 4, 10, 11 | matching | `Arrow_Create` (tentative) |
| `Arrow_Update` | arrow update (above) | arrows' `unk_170` | NON_MATCHING: store scheduling after a hit, `gAimGaugePitch` stored with `sw $zero` | `Arrow_Update` (tentative) |
| `Satyr_Footsteps` | footsteps: walk 0x130/0x134 frames 13/28, run 0x131 frames 6/18, range 3000 | `Satyr_Update` | matching | `Satyr_Footsteps` (tentative) |

## Proposed renames

Applied: the `Arrow_*` names. Not applied: `Satyr_*` and the TU name `satyr` (no string names the creature, and its `sy*` part names share the prefix of Serena's textures `sybow`/`syface`).

| old | new | status | evidence |
|---|---|---|---|
| `src/game/actors/satyr` (TU) | `src/game/actors/satyr` | tentative | archer model 1882 named `sy*` (horn, hoof, tail, fur, bow, quiver); also holds the shared arrow object |
| `Satyr_Create` | `Satyr_Create` | tentative | `actor_spawn` id 13; type 0x1B |
| `Satyr_Update` | `Satyr_Update` | tentative | main state; "Unknown AI state" |
| `Satyr_Defeated` | `Satyr_Defeated` | tentative | death animation, destroy |
| `Satyr_PlayHitSounds` | `Satyr_PlayHitSounds` | tentative | as `Minotaur_PlayHitSounds` |
| `Satyr_Hurt` | `Satyr_Hurt` | tentative | as `Minotaur_Hurt` |
| `Satyr_KnockedDown` | `Satyr_KnockedDown` | tentative | knock-down phases |
| `Satyr_Collide` | `Satyr_Collide` | tentative | collision handler, same signature as `Cyclops_Collide` |
| `Satyr_Footsteps` | `Satyr_Footsteps` | tentative | as `Minotaur_Footsteps` |
| `Satyr_DistanceClass` | `Satyr_DistanceClass` | tentative | returns the next state class from a distance |
| `Arrow_Destroy` | `Arrow_Destroy` | tentative | arrow `destroy` |
| `Arrow_Create` | `Arrow_Create` | tentative | type 0x4A projectile |
| `Arrow_CreatePlayer` | `Arrow_CreatePlayer` | tentative | player version (aim, trail, fov speed) |
| `Arrow_Update` | `Arrow_Update` | tentative | flight, hit, stick |

(If the coordinator prefers not to name the creature, `Archer_*` is the behaviour-only
alternative.)

## Proposed atlas changes

- `Thief_Contact` takes nine arguments: its frame (0x90) reads incoming `0xB0($sp)` (the ninth)
  for `Obj_InHitArc`, like `Cyclops_Collide`'s `arg8`; the arrow passes `(…, 0, 0, 1)`.
  `thief.h` declares eight and `thief.c` passes the eighth to `Obj_InHitArc`. Until fixed,
  `Arrow_Update` calls it through a nine-argument cast.
- `Satyr_InitRanges` takes the area (unused) — done in `tu_56610.h`.
- `gEnemyHealthBar` (`tu_0A450` `.bss`) is an `Object *` (created with `Obj_Create` in
  `EnemyHealthBar_Create`): the enemy health bar (`unk_58` enemy, `unk_5C`/`unk_60` health/max, `unk_64`
  frames shown). Added to `tu_0A450.h`.
- `gIconTable+0x6C` (`tu_0A450`): drop shadow texture resource (used by `src/game/gfx/ska`). Added to
  `tu_0A450.h`.
- `D_800BDA94` (`s32[]`, by `unk_C8`) and `gSfxVolume` (`s32[]`, by `unk_34`; also in thief, witch,
  harpy, tu_54760): per-level enemy flags/counters, owner unknown, declared locally.
- `gAimPitch`: aiming pitch, written by the arrow hit and read by `Arrow_CreatePlayer`.
- `D_80003EE8` is 18.0f (the last float of this TU); the npc `DLCHER_` strings after it are in
  the same `INCLUDE_RODATA` stub (`docs/roadmap.md` already lists it).
- Header prototypes added for callees: `tu_304C0.h` `Obj_FindNearest`, `Spawner_Contact`;
  `tu_0A450.h` `Obj_SubtractHealth`; `tu_66C50.h` `Iolaus_TakeHit`; `tu_6BA50.h` `Hercules_TakeHit`;
  `tu_72FD0.h` `Serena_TakeHit`; new `ares.h` with `Warrior_Collide` (ten arguments).

## Toolchain / matching notes

- `next = cond ? a : (b < k ? k : b)` with the call repeated (`Actor_OutOfRange` distance) matched
  only as a nested conditional; an if/else chain changes the cross-jump of the duplicated call.
- `obj->unk_8 + (guRandom() % 0x4000 + 0x4000)` (not `obj->unk_8 + 0x4000 + …`) gives the ROM's
  add order.
- Two `Audio_PlaySfxAt` calls in an if/else (cross-jumped) for 0x28/0x29; a variable becomes
  `sltu/negu/andi` store-flag code.
- Aim heights: `switch` with `case 1 ... 4:` (GNU range) and `case 5:` gives the ROM's
  `blez`/`slti 5`/`beq 5` tree; the 0x1C/0x1D test is `if (t >= 0x1E) … else if (t < 0x1C) …
  else …` (an `||` folds into a range test). In `Arrow_CreatePlayer` the same tree matched with gotos.
- `Arrow_CreatePlayer`'s aim `switch` matched only with the cases in order -1, -2, -3, default.
- The arrow's hit effect: one call per branch, and the effect's lifetime argument in a variable
  set in each branch, reproduces the ROM's cross-jumped call.
- The stuck-arrow `switch` needs three case groups (1–2, 3–4, 5) to get a jump table.
- Arrow creators: the `scale[] += 64.0f` lines before `unk_12C`/`unk_128` fix both the schedule
  and the `.rodata` constant order (64, 75, 150).
- Remaining register-allocation swaps (states 3/4/6/10, knock-down) resisted declaration order,
  inner-block declarations and CSE-based rewrites.

Version diffs: none (all 26 functions `same` in p1999, p2000 and PAL).

## Identification pass

- The `sy*` prefix is the archer's own: Serena's model (0x4B7) names its textures `hn*`
  (`hnskinsd`, `hnhoof`, ...: the hind) and borrows only `sybow`, `sybow2`, `syface` from it. With
  the horn, hoof, tail and fur textures this supports `satyr` (tentative; no text names it in any
  version's resources).
- `D_800BCAD0` is `gModelSlotObj[38]` (model slot 0x26) and `gDialogCamTargets+0x28` is `gDialogCamTargets[10]`; the C
  writes them as array elements.
- `sSatyrShootRange..sSatyrTooCloseRange`: the distance-class limits (atlas notes).
- Kill counter: `gSpawnGroupKills[unk_34 - 1]` (see `research/decomp/thief.md`).

## Object vars view

`vars.satyr` (SatyrVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create |
| 0x30 | flashStep | Satyr_Collide `unk_30 = arg5` |
| 0x34 | spawnGroup | Satyr_Defeated |
| 0x38 | knockdownDamage | Satyr_Collide |
| 0x3C | aiState | Satyr_Update `state = unk_3C; ... unk_3C = next` |
| 0x40 | wanderRadius | Satyr_Create only |
| 0x4C | hold | create 0; Satyr_Collide test |
| 0x50 | throwHeading | Satyr_KnockedDown |
| 0x58 | damageTaken | Satyr_KnockedDown |
| 0x68 | downTimer | Satyr_KnockedDown |
| 0x6C | turnTarget | Satyr_Walk writes, Satyr_Turn reads |
| 0x70 | skipDaze | Satyr_Collide `= knockDown` |
| 0x7C | stateAfterTurn | Satyr_Walk `unk_7C = 1`; Satyr_Turn `next = unk_7C` |
| 0x80 | sector | ObjectisInSector(obj, unk_80) |
| 0x84 | dropItem | create -1 |

`vars.arrow` (ArrowVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x54 | unk_54 | Arrow_Create/Arrow_CreatePlayer |
| 0x58 | aimHeight | toTarget[1] = target y + unk_58; also passed as particle height |
| 0x5C | stuck | Arrow_Update |
| 0x60 | fireFrame | `gFrameCount - unk_60 > 80` |
| 0x64 | target | `target = (Object *)arrow->unk_64` |
| 0x68 | hitRadius | `sqrtf(..) < arrow->unk_68` |
| 0x6C | targetRotY | stuck: `rotY = unk_70 + (target->rotY - unk_6C)` |
| 0x70 | rotYAtHit | as above |
| 0x74 | shooter | creators |
| 0x78 | trail | Arrow_CreatePlayer, Arrow_Destroy |
| 0x8C | floorY | Arrow_Update `gFloorY = unk_8C; .. unk_8C = gFloorY` |

Other objects: a player arrow's trail generator is stopped with `vars.pgen.spawnTotal = 1`
(ParticleGen_Update counts it down to state 3).

## Naming pass (remaining placeholders)

- `Satyr_ChargeBlocked` (tentative). AI state 6, entered only from
  `Satyr_Charge` when a step left its sector and the restored position is inside. Same code as
  `Satyr_Charge` with the standing animation 0x12B: while class 3 it keeps stepping at the player,
  restoring the position and staying in 6 while blocked; back to 3 once a step stays inside the
  sector, 11 if the restored position is outside, else the distance class.
- `Satyr_WalkInPlace` (tentative). AI state 7: loops the walk animation 0x134,
  no movement, returns 7. Unreachable: no state returns 7 except itself and `Satyr_Create` starts
  in 1.
- `Satyr_Freeze` (tentative). AI state 9: returns 9 and does nothing (no
  animation step, no movement). Unreachable like state 7.
