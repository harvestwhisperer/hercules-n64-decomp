# src/game/actors/mnem — the "MNEM" boss

## Summary

A boss object (type 0x12) in the style of `src/game/actors/braxis`: create / update / defeated / hurt
functions installed in `Object.unk_170`, plus the update of the rocks it throws.

- **Identity**: `Mnem_Defeated` starts the dialog `"DLHIND_MNEM_DEFEATED"` when it dies (the ROM
  also has `"DLHIND_MNEMLAIR_READ"`), the same pattern as Braxis
  (`"DLSTR04_BRAXIS_DEFEATED"`). `mojo/actor_spawn` creates it with `Mnem_Create(x, y, z,
  model)` (model slot 6, 7 or 8) and stores it in `gBoss`, the shared boss pointer.
- **States** (`unk_68`): 0 wait until `gDialogVars.unk_94` (label `gDialogVars+0x94`) reaches 7 —
  tu_0A450 `MnemSpout_Update` increments it and sets `gBoss->unk_170 = Mnem_Resume`;
  1 rise from 1450 units below (`unk_6C` = resting height) with screen shake, a looping sound
  emitter (`unk_190`) and a music change (`Audio_SendCmd(4, 0)`, `(3, 14)`) at the end;
  2 choose an attack at random; 3 pick up a rock (`Obj_CreateModel(0x65)`, type 0x20, child model
  0x4C type 0x45) and throw it at the player (`Mnem_RockUpdate` update, heading/pitch from
  `atan2s`); 4 and 5 projectile attacks with `ParticleGen_Create(7, …, gBoss, player, 3100, 20,
  player height - 100, &gMnemPalmMtxLocal / &gMnemHeadMtxLocal, 32 / 26)`.
- Animations: 0x2C at creation, 0x2D hurt, 0x2E rise, 0x2F/0x30/0x32 attacks, 0x31 death;
  0x2E–0x30 and 0x32 play once (`ModelActor_AnimOnce`), the others loop (`ModelActor_AnimLoop`).
