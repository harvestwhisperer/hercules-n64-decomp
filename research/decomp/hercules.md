# src/game/player/hercules — Hercules (player types 1–2, model slots 1–2)

## Summary

The playable character Hercules (player types 1 and 2) and his idle (NPC) form. Proposed TU
name: **`src/game/player/hercules`** (tentative). Evidence:

- **Name table**: `%CURRNAME` (`dialog.c`, `gPlayerNames[gLanguage * 5 + player type]`) gives
  "Hercules" for types 1 and 2 (French "Hercule"), "Iolaus" for 3–4, "Serena" for 5.
- **Player type → this TU**: `Pause_Update` accepts START for types 1–2 only while the player's
  `unk_170` is `Hercules_Update`; `tu_0A450/Player_Land` (landing) calls `Hercules_Actions(obj, 0)`
  for types 1–2 (types 3–4 call `tu_66C50`, 5 `Serena_Actions`); `level/Rooms_InitScripts`,
  `Olympus_InitScripts`, `Cave_InitScripts`, `Thrace_InitScripts` call `Hercules_LoadModel(1)` and
  `Hercules_CreateNpc(1, x, y, z)` for the idle form.
- **Models**: `Hercules_LoadModel`/`Hercules_LoadPlayer` load model slot 1 = resource us 0x49A (1178, PAL
  0x47C) for player type 1 and slot 2 = 0x49B (1179, PAL 0x47D) for type 2. Both have nodes
  `!GrabRoot`, `!Sheath`, `!Weapon`, `Bip01 Ponytail*`, textures `hfacesd`, `hhair`, `harm*`,
  `hhnd*`, `hpants`; 1178 has a bare chest (`hchestrt`, `hchestlf`, `hbacklft`, `hbackrt`), 1179
  a coat (`coldbckrig`, `coldside`, `coldbcklef`, `coldchstlef`): type 2 is Hercules in cold-weather
  clothes. (Serena's model 0x4B7 has `!Bow`, Iolaus' 0x5AC a staff and `io*` textures.)
- **Dialogs**: the TU's `.data` table `gHerculesDialogs` (64 `char *`, one per area, like
  `gSerenaDialogs`) points at `DLHERC_FOREST` (area 1), `DLHERC_RUINS` (3), `DLHERC_CHASM` (5),
  `DLHERC_RDTHRACE` (6), `DLHERC_THRACE` (7), `DLHERC_SEAPATH` (11, 58), `DLHERC_PORTICUS` (12),
  `DLHERC_OLYMPUS` (18), `DLHERC_CAVE` (46) — the dialog trigger of the idle form.
- **Structure** parallels `src/game/player/serena` function for function (load model, load player,
  create/init idle form, idle update, create/init player form, death, ..., jump, main update,
  sector change, actions, contact scan, hit taken, locked update, scripted walk, walk paths,
  footsteps), with Hercules-only parts: punch combos and kicks, grabbing enemies, lifting,
  carrying and throwing objects, climbing (object type 0x22), pushing blocks (0x23), dodges, and
  the magic items on the C buttons (`Hercules_Spells`, one of them the falling-rocks effect
  `EarthSpell_Create`).

