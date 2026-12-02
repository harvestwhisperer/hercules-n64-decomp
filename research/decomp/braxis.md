# src/game/actors/braxis — decompilation notes

## Summary

The Braxis boss actor (object type 0x13, model 9): a create function and three per-frame
state callbacks installed in `Object.unk_170`.

Evidence:
- String `"DLSTR04_BRAXIS_DEFEATED"` (`.rodata` 0x80002F5C), passed to `Dialog_LoadByName` by
  `Braxis_Defeated` once the object has faded out and the player (`gPlayer`) still has health.
- `mojo/actor_spawn` calls `Braxis_Create(x, y, z)` and stores the result in `gBoss`;
  `Braxis_Update` passes `gBoss` as the owner of the attack object it spawns.
- `Braxis_Create` creates the object with `ModelActor_Create(9, ...)` (model-actor create:
  `rsc_get_data(gModelSlotRsc[model])`, `Obj_Create`, `ModelActor_Draw` as update), health
  `unk_B4 = unk_B8 = 10000` (replaced for level-spawned actors by `Actor_SetParams`: MOJO p1, else the type default in `research/decomp/mojo.md`), scale 32.0 (`scale` is 256 = 1.0), collision sizes
  `unk_128/12C = 300`, `unk_130 = 2000`. `ModelActor_SetAnim` has a special case for model 9.
- Animations (via `ModelActor_SetAnim(obj, anim, 0x100)`): 0x36 at creation and in state 2,
  0x37/0x38 states 3/4 (turning), 0x39 attacking, 0x3A state 1 out of range, 0x3B hurt,
  0x3C death, 0x3D after 0x3C ends (`ModelActor_SwitchAnim`).
- Sound effects (bank 2, `Audio_PlaySfxAt`): 0x3C attack, 0x3E death, 0x41/0x42 close-by
  growl, 0x43..0x45 hurt.

Object fields used (offsets in `Object`):
`unk_8` heading; `unk_14` = `RenderState_Pack(1,1,0,3,0,0,1,0)`; `unk_18` 0xFF at creation,
decremented by 3 per frame while dying, destroyed at <= 0 (fade/visibility; the child object's
`unk_18` is set 0xFF while attacking and 0 otherwise); `priority` 8; `unk_28` cleared (the camera
object `gCamera` keeps its mode there: `Camera_SetMode` returns early when `unk_28 == mode`, so
Braxis writes -1 to force the change); `unk_68` attack object (its own `unk_68 = 3` stops it);
`unk_6C`/`unk_70` spawn x/z; `unk_74` state; `unk_78` turn target heading; `unk_7C` turn frames
left; `unk_90` child object (from `GlowDisc_Create(NULL, NULL, 16, 3.0f)`: type 0x47, `unk_5C =`
Braxis, `unk_AC = &gBraxisJawMtxLocal`, a matrix index written by `ModelActor_Draw`); `unk_A4` current
animation; `unk_B4` health; `unk_FC` position; `vel`; `unk_124` (copied from the skeleton at
animation change; > 6.0 gates the attack: animation time); `unk_138` spawn y; `unk_170` state;
`destroy`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Braxis_Create` | create Braxis at (x, y, z), state 3, update `Braxis_Update`, child effect object; returns it | `actor_spawn` (stored in `gBoss`) | NON_MATCHING: `0xFF` is kept in `$s4` across the calls in the ROM (x/z also swap `$s1`/`$s2`); C gives it `$s3` after y dies | `Braxis_Create` (tentative) |
| `Braxis_Defeated` | defeated: stop the attack object, death animation + sfx 0x3E, destroy the child; fall (`vel[1]` -300 during anim 0x3C, else -900 and fade by 3); at fade end destroy self, `gCameraFov = 45.0f`, camera mode 2 (`Camera_SetMode(gCamera, 2, 1)`), start `DLSTR04_BRAXIS_DEFEATED` if the player lives | `Braxis_Hurt`, `Braxis_Update`, itself (as `unk_170`) | matching | `Braxis_Defeated` (tentative) |
| `Braxis_Hurt` | hurt: (only when no attack object is out) hurt animation 0x3B, random cry 0x43..0x45, hide the child; slides forward at speed 0x60E; back to `Braxis_Update` when the animation ends (`ModelActor_AnimOnce`); dies if health <= 0 | `tu_72FD0` `Serena_Actions` (an aimed shot that hits Braxis: `Obj_TakeDamage(NULL, target, damage)`, then this) | matching | `Braxis_Hurt` (tentative) |
| `Braxis_Update` | main state: moves forward at 0xC1C along the heading. State 1: turn to the player (`Obj_TurnToward`); dist < 1000 → state 2 + growl; dist < 10000 → attack animation and, once `unk_124 > 6`, spawn the attack object (`ParticleGen_Create(7,0,0,250,6,0, Braxis, player, 3600, 36, player->unk_12C - 100, &gBraxisJawMtxLocal, 48)`) and show the child; else walk. State 2: idle, `Obj_PlayAnimCycleSfx`; dist > 16000 → random turn state 3 (heading - 0x4000) or 4 (+0x4000) for 120..240 frames. States 3/4: turn (see below) until `Obj_InView(obj, player, 0x2000, 0)` (facing the player) → state 1 | set as `unk_170` by `Braxis_Create`, `Braxis_Hurt` | matching | `Braxis_Update` (tentative) |

States 3/4 call `AngleApproach(obj->unk_7C, obj->unk_8, 16)` (approach angle `unk_7C` from the
heading by 1/16): `unk_7C` is the frame counter, not the target heading stored in `unk_78`, which
is never read. Looks like an original bug; kept as is.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Braxis_Create` | `Braxis_Create` | tentative | creates the actor whose death starts `DLSTR04_BRAXIS_DEFEATED`; result kept in `gBoss` |
| `Braxis_Defeated` | `Braxis_Defeated` | tentative | its own string `DLSTR04_BRAXIS_DEFEATED`, death animation, self-destroy |
| `Braxis_Hurt` | `Braxis_Hurt` | tentative | hurt animation/cry, returns to the main state |
| `Braxis_Update` | `Braxis_Update` | tentative | main per-frame state machine |
| `gBoss` | `gBoss` | tentative | `actor_spawn` stores `Braxis_Create`'s result; passed as attack owner |

