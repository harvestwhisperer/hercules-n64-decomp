# src/game/world/actor — shared actor helpers

69 functions (plus 12 `.rodata` stubs that are now compiler output), all in C: 67 match, 2 are
`NON_MATCHING`.
All four versions build OK. No version differences (`research/version_map/us_*.tsv`: every function
`same`).

## Summary

Not one subsystem but the game's shared object/actor toolkit, called from nearly every actor TU
(Minotaur, Cyclops, Thief, Witch, Harpy, Ares, npc, tu_54760, tu_56610, Serena/player code in
tu_66C50/tu_6BA50/tu_72FD0, Mojo level loading, Trigger_Update):

- distances and view tests: `Obj_Distance` (object distance, ~60 callers), `Obj_DistanceXZ`,
  `Obj_DistanceTo`, `Vec3_Distance`, `Obj_SideOf`, `Obj_InView` (view cone + line of sight),
  `PointInCone`, `Obj_CanHit`, `Obj_FacingEachOther`, nearest-object searches `Obj_FindNearestInCone`,
  `Obj_FindNearest`, lock-on list `LockOn_Next` (`gLockOnList[10]`, quicksort `LockOn_Sort`);
- damage and contact: `Obj_TakeDamage` (apply damage, enemy health bar `gEnemyHealthBar`, player
  rumble), `Obj_PushOut` (push out), `Obj_BumpActors` (bump/hit actors in a box), the contact
  handlers that `Serena_ScanContacts` dispatches by type (0x40 `Spawner_Contact`, 0x41
  `ScriptObj_Contact`, 0x46 `Pickup_Contact`, 0x39 `Chest_Contact`, 0x3E `Fire_Contact`, solids
  `Solid_Contact`), hit arcs `Obj_InHitArc`, attacker slots `Obj_TakeAttackSlot`/`Obj_ReleaseAttackSlot`,
  pending damage `Actor_SpellHit`..`Breakable_SpellHitUpdate`, floor hazard `Actor_FloorHazard`;
- carrying and throwing: barrels/milk cans/stones (MOJO kind 0x63, `Throwable_Init`, type 0x20) and
  stunned actors are picked up (`Obj_PickUp`), carried (`Carried_Update`), thrown
  (`Obj_Throw`, flight `Throwable_Fly`) or put down (`Obj_PutDown`/`Obj_Release`); the
  player's grab-and-hit hold of enemies (`Actor_Grabbed`..`Actor_PlaceInFront`, holder `unk_38`);
  push blocks (`PushBlock_Init`, MOJO kind 0x61 CRATE/OLSTATUE/OLBLOCK);
- enemy spawners (MOJO `)FOTENT*`, type 0x40: `Spawner_Update`, damage model `Spawner_CreateModel`/
  `SpawnerModel_Update`, destruction `Spawner_Destroyed`), item drops and pickups (`Obj_DropItem`,
  `Pickup_Update`, `Pickup_Contact` with the "+100 Health", "Silver Key", "%d Dinars", potion
  strings), daze effect (`DazeFx_Spawn`/`DazeFx_Update`);
- sectors: `ObjectisInSector` (its own `fatal_error` string), `Obj_InSectorKind`, `PointInSector`,
  `Obj_UpdateSector`;
- enemy AI helpers: `Actor_OutOfRange` (out of range), `Obj_UpdateVisible` (visible), `Actor_Wander`
  (wander around home), `Actor_PlayFootstep` (footsteps), `Obj_MoveTowards` (move to point),
  `Obj_CanMoveBack`/`Obj_CanMoveForward` (room behind/in front).

Data owned: `.data` `sLockOnIndex` (s16 lock-on index, 0x10-byte piece); `.bss` 0x80146060..0x80146110:
`sThrowStrength` (f32 throw strength), `gInteractPressed`, `gLockOnList` (`LockOnEntry[10]` lock-on list),
`D_801460C8` (hit-arc flag), `sThrowSpeed` (f32 throw speed factor, -1 = unset), `gThrownObject`
(object thrown last), `gNoAttackerFrames` (cleared on every hit, read by player code).

### TU boundary

`.rodata` starts at 0x80001BE0 (collision's piece ends with a zero pad word at 0x80001BDC, so the
object boundary in `.rodata` is at 0x80001BE0); its first entries belong to `PushBlock_Init`. The
five functions before it (`Obj_Distance`..`Obj_PushOut`) use no `.rodata`, `.data` or `.bss`,
so nothing places the `.text` cut between `Obj_PushOutOfBox` (collision) and `PushBlock_Init`.
The whole range compiled as one C file reproduces the TU's `.rodata` byte for byte in function
order, consistent with one object (weak: concatenated objects would also be in order). The
functions themselves form clusters (distance/push, carrying, view/damage, contact handlers,
sectors, AI helpers) but call each other across all of them (e.g. `Obj_PushOut` ↔
`Actor_FloorHazard`, `Carried_Update` → `Obj_BumpActors`/`Obj_CanMoveBack`, `DazeFx_Update` →
`Actor_HeldUpdate`), so I found no evidence for a cut inside the range. Unresolved; no change proposed.

## Per function (ROM order)