Player object fields used here (behaviour only; Serena's in `serena.md`): `unk_2C` 0/1/2 picks
the B+R attack, 2 also enables grabbing, climbing and pushing (a strength level?); `unk_38` object
held in hand (thrown by `Actor_HeldHit`, dropped by `Actor_Release`); `unk_3C` toggled by C-up:
the C buttons cast spells (`Hercules_Spells`); `unk_40` action state (1–4 combo, 7 busy, 9, 10 hold
pose, 11 lifting); `unk_48` 0 ground, 1 air, -1 climbing (no gravity), -2 water, -3/-4 coloured
ground; `unk_4C.w` grabbed or lifted object (`Object *`); `unk_50` lift/carry state (10 overhead);
`unk_5C`/`unk_60` climb height/top while climbing, path point/path in the scripted walk;
`unk_68` damage accumulated toward a knock-down (200); `unk_7C` set by C-down (dodges
0x177–0x17B; hits taken then do 10 chip damage); `unk_84` knocked down; `unk_88` raw stick
magnitude; `unk_8C` frames left of a running spell (no hit reactions); `unk_B4`/`unk_B8`
health/max (2000). Object types met: 0x20 liftable (`unk_30` size class), 0x22 climbable, 0x23
pushable block, 0x45 falling piece.

Animations (slots 0x13B..0x17B, loaded by `Hercules_LoadPlayer`; 0x156 also by `Hercules_LoadModel`):
0x13B/0x13F death (`Obj_CanMoveForward` true / false), 0x13C jump, 0x13D fall/landing, 0x13E/0x13F
knocked down (by hit direction), 0x140/0x141 get up, 0x142 hard landing, 0x146 climb hold,
0x147 up, 0x148 down, 0x149 over the top, 0x14A/0x14B stagger, 0x14C–0x14E charged B, 0x14F/0x150
kicks/lunges, 0x151 push, 0x153–0x155 punch combo, 0x156 idle, 0x157 walk, 0x158 run, 0x159
sprint, 0x15A–0x15F / 0x160–0x165 / 0x166–0x16B throw/pick-up/lift/raise/carry-walk/carry-stand
by object size, 0x16C–0x16F spell casts, 0x170/0x171 special attacks, 0x172/0x173 swim,
0x174 swing the held object, 0x175 grab attack, 0x176 wade, 0x177–0x17B dodges.

Data owned: `.rodata` float pools, jump tables and the scripted walk-path points `D_8000602C`..
`D_800061E8` (38 `Vec3f`, now `static const` in C); `.data` `gHerculesDialogs` (idle-form dialog per
area), `sMagicWindup`..`sMagicFlashStep` (the running spell: wind-up, started, damage, effect function,
duration, range, mode flags), `sHerculesStepAPlayed`/`sHerculesStepBPlayed` (footstep flags); `.bss` `gHerculesPaths`
(8 walk paths, `WalkPath[8]`, 0x380 bytes up to Serena's `gSerenaPath`).

## Object views (ObjectVars)

`include/types/vars_player.h`: `vars.hercules` (`HerculesVars`, the player form), `vars.herculesNpc`
(`HerculesNpcVars`, type 0x27 from `Hercules_CreateNpc`/`Hercules_InitNpc`) and `vars.rockPiece`
(`RockPieceVars`, the falling-rocks spell pieces of `EarthSpell_Create`). Old → new: `unk_2C`
attackChoice, `unk_30` flashStep, `unk_34` interactIcon, `unk_38` heldActor, `unk_3C` magicMode,
`unk_40` actionState, `unk_44` stickSpeed, `unk_48` groundState, `unk_4C.w` hold.carried, `unk_50`
carryState (`PlayerVars.busy`), `unk_54` lockTarget, `unk_5C`/`unk_60` move.climb.height/top or
move.walk.point/path, `unk_68` knockdownDamage, `unk_70` comboBlocked, `unk_7C` guarding, `unk_80`
sector, `unk_84` knockedDown, `unk_88` stickMag, `unk_8C` spellFrames, `unk_90` attackerSlots,
`unk_9C` landing.fell / landing.climbSurface (both meanings used: the climb copies the climbable's
`unk_30` there and the next landing then plays the hard-landing sound). NPC form: `unk_54` range,
`unk_6C` trigger, `unk_80` landed (0 only for a new `ModelActor_Create` object). Evidence: the field
list in the summary above and the code. Generic actor words use the shared views (`vars.actor`
weight, downTimer, hold, range, flashStep, floorKind; `vars.prop.flashStep` on type 0x40;
`vars.sprite.hitAnim` on `gHitEffect`). Other objects: liftable 0x20 `vars.throwable`
(`kind`, `liftKind`), climbable 0x22 `vars.climbable`, push block 0x23 `vars.pushBlock`, type 0x40
kick `vars.breakable` (`spellStun`, `actorHealth`, `actorType`), readables 3/0x48 `vars.readable`,
GENOBJ cameras `vars.genObjCamera`, floor surface `vars.surface.color[]`, the spell on wolves
`vars.wolf.extraKnockbacks`, the grab markers `vars.actor.damageTaken` / `vars.dummy.knockState`
== -5. `PlayerVars` now also names 0x3C `magicMode` and 0x64 `unk_64` (main.c, written only).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Hercules_LoadModel` | alloc tag 1: model of player type `type` (1: slot 1 = 0x49A, else slot 2 = 0x49B), idle animation 0x156 | `level/Rooms_InitScripts`, `Cave_InitScripts`, `Thrace_InitScripts`, `Olympus_InitScripts` | matching (PAL `RES()`) | `Hercules_LoadModel` (tentative) |
| `Hercules_LoadPlayer` | alloc tag 5: 60 player animations (0x13B..0x17B), four `Resource_LoadModelMode0` slots 0x59–0x5C, five HUD image/TLUT pairs `gIconTable+0xC..gIconTable+0x30` (`Tlut_ClearAlphaAt`), then the same as `Hercules_LoadModel` | `tu_0A450/Area_Enter`, `Player_Switch` | matching (PAL `RES()`) | `Hercules_LoadPlayer` (tentative) |
| `Hercules_CreateNpc` | create the idle form (type 0x27) in slot `slot` at (x, y, z), dialog trigger `gHerculesDialogs[area]`, health 2000, `gDialogCamTargets[0]` | `level/*` (as `Hercules_LoadModel`) | matching | `Hercules_CreateNpc` (tentative) |
| `Hercules_InitNpc` | the same on an existing object | `tu_0A450/Player_Switch` | matching | `Hercules_InitNpc` (tentative) |
| `Hercules_NpcUpdate` | idle update: distance cull, land once, face the player, animation 0x156 unless a dialog animates | `unk_170` of the two above | matching | `Hercules_NpcUpdate` (tentative) |
| `Hercules_Create` | create the player form (type 0xD, `unk_170 = Hercules_Update`, health 2000), walk paths | `tu_0A450/Area_Enter` | matching | `Hercules_Create` (tentative) |
| `Hercules_Init` | the same on an existing object | `tu_0A450/Player_Switch` | matching | `Hercules_Init` (tentative) |
| `Hercules_Die` | death: first call drops the held object, scream 0x26/0x27, death animation, music fade, clears the spell (`sMagicWindup/4`); then fall, fade, free tag 5, `GameOver_Update` | `unk_170` from `Hercules_Update` | matching | `Hercules_Die` (tentative) |
| `Hercules_AnimMove` | movement step of the current animation: punch lunges and swing sounds 0x76/0x77, climbing (±128·dt), climb over, charged-B move, kicks, dodges 0x178–0x17A | `Hercules_Update` | matching | `Hercules_AnimMove` (tentative) |
| `Hercules_ComboNext` | starts the next B-combo punch at the current animation time (state 2: `ANIM_HERCULES_PUNCH_2` 0x154 → state 3, 4: `ANIM_HERCULES_PUNCH_3` 0x155 → state 7), turns to the nearest enemy when `D_801460C8`; same role as `Iolaus_ComboNext` | `Hercules_Update` | matching | `Hercules_ComboNext` (tentative) |
| `Hercules_Attack` | attack input: throw the held object (0x174), C-left 0x170, charged B 0x14C/0x14D, B+R specials 0x171/0x150, plain punch 0x153, grab attack 0x175 (`Actor_Grabbed`); returns 1 when an action starts | `Hercules_Actions` | matching | `Hercules_Attack` (tentative) |
| `Hercules_Actions` | actions after the animation step: C-down dodges, attacks, A: throw/lift/raise/grab enemies/pick up (0x20)/climb (0x22)/push (0x23), grab timeout, lock-on candidate, movement animations | `Hercules_Update`, `tu_0A450/Player_Land` (types 1–2) | matching (declared `s32`, returns no value) | `Hercules_Actions` (tentative) |
| `Hercules_Jump` | jump: R (not in areas 0x18–0x2B/0x37–0x3B, nothing in hand, not dodging), vel 3800, sound 0x2D, animation 0x13C; gravity 11500 (−475 while jumping, none while climbing). p2000: L high jump 7600 | `Hercules_Update`, `tu_0A450/Player_Slide` | matching (us, p2000) | `Hercules_Jump` (tentative) |
| `Hercules_Update` | main player update (see the code comment): buttons, stick, busy states, contacts, jump, turning, climbing, combo windows, lifting (A mashed via `LiftGauge_Step`), getting up, floor handling, death, triggers, sectors, `DLOBJ_%s_%d` | `unk_170`; tested by `Pause_Update`, `tu_0A450/Player_Slide`, `Player_GiveControl` | matching | `Hercules_Update` (tentative) |
| `Hercules_UpdateSector` | sector change (camera paths: `unk_60` path, `unk_5C` point; `ModifyCamera(0)`), string `"Camera index: %d referes to invalid path.\n"` | `Hercules_Update` | matching | `Hercules_UpdateSector` (tentative) |
| `Hercules_ScanContacts` | collision scan with the attack of the current animation (damage/reach per punch, kick, special, swing of the held object), contact handlers, hit sounds, guarded hits (10 chip damage), `Hercules_TakeHit`, then the interaction icon in `unk_34` (grab 0xF/0x14, townsperson/Cyclops 0x10, climb 0x11, push 0x12, read 0x15 → `gReadableObject`); area-0 triggers | `Hercules_Update` | matches: `range[]` stored before `reach` in each attack case (cse otherwise makes the range stores reuse `reach`, adding 14 references that win it a register), the readable test split into two arms that each set `best`/`sel`, a per-object `bonus = 0` (100 for a chest) added to the range, and the Warrior icon case written after the Minotaur/Thief/Satyr case with that case's test repeated (cross-jumped into it) | `Hercules_ScanContacts` (tentative) |
| `RockPiece_Update` | update of a falling piece: falls; on landing either becomes a model actor (slot `unk_30*2 + 0x41`, animation `unk_30 + 3`, update `BreakAnim_Update`) or rests (`Obj_StartFadeOut(obj, 30, 10)`) | `unk_170` from `EarthSpell_Create` | matching | — |
| `EarthSpell_Create` | falling rocks: `Shockwave_Create` effect, 6 pieces of slot 0x64 and 8 of 0x63 (type 0x45) dropped above the camera around `obj`, sound 0x17 bank 2 | `Hercules_Spells` (C-left spell) | matching | — |
| `Hercules_Spells` | magic items on the C buttons in magic mode (`unk_3C`): C-up item 60 (0x16E, `FireSpell_Create`), C-down 62 (0x16F, `IceSpell_Create`), C-left 59 (0x16C, `EarthSpell_Create`), C-right 61 (0x16D, `LightningSpell_Create`); wind-up, duration, damage and range in `sMagicWindup..sMagicFlashStep`; hits enemies in range or in view (`gSpellTargets`) once; no charge: sound 0x80 | `Hercules_Update` | matching (all versions) | `Hercules_Spells` (tentative, behaviour only) |
| `Hercules_TakeHit` | hit taken: drops/releases held objects, stagger 0x14A/0x14B adding damage to `unk_68`; at 200 knocked down 0x13E/0x13F (`unk_84`) | `Hercules_ScanContacts`, `tu_56610/Arrow_Update`, `tu_0A450/Obj_HitPlayerInRange`, `tu_7A8B0/ParticleGen_UpdateShots` | matching | `Hercules_TakeHit` (tentative) |
| `Hercules_LockedUpdate` | update with the controls locked: idle 0x156, stay on the floor, `Trigger_Update(1)` | `tu_0A450/Player_TakeControl` (as `unk_170`) | matching | — |
| `Hercules_WalkPath` | walk the scripted path `gHerculesPaths[unk_60]`, point `unk_5C` (run 0x159, speed 0x616); at the end give control back (one point early in a demo, then `gDemoEnded = 1`) | `unk_170` from `Hercules_UpdateSector`, `Hercules_InitPaths`; `tu_0A450/Area_Enter`, `Player_WarpTo`, `Player_GiveControl`, `Warp_Update` | matching | `Hercules_WalkPath` (tentative) |
| `Hercules_InitPaths` | walk paths per area (0: 2 paths, 0x2E: 3, 0xC: 2, 1: 6, 2: 2, 0x30: 1 path of 9 points, starts walking) | `Hercules_Create`, `Hercules_Init` | matching | `Hercules_InitPaths` (tentative) |
| `Hercules_Footsteps` | footsteps by animation (walk/run/sprint/climb frames), swim splashes 0x172/0x173 (bank 2), wade 0x176 sound 0x5D; surface 0x8B uses bank 1 | `Hercules_Update`, `Hercules_WalkPath` | matching | `Hercules_Footsteps` (tentative) |

Totals: 24 functions, all matching.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/player/hercules` | `src/game/player/hercules` | tentative | `%CURRNAME` "Hercules" for player types 1–2; `DLHERC_*` dialog table; model nodes `!Weapon`/`!Sheath`, `h*` textures; paths keyed on types 1–2 (`Pause_Update`, `Player_Land`) |
| `Hercules_LoadModel` | `Hercules_LoadModel` | tentative | as `Serena_LoadModel` |
| `Hercules_LoadPlayer` | `Hercules_LoadPlayer` | tentative | as `Serena_LoadPlayer` |
| `Hercules_CreateNpc` | `Hercules_CreateNpc` | tentative | type 0x27, `DLHERC_*` trigger |
| `Hercules_InitNpc` | `Hercules_InitNpc` | tentative | same on an existing object |
| `Hercules_NpcUpdate` | `Hercules_NpcUpdate` | tentative | their `unk_170` |
| `Hercules_Create` | `Hercules_Create` | tentative | type 0xD player object |
| `Hercules_Init` | `Hercules_Init` | tentative | same on an existing object |
| `Hercules_Die` | `Hercules_Die` | tentative | death update, game over |
| `Hercules_AnimMove` | `Hercules_AnimMove` | tentative | per-animation movement |
| `Hercules_Attack` | `Hercules_Attack` | tentative | attack input |
| `Hercules_Actions` | `Hercules_Actions` | tentative | `Player_Land` calls it like `Serena_Actions` |
| `Hercules_Jump` | `Hercules_Jump` | tentative | as `Serena_Jump` (same p2000 block) |
| `Hercules_Update` | `Hercules_Update` | tentative | player `unk_170` for types 1–2 |
| `Hercules_UpdateSector` | `Hercules_UpdateSector` | tentative | as `Serena_UpdateSector` |
| `Hercules_ScanContacts` | `Hercules_ScanContacts` | tentative | as `Serena_ScanContacts` |
| `Hercules_Spells` | `Hercules_Spells` | tentative | C-button items with casting animations (behaviour only) |
| `Hercules_TakeHit` | `Hercules_TakeHit` | tentative | as `Serena_TakeHit` |
| `Hercules_WalkPath` | `Hercules_WalkPath` | tentative | as `Serena_WalkPath` |
| `Hercules_InitPaths` | `Hercules_InitPaths` | tentative | as `Serena_InitPath` (several paths) |
| `Hercules_Footsteps` | `Hercules_Footsteps` | tentative | as `Serena_Footsteps` |
| `gHerculesDialogs` | `gHerculesDialogs` | tentative | per-area `DLHERC_*` names (as `gSerenaDialogs`) |
| `gHerculesPaths` | `gHerculesPaths` | tentative | walked by `Hercules_WalkPath` |

## Proposed atlas changes

- **TU `.rodata` boundary**: the `DLHERC_*` strings at us 0x800056E0..0x8000576B (`DLHERC_CAVE`
  at 0x800056E0 … `DLHERC_FOREST` at 0x8000575C) lie in `tu_66C50`'s range, but only this TU's
  `.data` (`gHerculesDialogs`) points at them, and the label `D_80005760` cuts `DLHERC_FOREST` in two
  ("RC_FOREST"). 0x800056D4..0x800056DF is zero padding, and in p2000 `tu_66C50`'s floats sit 8
  bytes later while the strings stay at 0x800056E0: the object boundary is at 0x800056E0. This
  TU's `.rodata` should start there (owner `tu_6BA50`; new labels per string, `D_80005760` goes).
  Then the strings can be written in C with `gHerculesDialogs`.
- `gHerculesDialogs`: `char *[64]` (0x100); `gHerculesPaths`: `WalkPath[8]` (0x380; labels
  `gHerculesPaths+0x4`..`gHerculesPaths+0x234` are inside it); `D_8000602C`..`D_800061E8`: `Vec3f` each (0xC),
  now `static const` in C.
- `sMagicEffect` (`void (*)(Object *)`) is declared in `tu_6BA50.h`: `atlas.py lint` reads a
  function-pointer `extern` in `src/` as a prototype.
- `gHerculesWallObject` is an `Object *` (wall hit by the attack); `gHitEffect` an `Object *`.
- `gDialogVars+0x4` is `gDialogVars.unk_4`; `gTriggers+0x8`/`gTriggers+0xC` are `gTriggers[i]` fields
  (stride 0x3C); `gItems+0x588`/`C8`/`E0`/`F8` are `gItems[59..62][0]` (no longer referenced as
  labels).
- `Object` (report only, no layout change): for the player, `unk_38` held object, `unk_4C.w`
  grabbed/lifted `Object *` (the union's `w` is used as a pointer), `unk_7C` dodge/guard,
  `unk_84` knocked down, `unk_88` stick magnitude, `unk_8C` spell frames left; see the summary.
- Prototypes added to other headers (signatures from the callers): `tu_0A450.h`
  `LiftGauge_Step(cont, button, value, weight)`, `Obj_StartFadeOut(obj, s32, s32)`,
  `BreakAnim_Update(obj)`; `tu_304C0.h` `Obj_Release(obj)`, `Obj_PutDown(obj, s32)`,
  `Obj_Throw(obj)`, `Obj_FindNearestInCone(obj, lo, hi, range, angle, s32)` → `Object *`,
  `Actor_Grabbed(obj, other)`, `Actor_HeldHit(obj)`, `Actor_Release(obj)`,
  `Actor_SpellHit(obj, damage)`, `Breakable_SpellHit(obj, damage)`; `tu_7A8B0.h` `LightningSpell_Create(obj)`,
  `IceSpell_Create(obj)`, `Shockwave_Create(obj)`, `FireSpell_Create(obj)`, `HitEffect_Create(obj, wall)`
  (the first three of the spell effects return `Object *` per m2c, unused; declared `void` to fit
  `sMagicEffect`).

## Version differences

- `Hercules_Jump` (p2000 +23 insns): the flag block of `docs/version_diffs.md`. Proposed wording:
  "`Hercules_Jump` (Hercules' jump): L (with `unk_3C` clear) sets the flag; a jump started with
  it has vertical speed 7600 instead of 3800". Written with `#if defined(VERSION_P2000)`, matching
  in us and p2000.
- `Hercules_ScanContacts` (PAL +10 insns, `#if defined(VERSION_PAL)`): proposed line: "`Hercules_ScanContacts`
  (Hercules' collision scan): the push icon for a type-0x20 object checks `gThrownObject` (a
  type-0x20 object of the same `unk_30` group: 0–2, or 7) instead of `gBreakableActors+0x20[unk_30]` /
  `gBreakableActors+0x1C` having `update == Obj_NoOp`". The function matches in every version.
- `Hercules_LoadModel`, `Hercules_LoadPlayer`: PAL resource IDs (`RES(us, pal)`): animations and models
  −0x1E, `Resource_LoadModelMode0` slots −0x1F, images +2/−0x1E/−0x1F/−0x20.

## Toolchain / matching notes

- `Hercules_ComboNext`: the shared tail (`D_801460C8` test, `Obj_FindNearestInCone`) is written in both
  branches; one shared tail with a state variable is laid out differently.
- `RockPiece_Update`: `landed = Obj_MoveAndLand(); obj->unk_138 = gFloorY; if (landed)` (m2c
  moves the store before the call).
- `Hercules_Init`, `Hercules_Create`: unused `s32 unused[2]` for the ROM's 8 extra frame bytes.
- `Hercules_Update` (fork A): 0x98 frame from `s32 unused1[16]; u8 color[3]; s32 unused2[7];`;
  `x * 16 + x * 3` for the ROM's ×19 expansion (`* 19` gives `(x*5)*4 - x`); explicit `case 0:`
  labels; if/else chains instead of switches for the `unk_48` caps and the animation chains;
  one `AngleApproach` call per rate; `if (t < 0) t = -t;` not `ABS`; `vel[0] = vel[2] = 0.0f`
  stores `vel[2]` first; one temporary shared by two uses picks the ROM's `$s2`.
- `Hercules_AnimMove` (fork C): `obj->unk_5C += gDeltaTime * 128.0f; obj->unk_FC[1] += gDeltaTime *
  128.0f;` without a temporary; `if (unk_44 >= 6) { if (gClimbStepDone != 1) break; ... } else`.
- `Hercules_Attack`: `case 0x14D: case 0x14E: return 1;` before `case 0x14C`; the ROM returns no
  value on one path (falls off the end).
- `Hercules_Actions`: `target = NULL; if (obj->unk_4C.w != 0) target = ...;` gives the ROM's
  `sltu/negu/and`.
  It matches with an `s32` return type and bare `return;` (empty delay slots before the
  epilogue branches), one flag for both `switch`es, the anim sums passed straight to the calls,
  two calls for the throw sfx and the walk/wade anim, the `gThrownObject` test as an `else if`,
  and `actionState = 0; return;` closing the moving branch (`docs/nonmatching.md`).
- `Hercules_Spells` (fork B): `IN_RANGE(type, 0xE, 0x1F)`; `(unk_4C.w & 0xFFFF) < 2` for `lhu`
  + `slti`; the order of the spell-variable stores per button decides the schedule.
- `compare_func.py` does not define `NON_MATCHING`: a function inside `#ifdef NON_MATCHING` is
  compared as its `INCLUDE_ASM` and reports MATCH. Test such C in a copy without the wrapper
  (or with `#define NON_MATCHING` at the top).

## Identification pass (data)

- `gIconTable+0xC`..`gIconTable+0x30` are `gIconTable[3..12]` (magic item icons and TLUTs), now indexed.
- `sMagicWindup`..`sMagicFlashStep` (`.data`): the armed magic item of `Hercules_Spells` (wind-up frames,
  started, damage, effect function `sMagicEffect`, duration, range, hit-all flag, state/unk_30 values).
- `Hercules_LockedUpdate` is the update `Player_TakeControl` sets for types 1/2 (controls locked);
  `Hercules_ComboNext` continues the punch combo (not a lift: its animations are `PUNCH_2`/`PUNCH_3`).
- `D_801460xx` input state shared by the three player TUs: `gStickAngle` stick angle, `gStickWorldAngle`
  in the world, `gJumpRequest` jump request, `gZPressed` Z pressed, `gZHeldFrames`/`gBHeldFrames` frames
  Z/B held, `gZPressFrame`/`gZPrevPressFrame` frames of the last two Z presses.

## Naming pass (remaining placeholders)

- `EarthSpell_Create` (tentative). `sMagicEffect` of the C-left spell in
  `Hercules_Spells` (item 59, "Earth Potion" in `Pickup_Contact`; casting animation 0x16C):
  `Shockwave_Create(obj)`, 6 large (slot 0x64) and 8 small (0x63) rock pieces (type 0x45) dropped
  from up to 2300 above the camera within ±900 of the caster, sound 0x17 bank 2. Named like
  `FireSpell_Create` / `IceSpell_Create` / `LightningSpell_Create` (effects).
- `RockPiece_Update` (tentative). Update of those pieces (`rockPiece` view):
  gravity 11500/s², on landing 1 in 2 becomes a shatter model actor (slot `kind * 2 + 0x41`,
  animation `kind + 3`, update `BreakAnim_Update`) and destroys itself, else fades
  (`Obj_StartFadeOut(obj, 30, 10)`).
