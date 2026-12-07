# src/game/actors/ares — decompilation notes

## Summary

The TU is the **armed humanoid enemy actor** (object type 0x18) shared by twelve model
slots, plus the code that only the boss **Ares** (model slot 0x16) runs. The TU id `ares` is
right about the boss but narrower than the TU.

Evidence for the actor family:
- One creator, `Warrior_Create(x, y, z, weaponModel, model)`, sets `type = 0x18` for every
  model. `mojo/actor_spawn` calls it for actor 2 (model 0xE), 7 (0x14), 15 (0x15),
  32/33/34/50 (0xF-0x12, with a random weapon model 0x5D + rand), 39 (0x16) and 19, 28-30,
  42-45, 51, 52 (0x17-0x20). `actor_type_load` loads the models: 0xE-0x12 = resources
  0x42F-0x433, 0x14 = 0x7C3, 0x15 = 0x7AB, 0x16 = 0x199, 0x1D-0x20 = 0x648-0x64B. All of
  them are 23-node `Bip01` rigs with nodes named `Sheath` and `Weapon`.
- Each actor carries a weapon object (`unk_5C`, from `Weapon_Create(weaponModel)`) drawn
  by `Warrior_Draw` / `Warrior_DrawHeld`, with a trail effect (`TrailEffect_Create`, stored in
  `weapon->unk_50`, updated by `WarriorTrail_Update`, drawn by `DrawTrailEffect`). The hit sound
  depends on the weapon model (0x5D/0x5E: bank 1 fx 0x82-0x84, else 0x72/0x73; 0x5E swings
  with fx 0x2F).
- Two animation sets: slots 0xBA-0xDC (`Warrior_LoadAnimSet1`, base `unk_88 = 0`) and 0xE2-0x100
  (`Warrior_LoadAnimSet2`, `unk_88 = 0x28`, models 0x17-0x1C). `actor_type_load` calls
  `Warrior_LoadAnimSet1` for its actors 2, 7, 15, 32, 33, 34, 39, 50.
- Models 0x17-0x20 (except 0x1C) start as town people (`Warrior_WaitDialog`): they add a dialog
  trigger named `gNpcDialogNames[unk_48]` (`Trigger_Add(obj, 6, 1, 400, 1, ...)`), register
  themselves in `gModelSlotObj[model]` / `gDialogCamTargets+0x30` (dialog object tables) and turn hostile
  (`unk_170 = Warrior_Update`, loading their animation set) when a dialog sets
  `gDialogVars+0x70` to their `unk_48`.

Evidence for Ares (model slot 0x16):
- `actor_spawn` stores only the actor-39 result (model 0x16, weapon 0x5D) in `gBoss`.
- `actor_type_load` case 39 loads model resource 409 into slot 0x16; resources 410/411 are
  the `areslair` mojo level and its texture bank; model 409's textures are named
  `Arface`, `Arneck`, `Ahair`, `Abutt`, ... .
- `Warrior_Defeated` (defeated) starts `"DLSTR06_ARES_DEFEATED"` (first entry of the DLSTR06
  dialog files 738-744) only for model 0x16.
