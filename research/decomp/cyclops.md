# src/game/actors/cyclops — Cyclops boss actor (object type 0x16)

## Summary

A boss actor laid out exactly like src/game/actors/minotaur (create, defeated, wander, fight,
turn-to-player, hit sounds, hurt, main state, knock-back, block, collide, footsteps), mostly the
same code with other animations, sizes and sounds. Evidence for "Cyclops":

- Strings `"DLCYKE_AWAKEN"` (trigger dialog set up by `Cyclops_Create`) and `"DLCYKE_DEFEATED"`
  (`Cyclops_Defeated`); the resource archive has a `DLCYKE` dialog file (13 entries, first
  `DLCYKE_AWAKEN`), a mojo level `cykelair` and a model `object @CYCLOPS`
  (research/assets/*_rsc_types.tsv) — "CYKE" = Cyclops, lair = cykelair. The model slot 0xD
  created here is not yet tied to `@CYCLOPS` by code.
- `mojo/actor_spawn` creates it for actor id 1 and stores it in `gBoss` (as Minotaur/Braxis).
- Battle song 8 (`Audio_SendCmd(4, 0); Audio_SendCmd(3, 8)`), area song restored by
  `Audio_PlayAreaSong(gCurrentArea)` when defeated.
- Unlike the Minotaur it is not destroyed when beaten: `Cyclops_Defeated` plays the fall (0xA9),
  then on its end `DLCYKE_DEFEATED`, health restored, back to the main state. It starts asleep
  (0xB1) until the player (with `gAPressed` set, within `unk_54`, facing it,
  `Obj_FacingEachOther`) wakes it; it then talks (`unk_5C` 2: `Obj_TurnToward`, sets
  `gTriggers[unk_6C].unk_C`) and its behaviour follows `gDialogVars+0x6C` (dialog `.bss`, set to 3 by
  `Cyclops_Defeated`): 0 stands, 1 `Obj_TurnToward(obj, player, 8)`, 2 fights, 3 plays 0xB5.
- Create: model 0xD, `unk_B4 = unk_B8 = 1` (health 1;replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`), scale 16, sizes `unk_128/12C/130 = 175/700/400`,
  `RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0)`, home `unk_60`/`unk_70`/`unk_138`, priority 2.
  Also stored in `gModelSlotObj+0x34` and `gDialogCamTargets+0x20` (camera `.bss`), both written as array
  elements (`[0]`) to match the scheduling.
- Three unused local arrays in the create function (`s32[3] {0,0,1}`, `s32[3] {0,0,300}`,
  `u8[4] {0xFA,0,0,0}` from `.rodata` `D_800030D0`/`DC`/`E8`, then rewritten) are the
  Minotaur's trail-effect arguments left in place without the trail call.

Animations (`ModelActor_SetAnim`/`ModelActor_StartAnim`): 0xA5 walk, 0xA6 stand, 0xA7 attack (hit frames
5–16), 0xA8 run (moves at 1000), 0xA9 defeated fall (hits 26–51), 0xAA celebrate when the player
dies, 0xAB hurt, 0xAC knocked back, 0xAD face the player, 0xAE fall, 0xAF/0xB2 wake up, 0xB1
asleep, 0xB3 get up / stomp (hits 31–70, screen shake), 0xB5/0xB6 after defeat, 0xB7 attack
(hits 21–31), 0xB8 block / counter (hits 36–44).

Data owned: `.data` `sCyclopsDeathDone` (16 zero bytes; `[0]` = result of `ModelActor_AnimOnce` in the
defeated state, written only); `.rodata` 0x800030D0..0x8000327F (local-array initializers,
strings, float constants, jump tables `jtbl_80003140` (main state) and `jtbl_800031C8` (still in
`Cyclops_Collide`'s asm)).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Cyclops_Create` | create at (x, y, z), trigger DLCYKE_AWAKEN, returns obj | `actor_spawn` (actor 1, → `gBoss`) | matching | `Cyclops_Create` (tentative) |
| `Cyclops_Defeated` | defeated: fall back 0xA9 (slide back frames 17–35, thud 0x36, shake 38–47), area song; 0xB6 + `Player_TakeControl(player)` when `gAPressed` and in range; 0xB5; then DLCYKE_DEFEATED, health restored, back to main | `Cyclops_Update`, `Cyclops_Collide`, itself (`unk_170`) | matching | `Cyclops_Defeated` (tentative) |
| `Cyclops_Wander` | wander around home within radius (walk 230 ×2), face the player when close | `Cyclops_Update`, `Cyclops_TurnToPlayer` | matching (`do { } while (0)` around `walkTimer--` and around the `worldPos[0]`/`homeX` reads before `dx`) | `Cyclops_Wander` (tentative) |
| `Cyclops_Fight` | fight: run beyond 550, attack 0xA7 (player `unk_C4 < 0x800`) or 0xB7 (`< 0x3800`) unless recovering `unk_78`, else face (sound 0xA) | `Cyclops_Update` | matching (the else branch computes `dx`/`dz` into the run branch's locals) | `Cyclops_Fight` (tentative) |
| `Cyclops_TurnToPlayer` | turn to the player (state 2, 40 frames), else back to wandering (state 4) | `Cyclops_Update` | matching | `Cyclops_TurnToPlayer` (tentative) |
| `Cyclops_PlayHitSounds` | hit sounds: player cry by type, 1/3 Cyclops grunt 7–9 | `Cyclops_Hurt`, `Cyclops_KnockedDown`, `Cyclops_Collide` | matching | `Cyclops_PlayHitSounds` (tentative) |
| `Cyclops_Hurt` | hurt 0xAB, back to main when done | `Cyclops_TryBlock`(compared), `Cyclops_Collide` | matching | `Cyclops_Hurt` (tentative) |
| `Cyclops_Update` | main state (see summary) | `Cyclops_Create` / `Cyclops_Defeated` / `Cyclops_Hurt` / `Cyclops_KnockedDown` / `Cyclops_Collide` (as `unk_170`); tu_304C0 `Obj_Release`, `Actor_SpellHitUpdate` | matching | `Cyclops_Update` (tentative) |
| `Cyclops_KnockedDown` | knocked back: slide 1200 (+500 while player anim 0x14F) along `unk_50` for `unk_68` frames, fall 0xAE, get up 0xB3 (effect `CyclopsShockwave_Create(0x6C)` at its position) | `Cyclops_Collide` | matching | `Cyclops_KnockedBack` (tentative) |
| `Cyclops_TryBlock` | block check: 0xB8 ignores, blocks while player `unk_C4 < 0xB00` (effect `Spark_Create`, sound 0x86/0x87) | `Cyclops_Collide` | matching | `Cyclops_TryBlock` (tentative) |
| `Cyclops_Collide` | collide with `other` (9 args; same role as `Minotaur_Collide` plus `knockDown`, `arg8` angle for `Obj_InHitArc`) | tu_304C0 `Obj_BumpActors`, `Actor_SpellHitUpdate`; `Arrow_Update`, `Iolaus_ScanContacts`, `Hercules_ScanContacts`, `Hercules_Spells`, `Serena_Actions`, `Serena_ScanContacts` | matching: DEATH/ATTACK1/BLOCK set their sizes after the hit block, the hit macro tests `Obj_TakeDamage` true first, nested distance test, `fabsf(d) > size`, the hit section one if-block ending `result |= 1;`, `pushOther` a local copy of the stack argument declared last, the `damage == 0` and `fabsf(d) > range[i]` returns split, and the knock-back angle computed in each arm of `if (other != NULL)` (`d = 0x4000 - ABS(angle); if (d < 0) d = -d; d >>= 13;`) | `Cyclops_Collide` (tentative) |
| `Cyclops_Footsteps` | footsteps (0xA8, 0xAD; 0xB1 sfx 0x10/0x11 bank 1; 0xA5 has no first step frame, so silent — original bug) | `Cyclops_Update` (sfx 0x3C when on a floor object) | matching (`do { } while (0)` around the second-step `if` body) | `Cyclops_Footsteps` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/actors/cyclops` | `src/game/actors/cyclops` | tentative | DLCYKE_* strings, `cykelair` level, `@CYCLOPS` model |
| functions above | `Cyclops_*` as in the table | tentative | structure identical to minotaur.c |
| `sCyclopsDeathDone` | — | | written only |

## Proposed atlas changes

- `gModelSlotObj+0x34`, `gDialogCamTargets+0x20`: written as `Object *` array elements here (`extern Object *X[]`,
  file-local); their owners (tu_0A450 / camera) should say what they are.
- `Cyclops_Collide` takes 9 arguments (`Minotaur_Collide`'s 8 plus `arg8`, passed to
  `Obj_InHitArc`); prototype in the new `tu_4A0E0.h`.
- `CyclopsShockwave_Create` (tu_7A8B0) returns an `Object *` (an effect; position written at `unk_FC`);
  prototype `Object *CyclopsShockwave_Create(s32 arg0)` added to `tu_7A8B0.h`.
- `sCyclopsDeathDone` could be `s32[4]`.

## Toolchain / matching notes

- The create function only matched once its two global stores were array elements
  (`MEM_IN_STRUCT` scheduling) and the field stores followed `Minotaur_Create`'s order.
- `Cyclops_Wander`: homeX/state took $s5/$s4 the wrong way round (priorities 0.0625 vs 0.0633).
  `do { x = obj->worldPos[0]; hx = homeX; } while (0); dx = x - hx;` gives homeX a loop-weighted
  third reference (it wins $s4), and with the load first in that block the `cvt.s.w` keeps `$f0`.
- `Cyclops_Collide`: the ROM's knock-back select is two `WrapAngleS16` calls cross-jumped by
  jump2. A call per arm with the code after it in the join makes `angle` a two-set global (copied
  into `$v1`); repeating the whole chain in each arm keeps the call result in `$v0`. `d >>= 13`
  in place (no separate shift result, which local-alloc put in `$v0`) leaves `d` only `$v1`'s
  preference. Splitting two of the three `damage == 0 || fabsf(d) > range[i]` returns gives
  `result` the references to win $s5 over `pushOther` (24 refs / 430 insns against 8 / 108).
- `Cyclops_Update`: the ground snap (`gFloorY = unk_138; Obj_MoveAndLand(obj, 1); ...`) is
  written in every branch; gcc cross-jumps the copies into the ROM's shape. The distance uses
  `Obj_Distance(player, obj, 1, 1)` while the player is alive and `(obj, player)` otherwise.
- `Cyclops_KnockedDown`: an if/else chain with `unk_58 >= -2 && unk_58 < 0` (folded into the ROM's
  unsigned range test); a `switch` gives a different tree.
- `Cyclops_Hurt` needs the `done` temporary (store of `unk_68` after the call).

## Identification pass

`gModelSlotObj+0x34` is `gModelSlotObj[13]` (model slot 13) and `gDialogCamTargets+0x20` is `gDialogCamTargets[8]`; the C writes
them as array elements. `CyclopsShockwave_Create` (effects) is the Cyclops's shock wave when it gets up.

## Object vars view

`vars.cyclops` (CyclopsVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create |
| 0x30 | flashStep | Cyclops_Collide `= arg5`; Cyclops_TryBlock |
| 0x34 | spawnGroup | create |
| 0x38 | knockdownDamage | Cyclops_Collide |
| 0x40 | wanderRadius | radius argument of Cyclops_Wander |
| 0x44 | wanderTimers | packed: walk timer << 16 \| turn timer (p6 lands here via Actor_SetParams) |
| 0x48 | wanderHeading | low half: heading / direction from the player; high half kept, unused |
| 0x4C | hold | create 0 |
| 0x50 | throwHeading | Cyclops_KnockedDown |
| 0x54 | range | `unk_54 >= Obj_Distance(gPlayer, obj, 0, 1)` |
| 0x58 | damageTaken | Cyclops_KnockedDown |
| 0x5C | wakeState | Cyclops_Update |
| 0x60 | homeX | create `= x` |
| 0x68 | downTimer | Cyclops_KnockedDown |
| 0x6C | dialogTrigger | create `= Trigger_Add(..)`; `gTriggers[unk_6C].activated = 1` |
| 0x70 | homeZ | create `= z` |
| 0x74 | state | packed: state timer << 16 \| state |
| 0x78 | attackDelay | Cyclops_Fight |
| 0x84 | dropItem | create |
| 0x88 | battleSong | Cyclops_Update/Cyclops_Defeated |
