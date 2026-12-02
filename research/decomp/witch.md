# src/game/actors/witch — decompilation notes

## Summary

The witch enemy: object type 0x10 on model slot 0x21. A create function, three per-frame
states (`unk_170`) and the contact/hit handler that the attack code calls for this type.

Evidence:
- `mojo/actor_spawn` case 31 (`jtbl_800049E0[31]`) calls `Witch_Create(x, y, z)`.
  `actor_type_load` case 31 loads model resource 1941 (0x795) into model slot 0x21 and the
  skas 0x7AA, 0x7A1 and 0x7A9 into animation slots 0x20, 0x21 and 0x22, which are the only
  animations the TU uses.
- Model 1941 has 13 nodes (`Bip01 Head`, arms, `Spine`, `Pelvis`: no legs) and 20 textures
  named `witch01`..`witch20` (node and texture name tables, `docs/resources.md` model
  layout). The name "witch" comes only from those texture names; the legless model fits the
  behaviour of rising out of the ground and sinking back.
- `Witch_Create` creates it with `ModelActor_Create(0x21, x, y, z)`: type 0x10, priority 2,
  health `unk_B4 = unk_B8 = 10000` (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`), scale 16, `unk_128 = 110`, `unk_12C = 350` (how far it
  sinks below its spawn height), `RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0)`. It starts 350
  below its spawn height (`unk_68 = y`, `unk_6C = x`, `unk_70 = z`) and stores itself in
  `gModelSlotObj[0x21]` (its model slot), which nothing reads.
- Animations: 0x20 idle/move, 0x21 attack (started at speed 0x180 with `ModelActor_RestartAnim`),
  0x22 hurt and defeated.
- Sounds (`Audio_PlaySfxAt`): bank 0 0x76/0x77 in the attack swing (animation time 22..25,
  once per attack via `unk_DC`), bank 2 0x5D random ambient (1 in 3 every 16 frames while
  moving), bank 0 0x72/0x73 when its attack hits. `Witch_PlayHitSounds` plays an impact sound that
  depends on the player character type (`gPlayer->unk_10`: 1-2 → bank 0 0x72/0x73,
  3-4 → bank 1 0x7E..0x81).
- Hit effect: `ParticleGen_Create(6, pos, 0, 16, 16, 0, 11, height - 50, 300, 150, -1300, 15, 1)`
  at the witch (hurt) or at `other` (its attack hits).

Object fields used: `unk_58` damage taken recently (`+= damage` per hit, -2 per frame; at
>= 60 the hit makes it retreat for `RandRange(30, 90)` frames, stored in `unk_74`), `unk_60`
frames to the next attack while the player is within 320, `unk_7C` hurt sub-state, `unk_DC`
attack-sound countdown, `unk_34` index into the counter array `gSfxVolume` (incremented once
on defeat), `unk_138` floor height passed through `gFloorY` to `Obj_MoveAndLand`.
After each move it clamps `unk_FC[1]` between `unk_68 - unk_12C` and `unk_68` and calls
`Obj_RestorePosKeepRot` when clamping.

Floor tint: after `Obj_MoveAndLand`, if `gSurfaceObject` (an `Object *` set by the collision code
from the `gGeomSubset` list) is set, its `unk_48`/`unk_4C`/`unk_50` are used as an RGB colour
(0,0,0 → white) for `Ripple_Create(obj, rgb)` every other frame. The same block appears three
times (written out each time; the ROM has three copies).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Witch_Create` | create at (x, y, z), 350 below y; state `Witch_Update`, animation 0x20 | `actor_spawn` (type 31) | NON_MATCHING: scheduling of the first stores (same problem as `Braxis_Create`; a 200-step random search of store orders got from 34 to 23 differing instructions) | `Witch_Create` (tentative) |
| `Witch_Update` | main state. Health <= 0 → `Witch_Defeated`. During the attack animation 0x21: face the player, swing sound, drift forward at 320, then continue once the animation ends. Distance to the player (at least 3100 if the player is dead); `Actor_OutOfRange(obj, dist, 3000)` → `Obj_ReleaseAttackSlot` and stop. Within 320: rise 24/frame and attack every 16..36 frames; beyond 1400: sink 24 and move forward at 600; between: rise 16 and move when `Obj_TakeAttackSlot`; player dead: sink 8 | `unk_170` (from `Witch_Create`, `Witch_Hurt`, `tu_304C0/Actor_SpellHitUpdate`) | matching | `Witch_Update` (tentative) |
| `Witch_PlayHitSounds` | impact sound by player character type (see above), range 4000 | `Witch_Hurt`, `Witch_Contact` | matching | — |
| `Witch_Hurt` | hurt: animation 0x22, impact sound, hit effect at itself; when the animation ends animation 0x20 and sub-state 1: for `unk_74` frames sink 32, face the player and move backwards at 700, then back to `Witch_Update` | `Witch_Contact` | matching | `Witch_Hurt` (tentative) |
| `Witch_Rise` | rise by `step` up to `unk_68`; copy to `unk_138` | `Witch_Update` | matching | `Witch_Rise` (tentative) |
| `Witch_Sink` | sink by `step` down to `unk_68 - unk_12C`; copy to `unk_138` | `Witch_Update`, `Witch_Hurt`, `Witch_Defeated` | matching | `Witch_Sink` (tentative) |
| `Witch_Defeated` | defeated: count it in `gSfxVolume[unk_34]`, animation 0x22; then sink 16 per frame and destroy itself at the bottom | `Witch_Update`, `Witch_Contact` (also as `unk_170`) | matching | `Witch_Defeated` (tentative) |
| `Witch_Contact` | contact with `other` (player character or NULL), args `(obj, other, s32 range[3], maxDist, damage, arg5, push, arg7)`: attack hit on `other` (animation 0x21, time 25..33, `Obj_CanHit(obj, other, 0x6000, 320)`, not while `gPlayerInvulnTimer`; `other->unk_28 = 0xAA`, `unk_30 = 40`, `Obj_TakeDamage(obj, other, 95)`), range limits 200/600/200 and distance 200 → `Obj_PushOut`; then, if risen and `unk_74 == 0` and `Obj_InHitArc(other, obj, arg7, 0xA000)`: `unk_28 = 0xC4`, `unk_30 = arg5`, `Obj_TakeDamage(other, obj, damage)` → defeated or hurt. Returns bit 0 hit taken, bit 1 attack landed | `tu_304C0/Obj_BumpActors`, `tu_304C0/Actor_SpellHitUpdate`, `tu_56610/Arrow_Update`, `tu_66C50/Iolaus_ScanContacts`, `tu_6BA50/Hercules_ScanContacts`, `tu_6BA50/Hercules_Spells` (x2), `tu_72FD0/Serena_Actions`, `tu_72FD0/Serena_ScanContacts` | matching: the range limits are assigned on every path into the range tests (attack case, `default` that the move case falls into, the `else` of the spell-hit test), `push` is copied to a local, the distance test is `if (damage != 0) { if (dist > maxDist) return; inRange = FALSE; } else return;` | `Witch_Contact` (tentative) |

