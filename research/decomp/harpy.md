# src/game/actors/harpy — decompilation notes

## Summary

The harpy enemy: object type 0x11 on model slot 0x22. A create function, three per-frame
states (`unk_170`), a wander-point helper, the contact/hit handler, and an animation-sound
helper that `Braxis_Update` also uses. The TU's layout copies `tu_84A90` (the witch): create,
death, update, impact sound, hurt, contact, in the same shapes.

Evidence:
- `mojo/actor_spawn` case 35 (`jtbl_800049E0[35]`) calls `Harpy_Create(x, y, z)`.
  `actor_type_load` case 35 loads model resource 1135 (0x46F) into model slot 0x22 and nine
  skas (0x46E, 0x467, 0x466, 0x469, 0x468, 0x46A, 0x46B, 0x46C, 0x46D) into animation slots
  0x23..0x2B, the animations this TU uses.
- Model 1135 has 34 nodes including `Bip01 L/R HorseLink` and toe chains (bird legs) and
  textures `hpchest`, `hpback`, `hpneck`, `hpface`, `hphair1/2`, `hptail`, `feathers`,
  `hpwngin1..3`, `hpwngot1..3` (wing inside/outside). "hp" + feathers + wings + bird legs
  reads as harpy; the name is an inference from those texture names.
