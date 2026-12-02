# src/game/actors/minotaur — decompilation notes

## Summary

The Minotaur boss actor (object type 0x15): a create function, the per-frame state callbacks
installed in `Object.unk_170`, its collision handler (called by the collision code in
`tu_304C0`), and helpers for wandering, fighting, footsteps and blocking.

Evidence:
- Strings `"DLMINO_ASTRLAIR"`, `"DLMINO_GIGALAIR"`, `"DLMINO_LABRINTH"` (`.rodata` 0x80002FAC..),
  passed to `Dialog_LoadByName` by `Minotaur_Defeated` once the object has faded out, chosen by the
  area id `gCurrentArea` (0x17, 0x16, 0x36) — one dialog per lair the boss appears in.
- `mojo/actor_spawn` creates it for actor ids 0, 47 and 48 with models 0xA, 0xB, 0xC
  (`Minotaur_Create(x, y, z, model)`) and stores the result in `gBoss`, the same global it
  uses for Braxis (so `gBoss` is really "the current boss").
- `Minotaur_Update` (main state) starts song 7 (`Audio_SendCmd(4, 0)`, `Audio_SendCmd(3, 7)`)
  the first time it faces the player (`unk_9C` flag); `Minotaur_Defeated` restores the area song
  (`Audio_PlayAreaSong(gCurrentArea)`) when the fight ends.
- `tu_304C0` sets `Minotaur_Update` as `unk_170` (in `Obj_Release`, `Actor_SpellHitUpdate`,
  `Carried_Update`, `Actor_HeldUpdate`) and calls `Minotaur_Collide` directly from `Obj_BumpActors`
  and `Actor_SpellHitUpdate`; other actor TUs call it too (tu_56610, tu_66C50, tu_6BA50, tu_72FD0).
- Health `unk_B4 = unk_B8 = 2000`, scale 16.0, collision sizes `unk_128/12C/130 =
  100/500/200`, `RenderState_Pack(1, 1, 2, 3, 0, 0, 1, 0)`, priority 2.
- A trail effect object is created with `TrailEffect_Create(&gMinotaurAxeMtx, {0,7000,0}, {0,10000,0},
  {180,180,0,80}, 4)` (the `DrawTrailEffect` object of `tu_0A450`) and kept in `unk_7C`; its
  `unk_50` is set to -40 when an attack starts, 0xFFFF during the hit frames, -60 afterwards.

Animations (`ModelActor_SetAnim(obj, anim, speed)`): 0x94 walk, 0x95 stand, 0x96 swing (hit frames
21–33 and 36–41), 0x97 run, 0x98 lunge (`ModelActor_StartAnim`; hit frames 15–20, moves at 700),
0x99 death, 0x9A after a hit when the player is dead, 0x9C/0x9D hurt, 0x9E knocked down,
0xA1 rush (moves at 800, hit frames always), 0xA2 block → rush transition, 0xA4 block.

Sound effects (`Audio_PlaySfxAt`, bank 1 unless noted; by context only): 0x2F (bank 0) during
lunge/swing frames, 0x3C (bank 0) rush hit, 0x5E–0x60 death, 0x61–0x63 when hurt, 0x64/0x65
random idle (1/240 or 1/160 per frame), 0x66/0x67 lunge start and 0xA2 end, 0x68–0x6A swing
start, 0x72/0x73 (bank 0) and 0x7E–0x81 by player type (`gPlayer->unk_10` 1–2 / 3–4) when
the Minotaur is hurt, 0x82–0x84 hit dealt, 0x86/0x87 (bank 0) block.

