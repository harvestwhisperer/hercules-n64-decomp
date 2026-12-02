# src/game/actors/wolf — decompilation notes

## Summary

A wolf (object type 0xF) in three model variants (brown, grey, skeleton): create function, the
per-frame states installed in `Object.unk_170` (main, hurt/knocked back, defeated), wander /
fight / turn helpers, its collision handler and footsteps. Same layout as the thief TU just
before it (`tu_525B0`) and the Minotaur TU.

Evidence:
- `mojo/actor_spawn` actor ids 3, 17 and 46 (`jtbl_800049E0[3/17/46]`) call
  `Wolf_Create(x, y, z, model)` with model slots 0x23, 0x24, 0x25. `actor_type_load` (shared
  case for the three ids) loads model resources 2184 (0x888) into slot 0x23, 2056 (0x808) into
  0x24 and 1986 (0x7C2) into 0x25, then the skas 0x88A, 0x887, 0x880, 0x889, 0x88B, 0x88C, ...
  into animation slots 0x117.. (the animations this TU uses).
- The three models share a 25-node quadruped rig (`Box01 Fr/Bk L/R Hip/Thigh/Ankle/Hoof`,
  `Jaw`, `Neck`, `Skull`, `Ribs`, `Spine`, `Tail1..3`). Textures: 2184 `body1_2`, `face_2`,
  `tail_2`, `teeth`, `bjaw_2`, `pawtop_2`, `pawbot`; 1986 the same set with `_3`; 2056 is a
  skeleton (`skulltop`, `jaw`, `ribs`, `spine`, `femurs`, `pelvis`, `tibia`, `toes`, ...). So a
  toothed, tailed, pawed animal (two skins) and an undead skeleton version; the leap attack fits a
  wolf. No string names it.
- The skeleton variant (model 0x24, checked through `unk_10`) uses `RenderState_Pack` arg 2 = 2
  and a 1600 aggro range instead of 2400.
- `tu_304C0/Actor_SpellHitUpdate` installs `Wolf_Update` as `unk_170`; the attack code calls
  `Wolf_Contact` directly at the same nine call sites as the thief's and witch's contact
  handlers (`tu_304C0/Obj_BumpActors`, `Actor_SpellHitUpdate`, `tu_56610/Arrow_Update`,
  `tu_66C50/Iolaus_ScanContacts`, `tu_6BA50/Hercules_ScanContacts`, `tu_6BA50/Hercules_Spells` x2,
  `tu_72FD0/Serena_Actions`).