- `Obj_Distance` — distance between two objects' `unk_FC` positions, horizontal unless `with3d`; with `store` writes it (truncated) into both objects' `unk_B0`. Callers: ~60 actor functions (Braxis, Cyclops, Harpy, Minotaur, Thief, Witch, npc, Serena, Mnem, Trigger_Update, ...). NON_MATCHING: the ROM has a hazard `nop` after the first `mul.s` of each branch (compiler output has none; the j delay slot is filled instead) — likely source shape, not found. Proposed `Obj_Distance` (tentative).
- `Obj_DistanceXZ` — horizontal distance from an object to `(x, z)`. Callers: `Trigger_Update`, `Cat_Update`. Matches with `(Object *, f32 x, f32 z)` (`mtc1 $a1`); the header still says `s32` because `Trigger_Update` (C, matching) passes `Trigger.unk_14/unk_1C` unconverted, so those fields are `f32`. Kept `NON_MATCHING` (f32 C) until the header and `Trigger` change together. Proposed `Obj_DistanceXZ` (tentative).
- `Obj_DistanceTo` — 3D distance from an object to `(x, y, z)`; same f32 situation (`Trigger.unk_14/18/1C`). Callers: `Trigger_Update`, `Obj_MoveTowards`. Matches with f32 params. Proposed `Obj_DistanceTo` (tentative).
- `Vec3_Distance` — distance between two `f32[3]`. ~20 callers. matching.
- `Obj_PushOut` — moves `a` to `b + num/den * (a - b)` horizontally (pushes it out of `b`), lands it (`Obj_MoveAndLand`, `gFloorY` in `unk_138`), snaps y to the floor unless type 0x10; types 0x18/0x19/0xF/0x15 also get `Actor_FloorHazard`. Callers: all `*_Contact`/`*_Collide` actor hit functions, `Npc_PushOut`, `Obj_BumpActors`, `Chest_Contact`, `Solid_Contact`. matching. Proposed `Obj_PushOut` (tentative).
- `PushBlock_Init` — type 0x23, `unk_170 = PushBlock_Update`, health 100/100, `unk_C0 = 1`, size 175/300. Callers: `Mojo_SetProperty` (kind 0x61 CRATE, OLSTATUE, OLBLOCK), `Olympus_InitScripts`. matching (name already tentative).
- `Throwable_Init` — type 0x20 throwable: `unk_AC = &gHercGrabRootMtx`, `unk_84 = -1`, `unk_170 = Throwable_Update`, `unk_138 = 1`, size 150/300. Caller: `Mojo_SetProperty` kind 0x63 (BARREL, MILKCAN, STONE1-3; health 200, p0 = `unk_2C` = 500 weight). matching. Proposed `Throwable_Init` (tentative).
- `Throwable_Fly` — flight of a thrown/carried object by `unk_4C` state: 0 idle → 0, 1 held → 1, 2 launch (speed factor `sThrowSpeed = 125 / (200 + 300 * (weight - 200) / 9800)`, computed once per throw, `-1.0` = unset; strength `sThrowStrength = player->unk_88 / 82` for player types 1/2, else 1; upward speed `3800 * factor`), 3 airborne at heading `unk_50` (`-999999` = no horizontal motion, set on hitting a wall), gravity 11500, lands via `Obj_MoveAndLand`; then 5 frames of sliding (states 5..4). On landing: type 0x20 kinds 0..2 and 7 break (sfx 0x7B for kinds 0/7, 0x7A otherwise; `update = Obj_NoOp`; piece model `gBreakableActors+0x20[kind]` with anim kind+3 or `gBreakableActors+0x1C` anim 6 placed at the object, `unk_170 = BreakAnim_Update`, `unk_2C` = the object); landing on water (`gFloorObject->unk_8C == -998` or `gSurfaceObject`) gives a splash (`Ripple_Create`/`Splash_Create`, colour from `gSurfaceObject` unk_48/4C/50, sfx 0x80), else dust (`ParticleGen_Create(3, ...)`, sfx 0x43 except breaking kinds). Returns 2 while moving. Caller: `Carried_Update`. matching. Proposed `Throwable_Fly` (tentative).
- `Obj_PickUp(obj, carrier)` — `carrier` picks `obj` up: `unk_28 = 0`, weight default 200, kind ≥ 0, state 1, `unk_170 = Carried_Update`, `carrier->unk_4C = obj`, `sThrowSpeed = -1`; draw function by type (0x1E/0x20 `Obj_DrawAttached` with `unk_A4 = -1`, 0x18 `Warrior_DrawHeld`, else `ModelActor_DrawAttached`; `unk_68 = 0` for 0x18/0x19/0x1B). Callers: `Mnem_Update`, `Hercules_Actions` (player). matching. Proposed `Obj_PickUp` (tentative).
- `Obj_Release(carrier)` — releases the held object: clears `unk_C0`/`unk_4C` and the carrier's `unk_4C`, `update = ModelActor_Draw`, `unk_170` back to its type's update (0x15 `Minotaur_Update`, 0x16 `Cyclops_Update`, 0x18 Ares (`Ares_SummonWaves`/`Ares_Split` for unk_10 0x16 with unk_9C 1/2) or `Warrior_Update` with `update = Warrior_Draw`, 0x19 `Thief_Update`, 0x1B `Satyr_Update`, 0x1E/0x20 `Obj_FallToFloor` + `update = Obj_DrawModelProp`, else `Obj_NoOp` + `Obj_DrawModelProp`). Callers: `Obj_PutDown`, `Hercules_Update`. matching. Proposed `Obj_Release` (tentative).
- `Obj_PutDown(carrier, throwIt)` — puts down the held object (`Obj_Release`); in area 0 an object with `unk_3C == -99` sets `gTriggers[gTrigChironDropRock].unk_C` when `gDialogVars.unk_4 == 1`; type 0x20 kind 2 plays sfx 0x7A at the carrier; `throwIt` → `Actor_PlaceInFront(carrier, held)`. Callers: `Carried_Update`, `Hercules_Actions`, `Hercules_Update`, `Hercules_TakeHit`, `Hercules_WalkPath`. matching. Proposed `Obj_PutDown` (tentative).
- `Obj_Throw(carrier)` — throws the held object: state 2, `update = ModelActor_Draw` (0x1E/0x20: `Obj_DrawModelProp`; 0x20 starts `carrier->unk_12C` above the carrier, 0x1E clears `unk_130`), carried actors take throw damage (`Obj_TakeDamage`: 0x15/0x19/0x1B 200; 0x18 300, 400 for unk_10 0x14, 500 for 0x15, and `update = Warrior_Draw`); placed at the carrier's hand (`Obj_GetMtxWorldPos(.., &gCarryMtx, 0)`) when the height is -1 (never in practice) else at the carrier; heading `unk_50 = carrier->unk_8`, faces back (`unk_8 = carrier->unk_8 - 0x8000`); `gThrownObject = obj`. Caller: `Hercules_Update`. matching. Proposed `Obj_Throw` (tentative).
- `Carried_Update` — `unk_170` of a carried/thrown object. While `unk_4C & 0xFFFF > 0`: runs `Throwable_Fly`; Minotaur regains 5 health per frame, struggles (`unk_68` countdown: anims 0x9B/0xA3, breaks free via `Obj_PutDown(player, 1)`); actors play held (result 1) / thrown (result 2) animations and while flying hit others through `Obj_BumpActors` (damage 1000 Minotaur, 500/800 Ares by unk_10, 400 Thief, 600 type 0x1B, `2 * weight` for others; the 0x18 damage is uninitialised for unk_10 19). When stopped (`unk_C0 = 0`, `vel[1] = 0`): get-up animations (`Obj_CanMoveBack` picks front/back) then back to `Satyr_Update` / `Minotaur_Update` / Ares / `Thief_Update`; type 0x1E (townsperson) is knocked over (`Dummy_KnockOver`, `unk_60` -1/-2 by facing); type 0x20 in area 0 with `unk_3C == -1` while `gDialogVars.unk_4` is 1/2 counts `gDialogVars.unk_7C` (8 → `gTriggers[gTrigChironRocksDone].unk_C = 1`) and sets `gTriggers[gTrigChironThrow].unk_C`. Caller: `Obj_PickUp` (as `unk_170`). matching. Proposed `Carried_Update` (tentative).
- `Obj_SideOf(obj, other)` — `other->unk_C4` = angle of `other` from `obj`'s heading (wrapped s16); returns whether it is ≥ 0 (which side); 0 when `other->unk_B4 <= 0`. Caller: `Serena_TakeHit`. matching. —
- `Obj_InView(obj, target, fov, checkSight)` — true when `target` is within the cone `fov` (total width) around `obj`'s heading (|angle| stored in `target->unk_C4`) and, with `checkSight`, `Collision_SegmentBlocked` finds nothing between the two positions raised by `unk_12C`; false for a target with max health > 0 and none left unless type 0x16. ~35 callers (all actors, `Player_FindAimTarget`, `Trigger_Update`). NON_MATCHING: the absolute angle is copied to another register and the cone test branches the other way (3-4 tries). Proposed `Obj_InView` (tentative).
- PointInCone — whether point (targetX, targetZ) lies in the cone of width `range` around `angle` seen from (x, z) (`|WrapAngleS16(atan2s(dx, dz) - angle)| <= range >> 1`); callers: Actor_Wander (tu_304C0), ares (Warrior_Wander), thief.c; status NON_MATCHING: `$s0`/`$s1` swapped between `angle` and `range` (`angle = ABS(angle)` fixes the registers but gives the `bgez` abs instead of the ROM's `bltzl`); proposed `PointInCone` (tentative).
- Obj_CanHit — target alive (`unk_B4 > 0`), within `dist` (3D, Obj_Distance with3d) and inside obj's heading cone of width `angle`; callers: Cyclops_Collide, Harpy_Contact, Minotaur_Collide, Thief_Contact, Witch_Contact, Warrior_Collide (ares), Wolf_Contact (tu_54760); matching; proposed `Obj_CanHit` (tentative: every caller is an enemy attack/contact routine).
- Obj_FacingEachOther — both objects non-NULL and each inside the other's cone (`Obj_InView` both ways); callers: Serena_ScanContacts, Iolaus_ScanContacts, Hercules_Attack, Hercules_ScanContacts, cyclops.c, tu_66480.c; matching; proposed `Obj_FacingEachOther` (tentative).
- Obj_FindNearestInCone — nearest object of types lo..hi within `range` inside obj's cone `angle`; if none and `orBehind`, the nearest within `range` outside the cone; callers: tu_66C50 Iolaus_ComboNext/Iolaus_Attack/Iolaus_Actions, tu_6BA50 Hercules_ComboNext/Hercules_Attack/Hercules_Actions/Hercules_Update; NON_MATCHING: saved-register allocation differs (ROM obj=$s2, best=$s1); —.
- Obj_FindNearest — nearest object of types lo..hi within `range`, Obj_FindTypeRange flag `arg4`, optionally only with a clear line (`Collision_SegmentBlocked`); callers: Arrow_Update, Serena_Actions (Z lock-on nearest), Iolaus_Actions, Hercules_Actions; matching; proposed `Obj_FindNearest` (tentative).
- LockOn_Next — lock-on cycling: fills `gLockOnList[10]` with objects of types lo..hi within `range`, quicksorts by distance, returns the next candidate after `sLockOnIndex` (reset to the nearest when the nearest changed or the list wrapped); the call `Obj_Distance(current, obj, 0, 0)` has its result unused; caller: Serena_Actions (Z lock-on "next", serena.md); matching; proposed `LockOn_Next` (tentative).
- LockOn_Sort — K&R quicksort of `LockOnEntry` entries by `dist` (pivot `(l + r) >> 1`, swap, partition, recurse); caller: LockOn_Next (and itself); matching; proposed `LockOn_Sort` (tentative; the shape is K&R `qsort`).
- LockOn_Swap — swaps two `LockOnEntry` entries (field by field, `lhu`/`sh` for dist); caller: LockOn_Sort; matching; proposed `LockOn_Swap` (tentative).
- Obj_TakeDamage — applies `damage` to `target` (attacker unused): clears `gNoAttackerFrames`; for the player (`gPlayer`) nothing when `gPlayerInvulnTimer` (invulnerable) or by character `unk_10` 1/2 when `unk_7C` (shield?) / 3/4 when `unk_50`, else rumble (cmds 3,0 / 2,3 / 4,0); health `unk_B4` clamped at 0, enemy health bar `gEnemyHealthBar` (unk_58 target, unk_5C/unk_60 health/max, unk_64 = 160 frames) unless type 0xD; returns 1 and sets `unk_18 = 0xFF` on death, else `unk_CC` decremented (zeroed when `unk_BC == 0`) and `unk_BC -= damage`; callers: ~30 (all enemy contact routines, Arrow_Update, Serena_*, Dummy_Hit, MovingTrap_Update/F40C/10800, Obj_Throw, Obj_BumpActors, Spawner_Contact, ScriptObj_Contact, Fire_Contact, Solid_Contact, Actor_FloorHazard, ...); matching; proposed `Obj_TakeDamage` (tentative; header param names attacker/target/damage already say this).
- DazeFx_Spawn — spawns the daze effect: object from slot 0x52, type 0x45, update DazeFx_Update, owner in `unk_54`, scale +128, random heading, height `unk_50` 330 (type < 0x15), 450 (0x15/0x16, Minotaur/Cyclops), 380 (0x1E), else 330; callers: Minotaur_Collide, Mojo_LoadLevel (objects with `unk_6C == 0x5F`), Satyr_KnockedDown, ares.c, thief.c (Thief_KnockedDown "dazed 70 frames", thief.md), tu_56610.c; NON_MATCHING: the `type == 0x1E` test branches the other way (beq vs bne, 3 insns); proposed `DazeFx_Spawn` (tentative).
- DazeFx_Update — daze effect update: spins (`unk_8 += 0x1100`), follows the owner at height `unk_50`, destroys itself (`obj->destroy(obj)`) when the owner is gone/dead, is the player's `unk_4C` object, is in Actor_HeldUpdate (`Thief_KnockedDown`-style knock-down), `unk_18 == 0`, update `Obj_NoOp`, or the daze ended (type 0x1E: `unk_60 >= 0`, others `unk_68 <= 0`); caller: installed by DazeFx_Spawn; matching; proposed `DazeFx_Update` (tentative).
- Obj_BumpActors — every other frame (`gFrameCount & 1`), the first actor other than `obj` (types 0x15/0x16/0x19/0xF/0x10/0x11/0x18/0x1B/0x1E/0x3E, or 0x26..0x37) inside obj's box (`rangeX/Y/Z` + per-type padding 250/150/100/50/200/0) and horizontal distance `dist` + padding: pushes it out (Obj_PushOut) and calls its contact routine with `(other, NULL, NULL, 0, damage, 0x23, 0, TRUE[, TRUE[, 0]])` (Minotaur_Collide, Cyclops_Collide, Warrior_Collide, Thief_Contact, Wolf_Contact, Dummy_Hit, Satyr_Collide, Witch_Contact, Harpy_Contact); type 0x3E instead hurts obj by 25 (`Obj_TakeDamage(other, obj, 25)`, then `obj->unk_28 = 0` if that kills); returns the actor or NULL; callers: Carried_Update, Actor_Wander and cyclops/harpy/witch/tu_54760/minotaur/thief/ares/tu_56610 C files; matching: the box-size `switch` inside `do { } while (0)` (one more loop depth for the range/box references, so `rangeX/Y/Z` get `$s5-$s7` before `obj` (`$fp`) and the `&worldPos[1]` induction pointer is spilled), its default case leaving through `goto next` (a `continue` would bind to the `do`), `radius = dist; radius += 200;` in the default case (`radius` above `boxX` for `$s1`), `fabsf(...) > box` (conversion after the call), `first = Obj_First(0)` as its own variable, and the body inside `if (!(gFrameCount & 1))` with no return after it: on odd frames the ROM returns whatever is in `$v0` (1); proposed `Obj_BumpActors` (tentative).
- Obj_TurnToward — turns obj's heading toward `target` (`AngleApproach(atan2s(obj - target) + 0x8000, heading, speed)`); callers: ~25 (Dialog_Update, Mnem_Update, Thief_Approach, Spawner_Update, ares, tu_54760, tu_66C50, tu_6BA50, npc, braxis, witch, harpy, cyclops, serena ...); matching; proposed `Obj_TurnToward` (tentative).
- Spawner_Update — actor spawner update (MOJO `FOTENT*`, type 0x40, mojo.c sets it): state `unk_9C` 0 waits for a kill in spawn group `gSfxVolume[unk_34]` (decrements it, `unk_3C--`, 105-frame delay `unk_98`), 1 counts down, 2 `actor_spawn(unk_50, unk_44, y, unk_4C)`, `Actor_SetParams`, copies overrides (`unk_2C`, health `unk_30`, group `unk_34`, `unk_38`, `unk_54`), `unk_84 = 0x53`, `unk_94` = 20 (type 0x22) / 10 (2, 0x32) / 5, `unk_80 = -1`, Obj_UpdateSector at (unk_44, unk_4C), faces the player (Obj_TurnToward speed 1); then state 0 while `unk_3C > 0`, else 3; references: Mojo_LoadLevel (`unk_170 == Spawner_Update`), Spawner_Contact, Breakable_SpellHitUpdate, Hercules_ScanContacts, HitEffect_Create; matching; proposed `Spawner_Update` (tentative).
- Spawner_CreateModel — creates model actor slot 0x3F (the FOTENT model, mojo.c loads ID 0x813 into slot 0x3F) at `src`'s position: type 0x45, priority 2, update SpawnerModel_Update, `unk_4`/`unk_C`/health copied, heading `src->unk_48 * -0xFFFF / 360` (degrees), animation 12 speed 0x100; caller: Spawner_Contact; matching; —.
- SpawnerModel_Update — update of the spawner's damage model (type 0x45, model 0x3F, created by
  Spawner_CreateModel): per hit (unk_60) plays anim 0xC/0xD/0xE by unk_B4 vs unk_B8 (≤ 1/3, ≤ 0.66), at 0
  health anim 0xF + sfx 0x40; after 0xF ends fades unk_18 by 6/frame and calls destroy. Callers:
  Spawner_CreateModel (as unk_170). matching. —