Object fields used (offsets in `Object`): `unk_8` heading; `unk_14` render state; `unk_18`
fade (0xFF, -6 per frame while dying); `priority` 2 (8 while dying); `unk_28`/`unk_30` set on
the other object when hit (0xAA, 40) and on itself when hit (0xC4, arg5); `unk_40` wander
radius; `unk_44` = walk timer << 16 | turn timer; `unk_48` low half = angle from the player;
`unk_4C` low half: collision disabled when non-zero; `unk_58` damage taken (decays by 2 per
frame); `unk_68` knock-down frames; `unk_6C`/`unk_70`/`unk_138` home x/z/y; `unk_74` = state
timer << 16 | state (1/2 turning to the player, 3 fighting, 4 wandering); `unk_7C` trail
object; `unk_84` = -1 at creation; `unk_90` frame counter for 0xA4/0xA1; `unk_9C` battle
song started; `unk_A4` current animation; `unk_AC` = `&gHercGrabRootMtx` (matrix index written by
`ModelActor_Draw`); `unk_B0` (<= 5000: face the player while wandering); `unk_B4`/`unk_B8`
health; `unk_D8` footstep flags (second << 16 | first, -1 = reset); `unk_DC` hit cooldown;
`unk_E0` (cleared every frame by the main state; set: blocking disabled); `unk_124` animation
time; `unk_170` state.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Minotaur_Create` | create at (x, y, z) with `model` (`ModelActor_Create`), fields above, trail object, animation 0x95; returns it | `actor_spawn` (models 0xA/0xB/0xC, stored in `gBoss`) | matching | `Minotaur_Create` (tentative) |
| `Minotaur_Defeated` | defeated: death cry and animation 0x99, music fade (`Audio_SetMusicFade(-(gMusicVolume / 23))`); fades out after the animation, then area song, `Obj_DropItem`, destroys trail and self, `DLMINO_*` dialog by area if the player lives. Stores `ModelActor_AnimOnce`'s result in `sMinotaurDeathDone` (never read elsewhere) | `Minotaur_Update`, itself (`unk_170`) | matching | `Minotaur_Defeated` (tentative) |
| `Minotaur_Wander` | wander around home (`unk_6C`, `unk_70`) within `unk_40`: walks at 240 with random turns, heads home when outside; faces the player while `unk_B0 <= 5000` and `player->unk_44 > 30`; target heading in `sMinotaurWanderDir` | `Minotaur_Update`, `Minotaur_TurnToPlayer` | matching | `Minotaur_Wander` (tentative) |
| `Minotaur_Fight` | fight at distance `dist`: run at the player beyond 900; else if `player->unk_C4 < 0x1000` lunge (0x98, 400..900) or swing (0x96); else turn to the player | `Minotaur_Update` | matching | `Minotaur_Fight` (tentative) |
| `Minotaur_PlayHitSounds` | hit sounds: player cry by player type, then grunt | `Minotaur_Hurt`, `Minotaur_KnockedDown` | matching | `Minotaur_PlayHitSounds` (tentative) |
| `Minotaur_Hurt` | hurt: random 0x9C/0x9D, hit sounds, hit effect `ParticleGen_Create(6, &obj->unk_FC, ...)`; back to `Minotaur_Update` when the animation ends | `Minotaur_Collide`, itself | matching | `Minotaur_Hurt` (tentative) |
| `Minotaur_KnockedDown` | knocked down (0x9E): health +5 per frame up to `unk_B8 / 3`, for `unk_68` frames | `Minotaur_Collide`, itself | matching | `Minotaur_KnockedDown` (tentative) |
| `Minotaur_TurnToPlayer` | turn to the player (state 2 for 40 frames, then 1) using `sMinotaurPlayerAngle` as target; from another state switches to wandering (state 4) | `Minotaur_Update` | matching | `Minotaur_TurnToPlayer` (tentative) |
| `Minotaur_Update` | main state (see the summary): death check, trail flash and whoosh during attack frames, finish 0x98/0x96/0xA4/0xA2/0xA1, victory 0x9A when the player is dead, else wander / fight / turn by distance; ground snap (`gFloorY = unk_138; Obj_MoveAndLand; unk_FC[1] = unk_138 = gFloorY; Actor_FloorHazard`), `Obj_BumpActors` collision, footsteps (`gFloorObject->unk_D8`, else `gFootstepSfx`); dies when `gFloorObject->unk_8C == -999` (`Obj_TakeDamage(NULL, obj, 99999)`) | `Minotaur_Create`, `Minotaur_Hurt`, `Minotaur_KnockedDown` (as `unk_170`); tu_304C0 | matching | `Minotaur_Update` (tentative) |
| `Minotaur_Collide` | collision with `other`: during attack frames hits it (`Obj_CanHit` cone/range test, sound + effect unless shielded or on cooldown, `Obj_TakeDamage(obj, other, 85/40/95)`); pushes apart (`Obj_PushOut`) within 200/500/200 and distance 200; when `damage` and `Obj_InHitArc(other, obj, arg7, 0x8000)`: unless blocked (`Minotaur_TryBlock`) takes the hit → hurt, or knocked down at 0 health (health set to 1). Returns bit 0 = hit taken, bit 1 = hit dealt | tu_304C0 `Obj_BumpActors`, `Actor_SpellHitUpdate`; tu_56610, tu_66C50, tu_6BA50, tu_72FD0 | NON_MATCHING (34 edits, ROM size): limits assigned at the end of each case, in a `default:` the pushOther group falls into, and in the spell-hit `else`; hit if/else tests `Obj_TakeDamage` true first; `d = ABS((s32)(...))`; nested distance test; one hit if-block before the single `return result;`. Left: the ParticleGen argument 15 in `$v1` (as `Thief_Contact`) and the `$s5`/`$s6`/`$s7` argument order | `Minotaur_Collide` (tentative) |
| `Minotaur_Footsteps` | footsteps: plays `sfx` and `sfx + 1` at the two step frames of 0x94 (7/23), 0x97 (13/29), 0xA1 (12/28); bank 1 for sfx 0x8B; state in `unk_D8` | `Minotaur_Update` | matching | `Minotaur_Footsteps` (tentative) |
| `Minotaur_TryBlock` | block check when hit (see the summary); effect `Spark_Create(x, player y + player->unk_12C - 50, z)` | `Minotaur_Collide` | matching | `Minotaur_TryBlock` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Minotaur_Create` | `Minotaur_Create` | tentative | `actor_spawn` creates it; owner of the `DLMINO_*` dialogs |
| `Minotaur_Defeated` | `Minotaur_Defeated` | tentative | its own `DLMINO_*` strings, death animation, self-destroy |
| `Minotaur_Wander` | `Minotaur_Wander` | tentative | random walk around the home position |
| `Minotaur_Fight` | `Minotaur_Fight` | tentative | run/lunge/swing by distance |
| `Minotaur_PlayHitSounds` | `Minotaur_PlayHitSounds` | tentative | two `Audio_PlaySfxAt` only |
| `Minotaur_Hurt` | `Minotaur_Hurt` | tentative | hurt animation, back to the main state |
| `Minotaur_KnockedDown` | `Minotaur_KnockedDown` | tentative | recovers health for `unk_68` frames |
| `Minotaur_TurnToPlayer` | `Minotaur_TurnToPlayer` | tentative | turns to the player, states 1/2 |
| `Minotaur_Update` | `Minotaur_Update` | tentative | main per-frame state |
| `Minotaur_Collide` | `Minotaur_Collide` | tentative | called by the collision code with the other object |
| `Minotaur_Footsteps` | `Minotaur_Footsteps` | tentative | sfx at the step frames |
| `Minotaur_TryBlock` | `Minotaur_TryBlock` | tentative | ignores a hit, block animation |
| `gBoss` | `gBoss` | tentative | `actor_spawn` also stores `Minotaur_Create`'s result there |