- No `.data`/`.bss`; all `.rodata` belongs to single functions (the TU's last piece ends with
  12 bytes of zero padding after `Wolf_Footsteps`'s floats).

Creation: `ModelActor_Create(model, x, y, z)`, priority 2, `unk_18` 0xFF, health 1/1 (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`), type 0xF,
`update = ModelActor_Draw`, scale 16, sizes `unk_128/12C/130 = 200/150/200`, `unk_84 = -1`,
animation 0x118.

Animations: 0x117/0x120/0x121 walk variants (speed 0x140, picked with `guRandom() % 3`), 0x118
stand, 0x119 leap (`vel[1] = 1900` at the start, airborne between animation times 6 and 25 with
gravity `11500 - 3800` per second, hits at 8..19, lands at 24..29 with `Actor_PlayFootstep(obj, -1)`),
0x11A run (0x180, speed 1200), 0x11B death (thrown backwards at 1200 between 7 and 21), 0x11C
after killing the player (sound 0x23 bank 0 every 30 frames), 0x11D knocked back (when hit during
a leap, started at frame 11 with `ModelActor_SetAnimAt`; thrown back at 1600 between 7 and 21, lands at
19..24), 0x11E recover, 0x122/0x123 hurt (player behind / in front, `Obj_InView`).

Sounds (bank 1 unless noted): 0x74/0x75 leap cry, 0x76 hurt and death cry, 0x77/0x78 random
growl while wandering (1/256 per frame) and when the player dies, 0x79/0x7A while turning to the
player (1/256) and when recovering, 0x7B..0x7D while fighting (1/256); bank 0 0x72/0x73 when the
leap hits; impact sound by player type when hurt; footsteps `sfx`/`sfx + 1` at 28/58 (walk) and
14/24 (run), range 3000.

Object fields: `unk_6C`/`unk_70` home x/z, `unk_40` wander radius, `unk_44` = walk timer << 16 |
turn timer, `unk_48` low half wander direction / direction to the player, `unk_74` = state timer
<< 16 | state (as the thief), `unk_58` extra runs of the death / knock-back animation before
fading or recovering (cleared at creation, set elsewhere), `unk_D4` forces the fight, `unk_DC`
landing / hit cooldown, `unk_D8` footstep flags, `unk_34` index into `gSfxVolume`, `unk_10`
model slot.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Wolf_Create` | create with `model` at (x, y, z) (above); returns it | `actor_spawn` (ids 3, 17, 46) | NON_MATCHING: scheduling of the first stores (as `Witch_Create`) | — |
| `Wolf_Defeated` | defeated: 0x11B and cry 0x76 once; thrown backwards with gravity; when the animation ends count in `gSfxVolume[unk_34]` and (when `unk_58` has run out) fade by 6; at 0 `Obj_DropItem` and destroy | `Wolf_Update`, `Wolf_Contact` (also as `unk_170`) | matching | — |
| `Wolf_Wander` | wander around (homeX, homeZ) within radius with random walk animations, speed 180*2; faces the player within 2400/1600 when `player->unk_44 > 30` | `Wolf_Update`, `Wolf_TurnToPlayer` | matching | — |
| `Wolf_Fight` | fight at `dist`: beyond 500 run (0x11A) at 1200 when `Obj_TakeAttackSlot`; within 500 leap (0x119) unless blocked (`Obj_InSectorKind` → `Obj_TurnToward`); faces the player (0x117, speed 0x8C) while `player->unk_C4 >= 0xA80` | `Wolf_Update` | NON_MATCHING: `anim = 0x11A` in the call's delay slot instead of the branch's (same as the thief's `Thief_Approach`), and the `4000.0f` argument of the leap cry is loaded earlier | — |
| `Wolf_PlayHitSounds` | hurt cry 0x76 plus impact sound by player type (3-4: 0x7E..0x81 bank 1; 1-2: 0x72/0x73 bank 0) | `Wolf_Hurt`, `Wolf_Contact` | matching | — |
| `Wolf_Hurt` | hurt: cry, hit effect; during 0x11D thrown back and lands; when the animation ends repeats (`unk_58`), recovers (0x11E, sound 0x79/0x7A) or returns to `Wolf_Update` (0x118) | `Wolf_Contact` (also as `unk_170`) | matching | — |
| `Wolf_TurnToPlayer` | player out of reach: turn to the player (state 2 for 40 frames, then 1) with a random walk animation, else wander (state 4) | `Wolf_Update` | matching | — |
| `Wolf_Update` | main state (above): death, leap follow-through, after-kill cheer, stand still while `gDialogActive`, then wander / fight / turn with random sounds, floor, collisions (`Obj_BumpActors(obj, 100, 50, 100, 100, 0)`), footsteps | `unk_170` (create, hurt; `tu_304C0/Actor_SpellHitUpdate`) | matching | — |
| `Wolf_Contact` | contact handler, same arguments and result bits as `Thief_Contact` (thief): the leap hits for 14 (`Obj_CanHit(obj, other, 0x6000, 500)`), `other` is not pushed during 0x11B/0x11E; when hit `unk_28 = 0x80`, dies or is hurt (0x11D from frame 11 during a leap, else 0x122/0x123) | nine call sites above | matching: written as `Witch_Contact` (limits on every path, `push` copied to a local, nested distance test, hit if/else in ROM block order) | — |
| `Wolf_Footsteps` | footsteps for the walk (28/58) and run (14/24) animations | `Wolf_Update` | matching | — |

## Proposed renames

Named wolf (TU `src/game/actors/wolf`, `Wolf_*`, view `WolfVars`/`vars.wolf`), status tentative:
no string names the species. The rendered models (us 2184, 1986, 2056 through
`tools/assets/extract.py models`) are dogs: pointed ears, long snout with fangs, bushy tail, paw
pads; 2184 (slot 0x23, actor id 3) has brown fur, 1986 (slot 0x25, id 46) grey fur, 2056 (slot
0x24, id 17) is a canine skeleton. Placement in us: id 3 only in `rdthrace` (13), id 46 only in
`smpass` (9, a mountain pass), id 17 only in `astrmaze` (7). A wild, pack-placed canine that leaps
at the player reads as a wolf; jackal or wild dog would fit the brown skin too.

## Proposed atlas changes

- Prototypes added: `tu_3E260.h` `ModelActor_Draw(Object *)` (used as `Object.update`) and
  `ModelActor_SetAnimAt(Object *obj, s32 anim, s32 speed, f32 time, s32 arg4)` (starts `anim` at
  animation time `time`: `ska_load` then `ska_anim_set_time(..., time)`, sets `unk_124`).
- `gSfxVolume` as in `tu_525B0.md` (declared locally as `s32 []`).
- `Object.unk_10` holds the model slot passed to `ModelActor_Create` here (compared with 0x24).

## Toolchain / matching notes

- The thrown-back motion matches only as `x, y, z` statements:
  `unk_FC[0] += vel[0] * gDeltaTicks / 100.0f; vel[1] -= gDeltaTime * 11500.0f;
  unk_FC[1] += vel[1] * gDeltaTime; unk_FC[2] += vel[2] * gDeltaTicks / 100.0f;`
  (an `Obj_ApplyVelocity`-style block with `dt`/`dx`/`dz` temporaries loses the reloads of `vel`;
  the leap adds `vel[1] += gDeltaTime * 3800.0f;` before the gravity line).
- `guRandom() % 3` with three cases is a plain `switch` (compiled as a compare tree).
- `range + 100 > f()` and the per-branch `Obj_MoveAndLand` calls, as in the thief TU.
- `ModelActor_SetAnim` calls whose arguments differ by branch are separate calls in an `if`/`else`
  (the ROM's cross-jumped `RenderState_Pack` call in the create function, 0x122/0x123).

## Identification pass

No resource text in us or p1999 names the creature (searched all dialog and string resources for
animal names). Function names are offered only as an optional `Quadruped_*` set (rig evidence).
The kill counter is `gSpawnGroupKills[unk_34 - 1]` (see `research/decomp/thief.md`).

## Object vars view

`vars.quadruped` (WolfVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create |
| 0x30 | flashStep | Wolf_Contact `= arg5` |
| 0x34 | spawnGroup | Wolf_Defeated |
| 0x40 | wanderRadius | radius argument of Wolf_Wander |
| 0x44 | wanderTimers | packed: walk timer << 16 \| turn timer (p6 lands here) |
| 0x48 | wanderHeading | low half: wander heading / direction to the player; high half kept |
| 0x4C | hold | create 0; Wolf_Contact test |
| 0x58 | extraKnockbacks | Wolf_Hurt/Wolf_Defeated decrement |
| 0x6C | homeX | create |
| 0x70 | homeZ | create |
| 0x74 | state | packed: state timer << 16 \| state |
| 0x84 | dropItem | create; Obj_DropItem |
| 0x90 | attackSlots | create 0 |
