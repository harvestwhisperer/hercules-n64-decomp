# src/game/actors/npc — town NPCs and small animals

## Summary

Creation and behaviour of the non-hostile characters of the towns: Chiron, Salmoneus,
Aphrodite, the scribe, the cat, the mayor, Hephaestus, the baker, Zeus, the farmer, three more
NPCs without a named dialog, and three kinds of small animal; plus the shared code that pushes
the player out of an NPC and knocks a townsperson over when hit.

Evidence:
- Dialog names in the TU's `.rodata`, each passed to `Trigger_Add` (kind 6 = talk: A pressed, the NPC in
  view and within 400 units) by one creator: `DLSALMO_SHOPPING`, `DLAPHRO_FIRSTCONTACT`, `DLSCRIB_FIRST` /
  `DLSCRIB_SAVE`, `DLCAT_START` (kind 3), `DLLG_START`, `DLMAYOR_START`, `DLBAKER_START`,
  `DLZEUS_START`, `DLFARMR_START`; `DLHEPH_START` is started by Hephaestus' trigger callback
  (`Dialog_LoadByName`). Chiron's trigger dialog comes from the TU's `.data` table
  `gChironDialogs[area]` (64 pointers; area 0 → "DLCHER_DIALOG", area 12 → "DLCHER_ALPSUS"; both
  strings sit at 0x80003EF0/0x80003F00, i.e. this TU's `.rodata` starts there, not at the
  configured 0x80003F10).
- All creators are called from `mojo/actor_spawn` (one switch case each); `Critter_Create`
  from `mojo/Mojo_LoadLevel`. Every creator makes the object with `ModelActor_Create(model, x, y,
  z)` (model = slot 0x27..0x37), stores it in `gModelSlotObj[model]` (object of each model slot)
  and most also in `gDialogCamTargets[n]`, the array `DialogCam.obj` indexes (dialog camera targets).
- Object types 0x28..0x37, 0x3B..0x3D; `Npc_PushOut` (push the player out of an NPC) has a
  per-type box for exactly these types.
- Dialog variables (`gDialogVars`, `s32[0x5C]`): word 0 selects Chiron's path (> 0) or
  wandering (< 0), word 1 is advanced when he ends a path, words 0x17/0x18 drive the cat and the
  "DLLG" NPC, word 0x33 the mayor's glow, word 0x34 places Chiron at (-2826, 67, 3098).