## Proposed atlas changes

- `Object` (pads only, done): `pad_58` → `unk_58` (s32), `pad_80[8]` → `pad_80[4]` + `unk_84`,
  `pad_C4[8]` → `unk_C4` + `pad_C8[4]`. Offsets and `SIZE_ASSERT` unchanged.
- Existing field types that do not fit this actor (not changed): `unk_7C` (`s32`) holds the
  trail `Object *`; `unk_44`/`unk_48`/`unk_74`/`unk_D8` are pairs of 16-bit halves here (the C
  uses `(u32)x >> 16` / `x & 0xFFFF`, which is what the ROM's `srl`/`andi` and `lhu 0x76`/
  `lhu 0xA` loads need); `unk_40` is `u32` ("libmus handle") but holds the wander radius.
- Prototype changed (existing, in `tu_3E260.h`): `ModelActor_AnimLoop` returns `s32` (1 when the
  animation wrapped; the ROM function returns it in `$v0` and `Minotaur_Update` uses it).
- `ParticleGen_Create` (`tu_7A8B0.h`): its arguments depend on `arg0`; type 6 (hit effect) is called
  as `(6, &obj->unk_FC, 0, 16, 16, 0, 11, (s32)(y - 50.0f), 300, 150, -1300, 15, 1)`, so
  `arg1` is a position pointer and `owner`/`target`/`arg11` are plain ints here. The C casts;
  a generic `s32`/`void *` signature would read better.
- `D_80002F90` (`.rodata`, 0xFA000000): the anonymous initializer of `u8 color[4]` in
  `Minotaur_Create`; the label no longer exists in the build (the row can be dropped or noted).