- Spawner_Destroyed — spawner destroyed: unk_C0 = 0; unk_44 kind 1/2/3 → Obj_SpawnDebris(obj, 0x3C/0x3D/0x3E,
  9/10/11) (debris model) and destroy; other kinds fade (priority 8, unk_18 -= 6) and at < 0 drop the
  item (Obj_DropItem) and destroy. Callers: Spawner_Contact, ScriptObj_Contact (also as unk_170). matching. —
- Spawner_Contact — contact handler type 0x40 (spawner): needs damage and (`other` NULL or
  gWallObject == obj); unk_28 = 0xC4, unk_88 = arg3; first hit on a Spawner_Update spawner sets
  update = Obj_NoOp and creates the damage model (unk_8C = Spawner_CreateModel); Obj_TakeDamage(other, obj,
  damage) → destroyed: sfx 0x80/0x81 (cooldown unk_DC = 5), model unk_28 0/unk_60 1/unk_B4 0,
  unk_170 = Spawner_Destroyed; else model hurt (unk_28 0x94, unk_B4 copied). Returns 1 when a hit was
  processed; no return value (garbage) when not (the ROM sets no $v0 on that path). arg4 unused.
  Callers: Serena_ScanContacts, tu_56610 Arrow_Update, Breakable_SpellHitUpdate, Iolaus_ScanContacts, Hercules_ScanContacts,
  Hercules_Spells. Matching: `model` is one function-scope variable, set from `damageModel` after
  the `!= NULL` test in both branches (the ROM tests the loaded value and copies it to `model`).
  Proposed: Spawner_Contact (tentative).