`busy` in the contact handlers: `other->unk_10` 1-2 with `unk_7C != 0`, 3-4 with `unk_50 != 0`,
or (1-5) `gDialogActive != 0` suppresses only the hit sound and effect, not the hit itself.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/actors/witch` | `src/game/actors/witch` | tentative | model 1941 textures `witch01`..`witch20`; type-31 spawner and loader |
| `Witch_Create` | `Witch_Create` | tentative | `actor_spawn` create call, model slot 0x21 |
| `Witch_Update` | `Witch_Update` | tentative | main per-frame state |
| `Witch_Hurt` | `Witch_Hurt` | tentative | hurt animation, retreat, back to main state |
| `Witch_Rise` | `Witch_Rise` | tentative | raises `unk_FC[1]` to the spawn height |
| `Witch_Sink` | `Witch_Sink` | tentative | lowers `unk_FC[1]` by up to `unk_12C` |
| `Witch_Defeated` | `Witch_Defeated` | tentative | health <= 0 state, kill count, self-destroy |
| `Witch_Contact` | `Witch_Contact` | tentative | per-type contact/hit handler called by the attack code |

## Proposed atlas changes

- `Object` (done, pads only): `pad_58` → `s32 unk_58`, `pad_80[8]` → `s32 unk_80; s32 unk_84`.
  Offsets and `SIZE_ASSERT` unchanged.
- Prototypes added (from the call sites): `tu_304C0.h` `Obj_PushOut`, `Obj_CanHit`,
  `Obj_TakeDamage`, `Obj_BumpActors`, `Obj_DropItem`, `Obj_InHitArc`, `Obj_TakeAttackSlot`,
  `Obj_ReleaseAttackSlot`, `Actor_OutOfRange`, `Actor_PlayFootstep`, `Obj_MoveTowards`, `Actor_SpellHitUpdate`;
  `tu_3E260.h` `ModelActor_StartAnim`, `ModelActor_RestartAnim` (same `(obj, anim, speed)` shape as
  `ModelActor_SetAnim`); `tu_0A450.h` `Obj_RestorePosKeepRot`; `tu_7A8B0.h` `Ripple_Create(obj, u8 *rgb)`.
- Existing prototypes changed (return value used by `tu_85C10`, both return in `$v0` in their
  asm): `collision.h` `Obj_MoveAndLand` `void` → `s32` (nonzero when it landed on the floor);
  `tu_3E260.h` `ModelActor_AnimLoop` `void` → `s32` (same kind of flag as `ModelActor_AnimOnce`).
- `ParticleGen_Create`: type 6 (hit effect) passes a position pointer as `arg1`, 11 as `owner` and a
  height (`unk_12C - 50`, truncated) as `target`; the C casts. The prototype's `owner`/`target`
  names fit only some types; `arg1` should be a pointer (`f32 *pos`).
- `gSfxVolume`: used here as `s32 []` indexed by `Object.unk_34` (1..), declared `extern s32`
  (effects volume) in `audio.c`. One of them is wrong or the label covers two variables; not
  resolved (declared locally in both TUs as `extern s32 gSfxVolume[];`).
- New data types (declared file-locally): `gSurfaceObject` `Object *` (object under the actor from
  the collision code; `unk_48`/`unk_4C`/`unk_50` RGB), `gPlayerInvulnTimer` `s32` (no enemy attack
  while set), `gModelSlotObj[0x21]` `Object *` (the per-model-slot object table).

## Toolchain / matching notes

- `a = b = c = v;` stores `b` before `a`: `scale[2] = scale[1] = scale[0]` and
  `color[2] = color[1] = color[0] = 0xFF` give the ROM's 0x154, 0x158, 0x15C order.
- A float range test that branches on `c.lt`+`bc1t` first is `!(t < lo) && t < hi`
  (`t >= lo` emits `c.le`).
- `if (dist <= 1400) { if (f()) ... } else { ... }` places the blocks in ROM order; the
  reversed `if (dist > 1400) ... else if (f())` does not.
- `switch (obj->unk_A4) { case 0x21: ...; case 0x20: ... }` gives the ROM's compare order
  (0x20 first) with the 0x21 body first; if/else-if does not.
- `if (x) var = 0;` on a flag compiles to `slt/negu/and` (the ROM's `push`/`canHit` updates).
- `Witch_Contact`: the four range limits stay in four saved registers only when they are
  assigned on every path into the range tests. Assigned once after the switch, cse2 makes
  `rangeX` an alias of `rangeDist` (same constant, longer life) and the 600 limit is rematerialized
  from `.rodata`; jump2 later cross-jumps the per-path copies into the ROM's single block.

## Object vars view

`vars.witch` (WitchVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x30 | flashStep | Witch_Contact `= arg5` |
| 0x34 | spawnGroup | Witch_Defeated |
| 0x58 | damageTaken | Witch_Update decay; Witch_Contact |
| 0x60 | attackDelay | Witch_Update |
| 0x68 | restY | create `= y`; Witch_Rise/Witch_Sink |
| 0x6C | homeX | create |
| 0x70 | homeZ | create |
| 0x74 | retreatFrames | Witch_Contact RandRange(30, 90); Witch_Hurt |
| 0x7C | hurtState | Witch_Hurt |
| 0x90 | attackSlots | create 0 |

Other objects: the floor surface `gSurfaceObject` is read through `vars.surface.color[]` (SurfaceVars,
`types/vars_actor.h`; MOJO p7..p9 of a collision -1 scrolling prop).
