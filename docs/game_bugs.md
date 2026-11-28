# Probable game bugs

Behaviour of the original code that looks unintended, found while reading the C. The decompiled C
keeps it as is (it matches the ROM). Names are the current atlas names and `ObjectVars` views
(`include/types/vars_*.h`); "us" addresses unless noted.

## Memory overruns

- The lightning spell writes 17 entries into the 15-entry `gSpellEffects`.
- Area 0x3D's walk path has 11 points; `gSerenaPath` (`WalkPath`) holds 9, so the last two run
  0x18 bytes into pause's `gPauseSavedFov`.

## Words shared by generic and per-type code

- Minotaur: `minotaur.actionTimer` (0x90) is its block/rush timer, but `Actor_SpellHit` and
  `Actor_Grabbed` release it as an attacker slot (`Obj_ReleaseAttackSlot`): a stunned or grabbed
  Minotaur mid-block can give the player an extra attacker slot.
- Harpy: `harpy.wanderX` (0x78) is overwritten by the spell-stun flag, and `harpy.wanderZ` (0x80)
  overwrites the generic sector index.
- Mnemosyne's rock: `func_80014044` reads `mnemRock.ownerModel` (0x88, an `Object *`) as the
  prop flash step; harmless while the rock's hit flash (`unk_28`) stays 0.
- Mayor: `light` (0x88, an `Object *`) is also read as `animBase` by `ModelActor_SetAnim`.
- Hercules and Iolaus: one word (0x9C) holds the climbed surface while climbing and "fell"
  otherwise. Hercules only grabs climbables whose `surface` is 0, so his footstep-0x31 branch
  after a climb is dead; Iolaus has no such check, so after climbing a non-zero surface his next
  landing plays the hard-landing sound.
- Any type 3/0x48 object can become readable: the read scan treats MOJO p5/p9 of every such object
  as `readable.dialog`/`range`, which overlap words of moving traps, falling blocks and scroll
  props. Hercules and Serena test `dialog` unsigned, Iolaus signed.

## Type 0x40 (spawners, cracked walls)

- `Breakable_SpellHitUpdate` clears 0x30 (a reset copied from `Actor_SpellHitUpdate`), which on a
  spawner is `actorHealth`, and sets `update = Spawner_Update` right after `Spawner_Contact` even
  when that hit destroyed the spawner (update was `Spawner_Destroyed`). Hercules' kick on a
  stunned breakable (`Hercules_ScanContacts`) does the same and never applies `pendingDamage`.
- `Spawner_Destroyed` treats 0x44 as the debris kind (1..3); on a spawner it is `spawnX`, so a
  spawner placed at x 1..3 leaves debris. 0x98 is the spawn delay on spawners and pending damage
  for the spell code: a spell hit overwrites a running delay.
- The falling block (`func_8000D170`) becomes type 0x40 with 0x8C stuck at 2; `Spawner_Contact`
  reads 0x8C as a damage-model pointer.

## MOJO loading

- `Obj_CopyProps` copies 0x2C..0x6C, 0x84, 0x88, 0x8C and 0x94 only: template writes to 0x7C/0x80
  (WARP, MNTARGT/MNSPOUT `0x95`) never reach the objects, which start at 0.
- The small animal (`func_8005C028`) gets `Obj_CopyProps` right after its creator, which
  overwrites its home coordinates (0x58..0x60) and its update: `func_8005C128` never runs for a
  MOJO-placed one.
- NPC type 0x37 (`func_8005B854`) stores its trigger index in 0x8C but sets the range through
  0x6C, which is never written: it sets `gTriggers[0].range` every frame; its 0x48 dialog index is
  never set.
- `Mojo_LoadLevel` checks `unk_48 == 1` on every actor spawned in area 0xC, but `Actor_SetParams`
  copies MOJO p7 into 0x48 only for soldier actor types.
- The satyr's `wanderRadius = 500` in its creator is dead: `Actor_SetParams` overwrites it.

## Scripts and objects

- `Forest_InitScripts` sets `swingDir = 1` on `gForestDoor1L` for the second gate (probably meant
  `gForestDoor2L`); `ForestGate_Update` reads `closedRotY` of the right half, which nothing writes.
- `func_8000D45C` reads a trigger range at 0x54 that `func_8000D298` never sets.
- Sound emitter: with `randomRepeat` set and `randomRange` 0, `guRandom() % randomRange` divides by
  zero (`SoundEmitter_Update`, `Mojo_LoadLevel`).
- `Iolaus_InitNpc` destroys the trails but leaves `trailBase`/`trailTip`/`trailFull` and `destroy`
  set (stale pointers, possible double destroy); `Iolaus_Init` stores `trailBase` and `trailFull`
  but not `trailTip`.
- An NPC form made by `*_InitNpc` keeps the player form's sector value at 0x80, so the drop to the
  floor in `*_NpcUpdate` (`landed == 0`) runs only for objects made by `*_CreateNpc`.
- The arrow's `floorY` (0x8C) is never initialised by either creator.
- `IceBeam` decrements `rollTimer` but never reads it (copied from the lightning bolt).
- Particle generator types 1 (ring) and 4 (sparks) have no creator and are no MOJO kind: dead code.
