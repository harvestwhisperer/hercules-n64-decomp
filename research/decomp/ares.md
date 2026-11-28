# src/game/actors/ares — decompilation notes

## Summary

The TU is the **armed humanoid enemy actor** (object type 0x18) shared by twelve model
slots, plus the code that only the boss **Ares** (model slot 0x16) runs. The TU id `ares` is
right about the boss but narrower than the TU.

Evidence for the actor family:
- One creator, `func_8004B80C(x, y, z, weaponModel, model)`, sets `type = 0x18` for every
  model. `mojo/actor_spawn` calls it for actor 2 (model 0xE), 7 (0x14), 15 (0x15),
  32/33/34/50 (0xF-0x12, with a random weapon model 0x5D + rand), 39 (0x16) and 19, 28-30,
  42-45, 51, 52 (0x17-0x20). `actor_type_load` loads the models: 0xE-0x12 = resources
  0x42F-0x433, 0x14 = 0x7C3, 0x15 = 0x7AB, 0x16 = 0x199, 0x1D-0x20 = 0x648-0x64B. All of
  them are 23-node `Bip01` rigs with nodes named `Sheath` and `Weapon`.
- Each actor carries a weapon object (`unk_5C`, from `func_8000BB28(weaponModel)`) drawn
  by `func_8004B750` / `func_8004B7D8`, with a trail effect (`TrailEffect_Create`, stored in
  `weapon->unk_50`, updated by `func_8004BF44`, drawn by `DrawTrailEffect`). The hit sound
  depends on the weapon model (0x5D/0x5E: bank 1 fx 0x82-0x84, else 0x72/0x73; 0x5E swings
  with fx 0x2F).
- Two animation sets: slots 0xBA-0xDC (`func_8005175C`, base `unk_88 = 0`) and 0xE2-0x100
  (`func_8005154C`, `unk_88 = 0x28`, models 0x17-0x1C). `actor_type_load` calls
  `func_8005175C` for its actors 2, 7, 15, 32, 33, 34, 39, 50.
- Models 0x17-0x20 (except 0x1C) start as town people (`func_8004F9DC`): they add a dialog
  trigger named `D_800C7FA8[unk_48]` (`Trigger_Add(obj, 6, 1, 400, 1, ...)`), register
  themselves in `D_800BCA38[model]` / `gDialogCamTargets+0x30` (dialog object tables) and turn hostile
  (`unk_170 = func_8004DA10`, loading their animation set) when a dialog sets
  `gDialogVars+0x70` to their `unk_48`.

Evidence for Ares (model slot 0x16):
- `actor_spawn` stores only the actor-39 result (model 0x16, weapon 0x5D) in `gBoss`.
- `actor_type_load` case 39 loads model resource 409 into slot 0x16; resources 410/411 are
  the `areslair` mojo level and its texture bank; model 409's textures are named
  `Arface`, `Arneck`, `Ahair`, `Abutt`, ... .
- `func_8004BC6C` (defeated) starts `"DLSTR06_ARES_DEFEATED"` (first entry of the DLSTR06
  dialog files 738-744) only for model 0x16.
- Only model 0x16: summons waves at half health (`Ares_SummonWaves`), splits into three
  (`Ares_Split`, copies in `.bss` `sAresCopy1`/`sAresCopy2` vanish through
  `Ares_CopyVanish`), damage dealt doubled (`<< isAres` in `func_8004E72C`), detection range
  25000, own sounds (bank 2: 0x30-0x33 attack, 0x35/0x36 death, 0x37-0x39 hurt, 0x3A new
  wave, 0x3B summon).
- In area 0x2D (`gCurrentArea`) every type-0x18 actor and thief killed increments
  `gAresWaveKills`; `Ares_SummonWaves` waits for it to reach 4 per wave (thieves, then actors 0x20,
  0x21, 0x22, 0x32 at the four points `gAresLairObjects[0..3]`), so area 0x2D is Ares' arena.