## Proposed atlas changes

- `Object` (done in pads, report only): split `pad_4`, `pad_14`, `pad_28`, `pad_64`, `pad_94`,
  `pad_A8`, `pad_108`, `pad_134` into `unk_8` (heading), `unk_14`, `unk_28`, `unk_68`..`unk_7C`,
  `unk_94`, `unk_98`, `unk_9C`, `unk_A4` (current animation), `unk_AC` (`void *`), `vel[3]`
  (0x108), `accel[3]` (0x114), `unk_124`, `unk_128`, `unk_12C`, `unk_138`. Offsets and
  `SIZE_ASSERT` unchanged.
- Existing field types that do not fit this actor (change not made): `unk_90` is
  "sound emitter: active" (`s32`) but here holds an `Object *` (child); `unk_5C` (`s32`) holds
  the owner `Object *` in the child; `unk_68` holds an `Object *` here and a command (3 = stop)
  in the attack object. The C casts. A union or `Object *` member would read better.
- `unk_18`: comment "fade/visibility, 0xFF = full" (decremented to 0 while dying).
- New `D_` types: `gCamera` is the camera `Object *`; `gBoss` `Object *`;
  `gBraxisJawMtxLocal` `s32` (matrix index from `rot_num`); `gCameraFov` `f32`.

## Toolchain / matching notes

- Chained assignment `a = b = c;` stores `b` first: this fixed `unk_B4/unk_B8`, `scale[]`,
  `unk_128/12C` and `vel[0]/vel[2]` store order.
- `Braxis_Defeated` needed the child in a local (`child = (Object *)obj->unk_90`) so the load
  goes to `$a0` once.
- `Braxis_Create`: tried a local for `0xFF`, `child->unk_2C = obj->unk_18`, and all 720 orders
  of the first stores (best: 11 instructions off, registers right but scheduling wrong). Left
  NON_MATCHING.

## Object vars view

`vars.braxis` (BraxisVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x68 | attack | Braxis_Update |
| 0x6C | homeX | create |
| 0x70 | homeZ | create |
| 0x74 | state | Braxis_Update switch |
| 0x78 | turnTarget | Braxis_Update |
| 0x7C | turnFrames | Braxis_Update |
| 0x90 | jawGlow | create `unk_90 = (s32)child` |

Other objects: the attack particle generator is stopped with `vars.pgen.state = 3` (ParticleGenVars).
