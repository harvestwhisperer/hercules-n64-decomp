# Probable game bugs

Behaviour of the original code that looks unintended, found while reading the C. The decompiled C
keeps it as is (it matches the ROM). Names are the current atlas names and `ObjectVars` views
(`include/types/vars_*.h`); "us" addresses unless noted.

## Memory overruns

- The lightning and ice spells record three effects per target (up to five targets) and two more,
  17 entries in the 15-entry `gSpellEffects`; the last two land in the next `.bss` variable and
  are read back from there to end the spell.
- Area 0x3D's walk path has 11 points; `sSerenaPath` (`WalkPath`) holds 9, so the last two run
  0x18 bytes into pause's `sPauseSavedFov`.
- Iolaus' path 0 in area 0x3C has 14 points in a 9-point `WalkPath`: the last five run into his
  next path.

## Words shared by generic and per-type code

- Minotaur: `minotaur.actionTimer` (0x90) is its block/rush timer, but `Actor_SpellHit` and
  `Actor_Grabbed` release it as an attacker slot (`Obj_ReleaseAttackSlot`): a stunned or grabbed
  Minotaur mid-block can give the player an extra attacker slot.
- Harpy: `harpy.wanderX` (0x78) is overwritten by the spell-stun flag, and `harpy.wanderZ` (0x80)
  overwrites the generic sector index.
- Mnemosyne's rock: `Obj_DrawModelProp` reads `mnemRock.ownerModel` (0x88, an `Object *`) as the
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
- The falling block (`FallingBlock_Update`) becomes type 0x40 with 0x8C stuck at 2; `Spawner_Contact`
  reads 0x8C as a damage-model pointer.

## MOJO loading

- `Obj_CopyProps` copies 0x2C..0x6C, 0x84, 0x88, 0x8C and 0x94 only: template writes to 0x7C/0x80
  (WARP, MNTARGT/MNSPOUT `0x95`) never reach the objects, which start at 0.
- The small animal (`Critter_Create`) gets `Obj_CopyProps` right after its creator, which
  overwrites its home coordinates (0x58..0x60) and its update: `Critter_Update` never runs for a
  MOJO-placed one.
- NPC type 0x37 (`Tailor_Create`) stores its trigger index in 0x8C but sets the range through
  0x6C, which is never written: it sets `gTriggers[0].range` every frame; its 0x48 dialog index is
  never set.
- `Mojo_LoadLevel` checks `unk_48 == 1` on every actor spawned in area 0xC, but `Actor_SetParams`
  copies MOJO p7 into 0x48 only for soldier actor types.
- The satyr's `wanderRadius = 500` in its creator is dead: `Actor_SetParams` overwrites it.

## Scripts and objects

- `Forest_InitScripts` sets `swingDir = 1` on `gForestDoor1L` for the second gate (probably meant
  `gForestDoor2L`); `ForestGate_Update` reads `closedRotY` of the right half, which nothing writes.
- `CollapsingHut_Update` collapses the hut when the player is within `actor.range` (0x54), which
  `Actor_SetParams` sets from MOJO p10 with a default of 0 for type 0x16: without a level value the
  hut never collapses. No us level places one (type 0x16 or the falling block's kind 0x56).
- `GrypPlatform_Update`, state 0: the sound is turned off when the platform has sunk and then on
  again unconditionally (missing `else`), so it plays through the 130-frame wait.
- `OlympusKeyWarp_Update` replaces `Warp_Update` on its warp but never calls it: the warp shows
  its effects but never teleports (possibly intended, the lift carries the player).
- `AreaExit_Update`: the within-700 branch sets `draw = AreaExit_Draw`, which is overwritten with
  `Obj_NoOp` unless the player is also within 350.
- `Mayor_Create` builds the colour of its light disc as `color[0] = 0, color[1] = 0,
  color[2] = 0xFF, color[0] = 0xFF` in a `u8 color[3]`; `GlowDisc_Create` reads `color[3]` as alpha
  from the stack. Probably meant blue with `color[3] = 0xFF`; the light is magenta.
- Sound emitter: with `randomRepeat` set and `randomRange` 0, `guRandom() % randomRange` divides by
  zero (`SoundEmitter_Update`, `Audio_ThreadMain`, `Mojo_LoadLevel`).
- `SoundEmitter_Update`: away from the listener, a bank-1 emitter takes its volume from bank 2's
  table (`gSfxVolumes2`, 94 entries; bank 1 has 149), so effects 94..148 read past it.
- `Iolaus_InitNpc` destroys the trails but leaves `trailBase`/`trailTip`/`trailFull` and
  `destroy = Iolaus_Destroy` set: destroying the NPC destroys the trails a second time.
- An NPC form made by `*_InitNpc` keeps the player form's sector value at 0x80, so the drop to the
  floor in `*_NpcUpdate` (`landed == 0`) runs only for objects made by `*_CreateNpc`.
- `IceBeam` decrements `rollTimer` but never reads it (copied from the lightning bolt).
- Particle generator types 1 (ring) and 4 (sparks) have no creator and are no MOJO kind: dead code.

## Enemies

- `Warrior_Hurt` picks `Ares_SummonWaves` or `Ares_Split` as Ares' next update, then always sets
  `update = Warrior_Update`, overriding that choice.
- `Warrior_Collide` and `Warrior_SpellHit` test `vid >= 0x17 || vid < 0x21` (always true): any
  type-0x18 actor with a dialog trigger marks it done when hit, not only the town people.

## Camera

- `Camera_FindClearBehind` always returns 0 (its `else if (!blocked) ret = 0;` sets nothing new), so
  `Camera_UpdateMoveToClear` never jumps straight to the clear position.
- `Camera_UpdateBoss` places the camera around the world origin (y -700) without adding
  `gBoss->worldPos`: correct only while the boss stands at x = z = 0.

## Graphics

- 4-bit textures in models: `Model_Convert` loads CI4 textures with the generic
  `gDPLoadTextureBlock` at `G_IM_SIZ_4b` (the SDK's 4-bit macro is `gDPLoadTextureBlock_4b`), so
  the render tile gets a line width of 0 (`F5400000`, a constant in the code);
  `Model_ConvertMode2` writes the same tile. The RDP would then read every row of the texture
  from its first row. 135 models
  in us use a CI4 texture (`assets/extract/<ver>/models/*.gfx.c`: the `gsDPSetTile` lines with
  `G_IM_SIZ_4b, 0`); not checked on screen.

## Unused code

- `Game_FreeSharedResources` (no callers) calls `Obj_DestroyType(0)`, which runs `destroy` on free
  slots (type 0).