Object fields (this actor): `unk_10` model slot; `unk_34` kill counter index
(`gSfxVolume[unk_34]++` when defeated; Ares regenerates 5 health/frame while < 0);
`unk_38` damage taken before being knocked down; `unk_3C`/`unk_6C` home z/x; `unk_40`
wander radius; `unk_44` speed (130 = normal, 100 at creation); `unk_48` town person id;
`unk_50` knock-back direction; `unk_54` dialog range; `unk_58` damage taken recently, or
knock-down phase -1..-5; `unk_5C` weapon object; `unk_60` attack cool-down; `unk_64`
detection range; `unk_68` knock-down slide frames; `unk_70` "skip dazed" flag;
`unk_74` state timer << 16 | state; `unk_78` walk timer << 16 | turn timer; `unk_7C` turn
target (low half); `unk_80` sector (-1 none); `unk_88` animation base; `unk_8C` trigger
index; `unk_98` fight timer << 16 | fight move; `unk_9C` engaged flag (Ares: 0 normal,
1 summoning, 2 split, 3 last stand; copies -1/-2); `unk_D4` alerted.

Data owned: `.rodata` 0x80003280-0x80003C5F; `.data` `gAresWave` (0x20 bytes, only the
first word used: Ares wave state 0-6); `.bss` `sAresCopy1`, `sAresCopy2` (Ares copies).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `func_8004B750` | draw: `ModelActor_Draw`, then the weapon (`Obj_DrawAttached`) and its trail unless a town person is still waiting | `update` (set by the creator); tu_304C0 `Obj_Throw`, `Obj_Release` | matching | `Warrior_Draw` (tentative) |
| `func_8004B7D8` | draw via `ModelActor_DrawAttached` plus the weapon | tu_304C0 `Obj_PickUp`, `Actor_Grabbed` | matching | — |
| `func_8004B80C` | create (x, y, z, weapon model, model slot): type 0x18, health 1, scale 16, sizes 200/300/125, weapon + trail (colour and detection range by model; 20000 in area 0x2D), anim base+0xBF | `actor_spawn` (actor 39 → `gBoss`), `Ares_Split` | NON_MATCHING: int→float conversion scheduling (known creator issue) | `Warrior_Create` (tentative) |
| `func_8004BC6C` | defeated: fall anim (on back/front by `Obj_CanMoveBack`/`Obj_CanMoveForward`, else 0xC3), fade by 6, free self and weapon; counts the kill; Ares: copies vanish, `DLSTR06_ARES_DEFEATED` | `func_8004D368`, `func_8004DA10`, `func_8004E72C`, `func_80050934`, itself | matching | `Warrior_Defeated` (tentative) |
| `func_8004BF44` | trail update: freed with the owner; drawn during attack anims | trail `unk_170` | matching | `WarriorTrail_Update` (tentative) |
| `func_8004BFD8` | wander around home within radius / sector (like `Minotaur_Wander`) | `func_8004D82C`, `func_8004DA10` | NON_MATCHING: `$s` register swaps | `Warrior_Wander` (tentative) |
| `func_8004C5A8` | fight: run beyond 900, approach/circle/lunge 265-900, close: attack (`func_8004FE40`) or face | `func_8004DA10` | NON_MATCHING: registers and RandRange tail sharing | `Warrior_Fight` (tentative) |
| `func_8004CF28` | hit sounds (player cry by player type, own cry by model) | `func_8004D178`, `func_8004D368`, `func_8004E72C` | matching | `Warrior_PlayHitSounds` (tentative) |
| `func_8004D178` | hurt (0xC7/0xC8 + hit effect) → back to `func_8004DA10`; Ares at half health → summon | `func_8004E72C`, itself | matching | `Warrior_Hurt` (tentative) |
| `func_8004D368` | knocked down: slide, fall, get up, dazed 70 frames; dies if out of health | `func_8004E72C`, `func_80050934`, itself | matching | `Warrior_KnockedDown` (tentative) |
| `func_8004D82C` | turn to the player (state 2, 40 frames) or back to wandering (like `Minotaur_TurnToPlayer`) | `func_8004DA10` | matching | `Warrior_TurnToPlayer` (tentative) |
| `func_8004DA10` | main state (see C comment) | creator / many states as `unk_170` | matching | `Warrior_Update` (tentative) |
| `func_8004E72C` | collide with `other` (10 args; like `Cyclops_Collide` plus block chance) | tu_304C0 `Obj_BumpActors`; `Arrow_Update`, `Iolaus_ScanContacts`, `Hercules_ScanContacts`, `Serena_Actions`, `Serena_ScanContacts` | NON_MATCHING: block layout (0x1074 vs 0x12B0) | `Warrior_Collide` (tentative) |
| `func_8004F9DC` | town person waiting for its dialog | creator (`unk_170`) | matching | `Warrior_WaitDialog` (tentative) |
| `func_8004FCC8` | block check (1 in 3 for 0x14/Ares, else 1 in 4; spark `Spark_Create` + clang 0x86/0x87) | `func_8004E72C` | NON_MATCHING: obj/result `$s0`/`$s1` swap | `Warrior_TryBlock` (tentative) |
| `func_8004FE40` | choose an attack when close; returns 1 when it starts circling | `func_8004C5A8` | NON_MATCHING: block layout / tail merging | `Warrior_ChooseAttack` (tentative) |
| `func_80050528` | forward movement during the attack animations | `func_8004DA10` | matching | — |
| `func_8005075C` | hit by a spell (its `Actor_SpellHit`): stun flag `mode.stun.spellStun` = arg2 (`D_800B6AEC`), `flashStep` = arg3, damage in `mode.stun.damage`; state `func_80050934` | tu_6BA50 `Hercules_Spells` (x2, case 0x18) | NON_MATCHING: one register move in the angle code | `Warrior_SpellHit` (tentative; earlier proposal `Warrior_Grabbed` was wrong) |
| `func_80050934` | spell-stunned (its `Actor_SpellHitUpdate`); once `mode.stun.spellStun` is cleared takes `mode.stun.damage` (dies or knocked down) | `func_8005075C`, `unk_170` | matching | `Warrior_SpellHitUpdate` (tentative) |
| `func_80050A0C` | footsteps (like `Minotaur_Footsteps`, 4000 range) | `func_8004DA10`, `func_8004F9DC` | matching | `Warrior_Footsteps` (tentative) |
| `Ares_SummonWaves` | Ares summons four waves, then splits | `func_8004D178`, `func_8004D368`, `func_8004DA10`, `unk_170`; tu_304C0 `Obj_Release`, `Carried_Update` | matching | `Ares_SummonWaves` (tentative) |
| `Ares_Split` | Ares splits into three (copies walk off sideways 40 frames) | `Ares_SummonWaves`, `unk_170` | NON_MATCHING: constant registers / copy store order | `Ares_Split` (tentative) |
| `Ares_CopyVanish` | Ares copy vanishing (fade, free with weapon) | `unk_170` (set by `func_8004BC6C`) | matching | `Ares_CopyVanish` (tentative) |
| `func_8005154C` | load animation set 0xE2-0x100 once (`D_800BDD18`) | `func_8004F9DC`, `actor_type_load` | matching (all versions) | `Warrior_LoadAnims2` (tentative) |
| `func_8005175C` | load animation set 0xBA-0xDC once (`D_800BD2D8`) | `func_8004F9DC`, `actor_type_load` | matching (all versions) | `Warrior_LoadAnims1` (tentative) |

