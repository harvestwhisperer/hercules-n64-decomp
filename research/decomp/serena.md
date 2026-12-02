# src/game/player/serena — Serena, the Golden Hind (player type 5, model slot 5)

## Summary

The playable character of player type 5 and her idle (NPC) form. Proposed TU name:
**`src/game/player/serena`** (tentative). Evidence:

- **Model**: both creators use model slot 5 (`ModelActor_Create(5, ...)`), loaded by
  `Serena_LoadModel` as resource us 0x4B7 (1207, PAL 0x499). Its node names (`tools/rsc.py`
  data, node table at header +0x14) are `!Bip01 Doetail0`, `!Bip01 Doetail01` (a doe's tail),
  `!Bip01 Hair0..3`, `!Bip01 L/R Locks01/02`, `!Bow`, `!Bowstring`; textures `sybow`, `sybow2`,
  `syface`. For comparison the type 1–2 model 0x49B (1179, `tu_6BA50`) has `!Sheath`, `!Weapon`
  and textures `hfacesd`, `hhair` (Hercules), the type 3–4 model 0x5AC (1452, `tu_66C50`) has a
  staff and textures `iobutt`, `iohair` (Iolaus).
- **Dialogs**: the only string of the TU's own `.rodata` is `"DLHIND_SAVE"`, and the TU's `.data`
  table `gSerenaDialogs` (64 `char *`, one per area, like npc's `gChironDialogs`) points at it (area
  5) and at the `DLHIND_*` strings at us 0x800063C0..0x800063FF (`DLHIND_ROOM24`,
  `DLHIND_FORGE`, `DLHIND_OLYMPUS`, `DLHIND_SEAPATH`). "Hind" = the Golden Hind, Serena's
  identity in the series (Mnem's TU also starts `DLHIND_MNEM_DEFEATED`).
- **Player type 5**: `Pause_Update` accepts START only while the player object's `unk_170` is
  `Serena_Update` for type 5 (`Hercules_Update` 1–2, `Iolaus_Update` 3–4).
- **Bow**: B draws the bow (animation 0x67) and, held, aims (0x68, pitch from the stick through
  `ModelActor_AnimSetRange`); release fires `tu_56610/Arrow_CreatePlayer` (creates a projectile object with an
  effect and a sound). In the first-person camera (mode 4) B shoots straight at the aim target
  picked by `Player_FindAimTarget` (head 99999, body 50 damage). The other two characters have no such
  code path.

Structure (ROM order): resource loading (`Serena_LoadModel`, `Serena_LoadPlayer`), idle form
(create / convert / update), player form (create / convert), death update, target pitch, jump,
main update `Serena_Update` (the player object's `unk_170`) with its helpers (sector change,
actions, collision scan, hit taken), the locked-control and scripted-walk updates, walk-path
setup, the first-person aim selection (also called by the camera's first-person mode) and
footsteps. The layout follows the other player TUs (`tu_66C50`, `tu_6BA50`): the same call
sequence (`Trigger_Update`, `iatan2`, `Player_Land`, rumble) appears in `Iolaus_Update` and
`Hercules_Update`.

Player object fields used here: `unk_40` action state (7 busy: stagger/shot/death, 9 → 7 when hit,
10 hold pose), `unk_44` stick speed 0..82, `unk_48` ground state (0 ground, 1 jumping/falling,
-2 water, -3 coloured ground `gSurfaceObject`), `unk_54` locked-on target (`Object *`), `unk_68`
damage accumulated toward a knock-down (300), `unk_70` knocked down, `unk_80` current sector,
`unk_5C`/`unk_8C` scripted path and point, `unk_9C` falling flag, `unk_A8` previous animation,
`unk_B4`/`unk_B8` health/max (1500), `unk_120` reach of the collision scan (50), `unk_178`
animation state.

Animations (slots loaded by `Serena_LoadPlayer`/`Serena_LoadModel`): 0x5F, 0x60 walk, 0x61 run, 0x62
idle, 0x63/0x64 strafe forward/back, 0x65/0x66 strafe sideways, 0x67 draw bow, 0x68 aim, 0x6A
death, 0x6B stagger, 0x6C/0x6D knocked down (front/back), 0x6E/0x6F get up, 0x70/0x71 swim,
0x72 jump.

Data owned: `.rodata` `"DLHIND_SAVE"`, float pools, jump tables, the two walk paths
`sSerenaMnemlairPath` (1 point, area 0x14) / `sSerenaDemo3Path` (11 points, area 0x3D); `.data` `sSerenaStickLock`
(stick lock flag), `gSerenaDialogs` (dialog per area), `gAimBoxes` (aim boxes: per object type
from 0xF, two boxes (head, body) of 8 corners), `sSerenaStepAPlayed`/`sSerenaStepBPlayed` (footstep flags);
`.bss` `gSerenaPath` (the scripted walk path, `WalkPath`).

## Object views (ObjectVars)

`include/types/vars_player.h`: `vars.serena` (`SerenaVars`, the player form) and `vars.serenaNpc`
(`SerenaNpcVars`, type 0x31). Old → new: `unk_34` interactIcon, `unk_3C` magicMode (only
cleared), `unk_40` actionState, `unk_44` stickSpeed, `unk_48` groundState, `unk_50` busy (never
set), `unk_54` lockTarget (also the aimed-at target), `unk_58` unk_58, `unk_5C` path, `unk_68`
knockdownDamage, `unk_70` knockedDown, `unk_80` sector, `unk_8C` pathPoint, `unk_90`
attackerSlots, `unk_9C` fell. NPC form: `unk_50` busy, `unk_54` range, `unk_6C` trigger, `unk_80`
landed. Evidence: the field list in the summary above and the code. Other objects:
readables `vars.readable`, GENOBJ cameras `vars.genObjCamera`, floor surface `vars.surface.color[]`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Serena_LoadModel` | alloc tag 1: model slot 5 (0x4B7), animations 0x5F, 0x62 | `level/Rooms_InitScripts`, `level/Olympus_InitScripts` | matching | `Serena_LoadModel` (tentative) |
| `Serena_LoadPlayer` | alloc tag 9: 18 player animations, HUD images `gIconTable+0x38C..gIconTable+0x3A0` (two TLUTs through `Tlut_ClearAlphaAt`), then the same as `Serena_LoadModel` (inlined by hand) | `tu_0A450/Area_Enter`, `Player_Switch` | matching (PAL IDs with `RES()`) | `Serena_LoadPlayer` (tentative) |
| `Serena_CreateNpc` | create the idle form (type 0x31) at (x, y, z) with the area's `gSerenaDialogs` dialog trigger; slot `gModelSlotObj[5]`, dialog camera `gDialogCamTargets[11]` | `level/Rooms_InitScripts`, `level/Olympus_InitScripts` (when the player is another character) | NON_MATCHING: int→float conversion scheduling (8 insns) | `Serena_CreateNpc` (tentative) |
| `Serena_InitNpc` | the same on an existing object (`gModelSlotObj[obj->unk_10]`) | `tu_0A450/Player_Switch` | NON_MATCHING: same (8 insns) | `Serena_InitNpc` (tentative) |
| `Serena_NpcUpdate` | idle update: distance cull, land once, face the player, animation 0x62 unless a dialog animates | `unk_170` of the two above | matching | `Serena_NpcUpdate` (tentative) |
| `Serena_Create` | create the player form (type 0xD, `unk_170 = Serena_Update`, health 1500), set up the walk path | `tu_0A450/Area_Enter` | NON_MATCHING: `-1` constant and slot stores scheduled differently (14 insns) | `Serena_Create` (tentative) |
| `Serena_Init` | the same on an existing object | `tu_0A450/Player_Switch` | matching | `Serena_Init` (tentative) |
| `Serena_Die` | death: fall, fade sfx/music/model, then free tag 9 and `GameOver_Update` (sets `gGameOver`; the game-over sequence, unconfirmed) | `unk_170` from `Serena_Update` | matching | `Serena_Die` (tentative) |
| `Serena_AimPitch` | pitch (+0x2000) from her eye (275; others 200) to a target's head (player types 1–4: 225, 5: 165, Mnem targets/spouts (types 0x1C/0x1D): 0, else 230) | `Serena_Update` | matches: the type test is a nested `switch` with `default:` first | `Serena_AimPitch` (tentative) |
| `Serena_Jump` | jump: R (`gContPressed & 0x10`) outside areas 0x18–0x2B/0x37–0x3B; vel 2700, gravity 11500 − 475 while jumping, 5750 otherwise. p2000: L (0x20) high jump 7600 | `Serena_Update`, `tu_0A450/Player_Slide` | matching (us, p2000) | `Serena_Jump` (tentative) |
| `Serena_Update` | main player update (see the code comment) | `unk_170`; tested by `Pause_Update`, `tu_0A450/Player_Slide`, `Player_GiveControl` | NON_MATCHING: register allocation / layout (0x1448 vs 0x1430) | `Serena_Update` (tentative) |
| `Serena_UpdateSector` | sector change: camera-path sectors (kind 1: walk path / fixed camera), kind 3 sets `gSectorWeather`, `Camera_SetSectorPreset`; leaving all sectors restores the follow camera. String `"Camera index: %d referes to invalid path.\n"` | `Serena_Update` | matching | `Serena_UpdateSector` (tentative) |
| `Serena_Actions` | actions: bow (aim/shoot), first-person shot with damage per target type, Z lock-on (`Obj_FindNearest` nearest, `LockOn_Next` next, held 1 s releases), movement animation | `Serena_Update` | NON_MATCHING: layout; `Thief_Contact` arity (below) | `Serena_Actions` (tentative) |
| `Serena_ScanContacts` | collision scan over the object pool: enemy contact handlers, hurt sound + `Serena_TakeHit`, interaction target icon (`unk_34`: 0x10 townsperson, 0x12 type 0x39, 0x15 readable 3/0x48 → `gReadableObject`) | `Serena_Update` | NON_MATCHING: registers; `Thief_Contact` arity | `Serena_ScanContacts` (tentative) |
| `Serena_TakeHit` | hit taken: stagger 0x6B and accumulate damage; at 300 knocked down (0x6C front / 0x6D, `Obj_SideOf`) | `Serena_ScanContacts`, `tu_56610/Arrow_Update`, `tu_0A450/Obj_HitPlayerInRange`, `tu_7A8B0/ParticleGen_UpdateShots` | NON_MATCHING: return value register (30 insns) | `Serena_TakeHit` (tentative) |
| `Serena_LockedUpdate` | update with the controls locked: idle animation, stay on the floor | `tu_0A450/Player_TakeControl` (as `unk_170`) | matching | — |
| `Serena_WalkPath` | walk the scripted path (speed 0x616, run anim 0x61); at the end hand control back (one point early in a demo, then `gDemoEnded = 1`) | `unk_170` from `Serena_UpdateSector`, `Serena_InitPath`; `tu_0A450/Area_Enter`, `Player_WarpTo`, `Player_GiveControl`, `Warp_Update` | NON_MATCHING: float regs, call-arg order (11 insns) | `Serena_WalkPath` (tentative) |
| `Serena_InitPath` | walk path per area (0x14: 1 point; 0x3D: 11 points, starts walking) | `Serena_Create`, `Serena_Init` | matching | `Serena_InitPath` (tentative) |
| `Player_FindAimTarget` | first-person aim target: project each object's two aim boxes, keep the nearest box covering the screen centre in `gAimTarget`; returns the object | `camera/Camera_UpdateAim` (types 14..29) | NON_MATCHING: aim pointer copy + store scheduling (layout and frame match) | `Player_FindAimTarget` (tentative) |
| `Serena_Footsteps` | footsteps by surface and animation (5000 range), swim splashes | `Serena_Update`, `Serena_WalkPath` | matching | `Serena_Footsteps` (tentative) |

Totals: 20 functions, 10 matching, 10 NON_MATCHING (readable C for all).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/player/serena` | `src/game/player/serena` | tentative | model 1207 nodes `Doetail`/`Bow`, textures `sy*`; `DLHIND_*` dialog table; player type 5 |
| `Serena_LoadModel` | `Serena_LoadModel` | tentative | loads model slot 5 + 2 shared animations |
| `Serena_LoadPlayer` | `Serena_LoadPlayer` | tentative | player animations + HUD + model |
| `Serena_CreateNpc` | `Serena_CreateNpc` | tentative | type 0x31, dialog trigger |
| `Serena_InitNpc` | `Serena_InitNpc` | tentative | same on an existing object |
| `Serena_NpcUpdate` | `Serena_NpcUpdate` | tentative | its `unk_170` |
| `Serena_Create` | `Serena_Create` | tentative | type 0xD player object |
| `Serena_Init` | `Serena_Init` | tentative | same on an existing object |
| `Serena_Die` | `Serena_Die` | tentative | death update, game over |
| `Serena_AimPitch` | `Serena_AimPitch` | tentative | pitch to the locked target |
| `Serena_Jump` | `Serena_Jump` | tentative | R jump |
| `Serena_Update` | `Serena_Update` | tentative | player `unk_170` for type 5 |
| `Serena_UpdateSector` | `Serena_UpdateSector` | tentative | sector/camera changes |
| `Serena_Actions` | `Serena_Actions` | tentative | bow, lock-on, move animations |
| `Serena_ScanContacts` | `Serena_ScanContacts` | tentative | contact handlers over the pool |
| `Serena_TakeHit` | `Serena_TakeHit` | tentative | stagger / knock-down |
| `Serena_WalkPath` | `Serena_WalkPath` | tentative | scripted walk |
| `Serena_InitPath` | `Serena_InitPath` | tentative | path per area |
| `Player_FindAimTarget` | `Player_FindAimTarget` | tentative | first-person aim (camera calls it) |
| `Serena_Footsteps` | `Serena_Footsteps` | tentative | as `Thief_Footsteps` etc. |
| `gAimTarget` | `gAimTarget` | tentative | written by `Player_FindAimTarget`, read by `Serena_Actions` (+ HUD `Hud_Update`) |
| `gSerenaDialogs` | `gSerenaDialogs` | tentative | per-area `DLHIND_*` names (as `gChironDialogs`) |
| `gAimBoxes` | `gAimBoxes` | tentative | read only by `Player_FindAimTarget` |
| `gSerenaPath` | `gSerenaPath` | tentative | walked by `Serena_WalkPath` |
| `sSerenaMnemlairPath` / `sSerenaDemo3Path` | `sSerenaPath14` / `sSerenaPath3D` | tentative | path points of areas 0x14 / 0x3D |

Side observation (not this TU): `tu_6BA50` (types 1–2, model 0x49B with `!Weapon`/`!Sheath`,
`h*` textures) is Hercules and `tu_66C50` (types 3–4, model 0x5AC with a staff, `io*` textures)
is Iolaus.

## Proposed atlas changes

- **TU `.rodata` boundary**: the `DLHIND_*` strings at us 0x800063C0..0x800063FF are inside
  `tu_6BA50`'s last label `D_800063BC` but are referenced only by this TU's `.data`
  (`gSerenaDialogs[11/18/21/58]`); this TU's `.rodata` should start at 0x800063C0 (p2000's 8-byte
  alignment pad sits right before them, i.e. at the object boundary). New labels: `D_800063C0`
  "DLHIND_ROOM24", `D_800063D0` "DLHIND_FORGE", `D_800063E0` "DLHIND_OLYMPUS", `D_800063F0`
  "DLHIND_SEAPATH" (owner `tu_72FD0`; `D_800063BC` size 4).
- `gAimTarget` (`tu_0A450.h`: `extern s32`) is a 0x18-byte record, now `AimTarget` in
  `include/types/` (`obj`, `dist`, `box`, `unk_0C`, `x0/y0/x1/y1`); this TU reaches it through a
  cast. Proposed: `extern AimTarget gAimTarget;` (main.c's `gAimTarget = 0` becomes
  `gAimTarget.obj = NULL`); `gAimTarget+0x8` is its `box` field.
- `gSerenaPath`: `WalkPath` (0x70; `.bss` size). Area 0x3D's path has 11 points, so
  `Serena_InitPath` writes 0x18 bytes past it, over `gPauseSavedFov`, `sPauseDrawBlack`, `sPauseFadeStep`,
  `D_8015256C`, `gInventoryPage`, `0x80152574` (pause `.bss`): either a real overflow (harmless,
  the path is set up before any pause) or the boundary between this TU's and pause's `.bss` is
  later than 0x80152560 (pause's `.bss` is still a generated piece). Unresolved.
- `gSerenaDialogs` size 0x100 (`char *[64]`); `gAimBoxes` `f32[][2][8][3]` (labels `D_800B6C08`,
  `D_800B6C0C` are inside it); `sSerenaMnemlairPath` `Vec3f[1]`, `sSerenaDemo3Path` `Vec3f[11]` (labels
  `sSerenaDemo3Path+0xC`..`sSerenaDemo3Path+0x78` are inside it and no longer emitted).
- `gDialogCamTargets+0x2C` is `gDialogCamTargets[11]` (dialog camera target of this character) and `gModelSlotObj+0x14` is
  `gModelSlotObj[5]`; both written as array elements here.
- `Object`: split pads `unk_A8` (previous animation), `unk_120` (f32, scan reach), `unk_178`
  (`void *`, animation state `Unk_80074730`: `u16 *unk_0` header with the frame count at [1],
  `f32 unk_1C` current frame). New types in `unknown.h`: `AimTarget`, `Unk_80074730`,
  `LockOnEntry` (lock-on candidate `{Object *obj; s16 dist;}`, `gLockOnList[10]`),
  `LevelInfo` (`gLevelTable` entry `{mojoId, texBankId, char name[12]}`; `gLevelTable+0x8` is
  `gLevelTable[0].name`).
- **`Thief_Contact` arity**: every call site (all 9: `tu_56610/Arrow_Update`,
  `tu_66C50/Iolaus_ScanContacts`, `tu_304C0/Obj_BumpActors`, `Actor_SpellHitUpdate`, `tu_6BA50/Hercules_ScanContacts`,
  `Hercules_Spells` x2, and here `Serena_ScanContacts` (`…, 0, 0, flag`), `Serena_Actions` (`…, 0, 0, 1`))
  stores a ninth argument at `0x20($sp)`, the shape of `Cyclops_Collide`'s 9 parameters. The
  `thief.h` prototype has 8; proposed: add the ninth parameter. Until then the two calls here
  are written with 8 under `NON_MATCHING`.
- `ModelActor_SetAnimAt`'s last parameter is an `f32` (this TU passes `1.0f` with `swc1`; `tu_54760`'s
  `0` is the same bits). Written here as `0x3F800000` to keep the existing `s32` prototype.
- `Player_FindAimTarget` now returns `Object *` (it returns `gAimTarget.obj`); camera ignores it.
- `Tlut_ClearAlphaAt` is called with `rsc_get_data(...)` of a TLUT resource (fits `u16 *tlut`).

Prototypes added to other headers (signatures from the callees' argument use):
`tu_0A450.h` `Player_Land(Object *, f32 floorY)`, `Player_DropLockOn(Object *)`,
`Player_ChooseAttack(Object *, Object *target)`, `Obj_SubtractHealth(Object *, s32 damage)` (health -=, clamp
0), `Player_Slide(Object *)`, `GameOver_Update(Object *)`; `tu_304C0.h` `Obj_SideOf`,
`Obj_FindNearest`, `LockOn_Next`, `Spawner_Contact`, `ScriptObj_Contact`, `Obj_UpdateSector(obj, x, z)`
(finds the sector, sets `unk_80`), `Pickup_Contact`, `Chest_Contact`, `Fire_Contact`,
`Solid_Contact`; `tu_3E260.h` `Model_SetRgba16Repeat(s32)`, `ModelActor_AnimSetRange(obj, value, min, max)`,
`ModelActor_SwitchAnimBlend(obj, anim, speed, s32, f32)`; `tu_7A8B0.h` `WadeRipple_Hide(void)`,
`WadeRipple_Show(obj, u8 *color)`, `Splash_Create(obj, u8 *color, s32)`; new `ares.h`
(`Warrior_Collide`, 10 args) and `tu_56610.h` (`Satyr_Collide`, 9 args; `Arrow_CreatePlayer(owner,
target, s32)` fires the arrow).

## Version differences

- `Serena_Jump` (p2000 +20 insns) is the flag block of `docs/version_diffs.md` ("Code present
  only in p2000"): L (`gContPressed & 0x20`, consumed) sets `gJumpRequest = 2`, and a jump started
  with it gets `vel[1] = 7600` instead of 2700 (a high jump). Proposed wording for that line:
  "`Serena_Jump` (Serena's jump): L sets the flag; a jump started with it has vertical speed
  7600 instead of 2700". Written with `#if defined(VERSION_P2000)`, matching in us and p2000.
- `Serena_LoadModel`, `Serena_LoadPlayer`: PAL resource IDs (`RES(us, pal)`); models/animations −0x1E,
  images +1/+2.

## Toolchain / matching notes

- `x - (flag != 0)` is folded by `fold()` into `flag ? x - 1 : x` (branches); the ROM's `sltu`
  needs the comparison in its own variable first (`skip = demo != 0; ... count - skip`),
  `Serena_WalkPath`.
- A `switch` with case lists (`case 1: case 2: case 3: case 4:`, `case 5:`) reproduces the
  `blez`/`slti`/`bnel` tree of `Serena_AimPitch`; the nested type test is a second `switch`
  with `default:` listed before `case 0x1C: case 0x1D:` (the range gives the two `slti` tests;
  an if/else on the range becomes branch-free `negu`/`andi`).
- `Serena_Footsteps` matched only after copying the surface parameter into a local
  (`s32 sfx = surface;`), which fixes the prologue save order.
- `Player_FindAimTarget`'s 0x18-byte gap below its locals is an unused `f32 unused[6]` declared before
  the vectors; after that only the aim pointer copy (`$v0` → `$s7`) and store scheduling differ.
- Stores to `gDialogCamTargets[11]`/`gModelSlotObj[slot]` as array elements fixed `Serena_Init`.
- `Serena_TakeHit` returns an uninitialised value when the health is already 0 (the ROM returns the
  loaded `unk_B4`).
- `Player_FindAimTarget` never resets its depth sum between boxes (the first box starts from an
  uninitialised `$f20`); kept as in the ROM.

## Identification pass

`gSerenaPath` really is 0x70 bytes: pause's first `.bss` label `gPauseSavedFov` (0x80152560) is
referenced by pause itself, so the cut is right and the 11-point path of area 0x3D writes 0x18
bytes into pause's `.bss` (`gPauseSavedFov`, `sPauseDrawBlack`, `sPauseFadeStep`, `D_8015256C`,
`gInventoryPage[0..1]`; the same distance in every version). `gSerenaPath+0x4..gSerenaPath+0x64` are its
points (atlas notes). `Serena_LockedUpdate` is the locked-controls update set by `tu_0A450`.