- New prototypes added (other TUs' headers): `tu_0A450.h` `Obj_RestorePosKeepY`, `TrailEffect_Create`
  (returns the trail object), externs `gFootstepSfx` (default footstep sfx), `gSurfaceObject`,
  `gMinotaurAxeMtx`, `gHercGrabRootMtx` (matrix indices, like `gBraxisJawMtxLocal`), `gPlayerInvulnTimer`; `tu_304C0.h`
  `Obj_PushOut`, `Obj_CanHit`, `Obj_TakeDamage(attacker, target, damage)` (returns 1 when
  the target's health reaches 0), `DazeFx_Spawn`, `Obj_BumpActors`, `Obj_InSectorKind`,
  `Obj_DropItem`, `Obj_InHitArc`, `Actor_OutOfRange`, `Actor_PlayFootstep`, `Actor_SpellHitUpdate`,
  `Actor_FloorHazard`; `tu_3E260.h` `ModelActor_StartAnim`; `tu_7A8B0.h` `Spark_Create(x, y, z)`.
- Data of this TU (kept as generated pieces): `sMinotaurDeathDone` (s32, last `ModelActor_AnimOnce` result
  of the death animation), `sMinotaurPlayerAngle` (s32, target angle in `Minotaur_TurnToPlayer`; `sMinotaurPlayerAngle+0x2` is
  its low half read by `lhu`), `sMinotaurWanderDir` (`.bss` s32, wander target angle).
- No version differences (all twelve functions `same` in p1999, p2000, pal).

## Toolchain / matching notes

- `AngleApproach((atan2s(...) & 0xFFFF) + 0x8000 & 0xFFFF, obj->unk_8 & 0xFFFF, n)` written
  as one expression loads `lhu 0xA` before the `andi`; the ROM order comes from a separate
  statement `angle = atan2s(...) & 0xFFFF;` first. `(u16)` casts drop the `andi`.
- `obj->unk_8 & 0xFFFF` compiles to `lhu 0xA(obj)` and `sMinotaurPlayerAngle & 0xFFFF` to
  `lhu sMinotaurPlayerAngle+2` (splat's `sMinotaurPlayerAngle+0x2`).
- Cross-jumped calls again: `ModelActor_SetAnim(obj, state == 4 ? 0x94 : x, ...)`, the footstep
  sfx ternary and the `Obj_MoveAndLand(obj, 1/0)` ground snap are if/else with two calls; the
  three `AngleApproach` calls in `Minotaur_Wander` likewise.
- `Minotaur_TurnToPlayer`: `obj->unk_74 = state = 4;` puts the state in `$t0` as in the ROM.
- `Minotaur_Footsteps`: the `sfx` argument is copied to a local after the `unk_D8` reset (ROM moves
  `$a1` to `$a0`, then to `$s1`).
- `Minotaur_TryBlock`: early `return 1` for 0xA4 stays inline only when the 0xA1/0xA2 path falls
  through to its own `return 1` at the end of the `if (unk_E0 == 0)` block (no inner return).
- `Minotaur_Create`: store order found with a random permutation search over the field inits
  (script not committed).
- `Minotaur_Collide`: `d > 200` compiles to `slti d, 201`; the ROM's `slt lim, d` with the limit
  in `$a0`/`$a1`/`$a2` means the limits were variables (MIPS `sgt` only takes a register). With
  variables our build merges the two 200 limits into one register and keeps `bltzl` for abs;
  argument registers also differ. Left NON_MATCHING.

## Object vars view

`vars.minotaur` (MinotaurVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create |
| 0x30 | flashStep | Minotaur_Collide `= arg5` |
| 0x34 | spawnGroup | create |
| 0x40 | wanderRadius | radius argument of Minotaur_Wander |
| 0x44 | wanderTimers | packed: walk timer << 16 \| turn timer (p6 lands here) |
| 0x48 | wanderHeading | low half: heading / direction from the player; high half kept; zeroed on a deadly floor |
| 0x4C | hold | create 0; Minotaur_Collide test |
| 0x58 | damageTaken | Minotaur_Update |
| 0x68 | downTimer | Minotaur_KnockedDown `unk_68-- <= 0` |
| 0x6C | homeX | create |
| 0x70 | homeZ | create |
| 0x74 | state | packed: state timer << 16 \| state |
| 0x7C | trail | create `unk_7C = (s32)trail` |
| 0x84 | dropItem | create; Obj_DropItem |
| 0x90 | actionTimer | Minotaur_TryBlock / Minotaur_Update |
| 0x9C | battleSong | Minotaur_Update/Minotaur_Defeated |

Other objects: the axe trail is driven through `vars.trail.command` (TrailVars).
