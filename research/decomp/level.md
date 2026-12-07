# src/game/world/level — per-area setup and scripts, front end, demo, story pictures

## Summary

One TU of 51 functions (`.text` us 0x36210–0x3E260) holding everything that is specific to an
area (level) of the `gLevelTable` (64 × `{mojo id, texbank id, char name[12]}`, `.data` of this TU,
names "farm", "forest", "traycus", ... "titlelev", "demo1"..."demo5"; area numbers below are its
indices) plus the front end, the attract demo and the story pictures/credits. Evidence:

- `Level_SetupEnvironment(area, 0)` and `Level_InitScripts(area)` are called by
  `tu_0A450/Area_Enter` around `Mojo_LoadLevel(gLevelTable[area].mojo_id, .texbank_id, 0)`
  (load sequence: environment, layout, scripts). Both are `switch (area)` with a jump table.
- `Level_SetupEnvironment`: per area a sky object (type 0x49, model slot 0x77 from a per-area
  resource, update `Sky_Draw` = lighting/sky effect of tu_13540, `unk_8C` spin mode), fog
  start and colour (`gFogNear`, `gFogR/G/B`), default draw range `gDefaultDrawRange`, far plane
  `gFarPlane` (25000 by default), the 15-word light block `gSceneLights` (ambient rgb, light 1
  direction and rgb, light 2 direction and rgb, applied by `Lights_Set`), `SetClearColor`, the
  default footstep sound `gFootstepSfx` (0x41/0x47/0x4B/0x8B/0x3D) and the player's `unk_90`.
  olympus/braxlair add a cloud layer (slot 0x78, `sky->unk_98`), gos loads slots 0x7B..0x80
  (the shrine models of `GosPedestal_Update`), olympus slots 0x81..0x84 (statue models),
  titlelev (0x2C) calls `FrontEnd_Init`. The rooms 0x18..0x2B/0x37..0x3B only set lights.
- `Level_InitScripts` dispatches per area to the script setup functions that follow it; those
  create dialog triggers (`Trigger_Add`, strings "DLCHER_*" for the farm, "DLFORES_SWITCH1/2",
  "DLHIND_MNEMLAIR_READ"), attach per-frame functions (`unk_170`) to the level objects the MOJO
  loader stored in the `D_80151xxx` slots (`mojo.c` `gMojoObjectSlot`), and read/write dialog
  variables (`gDialogVars` words: dialog variable n is word n, `DIALOG_VARS[n]`).