- `gItems[4][0]` (label `gItems+0x60`, item 4's count) parks the cat once owned.
- Footsteps: `Npc_Footsteps` maps a ground type (`gFloorObject->unk_D8` or `gFootstepSfx`) to a
  step sound pair and plays them at frames 8 and 24 of the walk animation 0x136.

`.data` owned: `gChironDialogs` (Chiron dialog by area), `gCatTarget` (s32[3], the cat's target
-7800, 1800, 1600), `gNpcStepAPlayed`/`gNpcStepBPlayed` (footstep flags). `.bss` owned: `gCatHome`
(s32[3] cat home), `gCatHomeToTarget` (s32[3] home → target, y unused), `gChironPaths` (two
`WalkPath` paths of Chiron), `gCatHomeHeading` (cat home heading). The nine `Vec3f` constants
`D_80003F84..D_80003FE4` are Chiron's path points (static const in `Chiron_Create`).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Npc_PushOut` | push `other` out of an NPC's box/radius (per-type sizes) | `tu_66C50/Iolaus_ScanContacts`, `Hercules_ScanContacts`, `Serena_ScanContacts` | matching | `Npc_PushOut` (tentative) |
| `Salmoneus_Create` | create Salmoneus (model 0x28, type 0x29), "DLSALMO_SHOPPING" | `actor_spawn` | matching | `Salmoneus_Create` (tentative) |
| `Salmoneus_Update` | Salmoneus update | object `unk_170` | matching | `Salmoneus_Update` (tentative) |
| `Chiron_Create` | create Chiron (model 0x27, type 0x28), his paths, `update = ModelActor_Draw` | `actor_spawn` | matching | `Chiron_Create` (tentative) |
| `Chiron_Update` | Chiron update: path / wander / stand; footsteps | object `unk_170` | matching | `Chiron_Update` (tentative) |
| `Chiron_WalkPath` | Chiron walks his path | `Chiron_Update` | matching | `Chiron_WalkPath` (tentative) |
| `Chiron_Wander` | Chiron wanders around home | `Chiron_Update` | matching | `Chiron_Wander` (tentative) |
| `Aphrodite_Create` | create Aphrodite (model 0x29, type 0x2B) | `actor_spawn` | matching | `Aphrodite_Create` (tentative) |
| `Scribe_Create` | create the scribe (model 0x2A, type 0x2C) | `actor_spawn` | matching | `Scribe_Create` (tentative) |
| `func_800597B4` | create NPC model 0x2B, type 0x2D (no trigger) | `actor_spawn` | matching | — |
| `Cat_Create` | create the cat (model 0x2C, type 0x2E) | `actor_spawn` | matching | `Cat_Create` (tentative) |
| `Cat_Update` | cat state machine (runs off when approached) | object `unk_170` | matching | `Cat_Update` (tentative) |
| `Dummy_Init` | init a townsperson object (type 0x1E) | `mojo/Mojo_SetProperty` | matching | — |
| `Dummy_Hit` | attack on a townsperson: push out, hit test, knock over | `tu_304C0/Obj_BumpActors`, `Arrow_Update`, `Iolaus_ScanContacts`, `Hercules_ScanContacts`, `Hercules_Spells`, `Serena_Actions`, `Serena_ScanContacts` | NON_MATCHING (2 rows): x test as if/else (`return FALSE` in the else, which the other `return FALSE`s merge into), radius assignments in the order y, z, x (register allocation), trigger test folded into the hit condition; left: two delay slots (trigger branch fills `v0 = hit` where the ROM has a nop after merging into the `return FALSE` stub; distance test branch-likely) | `Dummy_Hit` (tentative) |
| `Dummy_KnockOver` | knocked over: slide, tip over, count for the 0x5E/0x5F trigger groups, fade | `Dummy_Hit`, `tu_304C0/Carried_Update`, `Actor_HeldUpdate` | matching | `Dummy_KnockOver` (tentative) |
| `Obj_FadeOut` | fade out and destroy | `Dummy_KnockOver` | matching | `Obj_FadeOut` (tentative) |
| `func_8005A608` | create NPC model 0x2D, type 0x2F (no behaviour) | `actor_spawn` | matching | — |
| `LittleGirl_Create` | create NPC model 0x2E, type 0x30, "DLLG_START" | `actor_spawn` | matching | — |
| `LittleGirl_Update` | "DLLG" NPC update | object `unk_170` | matching | — |
| `Mayor_Create` | create the mayor (model 0x2F, type 0x32) with glow, light, sound | `actor_spawn` | matching | `Mayor_Create` (tentative) |
| `Npc_Update` | shared talking-NPC update (late trigger, mayor glow fade, idle anim) | object `unk_170` | matching | `Npc_Update` (tentative) |
| `Hephaestus_Create` | create Hephaestus (model 0x30, type 0x33) | `actor_spawn` | matching | `Hephaestus_Create` (tentative) |
| `Hephaestus_Update` | Hephaestus at the anvil | object `unk_170` | matching | `Hephaestus_Update` (tentative) |
| `Hephaestus_Talk` | Hephaestus' trigger callback → "DLHEPH_START" | `Trigger` callback | matching (us, pal) | `Hephaestus_Talk` (tentative) |
| `Npc_Footsteps` | footstep sounds by ground type | `Chiron_Update` | matching | `Npc_Footsteps` (tentative) |
| `Baker_Create` | create the baker (model 0x31, type 0x34) | `actor_spawn` | matching | `Baker_Create` (tentative) |
| `Zeus_Create` | create Zeus (model 0x35, type 0x35) | `actor_spawn` | matching | `Zeus_Create` (tentative) |
| `Farmer_Create` | create the farmer (model 0x36, type 0x36) | `actor_spawn` | matching | `Farmer_Create` (tentative) |
| `Tailor_Create` | create NPC model 0x37, type 0x37 (trigger `gNpcDialogNames[unk_48]` later) | `actor_spawn` | matching | — |
| `Bird_Create` | create roaming animal (model 0x33, type 0x3D) | `actor_spawn` | matching | — |
| `Bird_Update` | roaming animal: pick one of 4 points, walk (`Obj_MoveTowards`) | object `unk_170` | matching | — |
| `Frog_Create` | create hopping animal (model 0x32, type 0x3B) | `actor_spawn` | matching | — |
| `Frog_Update` | hopping animal | object `unk_170` | matching | — |
| `Critter_Create` | create small animal (slot 0x34 via `Obj_CreateModel`, type 0x3C) | `Mojo_LoadLevel` | matching | — |
| `Critter_Update` | small animal: home / flee / random walk | object `unk_170` | matching | — |

Totals: 35 functions, 34 matching, 1 NON_MATCHING (C kept under `NON_MATCHING`).

The TU is 35 functions in `.text` 0x593F0-0x5CF90 (US); p1999/p2000 identical, PAL differs only
in `Hephaestus_Talk` (`Dialog_CanStart(0)`).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Salmoneus_Create` | `Salmoneus_Create` | tentative | trigger "DLSALMO_SHOPPING" |
| `Salmoneus_Update` | `Salmoneus_Update` | tentative | its `unk_170` |
| `Chiron_Create` | `Chiron_Create` | tentative | `gChironDialogs` dialogs "DLCHER_*" |
| `Chiron_Update` | `Chiron_Update` | tentative | its `unk_170` |
| `Chiron_WalkPath` | `Chiron_WalkPath` | tentative | walks `gChironPaths[var0 - 1]` |
| `Chiron_Wander` | `Chiron_Wander` | tentative | same pattern as `Minotaur_Wander` |
| `Aphrodite_Create` | `Aphrodite_Create` | tentative | "DLAPHRO_FIRSTCONTACT" |
| `Scribe_Create` | `Scribe_Create` | tentative | "DLSCRIB_FIRST"/"DLSCRIB_SAVE" |
| `Cat_Create` | `Cat_Create` | tentative | "DLCAT_START" |
| `Cat_Update` | `Cat_Update` | tentative | its `unk_170` |
| `Mayor_Create` | `Mayor_Create` | tentative | "DLMAYOR_START" |
| `Hephaestus_Create` | `Hephaestus_Create` | tentative | trigger callback starts "DLHEPH_START" |
| `Hephaestus_Update` | `Hephaestus_Update` | tentative | its `unk_170` |
| `Hephaestus_Talk` | `Hephaestus_Talk` | tentative | "DLHEPH_START" |
| `Baker_Create` | `Baker_Create` | tentative | "DLBAKER_START" |
| `Zeus_Create` | `Zeus_Create` | tentative | "DLZEUS_START" |
| `Farmer_Create` | `Farmer_Create` | tentative | "DLFARMR_START" |
| `Npc_Update` | `Npc_Update` | tentative | shared `unk_170` of 8 NPCs |
| `Npc_PushOut` | `Npc_PushOut` | tentative | per-NPC-type box, `Obj_PushOut` |
| `Dummy_Hit` | `Dummy_Hit` | tentative | hit sound, `Obj_TakeDamage`, knock-over |
| `Dummy_KnockOver` | `Dummy_KnockOver` | tentative | slides and tips `unk_4` to ±0x4000 |
| `Obj_FadeOut` | `Obj_FadeOut` | tentative | `unk_18 -= 6`, then `destroy` |
| `Npc_Footsteps` | `Npc_Footsteps` | tentative | step sounds at frames 8/24 |
| `gChironDialogs` | `gChironDialogs` | tentative | "DLCHER_*" by area |
| `gChironPaths` | `gChironPaths` | tentative | read by `Chiron_WalkPath` |
| `gNpcDialogNames` | — | | NPC dialog names `char[][0x18]` by `unk_48` (owner `tu_0A450`) |

## Proposed atlas changes

- `DialogVars` (`gDialogVars`): pads split into `unk_0`, `unk_4` (gDialogVars+0x4), `unk_5C`
  (gDialogVars+0x5C), `unk_60` (gDialogVars+0x60), `unk_CC` (gDialogVars+0xCC), `unk_D0` (gDialogVars+0xD0); offsets and
  size unchanged (done here, in `include/types/`).
- New `WalkPath` (path: `s32 count; Vec3f pts[9]`, 0x70) in `include/types/`;
  `gChironPaths` is `WalkPath[2]` (size 0xE0); `gCatHome` / `gCatHomeToTarget` are `s32[3]`
  (atlas has `gCatHome+0x8`/`gCatHomeToTarget+0x8` as separate labels: remove or keep as interior).
- `gCatTarget` is `s32[3]` (0xC; atlas `gCatTarget+0x8` is its `[2]`).
- `gItems+0x60` is `gItems[4][0]` (interior label of `gItems`).
- `Obj_DistanceXZ` takes `(Object *obj, f32 x, f32 z)` (asm moves `$a1`/`$a2` to FPRs), not
  `s32`. Not changed here: `tu_66480/Trigger_Update` (C, matching) passes `Trigger.unk_14`/`unk_1C`
  unconverted, so those fields are `f32` (kind 4/5 trigger point); fix the prototype and the
  `Trigger` field types together (and `Obj_DistanceTo` likewise with `unk_14/18/1C`). The cat's
  C (`Cat_Update`) calls it with ints until then.
- `.rodata` of `src/game/actors/npc` starts at 0x80003EF0 (US; others shifted alike): the two "DLCHER_"
  strings of `gChironDialogs` belong to this TU (currently inside `tu_56610`'s `D_80003EE8`).
- `gTrigChironPoint8`, `gTrigChironFail`, `gTrigChironSucceed`, `gDummyThrowCount`, `gDummyRunCount`, `gDummyThrowDown`,
  `gDummyRunDown`, `gTrigChironDummyThrowDone`, `gDummyRunTimer`: trigger indices and counters of the knock-over
  groups (also used by `Level_SetupEnvironment`, `Mojo_LoadLevel`, `Farm_InitScripts`,
  `Hud_Update`); owner unknown, declared `extern` in `npc.c` for now.
- `gModelSlotObj` (`Object *[]`, by model slot) and `gDialogCamTargets` (`Object *[]`, dialog camera
  targets) have no owner header yet; declared in `npc.c` like `dialog.c`/`mnem.c` do.

Version diff line (for `docs/version_diffs.md`): `Hephaestus_Talk` — PAL passes 0 to
`Dialog_CanStart` (already listed there).

## Toolchain / matching notes

- Creators: every `ModelActor_Create` creator differs only in where the scheduler puts the three
  `mtc1/cvt.s.w` of x/y/z relative to the first integer field stores (ROM: right after the
  `priority` store, before e.g. `unk_18`). No natural statement order reproduces it (hill-climb
  over store orders reaches 2 diffs only with nonsensical orders); `Minotaur_Create` with the
  same pattern does match, so some source detail is still missing.
- A call whose argument differs by branch is two calls (`Chiron_Update`, `Scribe_Create`).
- `Npc_Footsteps` matched only with the parameter copied into a local (`fx = ground`).
- `Dummy_KnockOver`: `obj->unk_60 == -1 || obj->unk_60 == -2` gives the ROM's unsigned range test;
  `boost + 1000` written in both calls (not `boost += 1000`) fixed the register choice.
- `Chiron_WalkPath`: index the global path array directly (`gChironPaths[path].pts[i]`), not through
  a pointer.
- `Dummy_Hit`: the 150/150/500 limits are `s32` variables (500 is loaded as an int from
  `.rodata` and converted); `(w & 0xFFFF) > 0` gives `lhu` + `bgtz`. The original has no
  `return` on the path where a group-94 dummy's trigger (gTrigChironPoint8) is not done: the hit
  code sits in `if (group != 94 || done) { ...; return hit; }` and the function then falls off its
  end with the tested done value (0) in `$v0`. That one change gives both delay slots: the
  trigger branch goes straight to the epilogue (nop), the done load stays a block-local pseudo
  (local-alloc's 3-quantity ordering gives the index `$v0`), and the distance test keeps its
  `REG_DEAD $v0` so its branch is not a branch-likely.

## Identification pass (data)

- `LittleGirl_Create`/`LittleGirl_Update`: the little girl (DLLG dialogs: "What's wrong, little girl?",
  "My name's Sherrius"), who lost Lucy the cat; she cries until dialog var 0x18 (GIVE_CAT).
- "Townsperson" = the training dummy: `Dummy_Init` is called only for MOJO FADUMMY objects
  (kinds 0x5E-0x60, the only type 0x1E objects). Group 0x5F dummies (`gDummyThrowCount` counted by
  `Mojo_LoadLevel`, `gDummyThrowDown` knocked over) fire DLCHER_DUMMY_THROW_DONE; group 0x5E
  (`gDummyRunCount`/`gDummyRunDown`) fire DLCHER_SUCCEED while `gDummyRunTimer` ("Time Left") runs.
- Cat: `gCatTarget` target, `gCatHome` home, `gCatHomeToTarget` home→target, `gCatHomeHeading` home heading;
  footsteps `gNpcStepAPlayed`/`gNpcStepBPlayed`. Sizes filled (`gChironDialogs` 0x100, `gChironPaths` 0xE0).
- `WalkPath` is also `gSerenaPath`'s type: proposed `WalkPath`.
- No evidence names the creators of models 0x2B, 0x2D, 0x37 or the three animals (models
  without names in the archive); kept as placeholders.

## Object vars views

Views in `include/types/vars_actor.h`: `NpcVars` (talk-trigger NPCs, Npc_Update; mayor `glow`/`light`
are `Object *`), `HephaestusVars` (`workHeading`), `ChironVars`, `CatVars`, `DummyVars` (townsperson),
`RoamerVars` (type 0x3D: `point[3][3]` overlays MOJO p0..p8), `HopperVars`, `CritterVars`. Evidence: the
creators' stores and the update functions in this file.

## Naming pass (remaining placeholders)

- `Tailor_Create` (tentative). Creator of actor type 0x31 (model slot 0x37, res
  0x809; skas 0x14..0x17), object type 0x37, `Npc_Update` with a late trigger. Spawned only in
  `room2` (area 25, mojo 1796; same in all versions). `Area_MakeDialogNames` names area 25's
  dialogs `DLROOM_2_<i>`; `DLROOM_2_0` (res 675, `assets/extract/us/dialog/0675_dialog_DLROOM_en.txt`) starts "Welcome
  to my tailor shop, Hercules.", sets `camera target 17` (= its `gDialogCamTargets[0x11]`) and
  `animate actor 55 anim 21` (= model slot 0x37, ska 0x15), and sells the leather coats. Model
  textures `smshrtf`, `smvest`, `smface`, ... (shared `c*` hand textures with the baker).
- `Bird_Create` (tentative). Creator of actor type 0x26 (model slot 0x33, res
  0x1BF: 9 `Box`/`dummy` nodes, one texture `mbird`; ska 0x1F), object type 0x3D (`roamer` view),
  no shadow. Spawned in `farm` only.
- `Bird_Update` (tentative). Its update: on arrival picks one of the other three
  of its four points (start + MOJO p0..p8) and flies there with `Obj_MoveTowards(.., 600, 900,
  24)` (non-zero turn = pitches too); replays animation 0x1F at random.
- `Frog_Create` (tentative). Creator of actor type 0x25 (model slot 0x32, res
  0x3DA: textures `fbottom`, `fback`, `flegs`; `fback` is green skin with an eye; ska 0x1E),
  object type 0x3B (`hopper` view), radius/height 50. Spawned in `cave` and `farm`.
- `Frog_Update` (tentative). Its update: 1100-unit hops (one per animation
  0x1E), a new hop 1 in 60 frames or with the player within 300: away from the player, back
  towards home beyond 1000, else a random heading.
- `Critter_Create` (tentative, behaviour only). Creator of MOJO object kind 0x45
  (`Mojo_LoadLevel`; type 0x3C, `critter` view) from model slot 0x34 (`Obj_CreateModel`, not a
  model actor). No loader fills slot 0x34 and no level in any version uses kind 0x45, so what the
  animal is cannot be told. `Obj_CopyProps` right after the creator also overwrites its home
  and update (docs/game_bugs.md).
- `Critter_Update` (tentative). Its update: runs home beyond 600 from it, away
  from the player within 300, else every 20..60 frames picks a random heading and walks (1 in 3)
  or stands; it moves backwards relative to `rotY` (heading + 0x8000).
- `func_800597B4` — kept. Creator of actor type 0x0B: model slot 0x2B, object type 0x2D,
  `Npc_Update`, idle animation 0x55, `gDialogCamTargets[6]`, no trigger. `actor_type_load` case
  0x0B loads only skas 0x55..0x57 (res 0x1FF..0x201, 16 nodes) and no model; no level (any
  version) spawns type 0x0B and no dialog targets camera 6 or actor 43. A cut NPC.
- `func_8005A608` — kept. Creator of actor type 0x0E: model slot 0x2D, object type 0x2F, update
  `Obj_NoOp`, no camera target or trigger; `actor_type_load` case 0x0E loads nothing; no level
  spawns it. A cut NPC.