- ScriptObj_Contact — contact handler type 0x41: needs damage, gWallObject == obj and
  Obj_InHitArc(other, obj, arg4, 0xA000). If obj is one of gAstrGong0/ED4/ED8: flinch (unk_28 0xC4,
  unk_88 = arg3, sfx 0x16 bank 2, cooldown 9) and gAstrFire->unk_88 = 600. If one of
  gGrypStatue0/830/834/838: takes damage, when destroyed GrypSlider_Update(unk_74) and Spawner_Destroyed.
  Returns bit 0; garbage when the first test fails (no return in the source). Callers:
  Serena_ScanContacts, Iolaus_ScanContacts, Hercules_ScanContacts. matching. —
- ObjectisInSector — fatal_error string "ObjectisInSector(): Couldn't find sector id:%d\n"; finds
  `gSectors[sector]` (by index, not by `id`), then an even-odd crossing test of the object's (x, z)
  against the sector polygon (`points`, `count`). Callers: Thief_Wander, Actor_Wander, Warrior_Wander,
  Satyr_Walk, Satyr_Charge, Satyr_BackOff, Satyr_ChargeBlocked. matching. (named)
- Obj_InSectorKind — same polygon test over every sector whose `unk_08` == `kind`; returns 1 on the first
  containing one. Callers: Ares_Split, Minotaur_Fight/Update/Wander, Thief_Approach/KnockedDown/Update/
  Wander, Actor_Wander, Warrior_Wander, Warrior_Fight, Warrior_KnockedDown, Warrior_AttackMove, Wolf_Wander,
  Wolf_Fight, Wolf_Update. matching. Proposed: Obj_InSectorKind (tentative).
- PointInSector — polygon test of (x, z) against `gSectors[sector]`. Callers: Obj_UpdateSector. matching.
  Proposed: PointInSector (tentative).
- Obj_UpdateSector — obj->unk_80 = index of the first sector containing (x, z): kind 4 skipped; the player
  (gPlayer) also skips kind 2 and sets -1 after the first candidate that misses; other objects only
  look at kind 0. Callers: Mojo_LoadLevel, Serena_UpdateSector, Spawner_Update, Iolaus_UpdateSector,
  Hercules_UpdateSector. matching. Proposed: Obj_UpdateSector (tentative).
- Pickup_Bounce — bouncing pickup motion: Obj_SavePos, vel[1] += (bounce >> 2) * dt - 11500 * dt,
  y += vel[1] * dt, x/z += vel * ticks / 100, Obj_MoveAndLand; on landing y = floor + 1 and bounce =
  bounce * 0.75 (double), vel[1] = bounce. Returns bounce. Callers: Pickup_Update. matching. —
- Pickup_Update — pickup update (unk_170 of type 0x46): heading += 0x300; lifetime unk_54 > 0 counts
  down, at 0 Obj_StartFadeOut(obj, 0, 0x20); unk_54 == 0 (taken) → update = Obj_NoOp,
  Obj_StartFadeOut(obj, 0, 0x100); bounces (Pickup_Bounce) while (s32)unk_40 > 100. Callers:
  Obj_DropItem (as unk_170). matching. Proposed: Pickup_Update (tentative).
- Obj_DropItem — drops obj's item: object slot unk_84 (Obj_CreateModel), RenderState_Pack(0,1,2,3,0,0,1,0),
  type 0x46, unk_170 = Pickup_Update, at obj's position, unk_B4 100, unk_40 0xB22 (bounce), vel[1] 2850,
  unk_130 100; amount unk_58 = obj->unk_94; lifetime unk_54 = 200 for dinars (slot 0x53) or amount 0,
  else -1 (stays); sfx 0x91/0x92. Callers: Harpy_Defeated, Minotaur_Defeated, Thief_Defeated,
  BreakAnim_Update, Spawner_Destroyed, Warrior_Defeated, Wolf_Defeated, Satyr_Defeated. matching.
  Proposed: Obj_DropItem (tentative).
- Pickup_Contact — contact handler type 0x46 (pickup touched by the player within 100 on each axis and
  horizontally): by unk_10: 0x53 dinars (gItems[1][0] += unk_58, gDinarEffect dinar effect, "%d Dinars"
  white), 0x55/0x57/0x56/0x54 health +100/+200/+300/+450 to the player's unk_B4 capped at unk_B8
  ("Full Health" / "+N Health", green, sfx 0x5D/0x5C/0x88-89/0x8A), 0x58 "Silver Key"
  (gItems[unk_58][0] = -1, Dialog_LoadByName("DLKEY")), 0x59..0x5C "Earth/Fire/Lightning/Ice Potion"
  (gItems[59..62][0]++). Message: gMessageText/gMessageColor/gMessageTimer 45. Returns 0. String
  copies are `__builtin_strcpy` (game is -fno-builtin; unaligned lwl/swl copy of strlen+1 bytes).
  Callers: Serena_ScanContacts, Iolaus_ScanContacts, Hercules_ScanContacts. matching. Proposed: Pickup_Contact
  (tentative; strings show item pickup).
- Obj_InHitArc — whether attacker `a` hits `b`: a NULL → 1; angle halved while D_801460C8 == 0; dir 0
  → Obj_InView(a, b, angle, 0) (in front), dir 1 → no return value (ROM returns the 1 left in $v0),
  else the same test with a's heading turned 0x8000 (from behind). Callers: Cyclops_Collide,
  Harpy_Contact, Minotaur_Collide, Thief_Contact, Dummy_Hit, Witch_Contact, ScriptObj_Contact,
  Solid_Contact, Warrior_Collide, Wolf_Contact, Satyr_Collide. matching. —
