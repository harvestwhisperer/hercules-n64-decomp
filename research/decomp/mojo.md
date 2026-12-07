# src/game/world/mojo — decompilation notes

## Summary

The level loader for `mojo` resources ("MOJO" chunk files, docs/resources.md), plus the
per-actor-type resource loader and actor factory it calls. 7 functions, all C: 6 match in every
version, `Mojo_LoadLevel` is `NON_MATCHING`.

Evidence:
- `fatal_error("Undefined type in mojo!\n")` in `Mojo_SetProperty` (the property handler);
  `Mojo_LoadLevel`'s own errors: `Too many warpin points.  Max %d.` (20), `Too many GENOBJ
  cameras:%d` (10), `Too many shadows. Max %d` (50).
- Only caller of `Mojo_LoadLevel`: `tu_0A450/Area_Enter` (level start) with
  `gLevelTable[area].mojo_id`, `.texbank_id` and 0. `actor_type_load` is also called from
  `level/Level_SetupEnvironment` and `level/AresLair_InitScripts` (6 types); `actor_spawn` +
  `Actor_SetParams` from `ares/Ares_SummonWaves` (5 times); `Obj_CopyProps` from
  `level/Obj_ReplaceModel` (clones an object into a new model object).
- All 54 `mojo` resources of the us archive parse with the layout below (checked with a script on
  `tools/rsc.py extract` output; counts below are over all of them).

Owned data (kept as generated pieces):
- `.data`: `sMojoStoreNextObject` (store the next object through `gMojoObjectSlot`; set by object kinds 0x5A and
  0x55), `sMojoChestModelSlot` (= -1; model slot for the next 0x24 object, set by kinds 0x52/0x4F to
  0x3A/0x3B, used through `ModelActor_Create` and reset), `D_800B5CF8`, `D_800B5CFC`, `D_800B5D00`
  (+0xC bytes; only zeroed by `Mojo_LoadLevel`, nothing reads them).
- `.bss`: `sMojoModelMode` (mode argument of `ModelSlot_LoadWithGeom`, set by the draw class), `gMojoObjectSlot`
  (`Object **`, where the next object goes), `gActorTypeLoaded[0x35]` (actor type resources loaded;
  `gActorTypeLoaded+0xD0` is only its element 0x34, the start pointer of the clearing loop).
- `.rodata`: the jump tables and floats of the functions, the four strings.

Note: research/decomp/camera.md lists "mojo" callers of `ModifyCamera`, `Camera_SetSectorPreset`,
`Camera_ResetDefault` and `Camera_CanLockOn` (`Serena_Actions`); none of them is in this TU (no `jal` to
any of them in `src/game/world/mojo`). `Serena_Actions` is in `tu_72FD0`.

## MOJO level format (as parsed by Mojo_LoadLevel)

`"MOJO"`, then chunks `{u16 type; u16 size; ...}` (size in bytes including the 4-byte header,
bit 0 ignored) until type 0xFFFF; `MojoChunk` in `include/types/mojo.h`. Objects are built
in a template `Object` on the stack (`tmpl`), reset by chunk 0x01 and copied into each new object
by `Obj_CopyProps`.

| type | body | action |
|---|---|---|
| 0x01 | — | new object: reset the template, type 0x48 (3 after chunk 0x20), draw class 0, `unk_C0 = 1`, current object = NULL |
| 0x02 | s32 x, y, z (degrees) | rotation of the current object (`unk_4/8/C` = -x, -y, z × 65535 / 360); for `ParticleGen_Create` spawners: call it with the last position and this rotation |
| 0x03 | s32 key, value | property (`Mojo_SetProperty`, table below) |
| 0x04 | s32 class | draw class (`Mojo_SetDrawClass`, table below) |
| 0x10 | — | start of the scenery section: reset, opaque, type 0x48 |
| 0x11, 0x21, 0x22 | char name[10], u16 model ID | model of the template; name characters below |
| 0x12 | s32 x, y, z | scenery position: one copy of the template (`Obj_CreateModel(slot)`), or translate the sector just loaded |
| 0x13 | 16 bytes (name) | `TexBank_Set(Resource_Load(texBankId))` (the level table's bank, not the chunk's data) |
| 0x1F, 0x2F, 0x30, 0x3F, 0x50, 0x5F | — | ignored (section ends / starts) |
| 0x20 | — | start of the object section: reset, opaque, type 3 |
| 0x24 | s32 x, y, z | object position: create one object of the template's kind (below) |
| 0x31 | s32 actor type | `actor_type_load(type)`; remembered for 0x33 |
| 0x33 | s32 x, y, z | `actor_spawn(type, x, y, z)`, `Actor_SetParams` (parameters from the template), shadow list `gShadowObjects` |
| 0x51 | 8 bytes | unless `noPlayerStart`: the current object is the player (`gPlayer`) |
| 0x52 | s32 value | `Obj_CreateModel(0x4D)` with `unk_170 = AreaExit_Update`, `unk_38 = value` |
| 0x53 | s32 x, y, z | unless `noPlayerStart`: player position, `unk_138 = y - 50` |

Section order in the levels: 0x50 0x01 0x51 0x53 0x5F (player), 0x10 ... 0x1F (scenery:
0x13 texture bank, then 0x01/0x11/0x12 groups), 0x20 ... 0x2F (objects: 0x01/0x04/0x21/0x03/0x24/
0x02 groups), 0x30 ... 0x3F (actors: 0x31/0x03/0x33).

Object name characters (chunks 0x11/0x21/0x22):
- `name[0]` or `name[2]` `)`: draw class 7 (cut-out). `name[0]` `-`: `unk_C0 = 0`.
- `name[2]` `_` `{` `}` `[` `]`: `unk_D8` = 0x3D, 0x41, 0x47, 0x8B, 0x4B.
- `name[0]` `%` (flag 1: copies get `update = unk_170 = Obj_NoOp`), `~` (flag 9: the same and
  `unk_8C = -998`), `$` (flag 2: `unk_8C = -999`): load the model into the next level model slot
  (`ModelSlot_LoadWithGeom(0x86 + n, id, 0, 0, sMojoModelMode, tmpl.unk_C0)`).
- `name[0]` `#` `(` `@` `'`, or `name[2]` `'`: a sector / point list, `Sector_Load(gSectorMax, id,
  0/2/1/3/4)` (flag 4: each 0x12 then does `Sector_Translate(gSectorMax++, x, z)`).
- Anything else: load the model into the next level model slot unless a model slot is pending
  (`sMojoChestModelSlot`).

Property keys (chunk 0x03, `Mojo_SetProperty`):
- 3: the draw class again (same values as the 0x04 chunks); 5: the actor type again (same values
  as the 0x31 chunks). Both ignored here, as are the unused keys 0..2 and 8..10.
- 4: object kind (table below). 6: `unk_84`/`unk_94` pair from a 21-entry table. 7: `unk_C8`.
- 11..21: the eleven parameters `unk_2C`..`unk_54`, each only when the value is non-zero. Key 12
  also sets `unk_128`/`unk_12C` (200/300, 300/350, 120/300, 120/500, 150/300) for type 0x20.

Object kinds (key 4), with the MOJO object names that use them:

| kind | names | effect |
|---|---|---|
| 0x41 | -OBJECT | sound emitter, only once `gDialogVars+0x6C` is set (else type 0) |
| 0x42 | BUTTNOUT, RDLEVRUP | marker `SwitchObj_RemovePressed`: `unk_170 = Obj_NoOp`, added to `gSwitchObjects`, model slots 0x66/0x67 get 0x6CE/0x1E0 |
| 0x43 / 0x44 | CAWATR*, FOWATR*, -C)LVINE / -C)DVINE, )TRBOLDR | type 0 (not created) unless / while `gDialogVars+0x6C` |
| 0x45 | — | type 0x3C: `Critter_Create(x, y, z)` (npc TU) |
| 0x46 | SOUND, -OBJECT | sound emitter (`SoundEmitter_Create(p2, p6, p3)`, p0..p3 copied, start delay `unk_8C` from p1, p4, p5, p7) |
| 0x47 | MNGWATR1-6 | type 0x5A, `MnemWater_Update`, drawn by `Obj_DrawModelF` |
| 0x48 | MNDOOR1-4 | type 0x59, `MnemDoor_Update`, own sound emitter (0x1D, bank 2, range 5000) |
| 0x49 | MNSPOUT1-4 | type 0x1D, `MnemSpout_Update` |
| 0x4A | MNTARGT1-6 | type 0x1C, `MnemTarget_Update` |
| 0x4B-0x4E | MIST, -OBJECT | marker `ParticleGen_Create`: a spawner called at chunk 0x02 with the parameters; `unk_5C` = kind |
| 0x4F / 0x52 | )CHEST | type 0x39 with model slot 0x3B / 0x3A (`ModelActor_Create`), `Chest_Update`, `ModelActor_Draw`; `Trigger_Add(obj, 7, 1, p10 + 100, 0, gChestDialogNames[p7])` |
| 0x50 | LBBLADE*, LBSLAB*, LBSPIK* | marker `MovingTrap_Update`: `Obj_UpdateSector`, own sound emitter (range 2000) |
| 0x51 | FIRE, -OBJECT | marker `Fire_Create`: creates the object itself from x, y, z and p0..p4 |
| 0x53 | WARP, CUBE | type 0x4C (`Obj_CreateGeneric` makes a type 0x47 object, `Obj_CopyProps` sets 0x4C), `Warp_Update`; p9 0x5C..0x63 store it in `gOlympusBraxWarp`..`gOlympusBlockWarp` |
| 0x54 | WARP, CUBE | type 0x4B: warp-in point (`gWarpInPoints`, max 20) |
| 0x55 | — | in area 0xB: store the object in `gSeapathObjects[p3]` |
| 0x56 | — | `unk_170 = FallingBlock_Update` |
| 0x57 | CAMERA | type 0x3F: GENOBJ camera (`gGenObjCameras`, max 10) |
| 0x59 | — | `gSpawnAsDialogTarget = 1` |
| 0x5A | GOSPDSTL, GRSTATUE, OLKEY1, OLBLOCK, OLPED1/2 | store the object in a story-script global chosen by area and p1 (tables in `Mojo_LoadLevel`) |
| 0x5B, 0x5C | CRCKWAL1/2, )ROCKWAL | type 0x40, health = p5; p6 = 1/2 load model slot 0x3C/0x3D (0x6EA/0x6EC) with ska 9/10 |
| 0x5D | )FOTENT1/2 | type 0x40, `Spawner_Update`; loads actor type p9 and model slot 0x3F (ID 0x813) with ska 12..15 |
| 0x5E-0x60 | FADUMMY | `Dummy_Init` (npc TU), `unk_6C` = kind |
| 0x61 | CRATE, OLSTATUE, OLBLOCK | `PushBlock_Init` |
| 0x62 | VINECLIM | type 0x22 |
| 0x63 | BARREL, MILKCAN, STONE1-3 | `Throwable_Init`, health 200, p0 = 500 |

(p0..p10 = `unk_2C`..`unk_54`, keys 11..21.)

Draw classes (chunk 0x04 / `Mojo_SetDrawClass`; render modes from research/decomp/renderstate.md):
0 opaque (`Obj_DrawModelProp`), 1 not drawn (`Obj_NoOp`, priority -1), 2 translucent, 3 translucent
pulsing (`Obj_DrawModelPulse`), 7 cut-out, 11 cloud with a 32×32 tile (`Obj_DrawModelTile32`), 4/5/6/12
scrolling cloud-mode texture (`Obj_DrawModelScroll`, t scroll 4 / 1 / every 2nd frame / every 2nd frame
opaque). Classes used by the levels: 1, 2, 5, 6, 7, 11, 12.

## Actor types (actor_type_load / actor_spawn / Actor_SetParams)

| type | creator (actor_spawn) | model slot | resources (us) |
|---|---|---|---|
| 0x00, 0x2F, 0x30 | `Minotaur_Create(.., 10/11/12)`, gBoss | 10-12 | 0x610-0x612, skas 0x94-0xA4 |
| 0x01 | `Cyclops_Create`, gBoss | 13 | 0x228, skas 0xA5-0xB8; slot 0x6C = 0x31C; `gCyclopsShockwaveImage = Resource_Load(0x31D)` |
| 0x02, 0x07, 0x0F, 0x20-0x22, 0x32 | `Warrior_Create(.., 0x5D + rand, slot)` (0x02 fixed 0x5E) | 14-18, 20, 21 | skas 0xB9/0xBF shared; then `Warrior_LoadAnimSet1` (more skas) |
| 0x27 | `Warrior_Create(.., 0x5D, 22)`, gBoss | 22 | 0x199 |
| 0x1C-0x1E, 0x2A | `Warrior_Create(.., 0x5D + rand % 5, slot)` | 29-32 | + skas 0xDD-0xE0 (types 0x1C..0x2A) |
| 0x13, 0x2B, 0x34, 0x2C, 0x2D | `Warrior_Create(.., 0x5D + rand % 5 or % 3, slot)` | 23-27 | skas 0xE7, 0xE1, 0x101-0x103 |
| 0x33 | `Warrior_Create(.., 0x5D, 28)` | 28 | same + `Warrior_LoadAnimSet2` |
| 0x03, 0x11, 0x2E | `Wolf_Create(.., 0x23/0x24/0x25)` (tu_54760) | 35-37 | skas 0x117-0x123 |
| 0x08 | `Thief_Create` | 19 | skas 0x104-0x116 |
| 0x1F | `Witch_Create` | 33 | skas 0x20-0x22 |
| 0x0D | `Satyr_Create` (tu_56610) | 38 | skas 0x124-0x134 |
| 0x04, 0x05, 0x09, 0x0A, 0x0C | Chiron, Salmoneus, Aphrodite, Scribe, Cat | 39-42, 44 | |
| 0x0B, 0x0E, 0x10 | `func_800597B4`, `func_8005A608`, `LittleGirl_Create` (npc) | —, —, 46 | |
| 0x15, 0x17, 0x24, 0x28, 0x29 | Mayor, Hephaestus, Baker, Zeus, Farmer | 47, 48, 49, 53, 54 | |
| 0x31, 0x26, 0x25 | `Tailor_Create`, `Bird_Create`, `Frog_Create` (npc) | 55, 51, 50 | |
| 0x16 | `CollapsingHut_Create(.., 0x38)` | 56 | |
| 0x18 | `Braxis_Create`, gBoss | 9 | |
| 0x19-0x1B | `Mnem_Create(.., 6/7/8)`, gBoss | 6 (0x19 only) | skas 0x2C-0x2E shared |
| 0x23 | `Harpy_Create` | 34 | |

The fifth argument of `Warrior_Create` is the model slot that `actor_type_load` filled; the fourth
is 0x5D plus a random 0..2 or 0..4 (a skin choice, unconfirmed). Types used by the levels' 0x31
chunks (decimal): 0-5, 7-10, 12, 13, 15-17, 19, 21, 23-25, 28-35, 37-39, 41, 42, 44, 46-49. Type
0x27 is in the `Warrior_LoadAnimSet1` group of `actor_type_load` too.

`Actor_SetParams` defaults (p0 / health / p2 / p3 / p5 / p6 / p10; template values > 0 win):
Minotaur 1000/2000/0/300/50/0/300, thief 100/200/0/50/300/0/300, `Warrior_Create` types
200/300/0/100/300/100..150/300 (0x07: 300/500/0/150/300/135/300, 0x0F/0x27:
250/600/0/200/300/150/300), tu_54760 types p10 = 1, Braxis health 1000, type 0x16 all 0,
default 100/100/0/100/1/0/300; p7 (`unk_48`) is copied only for types 0x13, 0x1C-0x1E,
0x2A-0x2D, 0x33, 0x34. Types 0x25/0x26 copy all eleven parameters (`MojoParams`).

## Functions (ROM order)

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Mojo_SetDrawClass` | template draw class: update function, `RenderState_Pack`, priority, scroll, `sMojoModelMode` | `Mojo_LoadLevel` (chunks 0x04, 0x01, names with `)`) | matching | `Mojo_SetDrawClass` (tentative) |
| `Obj_CopyProps` | copy an object's properties into another (42 fields), or reset them when the source is NULL | `Mojo_LoadLevel`, `level/Obj_ReplaceModel` | matching | `Obj_CopyProps` (tentative) |
| `Mojo_SetProperty` | apply a MOJO property (key, value) to the template | `Mojo_LoadLevel` (chunk 0x03) | matching | `Mojo_SetProperty` (tentative; "mojo" string) |
| `Mojo_LoadLevel` | parse a MOJO level and create its objects | `tu_0A450/Area_Enter` | NON_MATCHING: 22 rows, frame 0x258 vs 0x260 only (below) | — (keep) |
| `actor_type_load` | load an actor type's model and animations once per level | `Mojo_LoadLevel`, level | matching (all versions) | `Actor_LoadType` (tentative, optional) |
| `actor_spawn` | create an actor of a type at x, y, z; bosses also in `gBoss` | `Mojo_LoadLevel`, ares | matching | `Actor_Spawn` (tentative, optional) |
| `Actor_SetParams` | set an actor's parameters from the template or the type's defaults | `Mojo_LoadLevel`, ares | matching | `Actor_SetParams` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Mojo_SetDrawClass` | `Mojo_SetDrawClass` | tentative | chunk 0x04 / property 3 value → update function + render state |
| `Obj_CopyProps` | `Obj_CopyProps` | tentative | copies 42 Object fields, or resets them (NULL source) |
| `Mojo_SetProperty` | `Mojo_SetProperty` | tentative | "Undefined type in mojo!"; chunk 0x03 key/value |
| `Actor_SetParams` | `Actor_SetParams` | tentative | per-actor-type defaults vs MOJO parameters |
| `gActorTypeLoaded` | `gActorTypeLoaded` | tentative | set per type by `actor_type_load`, cleared per level |
| `gMojoObjectSlot` | `gMojoObjectSlot` | tentative | `*gMojoObjectSlot = obj` for named objects |
| `gWarpInPoints` | `gWarpInPoints` | tentative | "Too many warpin points.  Max %d." (20) |
| `gWarpInCount` | `gWarpInCount` | tentative | same |
| `gGenObjCameras` | `gGenObjCameras` | tentative | "Too many GENOBJ cameras:%d" (10) |
| `gGenObjCameraCount` | `gGenObjCameraCount` | tentative | same |
| `gShadowObjects` | `gShadowObjects` | tentative | "Too many shadows. Max %d" (50); `gShadowCount` its count |

`actor_type_load` / `actor_spawn` could become `Actor_LoadType` / `Actor_Spawn` for the
project's style; their current names are already tentative.

## Proposed atlas changes

- New type `MojoChunk` and `MojoParams` (`include/types/mojo.h`, added).
- `Object` (existing, not changed): `unk_2C`..`unk_54` are eleven generic parameters set by MOJO
  keys 11..21 and copied as one 0x2C-byte block by `Actor_SetParams` — they could become
  `s32 params[11]` (the sound emitter's and other per-type names would then be comments).
  `unk_B4`/`unk_B8` are health / max health (template key 12 → `unk_30` → health).
  `unk_40` is declared `u32` but compared `> 0` signed in `Actor_SetParams` (cast in the C).
- `ParticleGen_Create` (tu_7A8B0.h): args 1 and 2 are `f32 *pos` and `s32 *rot` (now `s32`, cast).
- `tu_66480.h` declares the story-script object slots (`gGosPedestal0`..`gGosPedestal4`,
  `gAresLairObjects`, `gSeapathObjects` arrays) as `s32`; they hold `Object *` (`gAresLairObjects`, `gSeapathObjects`
  are arrays indexed by a counter / `unk_38`). `Mojo_LoadLevel` casts through `SLOT()`.
- `SwitchObj_RemovePressed` (level.h, `void (void)`) is used only as an `unk_170` marker value here.
- Sizes: `gActorTypeLoaded` 0xD4 (0x35 words; `gActorTypeLoaded+0xD0` is its last element), `gWarpInPoints` 0x50,
  `gGenObjCameras` 0x28, `gShadowObjects` 0xC8.
- New prototypes added: `ares.h` (new: `Warrior_Create`, `Warrior_LoadAnimSet2`, `Warrior_LoadAnimSet1`),
  `tu_56610.h` (new: `Satyr_Create`), `tu_0A450.h` (`AreaExit_Update`, `LevelBounds_Reset`,
  `LevelBounds_AddModel`, `FallingBlock_Update`, `CollapsingHut_Create`, `Warp_Update`, `Chest_Update`,
  `MovingTrap_Update`, `MnemTarget_Update`, `MnemSpout_Update`, `MnemDoor_Update`, `MnemWater_Update`),
  `tu_304C0.h` (`PushBlock_Init`, `Throwable_Init`, `Spawner_Update`, `Obj_UpdateSector`),
  `tu_3E260.h` (`Model_SetRgba16Repeat`, sets `gModelRgba16Repeat`), `tu_7A8B0.h` (`WarpFx_Create`,
  `Fire_Create`).

## Version differences

Only immediates differ (research/version_map: `imm` for `Mojo_LoadLevel` and `actor_type_load`).
Written once with `RES(us, pal)`: p1999/p2000 = us − 2 for IDs ≥ 2006, PAL its own IDs.
Line for docs/version_diffs.md (PAL section):
- `Mojo_LoadLevel` (11 IDs) and `actor_type_load` (all 226 model/ska IDs) use PAL archive IDs:
  +1/+2 up to 0x228, −0x1E/−0x1F/−0x20 from 0x31C on; `RES(us, pal)` in `src/game/world/mojo.c`.

## Toolchain / matching notes

- `Mojo_SetProperty`: the key switch starts at 0 in the ROM (keys 0..3 jump to the end): listing
  `case 0: case 3:` as empty cases restores the table base.
- `actor_type_load`: the 0x19..0x1B inner switch is a 3-case tree (`== 0x1A`, `< 0x1B`, `== 0x19`)
  with empty cases 0x1A and 0x1B; with only 0x19/0x1A gcc emits a linear test and jump
  optimisation deletes the 0x1A branch. The `type - 0x1C < 15` unsigned test is a plain
  `type >= 0x1C && type < 0x2B` here.
- `Actor_SetParams`: `Object.unk_40` is `u32`; `> 0` needs a cast to `s32` (else `beql` instead of
  `blezl`). Every case sets the unused-looking `p34 = 0`, as the ROM keeps it in `$v0`.
- `Mojo_LoadLevel` (1540 -> 22 rows, all versions; code, registers and relocations match, only the
  frame is 8 bytes smaller: the ROM has a ninth 8-byte spill slot at 0x230 that no instruction uses,
  so every saved-register offset differs):
  - loop not rotated: `for (;;) { if (chunk->type == 0xFFFF) return; switch ... }`. A `break` to
    the loop end is a qualified exit test that stmt.c rolls to the bottom (jump.c then duplicates
    it before the loop); a `return` jumps to the function's return label, so nothing is rolled.
  - jump table 1..0x65: the ignored section types as empty cases (`0x1F, 0x2F, 0x30, 0x3F, 0x50,
    0x5F, 0x65: break;`).
  - per-case `gMojoObjectSlot = &X` stores kept apart: the AREA_SEAPATH case before AREA_ARESLAIR,
    so the code falling into `*gMojoObjectSlot = obj` ends with ARESLAIR's `slotIndex` stack store
    (not a slot store: no cross-jump), and the SEAPATH case cross-jumps into chunk 0x12's copy; 0x24
    clears `flags` after the store block, like 0x12, so the two tails merge.
  - the ROM's second chunk pointer (`$s3`): a `cur = chunk;` at the top of chunks 0x11, 0x12, 0x24,
    used for the positions there and the name characters of 0x11 (resId through `chunk`); cse
    replaces it by `chunk` until its path ends, as in the ROM.
  - constant 1 in `$fp` (hoisted by loop.c): 0x20 sets `inObjects = TRUE` at its end, after
    `tmpl.collision = 1` (before, `collision` and the RenderState_Pack argument used the `inObjects`
    register and the hoisted 1 lost `$fp` to `loadedSlot3F`).
  - level slot base 0x86 in `$t1` (`addiu $t1, $zero, 0x86; addu $a0, $t1, $s5`): a local
    `slotBase = MSLOT_LEVEL_MODELS` set before the loop (cse does not carry the constant into the
    loop; the pseudo gets no register and reload rematerialises it); `nextSlot++` as a statement
    after each `ModelSlot_LoadWithGeom` call; locals declared `nextSlot, slot, flags` (init order).
  - split `a[n++] = x` into `a[n] = x; n++;` (switch objects, warp-in points, GENOBJ cameras,
    shadows); `tmpl.floorY = tmpl.worldPos[1]`; debris kind 2 as a nested if; the dummy groups as
    a switch, THROW case first; `startDelay` as `if (repeatDelay != 0) {...} else startDelay = 0;`
    (beql); the random extra as `r % R + 1 + (guRandom() % R + R * 2)`.
  - left: the unused ninth spill slot. Not from the slot base (declared anywhere: no change) nor
    caller-saves (`-fno-caller-saves`: no change).
    The slot is allocated by reload after the 8 used ones (pseudo order 73, 74, 83..88), so it
    belongs to a pseudo numbered after `slotIndex` (or is made later in reload) and nothing
    references it. One way to get exactly that, seen in `Save_WriteSlot`: combine folds a
    one-use pointer (`P = X + R; *(P + off) = v`, with `R` a symbol constant still needed later)
    and, finding no place for `P`'s death note before a label, emits `(use (reg P))`; `P` then
    has refs but no constraint (`ST_REGS or none`), gets no register and a slot that stays unused.
    No such `use` in our Mojo combine dump; the original statement is not found. Also no change
    (frame or code): `-g`, `-fno-expensive-optimizations`, `-fno-rerun-cse-after-loop`,
    `-f[no-]force-mem`; a `u16 type` for `chunk->type`; temporaries for `chunk->u.value`, the
    particle kind, the random roll, the rotations; dead float/double locals;
    `&gSeapathObjects[p3]`. `-fno-schedule-insns` drops a slot (sched1 order changes the
    spills). The permuter cannot see it (base score 0: stack offsets are not scored).

## Identification pass (data)

Names proposed (tentative): `sMojoStoreNextObject` (`sMojoStoreNextObject`), `sMojoChestModelSlot`
(`sMojoChestModelSlot`), `sMojoModelMode` (`sMojoModelMode`), `gSwitchObjects`/`gSwitchObjectCount`
(`gSwitchObjects`/`gSwitchObjectCount`, the objects with update `SwitchObj_RemovePressed`, filtered by level).
Not identified: `D_800B5CF8..D_800B5D00` (only cleared), `gSpawnAsDialogTarget` (set by kind 0x59, cleared by
actor chunks, read by the archer creator in tu_56610). `gDialogVars+0x6C` is `gDialogVars` + 0x6C.

## Object vars views

`MojoVars` (`vars.mojo`) is the template view: `p[11]`, `cullRange`, `particleKind` (0x5C), `extra[4]`
(0x60..0x6C), `notCopied[2]` (0x7C/0x80: written for WARP, MNTARGT, MNSPOUT, but Obj_CopyProps does not
copy them, so those objects start with 0 there), `dropItem`, `extra88`, `floorKind`, `dropAmount`.
Mojo_SetDrawClass uses `PropVars`; per-kind template writes use the kind's view (`throwable`, `dummy`,
`actor` for VINECLIM); Mojo_LoadLevel uses `spawner`, `breakable`, `dummy`, `prop.floorKind`,
`actor.sector`. The chest trigger reads `chest.number` / `chest.range`
(ChestVars, `types/vars_world.h`); the WARP template's 0x84 = 5 is `warp.unk_84` (never read). GENOBJ
cameras (kind 0x57) are `GenObjCameraVars`, VINECLIM objects `ClimbableVars` (`types/vars_actor.h`).