Original bugs kept: `func_8004D178` always ends with `unk_170 = func_8004DA10`, overriding
the Ares choice just made; `func_8004E72C` and `func_8005075C` test
`unk_10 >= 0x17 || unk_10 < 0x21` (always true) before marking the dialog trigger done.

## Proposed renames

Applied: the `Ares_*` names and the Ares data names. Not applied: `Warrior_*` and a family TU name (no string names the type-0x18 family); those functions keep their `func_` names.

"Warrior" is a placeholder prefix for the coordinator to choose (the models have `Weapon`
and `Sheath` nodes; no name string exists for the family). The Ares names are backed by the
evidence above.

| old | new | status | evidence |
|---|---|---|---|
| `src/game/actors/ares` (TU) | keep, or a family name such as `src/game/warrior` | tentative | Ares code + shared type-0x18 armed humanoid actor |
| `Ares_SummonWaves` | `Ares_SummonWaves` | tentative | model 0x16 only; waves of four at `gAresLairObjects`, counter `gAresWaveKills` |
| `Ares_Split` | `Ares_Split` | tentative | creates two model-0x16 copies |
| `Ares_CopyVanish` | `Ares_CopyVanish` | tentative | copies fade and free themselves |
| `func_8004BC6C` | `Warrior_Defeated` | tentative | death anim, `DLSTR06_ARES_DEFEATED` for Ares |
| `func_8004B80C` | `Warrior_Create` | tentative | creator, type 0x18 |
| other `func_` rows | names in the table above | tentative | behaviour, parallel to `minotaur`/`cyclops` |
| `gAresWave` | `gAresWave` / `sAresWave` | tentative | wave state 0-6 of `Ares_SummonWaves` |
| `sAresCopy1`, `sAresCopy2` | `sAresCopy1`, `sAresCopy2` | tentative | set by `Ares_Split` |
| `gAresWaveKills` | `gAresWaveKills` | tentative | incremented per kill in area 0x2D, compared with 4 |