- Obj_TakeAttackSlot — takes an attacker slot: returns 1 if unk_D4 set or the object holds a slot
  (unk_90 > 0); else if the player's unk_90 > 0 takes one (obj->unk_90 = 1, player->unk_90--) → 1;
  else 0. Callers: Harpy_Update, Thief_Approach, Witch_Update, Warrior_Fight, Wolf_Fight. matching.
  Proposed: Obj_TakeAttackSlot (tentative).
- Obj_ReleaseAttackSlot — gives the slot back (player->unk_90++, unk_90 = 0). Callers: 24 enemy functions
  (Harpy, Thief, Witch, Actor_Grabbed, Actor_SpellHit, tu_4A0E0/tu_4F* ...). matching.
  Proposed: Obj_ReleaseAttackSlot (tentative).
- Chest_Contact — contact handler type 0x39: solid cylinder of radius 150, pushes `other` out
  (Obj_PushOut(other, obj, 150, dist)). Returns 0. Callers: Serena_ScanContacts, Iolaus_ScanContacts,
  Hercules_ScanContacts. matching. —
- Fire_Contact — contact handler type 0x3E: unless gPlayerInvulnTimer, when `other` is within unk_7C
  horizontally and unk_80 vertically deals 25 (Obj_TakeDamage(obj, other, 25)); on a hit clears
  other->unk_28 and its own unk_74/78/7C. Returns 2 in range, else 0. Callers: Serena_ScanContacts,
  Iolaus_ScanContacts, Hercules_ScanContacts. matching. —
- Obj_SpawnDebris — spawns model `model` (ModelActor_Create) at `src`'s position, copies `src->unk_4/unk_C`, heading `src->unk_48 * -0xFFFF / 360` (degrees → 16-bit angle, clockwise), scale 256, type 0x45, unk_170 = Debris_Update, plays `anim` and sfx 0x7A (range 9000); evidence: constants, callees; callers: tu_304C0/Spawner_Destroyed; matching; — (a one-shot effect/prop spawner).
- Debris_Update — unk_170 of Obj_SpawnDebris's object: once ModelActor_AnimOnce returns 1, priority 7, fades unk_18 by 6/frame and calls `destroy` at 0; callers: Obj_SpawnDebris (pointer); matching; —.
- Obj_UpdateVisible — sets and returns unk_D0 = object within 16000 (unk_B0), on screen (WorldToScreen inside 320x240) and the segment camera → object top (unk_FC + unk_12C up) not blocked (Collision_SegmentBlocked); callers: Actor_OutOfRange; matching (returns `obj->unk_D0 = visible`); proposed `Obj_UpdateVisible` (tentative, behaviour).
- Actor_OutOfRange — "too far away" test used by every enemy update: 0 while unk_D4; if `dist > range + 1300`: in camera mode 4 returns `1 - Obj_UpdateVisible(obj)` (only when also not visible), otherwise clears unk_D0 and returns 1; else unk_D0 = 1, returns 0; callers: Mnem_Update, tu_66C50/Iolaus_NpcUpdate, tu_6BA50/Hercules_NpcUpdate and the C TUs cyclops, harpy, mnem, ares, minotaur, tu_54760, serena, npc, thief, witch, tu_56610; matching; proposed `Actor_OutOfRange` (tentative).
- Actor_Wander — idle wander around a home point: unk_78 = timer << 16 | turn countdown, unk_7C = wander heading; walking (`walkAnim`) steers towards heading + 0x8000 (a new random heading every 50..100 frames), speed 240; outside sector unk_80 (ObjectisInSector) and facing away from home (PointInCone cone 0x4000) turns back home (atan2s, 100..210 frames); stops (`standAnim`) on Obj_InSectorKind(obj, 4); timer expiry picks walk 10..90 or stand 10..80 frames (1/2 each, RandRange(1,6) >= 4); walking lands (Obj_MoveAndLand), clears the timer on a wall, floor hazard (Actor_FloorHazard) for types 0x18/0x19/0xF/0x15, contacts Obj_BumpActors(obj,100,100,100,100,0); callers: ares.c; matching; proposed `Actor_Wander` (tentative).
- Actor_Grabbed — `obj` is grabbed by `holder`: holder->unk_38 = obj, obj->unk_4C (hold state) = 1, unk_170 = Actor_HeldUpdate, unk_C0 = 0, unk_28 = 0, unk_30 clamped to >= 0, Obj_ReleaseAttackSlot; update Warrior_Draw-family per type (0x18 Warrior_DrawHeld + anim unk_88 + 0xD5; 0x19 anim 0x115; 0x1B anim 0x12F; others ModelActor_DrawAttached); callers: tu_6BA50/Hercules_Attack (player code); matching; proposed `Actor_Grabbed` (tentative).
- Actor_HeldUpdate — unk_170 of a held object: when its animation ends or unk_B4 <= 0, by hold state unk_4C: 5 (let go after the 5th hit) puts it back in front of the player (Actor_PlaceInFront) and restores the type's update/unk_170 (0x15 Minotaur_Update; 0x18/0x19 → state 7; 0x1E townsperson knocked over, unk_60 -1/-2 from Obj_InView/Obj_CanMoveBack/Obj_CanMoveForward, Dummy_KnockOver); 6 (dropped) restores 0x15 Minotaur_Update, 0x18 Warrior_Update/Ares_SummonWaves/Ares_Split (unk_10 0x16, unk_9C 1/2), 0x19 Thief_Update, 0x1E Obj_DrawModelProp update; 7 knocks down (0x18 Warrior_KnockedDown, 0x19 Thief_KnockedDown, unk_50 = player heading); callers: Actor_Grabbed (pointer), tu_304C0/DazeFx_Update; matching; proposed `Actor_HeldUpdate` (tentative).
- Actor_HeldHit — a hit on the held object (holder->unk_38): ++unk_4C, at 5 releases (Actor_Release); hurt animation (0x15 0x9C; 0x18 unk_88 + 0xD6; 0x19 0x116) and sfx 0x72/0x73 unless released; other types get Obj_NoOp; spawns effect 6 (ParticleGen_Create) 150 in front of the holder at the held object's height; callers: tu_6BA50/Hercules_Attack; matching; proposed `Actor_HeldHit` (tentative).
- Actor_Release — holder lets go: held->unk_4C = 6 unless 5, holder->unk_38 = 0; callers: Actor_HeldHit, tu_6BA50 Hercules_Die/Hercules_Actions/Hercules_ScanContacts/Hercules_TakeHit; matching; proposed `Actor_Release` (tentative).
- Actor_PlaceInFront — places `held` on the floor in front of `holder` at distance 200 + held->unk_2C/32, facing the holder, velocity 0, unk_C0 = 0, floor hazard for 0x18/0x19/0xF/0x15; callers: tu_304C0 Obj_PutDown, Actor_HeldUpdate; matching; —.
- Obj_FallToFloor — falls at -300 (Obj_ApplyVelocity + Obj_MoveAndLand) until landed or on an object (gFloorObject), then unk_170 = Obj_NoOp, unk_C0 = 1; callers: tu_304C0/Obj_Release (pointer); matching; —.
- Solid_Contact — contact routine for a static solid object (same argument shape as Thief_Contact & co: `(obj, other, s32 range[3], maxDist, damage)`); extents per unk_30 class 0..7 (x/z/y/radius: 100/100/70/100, 250, 400, 75/75/200/75, 100/100/300/100, 150/150/700/150, 110/110/150/110, 50/50/200/50, default 100/100/50/100); pushes `other` out (Obj_PushOut) when inside all; with `damage`, class 7 is hit by `other` when facing (Obj_InHitArc 0xA000): Obj_TakeDamage, result |= 1, HitEffect_Create unless it is gWallObject; returns no value (garbage $v0) when obj->update == Obj_NoOp; callers: Serena_ScanContacts, tu_66C50/Iolaus_ScanContacts, tu_6BA50/Hercules_ScanContacts; NON_MATCHING: $s2/$s3 swapped between the y extent and the radius (20 insns); —.
- Actor_PlayFootstep — footstep sound by floor kind (callers pass gFloorObject->unk_D8, 0x4D or gFootstepSfx): 0x41/0x47 → 0x44, 0x4B → 0x45, 0x4D → 0x80, 0x8B → 0x46, else 0x43; range 5000; callers: Serena_Update, tu_56610/Satyr_KnockedDown, tu_66C50/Iolaus_Update, tu_6BA50/Hercules_Update, harpy.c, minotaur.c, tu_54760.c; matching; proposed `Actor_PlayFootstep` (tentative).
- Obj_MoveTowards — move towards (x, y, z) at `speed` while farther than `minDist` (Obj_DistanceTo), heading turned by `turn` (AngleApproach) and pitch into unk_4 when `turn`; returns 1 when arrived; callers: npc/Bird_Update, harpy.c, npc.c; NON_MATCHING: matches exactly once Obj_DistanceTo's prototype takes f32 x, y, z (passes the floats unconverted in $a1-$a3); proposed `Obj_MoveTowards` (tentative).
- Actor_SpellHit — sets unk_170 = Actor_SpellHitUpdate, unk_78 = 1, unk_98 = damage, Obj_ReleaseAttackSlot; callers: tu_6BA50/Hercules_Spells; matching; —.
- Breakable_SpellHit — same for Breakable_SpellHitUpdate (no Obj_ReleaseAttackSlot); callers: tu_6BA50/Hercules_Spells; matching; —.
- Actor_SpellHitUpdate — while unk_78 is set: flickers unk_28 (RandRange(130,190) one frame in three, unless unk_30 == -1); when unk_78 clears: applies pending damage unk_98 through the type's contact function with no other object (0x15 Minotaur_Collide, 0x16 Cyclops_Collide only when gDialogVars.unk_6C == 2 else Cyclops_Update, 0x19 Thief_Contact, 0xF Wolf_Contact with unk_58 = 6, 0x1B Satyr_Collide, 0x10 Witch_Contact, 0x11 Harpy_Contact; arg5 0x23) and restores the type's unk_170 if still itself; unk_28 = unk_30 = 0; callers: Actor_SpellHit (pointer), contact functions compare unk_170 with it (cyclops, harpy, minotaur, thief, tu_54760, witch); matching; —.
- Breakable_SpellHitUpdate — the same for breakable objects: flicker unless unk_88 == -1, then unk_28 = unk_30 = 0, Spawner_Contact(obj, NULL, unk_98, 0x23, 1), unk_170 = Spawner_Update when unk_50 set; callers: Breakable_SpellHit (pointer); matching; —.
- Throwable_Update — unk_170 of Throwable_Init's objects (type 0x20): class unk_30 7 with unk_B4 <= 0 and the piece model gBreakableActors+0x1C idle (unk_170 Obj_NoOp): deactivates itself (update/unk_170 = Obj_NoOp, unk_C0 = 0), sfx 0x7B, and starts gBreakableActors+0x1C at its place (anim 6, ModelActor_Draw, unk_18 0xFF, unk_170 BreakAnim_Update, unk_2C = obj); callers: Throwable_Init (pointer); matching; —.
- Actor_FloorHazard — floor hazard: gFloorObject->unk_8C == -999 kills (Obj_TakeDamage(NULL, obj, 99999)), -998 calls Obj_RestorePosKeepRot; callers: tu_304C0 Obj_PushOut/Throwable_Fly/Carried_Update/Actor_Wander/Actor_PlaceInFront, ares.c, minotaur.c, tu_54760.c, thief.c; matching; proposed `Actor_FloorHazard` (tentative).
- Obj_CanMoveBack — 1 when the segment from the object's middle (unk_12C/2 up) to the point unk_12C behind it (heading + 0x8000) is not blocked; callers: Thief_Contact, tu_304C0 Carried_Update/Actor_HeldUpdate, tu_56610/Satyr_KnockedDown, tu_66C50/Iolaus_TakeHit, tu_6BA50/Hercules_TakeHit, ares.c; matching; proposed `Obj_CanMoveBack` (tentative).
- Obj_CanMoveForward — same for the point unk_12C in front; callers: Thief_Contact, tu_304C0 Carried_Update/Actor_HeldUpdate, tu_56610, tu_66C50 Iolaus_Die/Iolaus_TakeHit, tu_6BA50 Hercules_Die/Hercules_TakeHit, ares.c; matching; proposed `Obj_CanMoveForward` (tentative).

