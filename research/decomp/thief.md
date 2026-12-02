# src/game/actors/thief — decompilation notes

## Summary

A thief enemy (object type 0x19, model slot 0x13): create function, the per-frame state callbacks
installed in `Object.unk_170` (main, hurt, knocked down, defeated), wander / approach / turn
helpers, its collision handler and footsteps. Same layout as the Minotaur TU (`minotaur.c`):
the wander, turn-to-player, footsteps and contact functions are near copies with other numbers.

Evidence:
- String `"5 Dinars stolen!"` (`.rodata` 0x80003C78), copied with a 17-byte `__builtin_memcpy`
  into the on-screen message buffer `gMessageText` by `Thief_Update` when the steal animation
  (0x114) reaches the player, together with `gItems[1][0] -= 5` (clamped at 0), message colour
  `gMessageColor[] = {0xFF, 0x30, 0x30}` and message time `gMessageTimer = 45`. `tu_304C0/Pickup_Contact`
  writes the same three globals with `sprintf(gMessageText, "%d Dinars", ...)` when dinars are
  picked up and adds to the same word, so `gItems[1][0]` (`gItems+0x18`) is the dinar count and
  `gMessageText`/`gMessageColor`/`gMessageTimer` are the pickup message. Both also update the effect
  object `gDinarEffect` (`unk_7C += 5`, `unk_80` = 0x5B on pickup, 0x85 on theft, position = player).
- The steal is skipped when the player is protected (`unk_84` for player types 1-2, `unk_70` for
  the others), and never tried in area 0x2D (`gCurrentArea`).
- `mojo/actor_spawn` actor id 8 (`jtbl_800049E0[8]`) calls `Thief_Create(x, y, z)`;
  `actor_type_load` case 8 loads model resource 424 (0x1A8) into slot 0x13 and the skas
  0x1E5, 0x1BE, 0x1AD, 0x1D6, 0x1AC, 0x1E4, 0x1B5, 0x1BA, 0x1AE, 0x1DB, 0x1B3, 0x1B4, 0x1BB, 0x1BC,
  0x1CF, 0x1D7, 0x1DA, 0x1BD into animation slots 0x104..0x115 (the animations this TU uses).
  Model 424 is a biped (`Bip01` rig, 17 nodes) with 21 textures named `ba*` (`baface`,
  `bachest`, `balegbk`, `babootsd`, ...) and `iohair`; "ba" may stand for "bandit" (unconfirmed).
- In area 0x2D the thief's aggro range is 20000 instead of 2000 and each one killed increments
  `gAresWaveKills`, which the Ares TU (`ares/Ares_SummonWaves`) resets and compares with 4 (waves of
  four), and `ares/Warrior_Defeated` increments the same way: the Ares arena spawns thieves as
  minions.
- `tu_304C0` installs `Thief_Update` as `unk_170` (`Actor_HeldUpdate`, `Actor_SpellHitUpdate`), calls and
  installs `Thief_KnockedDown` (`Actor_HeldUpdate`), and the attack code calls `Thief_Contact` directly
  (`Obj_BumpActors`, `Actor_SpellHitUpdate`, `tu_56610/Arrow_Update`, `tu_66C50/Iolaus_ScanContacts`,
  `tu_6BA50/Hercules_ScanContacts`, `tu_6BA50/Hercules_Spells` x2, `tu_72FD0/Serena_Actions`).
- No `.data`/`.bss`; all `.rodata` belongs to single functions.