## Proposed atlas changes

- `gAresLairObjects` (tu_66480 `.bss`): `Object *gAresLairObjects[4]` (Ares wave spawn points);
  `tu_66480.h` declares it `s32`, so `ares.c` casts `((Object **)&gAresLairObjects)[i]`.
- `Object` field types used through casts here: `unk_5C` = weapon `Object *`; the weapon's
  `unk_50` = trail `Object *`; the trail's `unk_2C` = owner `Object *`. A union or
  `Object *` members would read better (same report as braxis for `unk_5C`/`unk_90`).
- `gAresWave`: size 0x20 (`s32[8]`, only `[0]` used).
- `gTriggers[i].done` / `.range` are what the ROM addresses as `gTriggers+0x8`/`gTriggers+0x10`
  (`gTriggers` + 8 / + 0x10); those two rows could be dropped or noted as fields.
- Added prototypes (headers of other TUs): `func_8000BB28` (`Object *(s32 model)`,
  weapon object), `D_800BD2D8`, `D_800BDD18` (tu_0A450.h); `Obj_DrawAttached`, `ModelActor_DrawAttached`
  (tu_3E260.h); `Actor_Wander(obj, walkAnim, standAnim, homeX, homeZ)` (tu_304C0.h);
  new `mojo.h` with `actor_spawn(actor, x, y, z)` and `Actor_SetParams(obj, arg1, actor)`.

## Version differences

`func_8005154C` and `func_8005175C` differ in PAL only by their animation resource ids, all
30 lower (written once with an `SKA()` macro). Line for `docs/version_diffs.md`:
"`func_8005154C`, `func_8005175C` (ares): PAL animation resource ids are 30 lower."

## Toolchain / matching notes

- A jump table entry for values in range but not listed goes to `default`; in
  `func_8004DA10` the ROM table sends 0xC4/0xC5/0xD0/0xD9/0xDA/0xEC/0xED/0xF8 to the
  epilogue and the rest to the main code, so those values are explicit `case ...: return;`
  labels. `compare_func.py` cannot see this (relocations masked); only the full build did.
- `if (obj->unk_10 == 0x16) { f(..., speed * 8.0f); } else { f(..., speed * 10.0f); }` with
  the call written in both branches gives the ROM's `bnel` and shared call tail
  (`func_8004D82C`); a ternary or a `steps` variable does not.
- `x + (guRandom() % 2 + 0xC7)`: the ROM adds the constant to the random part first; only a
  temporary (`anim = guRandom() % 2 + 0xC7; ... obj->unk_88 + anim`) reproduces it.
- Two-case switch whose second case is trivial (`func_8004CF28`): case order 0x14, 0x15,
  default gives the ROM's `beq` / `beql` layout.
- `gDialogCamTargets+0x30` and `gDialogVars+0x70` as array elements (`[0]`) keep their stores in place
  (`func_8004F9DC`).
- Repeating the floor snap in each branch (`Obj_MoveAndLand(obj, 1)` / `(obj, 0)`) instead of
  a `fallOnly` variable, and `obj->unk_64 + 100 > Obj_Distance(...)` operand order, fixed
  the `$s0`/`$s1` allocation of the whole `func_8004DA10`.
- `func_8004D368`: the `unk_58` dispatch is an `if` chain (-1/-2 range test, -3, -4, -5),
  not a switch.

## Identification pass