## Proposed renames

All `tentative` (behaviour; no strings except the pickup messages).

| old | new | status | evidence |
|---|---|---|---|
| Obj_Distance | Obj_Distance | tentative | distance of two objects' unk_FC, optional y, optional store in unk_B0 |
| Obj_DistanceXZ | Obj_DistanceXZ | tentative | horizontal distance to (x, z) |
| Obj_DistanceTo | Obj_DistanceTo | tentative | 3D distance to (x, y, z) |
| Obj_PushOut | Obj_PushOut | tentative | moves `a` to `num/den` of its offset from `b`; every contact routine |
| Throwable_Init | Throwable_Init | tentative | MOJO kind 0x63 BARREL/MILKCAN/STONE1-3, type 0x20 |
| Throwable_Fly | Throwable_Fly | tentative | throw states, gravity, landing, break/splash |
| Obj_PickUp | Obj_PickUp | tentative | carrier->unk_4C = obj, called by player code |
| Obj_Release | Obj_Release | tentative | restores the held object's type update |
| Obj_PutDown | Obj_PutDown | tentative | release + optional throw |
| Obj_Throw | Obj_Throw | tentative | starts the flight from the carrier |
| Carried_Update | Carried_Update | tentative | unk_170 of carried objects |
| Obj_InView | Obj_InView | tentative | view cone + optional line of sight |
| PointInCone | PointInCone | tentative | cone test of a point |
| Obj_CanHit | Obj_CanHit | tentative | alive + range + cone; every attack routine |
| Obj_FacingEachOther | Obj_FacingEachOther | tentative | Obj_InView both ways |
| Obj_FindNearest | Obj_FindNearest | tentative | nearest type-range object, optional line of sight |
| LockOn_Next | LockOn_Next | tentative | Serena Z lock-on cycling |
| LockOn_Sort | LockOn_Sort | tentative | quicksort of the candidate list by distance |
| LockOn_Swap | LockOn_Swap | tentative | swaps two candidates |
| Obj_TakeDamage | Obj_TakeDamage | tentative | health, invulnerability, health bar, returns death |
| DazeFx_Spawn | DazeFx_Spawn | tentative | effect above a knocked-down actor |
| DazeFx_Update | DazeFx_Update | tentative | follows the owner until it gets up |
| Obj_BumpActors | Obj_BumpActors | tentative | pushes and hits actors inside a box |
| Obj_TurnToward | Obj_TurnToward | tentative | AngleApproach toward the target |
| Spawner_Update | Spawner_Update | tentative | MOJO `)FOTENT*` spawner state machine |
| Spawner_Contact | Spawner_Contact | tentative | contact handler of type 0x40 |
| Obj_InSectorKind | Obj_InSectorKind | tentative | polygon test over sectors of one kind |
| PointInSector | PointInSector | tentative | same code as ObjectisInSector for a point |
| Obj_UpdateSector | Obj_UpdateSector | tentative | containing sector index → unk_80 |
| Pickup_Update | Pickup_Update | tentative | unk_170 of the dropped item |
| Obj_DropItem | Obj_DropItem | tentative | spawns the bouncing pickup |
| Pickup_Contact | Pickup_Contact | tentative | "%d Dinars", "+100 Health", "Silver Key", potions |
| Obj_TakeAttackSlot | Obj_TakeAttackSlot | tentative | player->unk_90 attacker slots |
| Obj_ReleaseAttackSlot | Obj_ReleaseAttackSlot | tentative | gives the slot back |
| Obj_UpdateVisible | Obj_UpdateVisible | tentative | on screen + camera line of sight → unk_D0 |
| Actor_OutOfRange | Actor_OutOfRange | tentative | dist > range + 1300 and not visible |
| Actor_Wander | Actor_Wander | tentative | walk/stand timers around a home point |
| Actor_Grabbed | Actor_Grabbed | tentative | holder->unk_38 = obj, hold state 1 |
| Actor_HeldHit | Actor_HeldHit | tentative | counts hits on the held actor, releases at 5 |
| Actor_Release | Actor_Release | tentative | clears holder->unk_38 |
| Actor_PlayFootstep | Actor_PlayFootstep | tentative | sfx by gFloorObject->unk_D8 |
| Obj_MoveTowards | Obj_MoveTowards | tentative | velocity toward a point |
| Actor_FloorHazard | Actor_FloorHazard | tentative | floor unk_8C -999 kills |
| Obj_CanMoveBack | Obj_CanMoveBack | tentative | segment test behind |
| Obj_CanMoveForward | Obj_CanMoveForward | tentative | segment test in front |
| gLockOnList | gLockOnList | tentative | lock-on candidates (serena.md) |
| sLockOnIndex | sLockOnIndex | tentative | current candidate index |
| sThrowSpeed | sThrowSpeed | tentative | 125 / (weight-based speed), -1 = unset |
| sThrowStrength | sThrowStrength | tentative | player->unk_88 / 82 |
| gThrownObject | gThrownObject | tentative | set by Obj_Throw |