- `Harpy_Create`: `ModelActor_Create(0x22, x, y, z)`, type 0x11, priority 2, health 10000 (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`),
  scale 16, `unk_128 = 110`, `unk_12C = 350`, `RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0)`,
  home `unk_68/6C/70 = x/y/z`, `unk_84 = -1`; stored in `gModelSlotObj[0x22]` (its model slot; written only).
- It flies: `Obj_MoveTowards(obj, x, y, z, a, b, 0)` (returns nonzero on arrival) moves it
  toward a point; the swoop aims at the player's position plus `unk_12C` in y.
- Animations: 0x23 hover, 0x24 lying dead, 0x25 attack, 0x26 swoop start, 0x27 swoop,
  0x28 death, 0x29 falling, 0x2A fly back, 0x2B hurt.
- Sounds: bank 1 0x21 death, 0x22/0x23 hurt cry, 0x1F/0x20 attack screech; bank 0
  0x72/0x73 when its attack hits; wing beats through `Obj_PlayAnimCycleSfx` (0x8E/0x8F for 0x23 and
  0x2A, 0x8C/0x8D for 0x25). `Harpy_PlayHitSounds` is `Witch_PlayHitSounds` with range 6000.

States (`unk_74`): 0 hover: 1 in 40 frames (within 5800 of the player) swoop if
`Obj_TakeAttackSlot`, else 1 in 16 wander; otherwise 1 in 56 wander. 1 fly to the wander point
(`unk_78/7C/80`, from `Harpy_PickWanderPoint`), back to 0 on arrival. 2 swoop: animation 0x26 until
`Obj_MoveTowards` reaches the player (550, 1400), then 0x27 counting `unk_88`; on arrival
attack (state 3, animation 0x25, screech); after 29 frames give up (state 4). 3 attack:
keep following the player; when the animation ends, new wander point, state 4. 4 fly back to
the wander point with animation 0x2A, then state 0. `unk_D4 != 0` forces a swoop (cleared when
the swoop starts); while `gDialogActive` is set it only hovers.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Harpy_Create` | create at (x, y, z) (above); state `Harpy_Update`, animation 0x23 | `actor_spawn` (type 35) | NON_MATCHING: scheduling of the first stores, as `Witch_Create` / `Braxis_Create` | `Harpy_Create` (tentative) |
| `Harpy_Defeated` | defeated: death sound once, count in `gSfxVolume[unk_34]`; sub-state `unk_8C` 0 death animation, 1 fall at -600 until `Obj_MoveAndLand(obj, 1)` reports the floor (or `gFloorObject`), set y to floor + 75 and `Actor_PlayFootstep(obj, 0x4D / gFloorObject->unk_D8 / gFootstepSfx)`; 2 lying animation, fade `unk_18` by 6, then `Obj_DropItem` and destroy | `Harpy_Update`, `Harpy_Contact` (also as `unk_170`) | matching | `Harpy_Defeated` (tentative) |
| `Harpy_PickWanderPoint` | wander point: home + `RandRange(-1000, 1000)` per axis into `unk_78/7C/80` | `Harpy_Update` | matching | `Harpy_PickWanderPoint` (tentative) |
| `Harpy_Update` | main state machine (above); `Actor_OutOfRange(obj, dist, 5800)` → `Obj_ReleaseAttackSlot` unless `unk_D4`; dist at least 5900 when the player is dead | `unk_170` (from `Harpy_Create`, `Harpy_Hurt`, `tu_304C0/Actor_SpellHitUpdate`) | matching | `Harpy_Update` (tentative) |
| `Harpy_PlayHitSounds` | impact sound by player character type, range 6000 | `Harpy_Hurt`, `Harpy_Contact` | matching | — |
| `Harpy_Hurt` | hurt: cry, animation 0x2B, impact sound, hit effect at itself; back to `Harpy_Update` when the animation ends | `Harpy_Contact` | matching | `Harpy_Hurt` (tentative) |
| `Harpy_Contact` | contact with `other`, same arguments and result bits as `Witch_Contact`; attack in animation 0x25 hits with 26; limits all 100; no `canHit` condition | same nine call sites as `Witch_Contact` | matching: written as `Witch_Contact` (limits on every path, `push` copied to a local, nested distance test), with an always-TRUE `canHit` in the hit test (the ROM's `sltu`/`andi 1`) and `result |= 2` in a `do { } while (0)` (gives `result` `$s4`) | `Harpy_Contact` (tentative) |
| `Obj_PlayAnimCycleSfx` | animation-cycle sounds: per animation (0x23, 0x2A, 0x25, and Braxis' 0x36 with bank 2, range 12000, fx 0x3F) a window [start, end) of animation time (`unk_124`); plays `fx` on entering it and `fx + 1` on leaving it; `unk_D8` keeps the two played flags (low/high halfword, -1 reset to 0) | `Harpy_Update`, `Braxis_Update` | matching | `Obj_PlayAnimCycleSfx` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/actors/harpy` | `src/game/actors/harpy` | tentative | model 1135 textures `hp*`, `feathers`, `hpwng*`, bird-leg nodes; type-35 spawner and loader |
| `Harpy_Create` | `Harpy_Create` | tentative | `actor_spawn` create call, model slot 0x22 |
| `Harpy_Defeated` | `Harpy_Defeated` | tentative | health <= 0 state, fall, fade, destroy |
| `Harpy_PickWanderPoint` | `Harpy_PickWanderPoint` | tentative | random point around home |
| `Harpy_Update` | `Harpy_Update` | tentative | main per-frame state |
| `Harpy_Hurt` | `Harpy_Hurt` | tentative | hurt animation and cry |
| `Harpy_Contact` | `Harpy_Contact` | tentative | per-type contact/hit handler |
| `Obj_PlayAnimCycleSfx` | `Obj_PlayAnimCycleSfx` | tentative | sound pair per animation window; shared with Braxis |

## Proposed atlas changes

- See `tu_84A90.md` for the `Object` pad split (`unk_58`, `unk_80`, `unk_84`), the added
  prototypes and the two return-type changes (`Obj_MoveAndLand`, `ModelActor_AnimLoop` → `s32`), both
  needed here.
- `Object.unk_D8`: two halfword flags of `Obj_PlayAnimCycleSfx` (`u32` use; -1 = uninitialised);
  `Object.unk_D4`: swoop request; `Object.unk_88`: swoop frame count (comment says "sound
  emitter: effect bank 0-2"; per-type reuse).
- New data types (file-local): `gFootstepSfx` `s32` (default argument of `Actor_PlayFootstep` on
  landing), `gModelSlotObj[0x22]` `Object *` (the per-model-slot object table).

## Toolchain / matching notes

- `x < hi ? x >= lo : FALSE` keeps the ROM's two signed compares (upper bound first) where
  `x < hi && x >= lo` folds into one unsigned test.
- `Obj_PlayAnimCycleSfx`: assigning `range`/`start` after the `unk_D8 == -1` check and `fx` first in
  the 0x36 case gives the ROM's scheduling.
- Cross-jumped tails (wander in two branches of state 0, the give-up path shared by states 2
  and 3) are written out twice and merge as in the ROM.

## Object vars view

`vars.harpy` (HarpyVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x30 | flashStep | Harpy_Contact `= arg5` |
| 0x34 | spawnGroup | Harpy_Defeated |
| 0x68 | homeX | create `= x` |
| 0x6C | homeY | create `= y` |
| 0x70 | homeZ | create `= z` |
| 0x74 | state | Harpy_Update switch |
| 0x78 | wanderX | Harpy_PickWanderPoint; Obj_MoveTowards(obj, unk_78, unk_7C, unk_80, ..) |
| 0x7C | wanderY | as above |
| 0x80 | wanderZ | as above |
| 0x84 | dropItem | create; Obj_DropItem |
| 0x88 | swoopFrames | Harpy_Update |
| 0x8C | deathState | Harpy_Defeated |
| 0x90 | attackSlots | Harpy_Update |