Texture prefixes of the type-0x18 models: 0x42F `bar*` (barbarian), 0x430/0x432/0x433 `g*`,
0x431 `goon*`, 0x7C3 `sold*` (soldier), 0x7AB `s*` with `shelms`, 0x199 `A*` (Ares), 0x648-0x64A
`mn*` (townsmen), 0x64B `esk*`. Dialog: "Ares swooped down onto this town with his army of
soldiers", "Ares' skeletal minions" (p1999). No single family name; the prefix stays open.
`gDialogCamTargets+0x30` is `gDialogCamTargets[12]` (written as such); `gDialogVars+0x70` must stay an array or struct
(its address is kept in a register).

## Object vars view

`vars.warrior` (WarriorVars, `include/types/vars_enemy.h`): Object offset, field, evidence.

| off | field | evidence |
|---|---|---|
| 0x2C | weight | create =200; Actor_SetParams p0; Ares_Split copies it to the copies |
| 0x30 | flashStep | collide `unk_30 = arg5`; func_8005075C `= arg3`; func_80050934/func_8004FCC8 test != -1 |
| 0x34 | spawnGroup | func_8004BC6C kill count; func_8004DA10 `vid == 0x16 && unk_34 < 0` |
| 0x38 | knockdownDamage | collide `unk_58 >= unk_38 \|\| knockDown`; Ares_Split copies |
| 0x3C | homeZ | create `unk_3C = z`; homeZ argument of func_8004BFD8 / Actor_Wander |
| 0x40 | wanderRadius | radius argument of func_8004BFD8; Ares_Split copies |
| 0x44 | speed | `speed = unk_44 / 130.0f`; Ares_Split copies |
| 0x48 | variant | Actor_SetParams copies p7 only for actor types 0x13 0x1C-0x1E 0x2A-0x2D 0x33 0x34 (all func_8004B80C models); func_8004F9DC |
| 0x4C | hold | create 0; func_8004E72C first test |
| 0x50 | throwHeading | collide/func_8005075C write; func_8004D368 `MulSin(slide, unk_50)` |
| 0x54 | range | `gTriggers[unk_8C].range = unk_54`; `unk_54 >= dist`; Ares_Split copies |
| 0x58 | damageTaken | func_8004DA10 decay; func_8004D368 phase switch |
| 0x5C | weapon | create `unk_5C = (s32)weapon` |
| 0x60 | attackCooldown | RandRange(8,20) after attacks; decremented in func_8004DA10 |
| 0x64 | fadeDist | create switch on model |
| 0x68 | downTimer | func_8004D368 countdown |
| 0x6C | homeX | create `unk_6C = x` |
| 0x70 | flag.skipDaze / flag.playerNear | collide `= knockDown`; func_80050934 `= 1`; func_8004F9DC `dist < 400` |
| 0x74 | state | `(u32)unk_74 >> 16`, `unk_74 & 0xFFFF` |
| 0x78 | mode.wander.timers / mode.stun.spellStun | Actor_Wander; func_8005075C `unk_78 = arg2`; func_80050934 `unk_78 == 0` |
| 0x7C | mode.wander.heading / mode.stun.damage | `unk_7C & 0xFFFF`; func_8005075C `unk_7C = damage`; func_80050934 Obj_TakeDamage(.., unk_7C) |
| 0x80 | sector | `ObjectisInSector(obj, unk_80)`; `unk_80 == -1` |
| 0x84 | dropItem | create -1; Ares_Split copies get -1 |
| 0x88 | animBase | `ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, ..)` |
| 0x8C | dialogTrigger | func_8004F9DC `unk_8C = Trigger_Add(..)`; gTriggers[unk_8C].done |
| 0x90 | attackSlots | create 0 |
| 0x98 | fight.move / fight.split | `unk_98 & 0xFFFF`, `>> 16`; Ares_Split `unk_98 = 40; unk_98--` |
| 0x9C | phase.engaged / phase.ares | func_8004DA10 `unk_9C = 1`; Ares_SummonWaves/Ares_Split |

`vars.weapon` (WeaponVars, `include/types/vars_enemy.h`): the weapon object of func_8000BB28 (type
0x42) keeps the trail effect at 0x50 (`trail`, set in func_8004B80C, drawn by func_8004B750); 0x44 is
1 from func_8000BB28 and never read (`unk_44`).