TU id: none proposed (see "TU boundary").

## Proposed atlas changes

- **`Obj_DistanceXZ` → `s32 (Object *obj, f32 x, f32 z)`, `Obj_DistanceTo` → `s32 (Object *obj, f32 x,
  f32 y, f32 z)`** together with `Trigger.unk_14/unk_18/unk_1C` → `f32` (`include/types/dialog.h`;
  `Trigger_Update` passes them unconverted, `mtc1 $a1`). Then remove the `#ifdef NON_MATCHING` around
  `Obj_DistanceXZ`, `Obj_DistanceTo` and `Obj_MoveTowards` (all three match with it, checked); npc
  `Cat_Update` (NON_MATCHING) passes ints and should pass floats.
- `gSfxVolume`: `s32[]` kills per spawn group here and in harpy.c/ares.c; audio.c declares it as a
  scalar "effects volume". Reconcile and declare once in its owner's header (declared file-local here
  meanwhile).
- `ParticleGen_Create` (tu_7A8B0.h): called with `(s32)` positions and small ints in its `Object *`/
  `void *` parameters (here: `(3, pos, &obj->unk_8, 4, 0, 0, (Object *)6, (Object *)obj->unk_2C, ...)`
  and `(6, pos, 0, 16, 16, 0, (Object *)11, (Object *)(s32)(h / 2), ..., (void *)15, 1)`): its
  parameter types are wrong; generic `s32` would fit all callers.
- `gWallObject` (tu_0A450.h, `s32`) is compared with object pointers; `gAstrGong0..D8`,
  `gGrypStatue0..38`, `gAstrFire` (tu_66480.h, `s32`) hold `Object *`.
- `gCarryMtx` (Mtx copy of a model matrix): declared file-local here and in model.c; belongs in a
  header.
- `Obj_DrawModelProp` (tu_13540.h) returns `s32` but is stored as an `update` function.
- Data rows: `sLockOnIndex` s16 (size 0x2); `gLockOnList` `LockOnEntry[10]` (size 0x50; `gLockOnList+0x4`
  is `gLockOnList[0].dist`); `sThrowStrength`, `sThrowSpeed` f32; `gBreakableActors+0x20` `Object *[3]` (tu_0A450);
  `D_800BD6D0` = `gSectors[0].unk_08`; `gMessageColor+0x4/F8` = `gMessageColor[1]/[2]`; `gItems+0x18` =
  `gItems[1][0]`, `gItems+0x588/65C8/65E0/65F8` = `gItems[59..62][0]` (earth/fire/lightning/ice
  potions); `gTriggers+0xC` = `gTriggers[0].unk_C`; `gDialogVars+0x6C` = `gDialogVars.unk_6C`,
  `gDialogVars+0x7C` = `gDialogVars.unk_7C`; `D_80001F3C` (ObjectisInSector string) no longer a label.
- `Sector.unk_08` (gSectors): sector kind (0 normal, 2 not for the player, 4 ignored).
- Object field uses (comments, no layout change): `unk_4C` carrier → carried object / carried
  object → throw state; `unk_38` holder → held actor; `unk_2C` weight of throwables (MOJO p0),
  `unk_30` kind (0..2, 7 break); `unk_50` throw heading (-999999 none); `unk_B4`/`unk_B8` health /
  max health; `unk_C4` angle to the viewer (Obj_InView); `unk_90` player: free attacker slots,
  enemy: holds one; `unk_D0` visible, `unk_D4` never out of range; floor objects: `unk_8C` -999
  deadly / -998 water, `unk_D8` footstep kind; pickups (type 0x46): `unk_10` item, `unk_54` lifetime,
  `unk_58` amount, `unk_40` bounce; droppers: `unk_84` pickup slot, `unk_94` amount; spawner
  (0x40): `unk_8C` damage model, `unk_9C` state, `unk_98` timer, `unk_3C` spawns left, `unk_34`
  group, `unk_50` actor type, `unk_44`/`unk_4C` spawn x/z.
- Added (worker additions, no layout change): `gDialogVars` pad split at 0x7C (`unk_7C`, label
  `gDialogVars+0x7C`); externs `gBreakableActors+0x1C`, `gBreakableActors+0x20[3]`, prototypes `BreakAnim_Update`,
  `Obj_StartFadeOut` (tu_0A450.h); `gTrigChironThrow`, `gTrigChironRocksDone`, `gTrigChironDropRock` (tu_66480.h, gTriggers
  indices); `GrypSlider_Update` (level.h); `HitEffect_Create` (tu_7A8B0.h).

## version_diffs.md

Nothing to add: the TU is identical in all four versions.

## Toolchain / matching notes

- `bltzl $vN; negu $vN, $vN` with no copy before it is GCC's `abssi2` insn (one schedulable insn,
  same source and destination register): write `x = ABS(x)` / `ABS(expr)`; `if (x < 0) x = -x`
  gives a branch the scheduler cannot move across (Carried_Update: `offset = 0x4000 - ABS(diff);
  unk_68 = ABS(offset) >> 11;` matched, with the call's argument setup scheduled before it).
- An argument that differs by branch, cross-jumped into one call: two calls in an if/else (sfx
  0x7B/0x7A in Throwable_Fly; get-up animations in Carried_Update).
- `if (held == NULL) {...} else {...}` vs `if (held != NULL)` decides the `bnel`/`beql` layout
  (Obj_Release); a pointer read as `s32` then cast in an inner block gives the ROM's extra copy
  (Obj_Throw).
- A `switch` case whose code falls into `default` in the ROM layout but sits before other cases:
  duplicate the default's statement in that case (cross-jumped) and put `default:` last
  (Carried_Update case 0x20).
- Missing returns reproduce the ROM in Spawner_Contact, ScriptObj_Contact, Obj_InHitArc, Solid_Contact, Obj_BumpActors.
- `__builtin_strcpy` for the fixed pickup messages (game is `-fno-builtin`).
- Open: Obj_Distance's ROM has a `nop` after the first `mul.s` of each branch (the compiler fills the
  `j` delay slot instead); register-allocation differences in Obj_InView, PointInCone,
  Obj_FindNearestInCone, Spawner_Contact, Pickup_Bounce, Solid_Contact; branch polarity in
  DazeFx_Spawn.