- Front end: `FrontEnd_Init` (strings none; creates the controller and four sub-objects),
  `FrontEnd_Update` ("Unknown FE state:%d\n"), the main menu `FrontEnd_MenuUpdate`
  ("unknown level (%d) in gamefile[%d]\n", the three save slots of `gSaveFile`, effects/music
  volume bars stored in each slot's `unk_3C`/`unk_40` and applied through `Audio_SendCmd(1/0)`),
  the language menu `FrontEnd_LanguageMenuUpdate` (sets `gLanguage`). Their pictures live in `gMenuResIds[40]`
  (tu_0A450 `.bss`, shared with the save menu of `src/game/ui/save`): every `gMenuResIds+0x4`..`gMenuResIds+0x9C`
  label of the old code is an element of it (the ROM addresses them relative to each other).
- `Demo_Update` ("unknown demo state:%d\n", called by `main.c` while `gDemoPlaying`) cycles
  demo1/demo2/demo3 with player types 2/3/5 and returns to titlelev (0x2C) on a button.
- Story pictures: `Story_Command` ("Bad story command:%d\n", called by `main.c` with dialog
  variable 0x2D) drives `StoryPicture_Init/Update/Draw` (dialogs "DLSTR00_START".."DLSTR07_START"
  through `gStoryDialogs`, pictures `gStoryPictureIds`) and the credits (`Credits_Draw`).
  docs/resources.md already describes the pictures and credit strings.
- `SwitchObj_RemovePressed` (switch objects of `gSwitchObjects`, added by `Mojo_LoadLevel` chunk 0x42) is called
  by `Level_InitScripts`, `dialog.c` and used as a marker value by `mojo.c`.
- Owned data: `.data` `gCreditsStringsId`..`gStoryPictureIds` (credits state, `gLevelTable`, `sGosPedestalGlowColors`/
  `sOlympusGlowColors` glow colours, front-end volume flags `sSfxLevelChanged/2/4`, demo state
  `sDemoState/8/A`, `sCurrentStory`, `gStoryDialogs`, `gStoryPictureIds`); `.bss` `gCreditsNext`
  (next credits string), `gCreditsLines` (lines of the current credits group).

## Functions (ROM order)

| function | what | callers | status | proposed name |
|---|---|---|---|---|
| `Level_SetupEnvironment` | per-area sky, fog, ranges, lights, clear colour, footstep sound (above) | `tu_0A450/Area_Enter` | matching | (keep) |
| `Level_InitScripts` | per-area script setup dispatch (after `SwitchObj_RemovePressed`) | `tu_0A450/Area_Enter` | matching | (keep) |
| `Level_DestroyObjects` | `Obj_DestroyOutsideRange(4, 12)`; gets the area | `tu_0A450/Area_Leave` (area exit) | matching | — |
| `Farm_InitScripts` | farm (0): Chiron's DLCHER_* triggers (START once, dialog variable 0x34), positions for POINT5/6/8 | `Level_InitScripts` | NON_MATCHING: needs `Trigger.unk_14..1C` as f32 | `Farm_InitScripts` (tentative) |
| `AresLair_InitScripts` | areslair (0x2D): stops `gAresLairObjects[4]`, loads actor types 8, 2, 0x20–0x22, 0x32 | `Level_InitScripts` | matching | `AresLair_InitScripts` (tentative) |
| `AstrLair_InitScripts` | astrlair (0x17): lift pair `gAstrFire`/`gAstrDeath`, sound 14 | `Level_InitScripts` | matching | `AstrLair_InitScripts` (tentative) |
| `AstrFire_Update` | the lift pair's `unk_170`: up 200 while `unk_88` counts, then down | via `AstrLair_InitScripts` | NON_MATCHING: decrement of `unk_88` scheduled later | — |
| `GrypLair_InitScripts` | gryplair (0x36): model 0x3E/ska 0xB, four sliding objects with sounds and ±6 velocities, the objects of `GrypRiser_Update`/`GrypPlatform_Update` | `Level_InitScripts` | matching (all versions) | `GrypLair_InitScripts` (tentative) |
| `GrypSlider_Update` | gryplair sliding object pushed (sound, raises the three risers by 600), slides ≤ 1000 | `tu_304C0/ScriptObj_Contact` (with `obj->unk_74`) | matching | — |
| `GrypRiser_Update` | riser: up 3/frame while `unk_54` counts down by 3 | via `GrypLair_InitScripts` | matching | — |
| `GrypPlatform_Update` | riser 2: after 2400 sinks 600, waits 130, rises; stops with the boss (`gBoss->unk_B4`) | via `GrypLair_InitScripts` | matching | — |
| `Rooms_InitScripts` | room3: `Mill_Update` on two objects; room24: NPC by player type | `Level_InitScripts` | matching | — |
| `Traycus_InitScripts` | traycus (2): `Mill_Update` on `gTraycusWheel` | `Level_InitScripts` | matching | `Traycus_InitScripts` (tentative) |
| `Forest_InitScripts` | forest (1): slot 0x66, DLFORES_SWITCH1/2 triggers, the two gates (dialog variables 0x21/0x22) | `Level_InitScripts` | matching (all versions) | `Forest_InitScripts` (tentative) |
| `Cave_InitScripts` | cave (0x2E): NPC for player types 1/3 | `Level_InitScripts` | matching | `Cave_InitScripts` (tentative) |
| `Thrace_InitScripts` | thrace (7): NPC for player types 1/3 | `Level_InitScripts` | matching | `Thrace_InitScripts` (tentative) |
| `Chasm_InitScripts` | chasm (5): active trigger calling `Chasm_TriggerUpdate` | `Level_InitScripts` | matching | `Chasm_InitScripts` (tentative) |
| `MnemLair_InitScripts` | mnemlair (0x14): trigger `MnemLair_TriggerUpdate`, DLHIND_MNEMLAIR_READ at (2841, 34), dialog variables 0x25/0x26 | `Level_InitScripts` | NON_MATCHING: needs `Trigger.unk_14..1C` as f32 | `MnemLair_InitScripts` (tentative) |
| `MnemLair_TriggerUpdate` | mnemlair trigger callback: variable 0x25 0→1, 2→3 + camera mode 0x13 | trigger of `MnemLair_InitScripts` | matching | — |
| `Seapath_InitScripts` | empty (seapath, 0xB) | `Level_InitScripts` | matching | — |
| `Porticus_InitScripts` | empty (porticus, 0xC) | `Level_InitScripts` | matching | — |
| `Forge_InitScripts` | empty (forge, 0x15) | `Level_InitScripts` | matching | — |
| `Gos_InitScripts` | gos (0x32): `GosPedestal_Update` on six shrines, `gGosWarp` waits for `gGosPedestal5` | `Level_InitScripts` | matching | `Gos_InitScripts` (tentative) |
| `GosWarp_Update` | when its target reaches state 1: sfx 0x5E at volume 225 and four effects 0x73–0x76 (`WarpFx_CreateLayer`), then `Warp_Update` | via `Gos_InitScripts` | matching | — |
| `GosPedestal_Update` | gos shrine state machine (dialog variable 0x35 bit `unk_30`), spawns `LightningBolt_Create`/`ParticleGen_Create` | via `Gos_InitScripts` | matching | — |
| `Olympus_InitScripts` | olympus (0x12): NPC, push blocks, pedestals, statues, watchers | `Level_InitScripts` | matching | `Olympus_InitScripts` (tentative) |
| `OlympusPedestal_Update` | olympus pedestal (variable 0x36 bit `unk_30 - 5`) | via `Olympus_InitScripts` | matching | — |
| `OlympusKey_Update` | olympus statue (variable 0x36 bit `4 + unk_30 - 9`, variable 0x37) | via `Olympus_InitScripts` | matching | — |
| `OlympusKeyWarp_Update` | olympus lift rises when variable 0x36 is 0xFF | via `Olympus_InitScripts` | matching | — |
| `OlympusBraxWarp_Update` | effects when variable 0x37 is 0x5C | via `Olympus_InitScripts` | matching | — |
| `OlympusPedWarp_Update` | pedestal watcher (effects, moves the pedestal model to the statue) | via `Olympus_InitScripts` | matching | — |
| `OlympusBlock_Update` | olympus push block (`PushBlock_Update`, position class in `unk_94`) | via `Olympus_InitScripts` | matching | — |
| `OlympusBlockWarp_Update` | effects while the push blocks are at 2/0/2 | via `Olympus_InitScripts` | NON_MATCHING: branch-free `&` of the three tests | — |
| `Chasm_TriggerUpdate` | chasm sequence (`sChasmStep` step, restarted by `gChasmRestart`) | trigger of `Chasm_InitScripts` | matching | — |
| `Mill_Update` | spins `unk_C` while dialog variable 0x1B | via `Rooms_InitScripts`, `Traycus_InitScripts` | matching | — |
| `ForestGate_Update` | forest gate (`DIALOG_VARS[unk_3C]` opens, sets `DIALOG_VARS[unk_40]`) | via `Forest_InitScripts` | matching | — |
| `FrontEnd_Update` | front-end controller states 0/2/3/4/999 | `FrontEnd_Init` (`unk_170`) | matching (us, pal) | (keep) |
| `FrontEnd_Draw` | front-end drawing (panorama, press start, main menu, language menu) | `FrontEnd_Init` (`update`) | matching (us, pal) | `FrontEnd_Draw` (tentative) |
| `FrontEnd_LogoUpdate` | logo model flight, reflection vectors `gReflectEye`/`gReflectAt`/`gReflectUp` | `FrontEnd_Init` | matching | `FrontEnd_LogoUpdate` (tentative) |
| `FrontEnd_PressStartUpdate` | "press start" picture; starts the demo after 1571 frames (`gDemoPlaying`) | `FrontEnd_Init` | matching | `FrontEnd_PressStartUpdate` (tentative) |
| `FrontEnd_MenuUpdate` | main menu: save slots, volumes, erase/start | `FrontEnd_Init` | matching (all versions) | `FrontEnd_MenuUpdate` (tentative) |
| `FrontEnd_LanguageMenuUpdate` | language menu (6 languages) | `FrontEnd_Init` | matching (all versions) | `FrontEnd_LanguageMenuUpdate` (tentative) |
| `FrontEnd_Init` | creates the front end | `Level_SetupEnvironment` (titlelev 0x2C) | NON_MATCHING: reloads of `gFrontEndSkipIntro`, store order | (keep) |
| `Demo_Update` | attract demo | `main.c` | matching | (keep) |
| `StoryPicture_Init` | story sequence start (titlelev 0x31, actor, pictures 875/874/528) | `Story_Command(2)` | matching | (keep) |
| `StoryPicture_Update` | story actor states 0/200/100/1/2/10/11/12 | `StoryPicture_Init` | matching | (keep) |
| `StoryPicture_Draw` | picture + cross-fade + credits | `StoryPicture_Update` | matching | (keep) |
| `Credits_Draw` | credits lines with shadow | `StoryPicture_Draw` | NON_MATCHING: register of the 168 constant | (keep) |
| `Story_Command` | story commands 1–7 | `main.c` | matching | (keep) |
| `SwitchObj_RemovePressed` | removes switch objects whose bit is set in the area's dialog variable (0x38 labrinth, 0x3E rdthrace, 0x51 gigamaze), leaving their pressed model | `Level_InitScripts`, `dialog.c`, `mojo.c` (marker) | matching | — |
| `Obj_ReplaceModel` | replaces an object by a copy drawing model slot `slot` | `Forest_InitScripts`, `ForestGate_Update`, `SwitchObj_RemovePressed` | matching | `Obj_ReplaceModel` (tentative, weak) |

Counts: 51 functions, 42 matching (all four versions build), 9 `NON_MATCHING`.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Farm_InitScripts` | `Farm_InitScripts` | tentative | area 0 "farm" in `Level_InitScripts`, DLCHER_* triggers |
| `AresLair_InitScripts` | `AresLair_InitScripts` | tentative | area 0x2D "areslair" |
| `AstrLair_InitScripts` | `AstrLair_InitScripts` | tentative | area 0x17 "astrlair" |
| `GrypLair_InitScripts` | `GrypLair_InitScripts` | tentative | area 0x36 "gryplair" |
| `Traycus_InitScripts` | `Traycus_InitScripts` | tentative | area 2 "traycus" |
| `Forest_InitScripts` | `Forest_InitScripts` | tentative | area 1 "forest", "DLFORES_SWITCH*" |
| `Cave_InitScripts` | `Cave_InitScripts` | tentative | area 0x2E "cave" |
| `Thrace_InitScripts` | `Thrace_InitScripts` | tentative | area 7 "thrace" |
| `Chasm_InitScripts` | `Chasm_InitScripts` | tentative | area 5 "chasm" |
| `MnemLair_InitScripts` | `MnemLair_InitScripts` | tentative | area 0x14 "mnemlair", "DLHIND_MNEMLAIR_READ" |
| `Gos_InitScripts` | `Gos_InitScripts` | tentative | area 0x32 "gos" |
| `Olympus_InitScripts` | `Olympus_InitScripts` | tentative | area 0x12 "olympus" |
| `FrontEnd_Draw` | `FrontEnd_Draw` | tentative | `update` of the FrontEnd_Init controller, draws all front-end screens |
| `FrontEnd_LogoUpdate` | `FrontEnd_LogoUpdate` | tentative | logo model object of FrontEnd_Init |
| `FrontEnd_PressStartUpdate` | `FrontEnd_PressStartUpdate` | tentative | press-start picture, starts the demo |
| `FrontEnd_MenuUpdate` | `FrontEnd_MenuUpdate` | tentative | save-slot/volume menu, "unknown level (%d) in gamefile[%d]" |
| `FrontEnd_LanguageMenuUpdate` | `FrontEnd_LanguageMenuUpdate` | tentative | sets `gLanguage` from 6 entries |
| `gSkyObject` | `gSkyObject` | tentative | sky object of every area, passed to `SceneLights_Save` |
| `sDemoState` | `sDemoState` | tentative | step of `Demo_Update` ("unknown demo state") |
| `sDemoTimer` | `sDemoTimer` | tentative | frames before the demo fade |
| `sDemoIndex` | `sDemoIndex` | tentative | demo 0..2 (new row) |
| `gStoryDialogs` | `gStoryDialogs` | tentative | `char *[8]` → "DLSTR00_START".. used by `StoryPicture_Update` |
| `gStoryPictureObj` | `gStoryPictureObj` | tentative | `StoryPicture_Init`, `Story_Command(3)` |
| `gCreditsStringsId` / `gCreditsStrings` / `gCreditsLineCount` | `gCreditsStringsId` / `gCreditsStrings` / `gCreditsLineCount` | tentative | `Story_Command(5/6/7)`, `StoryPicture_Draw` |
| `gCreditsNext` / `gCreditsLines` | `gCreditsNext` / `gCreditsLines` | tentative | `Story_Command(6)`, `Credits_Draw` |

## Proposed atlas changes

- `Trigger` (`include/types/dialog.h`): `unk_14`, `unk_18`, `unk_1C` are `f32` (trigger position x, y, z;
  kind 4 tests x/z, kind 5 x/y/z). Farm and mnemlair store floats there (`swc1`), and
  `Obj_DistanceXZ(Object *, f32, f32)` / `Obj_DistanceTo(Object *, f32, f32, f32)` (tu_304C0)
  receive them in `$a1..$a3` (O32: floats after an int argument go in integer registers). With
  the f32 fields `Farm_InitScripts` and `MnemLair_InitScripts` match as written with `TRIGGER_X/Z`
  replaced by the fields (checked); tu_66480's `Trigger_Update` and tu_304C0 then need the f32
  prototypes.
- `Object.unk_190` (`types/object.h`): `Object *` (attached sound emitter / child, also in
  `mnem.c`, `npc.c`); this TU uses `SOUND(obj)`.
- `tu_66480.h`: the level-object slots are `Object *`, not `s32`: `gGrypStatue0`, `gGrypStatue1`,
  `gGrypStatue2`, `gGrypStatue3`, `gGosPedestal0`, `gMill1`, `gMill2`, `gForestKeyhole`,
  `gForestLever`, `gGosPedestal1`, `gGosPedestal3`, `gForestDoor1LOpen`, `gForestDoor2LOpen`, `gGosPedestal2`,
  `gChasmEndObject`, `gForestDoor1ROpen`, `gForestDoor2ROpen`, `gGrypPlatform`, `gGrypLava1`..`gGrypHurt4`,
  `gChasmTiltObject`, `gAstrFire`, `gGrypLava`, `gForestDoor1L`, `gForestDoor2L`, `gGosPedestal5`,
  `gTraycusWheel`, `gAstrDeath`, `gGrypDeath`, `gOlympusBlockWarp`, `gForestDoor1R`, `gForestDoor2R`,
  `gGosPedestal4`; `gAresLairObjects` is `Object *[4]`. This TU casts with `OBJ()`/`SLOTS()` meanwhile;
  `mojo.c` already declares several of the others as `Object *` locally.
- `gSceneLights`: `s32[15]`, size 0x3C (`Lights_Set` block); declared locally in tu_13540.c and
  here — worth a header (tu_27150.h or the owner's).
- `gMenuResIds[40]` (size 0xA0): declared locally in save.c and here; `gMenuResIds+0x4`..`gMenuResIds+0x9C`
  rows are its elements (slots listed as `RSLOT_*` in level.c) and could be dropped or noted.
- `sDemoTimer`: size 2 (`s16`); new row `sDemoIndex` (`s16`, demo index) added (all versions,
  +2 from `sDemoTimer`).
- `sGosPedestalGlowColors`, `sOlympusGlowColors`: `u8[6][4]` colours (RGBA) of the gos shrines and olympus
  statues; `gStoryDialogs`: `char *[8]`; `sSfxLevelChanged/D2/D4/D6`: `s16`.
- `DialogVars` (gDialogVars): pads split for the words used here (`unk_7C`, `unk_84`,
  `unk_88`, `unk_98`, `unk_B0` story picture, `unk_D4`, `unk_DC`) — layout unchanged.
  Dialog variable numbers used: 0x1A (`unk_68`, player type), 0x1B (`unk_6C`), 0x1F (`unk_7C`),
  0x21/0x22 forest gates, 0x25/0x26 mnemlair, 0x27 (`unk_9C`, mempak command), 0x2B (`unk_AC`,
  story sequence / target area), 0x2C (`unk_B0`, story picture), 0x2D (`unk_B4`, story
  command), 0x34 (`unk_D0`), 0x35 gos shrines, 0x36/0x37 olympus, 0x38/0x3E/0x51 switch masks.
- Headers touched: `level.h` (all prototypes), `tu_0A450.h` (`EnemyHealthBar_Create`, `TargetMarker_Create`,
  `CandidateMarker_Create`), `tu_6BA50.h` (`Hercules_LoadModel`, `Hercules_CreateNpc`), `tu_66C50.h`
  (`Iolaus_LoadModel`, `Iolaus_CreateNpc`), `tu_7A8B0.h` (`LightningBolt_Create`, `Spell_AddObjects`,
  `WarpFx_CreateLayer`), `include/types/` (gDialogVars pads).

## Version differences (line for docs/version_diffs.md)

- `level`: resource IDs written with `RES(us, pal)` (`Level_SetupEnvironment` sky/cloud/gos
  models, `GrypLair_InitScripts`, `Forest_InitScripts`, front end, `StoryPicture_Init`, `Story_Command`);
  p1999/p2000 differ only in IDs ≥ 2006 (−2). PAL `FrontEnd_Update` state 3 starts the language
  menu (`unk_3C`, flag 4) instead of the main menu; PAL `FrontEnd_Draw` draws language entry 4
  128 wide at (103, 149); PAL `FrontEnd_MenuUpdate` state 100 does not fade the music in and also
  frees the language menu's resources (`gMenuResIds[24..37]`); PAL `FrontEnd_LanguageMenuUpdate` language IDs
  +2.

## Toolchain / matching notes

- Unused `u8 color[4] = {255, 255, 255, 255};` locals (lwl/lwr copy at the top of
  `FrontEnd_MenuUpdate`, `FrontEnd_LanguageMenuUpdate`) come from initializers that cc1n64 pools once per file:
  `D_800025FC` is shared by both functions, so one of them in C with the other `INCLUDE_ASM`
  duplicates the constant (the full build fails by 0x10 bytes). Both are C, so the compiler emits
  the constant once, before `FrontEnd_MenuUpdate`'s string (no `INCLUDE_RODATA` stub).
- `FrontEnd_MenuUpdate`: `case 999: break;` gives the ROM's compare tree; each volume branch
  stores both globals itself (`gMusicVolume = 32767; gMusicVolumeMax = 32767;` / `= level * 1424`)
  and jump2 merges the stores, so the following `Audio_SendCmd(.., gMusicVolume)` starts a new
  block and reloads the global; the stick/L test as one `||`; `state = 999;` after case 7's
  if/else and `state = 1;` after case 8's `Pak_Identify` test (one assignment, not one per arm:
  otherwise cse reuses state's register for the constant 1 and sched1 hoists the `storyArg` store
  above the 999).
- State machines: an explicit `case 999: break;` (or the other "done" value) is needed for the
  compare tree's pivot (`FrontEnd_LogoUpdate`, `FrontEnd_PressStartUpdate`, `FrontEnd_LanguageMenuUpdate`).
- `controller->unk_2C = 3; state = 3;` (store first) keeps two separate constants as in the ROM.
- `gPlayerType = gDialogVars.unk_68 = n;` gives the ROM's store order.
- `gMenuResIds` must be indexed as the array (the ROM computes `&gMenuResIds[11]` from
  `&gMenuResIds[18]`); declaring the elements as separate symbols changes the stack frame of
  `FrontEnd_Draw` by 0x10.
- `sDemoTimer`/`sDemoIndex` must be two scalars (as an `s16[2]` the address is kept in a register).
- Calls with a per-branch argument (`actor_spawn(10, 300 or 160, ...)`) are two calls.
- `AstrFire_Update`: `if (x) { x--; ...}` is scheduled with the store after the first compare; the
  ROM stores right after the branch (delay slot `addiu`); `x-- != 0` gives the ROM's slot but
  also stores when 0. Not solved.
- `Level_SetupEnvironment` matches: the first block's `gSceneLights` addresses stay
  base-relative where the `default:` case reuses them (it stores `[0]` before `[2]`/`[8]`), and
  four cases needed their statement order (docs/nonmatching.md, "Array stores through cse's
  path into another block").

## Identification pass (data)

- `gFootstepSfx` default footstep sound, `gFarPlane` far plane, `gDefaultDrawRange` default draw range
  (copied into each MOJO object's `unk_58`), `gReflectAt`/`gReflectUp`/`gReflectEye` reflection
  look-at/up/eye (`guLookAtReflect`); `gLevelTable` (`LevelInfo[64]`, proposed `LevelInfo`) is
  declared in `level.h`.
- `Seapath_InitScripts`/`50`/`58`: the empty script setups of seapath, porticus and forge.

## Object views (ObjectVars, `include/types/vars_world.h`)

- `sky` (SkyVars: Level_SetupEnvironment sky and clouds, drawn by Sky_Draw), `astrLift`
  (AstrFire_Update), `grypSlider` (GrypSlider_Update) and `grypRiser` (GrypRiser_Update, GrypPlatform_Update;
  `riseLeft` is shared because GrypSlider_Update adds 600 to all three), `mill`, `forestGate`, `chasm`,
  `shrine` (GosPedestal_Update, OlympusPedestal_Update, OlympusKey_Update: same offsets), `olympusLift`, `warp` (the
  five scripted warps share WarpVars with Warp_Update: their words do not overlap), the front end
  (`frontEnd` controller, `frontEndLogo`, `pressStart`, `frontEndMenu` for both menus),
  `storyPicture`, `switchObj` (SwitchObj_RemovePressed).
- Sound emitters use `soundEmitter.enabled` (0x90); the front-end controller's 0x68 is
  `frontEnd.unk_68` (set to 6, never read).
- The forest switches pass MOJO p10 (`actor.range`) as their trigger range.

## Naming pass (remaining placeholders)

Naming pass for the remaining placeholders (all `tentative`: behaviour plus the MOJO object names
of the level-object slots they run on, from the atlas notes of `tu_66480`/trigger slots). Object
callbacks are named after the slot's object (`Gos`, `Olympus`, `Gryp`, `Astr` + MOJO name), the
gryplair ones after their `ObjectVars` view.

- `Level_DestroyObjects`: `Obj_DestroyOutsideRange(4, 12)`, keeping the persistent
  object types 4..12 (camera 7, dialog 10, 0xB, ...); `area` is unused. Called only by
  `Area_Leave(gCurrentArea)`, the leave-side counterpart of `Level_SetupEnvironment` /
  `Level_InitScripts`.
- `AstrFire_Update`: `update` of astrlair `-ALFIRE` (`gAstrFire`, set by
  `AstrLair_InitScripts`). While `astrLift.riseTimer` counts down (set to 600 by
  `ScriptObj_Contact` when a gong `)ALGONG0..2` is hit) it and `$ALDETH` (`gAstrDeath`) rise 1/frame
  to 200 above `baseY`, then both sink back; the fire's sound plays while it moves.
- `GrypSlider_Update`: gryplair lava blocks `-GRLAVA1..4`. Not installed by
  `GrypLair_InitScripts`: `ScriptObj_Contact` calls it on the statue's `breakable.slider` when a
  `GRSTATUE` breaks; the first call installs itself as `update`, starts the sound and adds 600 to
  `riseLeft` of `gGrypLava`, `gGrypDeath`, `gGrypPlatform`. Slides by `vel` (±6 x/z, moving its
  `$GRHURT` object along) until 1000 from `startX`.
- `GrypRiser_Update`: `update` of `-GRLAVA` (`gGrypLava`, with sound) and `$GRDETH`
  (`gGrypDeath`, no sound): rises 3/frame while `riseLeft` counts down, i.e. the lava and the death
  floor rise 600 per broken statue.
- `GrypPlatform_Update`: `update` of `GRPLAT` (`gGrypPlatform`). Once `riseLeft`
  reaches 2400 (all four statues): sinks 600 at 5/frame, waits 130, rises 600, then `Obj_NoOp`;
  also stops when `gBoss` is NULL or dead. State 0 sets the sound off and then unconditionally on
  (missing `else`), so the sound keeps playing through the 130-frame wait.
- `Rooms_InitScripts`: `Level_InitScripts` cases room3 (0x1A) and room24 (0x3A):
  room3 starts `Mill_Update` on `MILL1`/`MILL2` (spin modes 2/1); room24 places Serena (player
  type 1) or Hercules (type 5) at (30, -595, -1345).
- `MnemLair_TriggerUpdate`: callback of the kind-1, repeating, pre-activated
  trigger `gTrigMnemLair` of `MnemLair_InitScripts`, so it runs every `Trigger_Update`:
  `mnemStep` (dialog variable 0x25) 0 → 1, 2 → 3 with `Camera_SetMode(gCamera, 0x13, 0)`.
- `GosWarp_Update`: `update` of gos `WARP` p9 0x62 (`gGosWarp`). Once `watched`
  (`gGosPedestal5`) has `shrine.done == 1`: sfx 0x5E at volume 225 and effects 0x73..0x76
  (`WarpFx_CreateLayer`) once, then `Warp_Update`.
- `GosPedestal_Update`: `update` of the six gos `GOSPDSTL` (`gGosPedestal0..5`):
  shrine model (slot 0x7B + index) and glow by bit `index` of `gosPedestals` (dialog variable
  0x35); on the bit it raises the model, strikes up to four enemies (`LightningBolt_Create`) and a
  `ParticleGen_Create`; index 5 sets `done` for `GosWarp_Update`.
- `OlympusPedestal_Update`: `update` of olympus `OLPED1`/`OLPED2`
  (`gOlympusPedestal0..3`): model above it with a glow until gem bit `index - 5` of `olympusGems`
  (dialog variable 0x36) is set, then sinks 200 with rumble sounds and sets `done`.
- `OlympusKey_Update`: `update` of olympus `OLKEY1` (`gOlympusKey0..3`), the same
  machine as `GosPedestal_Update` with gem bit `4 + index - 9` of 0x36, raised 200 while
  `olympusSwitch` (0x37) is 1; models slots 0x81..0x84 shared with the pedestals.
- `OlympusKeyWarp_Update`: `update` of olympus `WARP` p9 0x5D
  (`gOlympusKeyWarp`, at `OLWARP1`). When `olympusGems == 0xFF` raises `watched` (`OLWARP1`,
  `gOlympusWarp1`) at 80 to 700 above `olympusLift.baseY` with rumbling, then sound and the four
  effects once. Unlike the other scripted warps it never calls `Warp_Update`.
- `OlympusBraxWarp_Update`: `update` of olympus `WARP` p9 0x5C (leads to braxlair,
  0x33; `gOlympusBraxWarp`): effects once and `Warp_Update` while `olympusSwitch` (0x37) is 0x5C.
- `OlympusPedWarp_Update`: `update` of olympus `WARP`s p9 0x5E..0x61
  (`gOlympusPedWarp0..3`, at the pedestals): once `watched` (its pedestal) is `done`, effects once,
  hands the pedestal's model to `statue` (`gOlympusKeyN`), then `Warp_Update`.
- `OlympusBlock_Update`: `update` of olympus `OLBLOCK` (`gOlympusBlock1..3`):
  `PushBlock_Update`, then `pushBlock.olympus.zone` 2 (z ≥ 3950) / 0 (z ≤ 3410) / 1, sfx 0x3B on
  reaching an end.
- `OlympusBlockWarp_Update`: `update` of olympus `WARP` p9 0x63
  (`gOlympusBlockWarp`): while the blocks' zones are 2/0/2 effects once and `Warp_Update`; else
  removes the effects with sfx 0x86.
- `Chasm_TriggerUpdate`: callback of the repeating, pre-activated trigger
  `gTrigChasm` of `Chasm_InitScripts` on `gChasmTiltObject` (area 5 "chasm", no level in us): swaps it in
  for its `link`, waits for `D_800BDA98[0]` and `[1]`, tilts it (`rotX`, accelerating by 40) to
  0x3FFF while no dialog is open, swaps back and stores `doneFrame`. Step in `sChasmStep`,
  restarted by `gChasmRestart` (set by `Area_Leave`).
- `Mill_Update`: `update` of room3 `MILL1`/`MILL2` and traycus `TRWHEEL`: spins
  `rotZ` by -0x100/-0x280/+0x280 (`mill.spinMode` 0..2) while `cyclopsState` (dialog variable 0x1B)
  is set.
- `SwitchObj_RemovePressed`: for labrinth/rdthrace/gigamaze (dialog variables
  0x38/0x3E/0x51) removes each `gSwitchObjects` entry whose `varMask` bit is set, leaving the
  pressed model (slot 0x66/0x67) via `Obj_ReplaceModel`. Called by `Level_InitScripts` (first) and
  by `DisplayDialog` when a dialog closes; `mojo.c` stores its address as the `update` of MOJO kind
  0x42 (BUTTNOUT, RDLEVRUP) only to mark switch objects.
- `Obj_ReplaceModel`: `Obj_CreateModel(slot)`, `Obj_CopyProps` and the rotation
  from `obj`, then hides `obj` (`draw = Obj_NoOp`; it is not destroyed here). Used by
  `Forest_InitScripts`, `ForestGate_Update`, `SwitchObj_RemovePressed`.