- Hurt (`Mnem_Hurt`): called by tu_0A450 `MnemTarget_Update`; 12-frame countdown `sMnemHurtTimer`
  (this TU's `.bss`) to the hurt cry; releases the held rock/projectile.
- Resources: `ModelSlot_LoadWithGeom(0x65, 0x6E8)` and `Resource_LoadModel(0x4C, 0x6E9)` (both models;
  PAL `0x6C9`/`0x6CA`, the same entries — identical sha1 in the archive index).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Mnem_Create` | create at (x, y, z) with a model slot; glow child; stores into `gModelSlotObj[model]` | `actor_spawn` | matching (us, pal) | `Mnem_Create` (tentative) |
| `Mnem_Defeated` | defeated: death anim, cries, stop music; at the end free, reset camera, dialog | `Mnem_Update` | matching | `Mnem_Defeated` (tentative) |
| `Mnem_Update` | main update / state machine | `unk_170` (from `Mnem_Create`, `Mnem_Resume`) | NON_MATCHING: scheduling of the rock set-up stores (10 insns) | `Mnem_Update` (tentative) |
| `Mnem_Hurt` | hurt | tu_0A450 `MnemTarget_Update` | matching | `Mnem_Hurt` (tentative) |
| `Mnem_Resume` | state 2, back to `Mnem_Update` | tu_0A450 `MnemSpout_Update` (as `unk_170`) | matching | `Mnem_Resume` (tentative) |
| `Mnem_RockUpdate` | thrown rock: spin, fly, floor; on collision impact sound and free | `unk_170` of the rock | matching | `Mnem_RockUpdate` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Mnem_Create` … `Mnem_RockUpdate` | `Mnem_*` as above | tentative | dialog `"DLHIND_MNEM_DEFEATED"` started on death |
| TU `src/game/actors/mnem` | `src/game/actors/mnem` | tentative | same |
| `sMnemHurtTimer` | `sMnemHurtTimer` | tentative | 12-frame countdown in `Mnem_Hurt` |

## Proposed atlas changes

- `Object`: `pad_80` split into `s32 unk_80` (rock spin speed, added to `unk_C`) + `pad_84[4]`
  (done). `unk_4C` is used as an `Object *` here (held rock/projectile), `unk_78` and `unk_88`
  as child `Object *`, `unk_190` as the sound emitter `Object *`.
- `DialogVars`: `pad_94` split into `s32 unk_94` (`gDialogVars+0x94`, counter that wakes this boss)
  + `pad_98[4]` (done; the layout is unchanged).
- Prototype fixes (done; both return a value that this TU uses): `ModelActor_AnimLoop` `void` → `s32`
  (1 when the looping animation wraps, like `ModelActor_AnimOnce`), `Obj_MoveAndLand` `void` → `s32`
  (non-zero on collision).
- New prototypes: `ModelActor_StartAnim`, `ModelActor_RestartAnim` (tu_3E260, `(Object *, s32 anim, s32 speed)`),
  `Obj_PickUp`, `Actor_OutOfRange` (tu_304C0), `Obj_GetMtxWorldPos`, `Obj_DrawModelProp` (tu_13540),
  `Obj_HitPlayerInRange` (tu_0A450). Signatures are from these call sites only.
- `gModelSlotObj`: `Object *[]` indexed by model slot (written here); no owner in the atlas.
- `gMnemPalmMtxLocal`, `gMnemHeadMtxLocal`, `gMnemPalmMtx`: passed by address as effect parameters
  (`gMnemPalmMtxLocal`'s first word is also passed by value to `Obj_GetMtxWorldPos`); declared `s32` here.

## Version differences

Line for `docs/version_diffs.md` (PAL immediates): `Mnem_Create` loads resources
`0x6C9`/`0x6CA` instead of `0x6E8`/`0x6E9` (same entries; PAL's archive is 0x1F shorter).

## Toolchain / matching notes

- `Mnem_Create` matches once `obj->unk_18 = 0xFF` comes right after `obj->priority = 2`
  (the same store-order change may fix `Braxis_Create`, which is NON_MATCHING for a `0xFF`
  register allocation).
- `Mnem_Defeated`: one `Object *` local for the child and the held object; `Mnem_RockUpdate`
  reassigns `obj = obj->unk_88` before freeing the child (the ROM keeps both in `$s1`).
- `Mnem_Update`: the animation test is a `switch` with `case 0x2E..0x30, 0x32` (an `||`
  of comparisons is folded into `or`); the distance argument of `Actor_OutOfRange` is a ternary in
  the call; the rock's delta vector is an `f32[3]` on the stack (separate locals take
  `$f20`–`$f26`).

## Object vars view

`vars.mnem` (MnemVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x4C | hold | Mnem_Update `unk_4C.w = (s32)ParticleGen_Create(..)`; Obj_PickUp(rock, obj) |
| 0x50 | unk_50 | Mnem_Update `obj->unk_50 = 0` |
| 0x68 | state | Mnem_Update switch; Mnem_Resume |
| 0x6C | restY | create `= y`; Mnem_Update (s32: lwc1+cvt.s.w) |
| 0x78 | palmGlow | create `unk_78 = (s32)child` |

`vars.mnemRock` (MnemRockVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | Mnem_Update |
| 0x30 | kind | Mnem_Update |
| 0x4C | hold | Mnem_Update |
| 0x50 | speed | Mnem_RockUpdate `MulSin(unk_50, rotY)` |
| 0x54 | alpha | Mnem_Update |
| 0x6C | unk_6C | Mnem_RockUpdate |
| 0x80 | spin | Mnem_RockUpdate |
| 0x88 | ownerModel | rock->unk_88 = (s32)child |

Other objects: an attack particle generator it holds is stopped with `vars.pgen.state = 3`.