- `Obj_FacingEachOther`: the ROM reloads `$a0..$a2` from saved registers before the first call: the NULL test is its own `if` (`return FALSE`), not part of the `||` chain with the calls.
- `Spawner_Update`: the inner switch matches only with the case bodies in the order `case 2: case 0x32:` / `case 0x22:` / `default:` (the 0x32 compare is a `bne` to default); the last state store must be `if (unk_3C <= 0) 3 else 0` so it is not cross-jumped with case 1's store.
- `Spawner_CreateModel`: the heading statement goes right after `unk_4` for the `lw unk_48`/`mult` schedule.
- `LockOn_Swap`: field-by-field copy (`lhu`/`sh`), not a struct assignment.
- `Obj_TakeDamage`: `if (unk_BC != 0) unk_CC--; else unk_CC = 0;` gives the ROM's `beql`; `case 5: default:` keeps the 5-entry jump table.
- `DazeFx_Spawn`: per-branch stores to `fx->unk_50` (cross-jumped into one) get the registers right; only the 0x1E test's polarity is left.
- Missing returns reproduce the ROM: Obj_InHitArc (dir 1 falls off the end, returns the 1 in $v0),
  Spawner_Contact/ScriptObj_Contact (no return when the guard fails).
- ScriptObj_Contact: `killed = Obj_TakeDamage(...); result |= 1; if (killed)` puts the `ori` in the
  branch delay slot.
- Polygon test: matched only with `cur = &s->points[j]` inside the loop and
  `if ((A >= B) == curAbove) inside = !inside;`; the code is written out in each function (inside
  starts at 0 at the top of each, the point is a local `s32 pt[2]` whose stores stay in the frame).
  ObjectisInSector reuses one counter for both loops; Obj_InSectorKind sets `s = &gSectors[i]` inside
  the `if`.
- Obj_DropItem: store order found by permutation (`unk_130` first among the int/float field stores).
- Spawner_Destroyed: an if/else-if chain with `destroy` in each branch (a switch reorders the tests).
- Pickup_Contact: `range = 100` int compared to float fabsf results; `dist = ...; obj->unk_B0 = 1;
  if (dist > range)`; `__builtin_strcpy` for the fixed messages.
- `return obj->unk_D0 = visible;` reproduces a function whose callers use the stored value.
- A bail-out returning no value (`return;` in an s32 function) leaves $v0 = Obj_NoOp's address
  (Solid_Contact).
- `held->vel[0] = held->vel[1] = held->vel[2] = 0.0f;` gives the `mtc1 $zero` + three `swc1`;
  separate `= 0.0f` stores become `sw $zero`. Statement order around it fixed the schedule
  (Actor_PlaceInFront: unk_8 store before unk_C0 and the velocity chain).
- `0x4000 - ABS(diff)` then `ABS(side) >> 11` (in-place bltzl/negu) as the coordinator noted.
- `guRandom() % 3 == 0 ? RandRange : 0` order decides bnel vs beq.
- if/else chain on `gFloorObject->unk_8C` (not a switch) for Actor_FloorHazard.
- Obj_MoveTowards: `if (dist <= minDist) return 1;` early return and `dy` computed before the
  sqrtf (scheduled into the NaN-check delay slot).
- Floats: D_80002050, D_80002054, D_80002058, D_800020B4, D_800020B8 are function-local
  literals; jtbl_80002060, jtbl_80002080 are emitted by the compiler. No shared rodata here.

## Identification pass

- Contact handler types: 0x39 = MOJO CHEST (`Chest_Contact`), 0x3E = MOJO FIRE (`Fire_Create`
  creates type 0x3E; `Fire_Contact` deals its 25 damage), 0x41 = story objects (MOJO kind 0x5A).
- `Actor_SpellHit`/`Breakable_SpellHit` are only called by `Hercules_Spells`: spell hits applied after a
  flicker (`Actor_SpellHitUpdate`/`Breakable_SpellHitUpdate`).
- `.bss` sizes: `gLockOnList` 0x50 (`LockOnEntry[10]`, `gLockOnList+0x4` = `[0].dist`), `sThrowStrength`,
  `sThrowSpeed`, `gThrownObject`, `D_801460C8`, `gNoAttackerFrames` 4 each. `D_801460C8` is never written
  (always 0: hit arcs always halved). The rest of this object's `.bss` (`gZLatch`..`gLiftAnimTimer`)
  are commons of the player code (button and stick state, readable object `gReadableObject`, ...);
  `gInteractPressed` = A pressed this frame (`gContPressed & 0x8000`), read by Trigger_Update.
- TU name proposed: `src/game/world/actor` (tentative; behaviour, no file-name string).

## Object vars views

Views in `include/types/vars_actor.h`. Generic code (carry/throw, spell stun, sector, attack
slots, drops) uses the shared `ActorVars` (`vars.actor`), `WanderVars` (Actor_Wander) and
`PropVars.floorKind` on gFloorObject; the player side of a hold uses `PlayerVars` (`heldActor`,
`hold.carried`, `attackerSlots`, `busy` = Iolaus shield). Per-type views: `ThrowableVars` (type 0x20:
`kind`, `liftKind`, `ownerModel`), `PushBlockVars` (PushBlock_Init), `SpawnerVars` (Spawner_Update),
`BreakableVars` (type 0x40 spawners and cracked walls, 0x41 statues: Spawner_Contact, Spawner_Destroyed,
Breakable_SpellHit*), `DamageModelVars` (spawner model, debris), `DazeFxVars`, `PickupVars` (type 0x46),
`DummyVars` (townsperson branches of Carried_Update / Actor_HeldUpdate). Evidence: the phase-1 tables
(`vars.tsv`, per-word readers and writers). `ActorVars.damageTaken` (0x58) names the knock-down
word of types 0x15/0x18/0x19/0x1B (-5 dazed: grabbable). `ThrowableVars.liftKind` (0x3C, MOJO p4):
-99 is lifted with the lift gauge (hercules.c, the HUD gauge in game.c; Chiron's lift test in area 0),
-1 marks Chiron's throwing rocks in area 0 (one word, both values used; formerly `chironRock`).
`SurfaceVars` (`vars.surface`): the collision -1 scrolling props that gSurfaceObject points at, colour
MOJO p7..p9 at 0x48..0x50. `GenObjCameraVars`, `ReadableVars` (types 3/0x48 read with A: `dialog`
u32 0x40, `anyAngle` 0x4C, `range` 0x50) and `ClimbableVars` (type 0x22 VINECLIM: `surface` 0x30,
`height` 0x38) are here too. gDinarEffect uses `dinar` (DinarVars, `types/vars_world.h`).
Breakable_SpellHitUpdate clears 0x30 (the actor flash-step reset copied from Actor_SpellHitUpdate),
which on a spawner is `actorHealth`; and it puts a spawner back on Spawner_Update right after
Spawner_Contact, even when that hit destroyed it (update was Spawner_Destroyed).