- Only model 0x16: summons waves at half health (`Ares_SummonWaves`), splits into three
  (`Ares_Split`, copies in `.bss` `sAresCopy1`/`sAresCopy2` vanish through
  `Ares_CopyVanish`), damage dealt doubled (`<< isAres` in `Warrior_Collide`), detection range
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
| `Warrior_Draw` | draw: `ModelActor_Draw`, then the weapon (`Obj_DrawAttached`) and its trail unless a town person is still waiting | `update` (set by the creator); tu_304C0 `Obj_Throw`, `Obj_Release` | matching | `Warrior_Draw` (tentative) |
| `Warrior_DrawHeld` | draw via `ModelActor_DrawAttached` plus the weapon | tu_304C0 `Obj_PickUp`, `Actor_Grabbed` | matching | — |
| `Warrior_Create` | create (x, y, z, weapon model, model slot): type 0x18, health 1, scale 16, sizes 200/300/125, weapon + trail (colour and detection range by model; 20000 in area 0x2D), anim base+0xBF | `actor_spawn` (actor 39 → `gBoss`), `Ares_Split` | matched (all versions): the Create store order | `Warrior_Create` (tentative) |
| `Warrior_Defeated` | defeated: fall anim (on back/front by `Obj_CanMoveBack`/`Obj_CanMoveForward`, else 0xC3), fade by 6, free self and weapon; counts the kill; Ares: copies vanish, `DLSTR06_ARES_DEFEATED` | `Warrior_KnockedDown`, `Warrior_Update`, `Warrior_Collide`, `Warrior_SpellHitUpdate`, itself | matching | `Warrior_Defeated` (tentative) |
| `WarriorTrail_Update` | trail update: freed with the owner; drawn during attack anims | trail `unk_170` | matching | `WarriorTrail_Update` (tentative) |
| `Warrior_Wander` | wander around home within radius / sector (like `Minotaur_Wander`) | `Warrior_TurnToPlayer`, `Warrior_Update` | matched (all versions) | `Warrior_Wander` (tentative) |
| `Warrior_Fight` | fight: run beyond 900, approach/circle/lunge 265-900, close: attack (`Warrior_ChooseAttack`) or face | `Warrior_Update` | matching (all versions): `fwd` declared in a block around each `MulSin`/`MulCos` pair (local pseudo, so it takes `$s0` before the `0x8000` constant), `move` set in each arm of move 0, the AngleApproach calls written per arm after `heading = obj->rotY & 0xFFFF` (the ROM's shared tail is cross-jumping) | `Warrior_Fight` (tentative) |
| `Warrior_PlayHitSounds` | hit sounds (player cry by player type, own cry by model) | `Warrior_Hurt`, `Warrior_KnockedDown`, `Warrior_Collide` | matching | `Warrior_PlayHitSounds` (tentative) |
| `Warrior_Hurt` | hurt (0xC7/0xC8 + hit effect) → back to `Warrior_Update`; Ares at half health → summon | `Warrior_Collide`, itself | matching | `Warrior_Hurt` (tentative) |
| `Warrior_KnockedDown` | knocked down: slide, fall, get up, dazed 70 frames; dies if out of health | `Warrior_Collide`, `Warrior_SpellHitUpdate`, itself | matching | `Warrior_KnockedDown` (tentative) |
| `Warrior_TurnToPlayer` | turn to the player (state 2, 40 frames) or back to wandering (like `Minotaur_TurnToPlayer`) | `Warrior_Update` | matching | `Warrior_TurnToPlayer` (tentative) |
| `Warrior_Update` | main state (see C comment) | creator / many states as `unk_170` | matching | `Warrior_Update` (tentative) |
| `Warrior_Collide` | collide with `other` (10 args; like `Cyclops_Collide` plus block chance) | tu_304C0 `Obj_BumpActors`; `Arrow_Update`, `Iolaus_ScanContacts`, `Hercules_ScanContacts`, `Serena_Actions`, `Serena_ScanContacts` | NON_MATCHING (32 rows, ROM size): the Contact/Collide recipes, ParticleGen's argument 15 through a local and the `Thief_Contact` knock-back `ABS` chain; then matched (all versions): `pushOther` as a local copy of the argument declared last, `push`/`result`/`canHurt` declaration order, `goto hit` from the defeated path to `result \|= 1`, `ABS()` used in place for the knock-back angle | `Warrior_Collide` (tentative) |
| `Warrior_WaitDialog` | town person waiting for its dialog | creator (`unk_170`) | matching | `Warrior_WaitDialog` (tentative) |
| `Warrior_TryBlock` | block check (1 in 3 for 0x14/Ares, else 1 in 4; spark `Spark_Create` + clang 0x86/0x87) | `Warrior_Collide` | matches: `if (roll % 3 == 0) blocked = TRUE; else blocked = FALSE;` per branch | `Warrior_TryBlock` (tentative) |
| `Warrior_ChooseAttack` | choose an attack when close; returns 1 when it starts circling | `Warrior_Fight` | matching (all versions): one `return circling;` at the end (if/else chain, no early `return 0`), case 3 / lunge tests written with the ROM's fall-through arm first, the `% 5` attack roll through its own local | `Warrior_ChooseAttack` (tentative) |
| `Warrior_AttackMove` | forward movement during the attack animations | `Warrior_Update` | matching | — |
| `Warrior_SpellHit` | hit by a spell (its `Actor_SpellHit`): stun flag `mode.stun.spellStun` = arg2 (`sMagicStun`), `flashStep` = arg3, damage in `mode.stun.damage`; state `Warrior_SpellHitUpdate` | tu_6BA50 `Hercules_Spells` (x2, case 0x18) | matched (all versions) | `Warrior_SpellHit` (tentative; earlier proposal `Warrior_Grabbed` was wrong) |
| `Warrior_SpellHitUpdate` | spell-stunned (its `Actor_SpellHitUpdate`); once `mode.stun.spellStun` is cleared takes `mode.stun.damage` (dies or knocked down) | `Warrior_SpellHit`, `unk_170` | matching | `Warrior_SpellHitUpdate` (tentative) |
| `Warrior_Footsteps` | footsteps (like `Minotaur_Footsteps`, 4000 range) | `Warrior_Update`, `Warrior_WaitDialog` | matching | `Warrior_Footsteps` (tentative) |
| `Ares_SummonWaves` | Ares summons four waves, then splits | `Warrior_Hurt`, `Warrior_KnockedDown`, `Warrior_Update`, `unk_170`; tu_304C0 `Obj_Release`, `Carried_Update` | matching | `Ares_SummonWaves` (tentative) |
| `Ares_Split` | Ares splits into three (copies walk off sideways 40 frames) | `Ares_SummonWaves`, `unk_170` | matching | `Ares_Split` (tentative) |
| `Ares_CopyVanish` | Ares copy vanishing (fade, free with weapon) | `unk_170` (set by `Warrior_Defeated`) | matching | `Ares_CopyVanish` (tentative) |
| `Warrior_LoadAnimSet2` | load animation set 0xE2-0x100 once (`gWarriorAnimSet2Loaded`) | `Warrior_WaitDialog`, `actor_type_load` | matching (all versions) | `Warrior_LoadAnims2` (tentative) |
| `Warrior_LoadAnimSet1` | load animation set 0xBA-0xDC once (`gWarriorAnimSet1Loaded`) | `Warrior_WaitDialog`, `actor_type_load` | matching (all versions) | `Warrior_LoadAnims1` (tentative) |

Original bugs kept: `Warrior_Hurt` always ends with `unk_170 = Warrior_Update`, overriding
the Ares choice just made; `Warrior_Collide` and `Warrior_SpellHit` test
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
| `Warrior_Defeated` | `Warrior_Defeated` | tentative | death anim, `DLSTR06_ARES_DEFEATED` for Ares |
| `Warrior_Create` | `Warrior_Create` | tentative | creator, type 0x18 |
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
- Added prototypes (headers of other TUs): `Weapon_Create` (`Object *(s32 model)`,
  weapon object), `gWarriorAnimSet1Loaded`, `gWarriorAnimSet2Loaded` (tu_0A450.h); `Obj_DrawAttached`, `ModelActor_DrawAttached`
  (tu_3E260.h); `Actor_Wander(obj, walkAnim, standAnim, homeX, homeZ)` (tu_304C0.h);
  new `mojo.h` with `actor_spawn(actor, x, y, z)` and `Actor_SetParams(obj, arg1, actor)`.

## Version differences

`Warrior_LoadAnimSet2` and `Warrior_LoadAnimSet1` differ in PAL only by their animation resource ids, all
30 lower (written once with an `SKA()` macro). Line for `docs/version_diffs.md`:
"`Warrior_LoadAnimSet2`, `Warrior_LoadAnimSet1` (ares): PAL animation resource ids are 30 lower."

## Toolchain / matching notes

- A jump table entry for values in range but not listed goes to `default`; in
  `Warrior_Update` the ROM table sends 0xC4/0xC5/0xD0/0xD9/0xDA/0xEC/0xED/0xF8 to the
  epilogue and the rest to the main code, so those values are explicit `case ...: return;`
  labels. `compare_func.py` cannot see this (relocations masked); only the full build did.
- `if (obj->unk_10 == 0x16) { f(..., speed * 8.0f); } else { f(..., speed * 10.0f); }` with
  the call written in both branches gives the ROM's `bnel` and shared call tail
  (`Warrior_TurnToPlayer`); a ternary or a `steps` variable does not.
- `x + (guRandom() % 2 + 0xC7)`: the ROM adds the constant to the random part first; only a
  temporary (`anim = guRandom() % 2 + 0xC7; ... obj->unk_88 + anim`) reproduces it.
- Two-case switch whose second case is trivial (`Warrior_PlayHitSounds`): case order 0x14, 0x15,
  default gives the ROM's `beq` / `beql` layout.
- `gDialogCamTargets+0x30` and `gDialogVars+0x70` as array elements (`[0]`) keep their stores in place
  (`Warrior_WaitDialog`).
- Repeating the floor snap in each branch (`Obj_MoveAndLand(obj, 1)` / `(obj, 0)`) instead of
  a `fallOnly` variable, and `obj->unk_64 + 100 > Obj_Distance(...)` operand order, fixed
  the `$s0`/`$s1` allocation of the whole `Warrior_Update`.
- `Warrior_KnockedDown`: the `unk_58` dispatch is an `if` chain (-1/-2 range test, -3, -4, -5),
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
| 0x30 | flashStep | collide `unk_30 = arg5`; Warrior_SpellHit `= arg3`; Warrior_SpellHitUpdate/Warrior_TryBlock test != -1 |
| 0x34 | spawnGroup | Warrior_Defeated kill count; Warrior_Update `vid == 0x16 && unk_34 < 0` |
| 0x38 | knockdownDamage | collide `unk_58 >= unk_38 \|\| knockDown`; Ares_Split copies |
| 0x3C | homeZ | create `unk_3C = z`; homeZ argument of Warrior_Wander / Actor_Wander |
| 0x40 | wanderRadius | radius argument of Warrior_Wander; Ares_Split copies |
| 0x44 | speed | `speed = unk_44 / 130.0f`; Ares_Split copies |
| 0x48 | variant | Actor_SetParams copies p7 only for actor types 0x13 0x1C-0x1E 0x2A-0x2D 0x33 0x34 (all Warrior_Create models); Warrior_WaitDialog |
| 0x4C | hold | create 0; Warrior_Collide first test |
| 0x50 | throwHeading | collide/Warrior_SpellHit write; Warrior_KnockedDown `MulSin(slide, unk_50)` |
| 0x54 | range | `gTriggers[unk_8C].range = unk_54`; `unk_54 >= dist`; Ares_Split copies |
| 0x58 | damageTaken | Warrior_Update decay; Warrior_KnockedDown phase switch |
| 0x5C | weapon | create `unk_5C = (s32)weapon` |
| 0x60 | attackCooldown | RandRange(8,20) after attacks; decremented in Warrior_Update |
| 0x64 | fadeDist | create switch on model |
| 0x68 | downTimer | Warrior_KnockedDown countdown |
| 0x6C | homeX | create `unk_6C = x` |
| 0x70 | flag.skipDaze / flag.playerNear | collide `= knockDown`; Warrior_SpellHitUpdate `= 1`; Warrior_WaitDialog `dist < 400` |
| 0x74 | state | `(u32)unk_74 >> 16`, `unk_74 & 0xFFFF` |
| 0x78 | mode.wander.timers / mode.stun.spellStun | Actor_Wander; Warrior_SpellHit `unk_78 = arg2`; Warrior_SpellHitUpdate `unk_78 == 0` |
| 0x7C | mode.wander.heading / mode.stun.damage | `unk_7C & 0xFFFF`; Warrior_SpellHit `unk_7C = damage`; Warrior_SpellHitUpdate Obj_TakeDamage(.., unk_7C) |
| 0x80 | sector | `ObjectisInSector(obj, unk_80)`; `unk_80 == -1` |
| 0x84 | dropItem | create -1; Ares_Split copies get -1 |
| 0x88 | animBase | `ModelActor_SetAnim(obj, obj->unk_88 + 0xBF, ..)` |
| 0x8C | dialogTrigger | Warrior_WaitDialog `unk_8C = Trigger_Add(..)`; gTriggers[unk_8C].done |
| 0x90 | attackSlots | create 0 |
| 0x98 | fight.move / fight.split | `unk_98 & 0xFFFF`, `>> 16`; Ares_Split `unk_98 = 40; unk_98--` |
| 0x9C | phase.engaged / phase.ares | Warrior_Update `unk_9C = 1`; Ares_SummonWaves/Ares_Split |

`vars.weapon` (WeaponVars, `include/types/vars_enemy.h`): the weapon object of Weapon_Create (type
0x42) keeps the trail effect at 0x50 (`trail`, set in Warrior_Create, drawn by Warrior_Draw); 0x44 is
1 from Weapon_Create and never read (`unk_44`).

## Naming pass (remaining placeholders)

Naming pass for the type-0x18 armed humanoid family. All names are `tentative` and use the
prefix `Warrior`, the name of the family's `ObjectVars` view (`vars.warrior`, `WarriorVars`).
No string in the ROM names the family. The models' texture prefixes are `bar*`, `g*`, `goon*`,
`sold*`, `s*`, `A*`, `mn*` and `esk*`, so there is no single model name. The state names follow
the Minotaur and Cyclops TUs, whose functions have the same structure, arguments and callers.

- `Warrior_Draw`: the draw callback. Calls `ModelActor_Draw`, then draws the
  weapon (`Obj_DrawAttached`, with the actor's alpha) and, while the actor is alive, the weapon's
  trail (`DrawTrailEffect`). A town person still waiting for its dialog (`update ==
  Warrior_WaitDialog`, models 0x17-0x20) draws no weapon. Set by the creator, and set again by
  tu_304C0 `Obj_Throw`/`Obj_Release` when a held actor is let go.
- `Warrior_DrawHeld`: the draw used while the actor is carried or grabbed.
  tu_304C0 `Obj_PickUp` and `Actor_Grabbed` set it in their type-0x18 case; other types get
  `ModelActor_DrawAttached` in the same place. It calls `ModelActor_DrawAttached`, then draws
  the weapon.
- `Warrior_Create`: the creator `(x, y, z, weaponModel, model)`. Sets
  `type = 0x18` and creates the weapon (`Weapon_Create`) and its trail (`TrailEffect_Create`,
  update `WarriorTrail_Update`). Called by `actor_spawn` (actor 39, Ares, goes to `gBoss`) and by
  `Ares_Split`. Its shape matches `Minotaur_Create`.
- `Warrior_Defeated`: plays the fall animation, fades out, then frees the
  actor and its weapon. Counts the kill (`gSpawnGroupKills`, and `gAresWaveKills` in area 0x2D).
  For Ares (model 0x16) it sends the copies to `Ares_CopyVanish` and starts
  `"DLSTR06_ARES_DEFEATED"`. Its sibling is `Minotaur_Defeated`.
- `WarriorTrail_Update`: the update of the weapon trail, stored by
  `Warrior_Create` as `trail->update`. It frees the trail when its owner (`vars.trail.owner`) is
  gone or dead, and turns the trail on (`command = 0xFFFF`) during the owner's attack
  animations. The Minotaur's trail has no update of its own.
- `Warrior_Wander`: `(obj, radius, homeX, homeZ)`, the same signature and
  behaviour as `Minotaur_Wander`. Called by `Warrior_TurnToPlayer` and `Warrior_Update`.
- `Warrior_Fight`: `(obj, dist)`. Runs at the player when farther than 900;
  between 265 and 900 it approaches, circles or lunges; closer, it attacks through
  `Warrior_ChooseAttack`. Called by `Warrior_Update`. Its sibling is `Minotaur_Fight`.
- `Warrior_PlayHitSounds`: plays the player's cry (by player type) and the
  actor's own cry (by model). Called by the hurt, knocked-down and collide functions. Its
  sibling is `Minotaur_PlayHitSounds`.
- `Warrior_Hurt`: plays the hurt animation 0xC7/0xC8, the hit sounds and a
  hit effect (`ParticleGen_Create`). Ares at half health goes to `Ares_SummonWaves` instead.
  Called by `Warrior_Collide`. Its sibling is `Minotaur_Hurt`.
- `Warrior_KnockedDown`: slides back, falls, gets up and stays dazed for 70
  frames; dies if out of health. Called by `Warrior_Collide` and `Warrior_SpellHitUpdate`. Its sibling is
  `Minotaur_KnockedDown`.
- `Warrior_TurnToPlayer`: turns towards the player when out of reach (state 2
  for 40 frames), or goes back to wandering. Called by `Warrior_Update`. Its sibling is
  `Minotaur_TurnToPlayer`.
- `Warrior_Update`: the main state. Other functions return the actor to it by
  setting `update`: the creator, the hurt and knocked-down states, and `Warrior_WaitDialog` when a
  town person turns hostile. It dispatches between `Warrior_Wander`, `Warrior_Fight` and
  `Warrior_TurnToPlayer`. Its sibling is `Minotaur_Update`.
- `Warrior_Collide`: takes the same 10 arguments as `Minotaur_Collide` and
  `Cyclops_Collide`. Callers: tu_304C0 `Obj_BumpActors` and the players' contact scans
  (`Hercules_ScanContacts`, `Iolaus_ScanContacts`, `Serena_*`, `Arrow_Update`).
- `Warrior_WaitDialog`: the starting update of the town people (models
  0x17-0x20). It adds a dialog trigger named `gNpcDialogNames[variant]` and registers itself as a
  dialog target. When the dialog sets `gDialogVars.unk_70` to its variant, it loads its
  animation set and switches to `Warrior_Update`.
- `Warrior_TryBlock`: returns 1 when a hit is blocked, then plays a spark and
  a clang. Blocks one time in three for model 0x14 and Ares, else one in four. Called by
  `Warrior_Collide`. Its sibling is `Minotaur_TryBlock`.
- `Warrior_ChooseAttack`: `(obj, speed)`. Picks a lunge, a swing or a special
  move when close to the player; returns 1 when it starts circling. Called by
  `Warrior_Fight`. Compare `Player_ChooseAttack`.
- `Warrior_AttackMove`: sets the forward speed during the attack animations
  (lunges 0xD1/0xDB/0xD2, dashes 0xD3/0xD4) and stops at walls. Called by `Warrior_Update`.
  Compare `Hercules_AnimMove`.
- `Warrior_SpellHit`: `(obj, damage, spellStun, flashStep)`, the type-0x18
  case of `Hercules_Spells` (called twice). It replaces the generic `Actor_SpellHit`: sets the
  pending damage (1 for Ares), sets the stun, picks the facing, then enters `Warrior_SpellHitUpdate`.
- `Warrior_SpellHitUpdate`: flashes until `mode.stun.spellStun` is cleared,
  then takes `mode.stun.damage` and dies (`Warrior_Defeated`) or is knocked down
  (`Warrior_KnockedDown`). It replaces the generic `Actor_SpellHitUpdate`.
- `Warrior_Footsteps`: `(obj, sfx, bank)`, step sounds at the step frames of
  the walk, run and lunge animations. Called by `Warrior_Update` and `Warrior_WaitDialog`. Its sibling
  is `Minotaur_Footsteps`.
- `Warrior_LoadAnimSet2`: loads ska slots 0xE2-0x100 once (flag
  `gWarriorAnimSet2Loaded`). These are the animations of `animBase` 0x28 (models 0x17-0x1C). Called by
  `Warrior_WaitDialog` and `mojo/actor_type_load` (type 0x33).
- `Warrior_LoadAnimSet1`: loads ska slots 0xBA-0xDC once (flag
  `gWarriorAnimSet1Loaded`). These are the animations of `animBase` 0, which the town people 0x1D-0x20 also
  use. Called by `Warrior_WaitDialog` and `actor_type_load`. The two loaders get numbers rather than
  model names because the town people use both sets.

Data names that would follow: `gWarriorAnimSet1Loaded` → `gWarriorAnimSet1Loaded`, `gWarriorAnimSet2Loaded` →
`gWarriorAnimSet2Loaded` (game.h; not on this list, reported only).