Creation: `ModelActor_Create(0x13, x, y, z)`, priority 2, `unk_18` 0xFF, health `unk_B4 = unk_B8 = 1` (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`),
scale 16, sizes `unk_128/12C/130 = 200/300/120`, `RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0)`,
`unk_AC = &gHercGrabRootMtx`, `unk_80 = unk_84 = -1`, animation 0x105 via `ModelActor_RestartAnim`.

Animations: 0x104 walk (speed 0x11E), 0x105 stand, 0x106 attack (0x180, hits at times 23..32,
swing sound 0x33 at 18..21), 0x107 run (800), 0x108 lunge (`ModelActor_StartAnim`, moves at 700, hits
at 17..23), 0x109 after the player died, 0x10A/0x10D knocked back / forward (slide at 1200, 1700
while the player plays animation 0x14F), 0x10B hurt, 0x10C dazed, 0x10E/0x10F fall (chosen with
`Obj_InView`/`Obj_CanMoveBack`/`Obj_CanMoveForward`), 0x110/0x111 get up, 0x112 turn, 0x113 flee
(runs at 800, fades out with `unk_18 = unk_60`), 0x114 steal.

Sounds (`Audio_PlaySfxAt`): bank 1 fx 0..3 (random) when it first engages the player (`unk_9C`)
and when it starts a steal; bank 0 0x33 swing; bank 0 0x72/0x73 when its attack hits; hit sound
by player type (0x72/0x73 bank 0 for types 1-2, 0x7E..0x81 bank 1 for 3-4) when it is hurt;
footsteps `sfx`/`sfx + 1` (from `gFloorObject->unk_D8` or `gFootstepSfx`; bank 1 for 0x8B), range 3000.

Object fields: `unk_6C`/`unk_3C` home x/z; `unk_40` wander radius; `unk_80` sector to stay in
(-1: none; `ObjectisInSector`); `unk_64` aggro range; `unk_44` = walk timer << 16 | turn timer;
`unk_48` low half wander direction; `unk_74` = state timer << 16 | state (1/2 turning, 3
approaching, 4 wandering); `unk_7C` low half direction to the player; `unk_58` damage taken
(decays by 2), or knock-down sub-state -1..-5; `unk_38` damage that knocks it down; `unk_50`
slide direction; `unk_68` slide / daze frames; `unk_70` skip the daze; `unk_60` attack cooldown,
then fade counter while fleeing; `unk_9C` engaged; `unk_D4` forces the approach; `unk_DC` hit
cooldown; `unk_D8` footstep flags; `unk_34` index into the counters `gSfxVolume`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Thief_Create` | create at (x, y, z) (above); state `Thief_Update` | `actor_spawn` (id 8) | NON_MATCHING: scheduling of the first stores (as `Witch_Create`, `Harpy_Create`) | `Thief_Create` (tentative) |
| `Thief_Defeated` | defeated: when the animation ends count in `gSfxVolume[unk_34]`, priority 8, fade by 6; at 0 `Obj_DropItem`, destroy, `gAresWaveKills++` in area 0x2D | `Thief_Update`, `Thief_KnockedDown`, `Thief_Contact` (also as `unk_170`) | matching | `Thief_Defeated` (tentative) |
| `Thief_Wander` | wander around (homeX, homeZ) within radius: walk 0x104 at 110*2 with random turns, head home when outside the radius or out of sector `unk_80` (`PointInCone` cone test, `Obj_RestorePos` undo); faces the player while within `unk_64` and `player->unk_44 > 30` | `Thief_Update`, `Thief_TurnToPlayer` | matching | `Thief_Wander` (tentative) |
| `Thief_Approach` | approach the player at `dist`: beyond 800 run (0x107) at 800 when `Obj_TakeAttackSlot`; 230..800 run or (1/37) lunge 0x108; within 230 attack 0x106 or (1/7, not area 0x2D) steal 0x114; faces the player (0x112) while `player->unk_C4 >= 0xA80` | `Thief_Update` | NON_MATCHING: `anim = 0x107` lands in the call's delay slot instead of the branch's | `Thief_Approach` (tentative) |
| `Thief_PlayHitSounds` | hit sound by player type (1-2: 0x72/0x73 bank 0; 3-4: 0x7E..0x81 bank 1) | `Thief_Hurt`, `Thief_KnockedDown`, `Thief_Contact` | matching | — |
| `Thief_Hurt` | hurt: 0x10B, hit sound, hit effect (`ParticleGen_Create(6, ...)`); back to `Thief_Update` (state 3) when it ends | `Thief_Contact` (also as `unk_170`) | matching | `Thief_Hurt` (tentative) |
| `Thief_KnockedDown` | knocked down: sub-states -1/-2 slide along `unk_50` for `unk_68` frames then fall (-3), get up (-4) or die (`Thief_Defeated`), dazed 70 frames (-5, `DazeFx_Spawn`) unless `unk_70`; then back to `Thief_Update` | `Thief_Contact`, `tu_304C0/Actor_HeldUpdate` (also as `unk_170`) | matching | `Thief_KnockedDown` (tentative) |
| `Thief_TurnToPlayer` | player out of reach: turn to the player (state 2 for 40 frames, then 1), else wander (state 4) | `Thief_Update` | matching | `Thief_TurnToPlayer` (tentative) |
| `Thief_Update` | main state (above): death fall, lunge / attack / steal follow-up, flee and vanish, then wander / approach / turn, floor (`Obj_MoveAndLand`), collisions (`Obj_BumpActors`), footsteps | `unk_170` (from create, hurt, knock-down; `tu_304C0/Actor_HeldUpdate`, `Actor_SpellHitUpdate`) | matching | `Thief_Update` (tentative) |
| `Thief_Contact` | contact with `other` (NULL: the player), `(obj, other, s32 range[3], maxDist, damage, arg5, pushOther, arg7)`: lunge/attack hits (damage 30/20), size limits 200/500/200 and distance 200 → `Obj_PushOut`; when hit (not while knocked down except dazed): `unk_28 = 0xC4`, dies, is knocked down (`unk_58 >= unk_38`; slide frames from the angle between the two headings) or hurt. Returns bit 0 hit taken, bit 1 hit dealt | 9 call sites listed above | NON_MATCHING (35 edits, ROM size): written as `Witch_Contact` (limits on every path, `push` copied to a local, nested distance test), the defeated path `goto`es the shared `result |= 1`, plain-`if` absolute values; left: the ParticleGen argument 15 in `$v1`, and the FALL1/FALL2 layout | `Thief_Contact` (tentative) |
| `Thief_Footsteps` | footsteps: `sfx` and `sfx + 1` at the two step times of 0x104 (12/27), 0x107/0x113 (1/13), 0x112 (2/14); `unk_D8` flags | `Thief_Update` | matching | `Thief_Footsteps` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/actors/thief` | `src/game/actors/thief` | tentative | `"5 Dinars stolen!"`; takes 5 from the dinar count `gItems[1][0]` |
| `Thief_Create` | `Thief_Create` | tentative | `actor_spawn` id 8 create call, model slot 0x13 |
| `Thief_Defeated` | `Thief_Defeated` | tentative | health <= 0 state, kill count, fade and destroy |
| `Thief_Wander` | `Thief_Wander` | tentative | as `Minotaur_Wander` |
| `Thief_Approach` | `Thief_Approach` | tentative | run / lunge / attack / steal selection |
| `Thief_Hurt` | `Thief_Hurt` | tentative | hurt animation, back to the main state |
| `Thief_KnockedDown` | `Thief_KnockedDown` | tentative | slide, fall, get up, daze sub-states |
| `Thief_TurnToPlayer` | `Thief_TurnToPlayer` | tentative | as `Minotaur_TurnToPlayer` |
| `Thief_Update` | `Thief_Update` | tentative | main per-frame state |
| `Thief_Contact` | `Thief_Contact` | tentative | contact/hit handler called by the attack code |
| `Thief_Footsteps` | `Thief_Footsteps` | tentative | as `Minotaur_Footsteps` |
| `gItems+0x18` | (alias of `gItems[1][0]`) | — | used here as `gItems[1][0]`; label could be dropped or noted as the dinar count |
| `gMessageText` | `gMessageText` | tentative | `"%d Dinars"` / `"5 Dinars stolen!"` written there |
| `gMessageColor` | `gMessageColor` | tentative | R, G, B written together with the text |
| `gMessageTimer` | `gMessageTimer` | tentative | 45 frames written together with the text |

## Proposed atlas changes

- `gItems+0x18` is `gItems[1][0]` (`gItems` at 0x800B6028, 0x18-byte rows): the dinar count.
  This TU writes it as `gItems[1][0]` (the ROM keeps the address in a register as for an array
  element); the label stays for `tu_304C0` / `tu_0A450` asm.
- Declared in `tu_0A450.h` (new, no previous declaration): `Object *gDinarEffect`,
  `char gMessageText[]`, `s32 gMessageColor[3]`, `s32 gMessageTimer`. `gMessageColor` is declared as an
  array covering `gMessageColor+0x4`/`gMessageColor+0x8` (size 0xC): the ROM orders the colour stores after the
  `memcpy` into `gMessageText`, which gcc only does when they are array (in-struct) accesses. If
  accepted, give `gMessageColor` size 0xC and drop or alias the `gMessageColor+0x4`/`gMessageColor+0x8` rows.
- Prototypes added: `tu_304C0.h` `PointInCone(f32 x, f32 z, s32 angle, f32 targetX, f32 targetZ,
  s32 range)` (true when the direction to the target is within `range / 2` of `angle`),
  `ObjectisInSector(Object *, s32 sector)`, `Obj_CanMoveBack(Object *)`, `Obj_CanMoveForward(Object *)`.
- `gSfxVolume`: used as `s32 []` indexed by `unk_34`, as in witch/harpy (still declared
  `extern s32` "effects volume" in `audio.c`/`save.c`; unresolved, declared locally here).
- `gAresWaveKills`: thief kills in area 0x2D (Ares waves); declared locally.
- `Object` fields used here are all existing named/`unk_` fields; no layout change needed.

## Toolchain / matching notes

- `(cond) ? !f() : g()` as an `if` condition reproduces the ROM's fall-animation choice
  (`Obj_CanMoveBack` / `Obj_CanMoveForward` with a shared 0x10E call); `anim = f() ? a : b` becomes
  a store-flag sequence instead.
- The knock-down sub-states are an `if`/`else if` chain whose first test is
  `unk_58 == -1 || unk_58 == -2` (folded to `(u32)(x + 2) < 2`), not a `switch`.
- The steal test is cross-jumped in the ROM (`beqz unk_84` straight to the steal code, `j` out):
  written as `if (types 1-2) { if (!unk_84) goto steal; } else if (!unk_70) { steal: ... }`.
- `limit > f()` (limit first) puts `unk_64 + 100` in the register that then holds `dist`, as the
  ROM does; `f() < limit` swaps `$s0`/`$s1` for the whole function.
- Per-branch `gFloorY = obj->unk_138; Obj_MoveAndLand(obj, 1|0);` (as in `Minotaur_Update`)
  rather than one call with a flag variable.
- `Thief_TurnToPlayer`: reading all six halves (`unk_7C`, `unk_44`, `unk_74`) at the top keeps the
  high halves in `$s3`/`$s4` as in the ROM.
- `Thief_Approach`: with `anim = 0x107` before `if (Obj_TakeAttackSlot(obj))` everything matches except
  that the constant fills the call's delay slot (ROM: the branch's). Inside the `if` (either order
  with `speed`) the scheduler moves it next to `atan2s`.
- `Thief_Create`: best order (priority, `unk_18`, x, y, ...) leaves 8 instructions scheduled
  differently.

## Identification pass: spawn-group kill counters

`gSfxVolume` is the effects volume (`audio`, `save`, `level`); the enemies' `gSfxVolume[unk_34]++`
(only when `unk_34 > 0`) and `Spawner_Update`'s `gSfxVolume[unk_34]` address the `s32[8]` array
after it, `gSpawnGroupKills[unk_34 - 1]` (GCC folds the -1 into the address, so the ROM shows
`gSfxVolume`). `tu_0A450`'s clearing loop runs from `D_800BDD7C` (= `gSpawnGroupKills[7]`) down. The
enemy TUs now use `gSpawnGroupKills` (new atlas row); `Spawner_Update` and `tu_0A450` still use the old
form. `Thief_PlayHitSounds` plays the impact cry like `Minotaur_PlayHitSounds`.

## Object vars view

`vars.thief` (ThiefVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create =200 |
| 0x30 | flashStep | Thief_Contact `unk_30 = arg5` |
| 0x34 | spawnGroup | `gSpawnGroupKills[unk_34 - 1]++` |
| 0x38 | knockdownDamage | Thief_Contact `unk_58 >= unk_38` |
| 0x3C | homeZ | create `= z`; homeZ argument of Thief_Wander |
| 0x40 | wanderRadius | radius argument of Thief_Wander |
| 0x44 | wanderTimers | `(u32)unk_44 >> 16`, `unk_44 & 0xFFFF` |
| 0x48 | wanderHeading | `unk_48 & 0xFFFF` |
| 0x4C | hold | create 0 |
| 0x50 | throwHeading | Thief_KnockedDown `MulSin(.., unk_50)` |
| 0x58 | damageTaken | Thief_KnockedDown phase switch |
| 0x60 | cooldown.attack / cooldown.fade | Thief_Approach RandRange(7,15); Thief_Update `alpha = unk_60` |
| 0x64 | fadeDist | create |
| 0x68 | downTimer | Thief_KnockedDown |
| 0x6C | homeX | create `= x` |
| 0x70 | skipDaze | Thief_KnockedDown `unk_70 != 0` |
| 0x74 | state | packed: state timer << 16 \| state (2 turning, 3 engaged, 4 wandering) |
| 0x7C | toPlayer | `unk_7C & 0xFFFF` |
| 0x80 | sector | ObjectisInSector(obj, unk_80) |
| 0x84 | dropItem | create -1; Obj_DropItem in Thief_Defeated |
| 0x90 | attackSlots | create 0 |
| 0x9C | engaged | Thief_Update `if (unk_9C == 0) { unk_9C = 1; sfx }` |

Other objects: a theft adds to the dinar effect's `vars.dinar.coinsLeft` and sets `vars.dinar.sfx`
0x85 (DinarVars, `types/vars_world.h`).
