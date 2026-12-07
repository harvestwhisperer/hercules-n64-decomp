# TU cut review — batch F

TUs: tu_63160, tu_63690, tu_63E70, tu_66480, tu_66C50, tu_6BA50, tu_72FD0, tu_77150, tu_79F10,
tu_7A5D0, tu_7A8B0, tu_84A90, tu_85C10. Evidence: `research/tu/review/<tu>.txt`, m2c on
`asm/us/nonmatchings/src/game/<tu>/`, `research/tu/owners.tsv`, `asm/us/data/main.data.s`.
Opcode-sequence similarity (difflib ratio on mnemonics) was used to match "template" functions
across the three level modules and the two actor modules.

**Result: no new cuts in this batch.** Every `open ro ok` candidate is rejected. Each TU is one
object as it stands.

---

## src/game/world/pushblock

Purpose: one actor update/AI routine (0x530; uses `guRandom`, the player pointer `gPlayer`, the
current level `gCurrentArea` with a special case for level 0x12, and the three actor slots
`gOlympusBlock1/8/C`). Called from tu_2E080 (x2). No candidates.

```
src/game/world/pushblock PushBlock_Update candidate pad; single actor-update function
```

## src/game/math/quat

Purpose: quaternion math. Euler→quaternion, quaternion→4x4 matrix, quaternion multiply, a static
`arccos`, and slerp. All entry points are called only from tu_2ABE0. No candidates (80062D10 is
`ro ALIGN us`, the rest `no`).

```
src/game/math/quat eulertoquat candidate pad; quaternion math (eulertoquat/arccos strings)
```

Names (suggestions):
- `eulertoquat` → `eulertoquat`: string `bad eulertoquat() type\n` in its default case; it
  builds a quaternion from three angles with sinf/cosf and a rotation-order argument.
- `arccos` → `arccos`: string `arccos parm out of range!\n`; clamps to [-1,1] and
  returns atan(sqrt(1-x²)/x). It is static, called only by quatslerp.
- `quattomatrix` (quat→matrix: 2q·q products, writes m[3][3]=1), `quatmul` (Hamilton
  product a*b→c), `quatslerp` (slerp: dot<0 negation, clamped t, calls arccos/sinf). The
  behaviour is clear, but the original names are unknown. Use `quattomatrix`/`quatmul`/`quatslerp`
  only if the coordinator accepts names derived from behaviour in eulertoquat's naming style.
- TU file name: `src/game/math/quat` would be reasonable (behaviour only, no `__FILE__`).

## src/game/ui/dialog

Purpose: dialog/conversation system. Dialog table `gItemTable` (0x5B entries, stride 0x18,
filled by Items_LoadNames from a resource). Its .data run 800B5D10–800B68B2 is used only by this TU.
Strings: `Unknown dialog prefix`, `ChainDialog() idx out of range`,
`Unknown DisplayDialog state`, `Currdialog out of range`, `dialogif …`, `%CURRINV`/`%CURRNAME`
token expansion, `Too many choices`. Every non-start function is `no`. No candidates.

```
src/game/ui/dialog Items_LoadNames candidate pad; dialog system (ChainDialog/DisplayDialog strings)
```

Names (suggestions; each error string names its function):
- `ChainDialog` → `ChainDialog` (`ChainDialog() idx out of range:%d\n`).
- `DisplayDialog` → `DisplayDialog` (`Unknown DisplayDialog state:%d\n`; the DisplayDialog state
  machine that calls the big runner Dialog_Update).
- TU file name: `src/game/ui/dialog` (behaviour + strings; no `__FILE__`).

## src/game/world/trigger

Purpose: level event-trigger list. `Trigger_Add` appends a trigger (type, params, object,
callback) to the array at `gTriggers` (stride 0x3C, count `gTriggerCount`). It is called from 7 TUs,
including all three level modules. `Trigger_Update` polls triggers by type (distance to the player,
`gInteractPressed` button/interaction flag, …). `Story_ClearObjects` resets level globals (called from tu_0A450).
No candidates.

```
src/game/world/trigger Trigger_Update candidate pad; level trigger list (add/poll/reset)
```

## src/game/player/iolaus, src/game/player/hercules, src/game/player/serena — three level modules from one template

These three TUs are per-level "stage" modules with the same function layout. All three have the
`DLOBJ_%s_%d` and `Camera index: %d referes to invalid path.\n` strings. Each starts with a
resource-load function (`Resource_LoadModel(level, archive)`): tu_66C50 loads levels 3/4, tu_6BA50
levels 1/2, tu_72FD0 level 5. tu_0A450's `Area_Enter`/`Player_Switch` dispatch to the three
init functions side by side. Matched functions (opcode similarity in parentheses):

| role | tu_66C50 | tu_6BA50 | tu_72FD0 |
|---|---|---|---|
| resource load (called by tu_2E080) | 80066364 | 8006AE50 (0.88) | 800723D0 (0.75) |
| init (tu_0A450 x2) | 800660EC (`no`) | **8006AEC0** (0.58) | 8007242C (0.72) |
| spawn pair → shared helper | 800663F4 (`no`) / 800665D4 / 800667B8 | **8006B460** (0.80) / 8006B5F0 / 8006B780 (1.00) | **80072640** (0.76) / 800727D4 / 80072964 (1.00) |
| entry pair → main + table fn | 800668BC / 80066B1C | 8006B884 / 8006B9EC | 80072A68 / 80072BBC |
| first static of main | 80066D74 (`no`) | 8006BB44 (`no`, 0.59) | **80072D10** (0.80) |
| main per-frame (DLOBJ) | 800680BC | 8006DAAC | 800730A8 |
| camera path | 80069738 | 8006F320 (1.00) | 800744D8 (0.99) |
| level-specific statics | **80069990** | 8006F578, 80070424, 8007059C, 80070848 (`no`) | **80074730**, 80075270 |
| callback used by tu_0A450/56610/7A8B0 | **8006A440** | 8007155C (0.82, `no`) | 8007584C (0.74, `no`) |
| small tu_0A450 hook | **8006A520** | 80071684 (`no`, 0.60) | **80075940** (0.67) |
| camera/target helper (tu_0A450 x4) | **8006A5E0** | 80071720 (`no`, 0.98) | **800759A0** (1.00) |
| table helper of the entry pair | 8006A7E8 | 8007193C | 80075BA8 |
| (72FD0 only, called by tu_2ABE0) | – | – | 80075DE8 |
| last helper (own .data pair) | 8006AB78 | 800720E8 (0.98) | 800761D8 (0.72) |

Each `ro ok` candidate (bold) is the counterpart of a function that cannot start a TU (`no`) in at
least one of the other two modules. Each module's .data block also starts 16-aligned exactly at
its TU (800B68C0, 800B69D0, 800B6B00) and is used only by that TU. Reading: three objects, one per
level module, no internal cuts.

### src/game/player/iolaus

Level module for levels 3/4.

```
src/game/player/iolaus Iolaus_DestroyTrails candidate pad; level module (levels 3/4), same template as tu_6BA50/tu_72FD0
```

Rejected:
- `Iolaus_ScanContacts`: static of main Iolaus_Update (its only caller). It calls 8006A440 next, and its
  6BA50 counterpart 8006F578 is `no`. High confidence it is not a cut.
- `Iolaus_TakeHit`: only in-TU caller is 80069990, just before it. The 6BA50 counterpart 8007155C
  is `no`. Not a cut.
- `Iolaus_LockedUpdate`: counterpart 80071684 is `no`. Not a cut.
- `Iolaus_WalkPath`: it calls main 800680BC, is called by 80069738 and 8006A7E8 on both sides, and
  its counterpart 80071720 is `no`. Not a cut.

### src/game/player/hercules

Level module for levels 1/2.

```
src/game/player/hercules Hercules_LoadModel candidate pad; level module (levels 1/2), same template as tu_66C50/tu_72FD0
```

Rejected:
- `Hercules_LoadPlayer`: init. Its 66C50 counterpart 800660EC is `no`, and the load/init pair stays
  together in all three modules. Not a cut.
- `Hercules_CreateNpc`: spawn pair. Its 66C50 counterpart 800663F4 is `no`. Not a cut.

### src/game/player/serena

Level module for level 5. It also has `Player_FindAimTarget`, called by tu_2ABE0, with a big float
table at `D_800B6C0C`.

```
src/game/player/serena Serena_LoadModel candidate pad; level module (level 5), same template as tu_66C50/tu_6BA50
```

Rejected:
- `Serena_CreateNpc`: its counterparts 800663F4 (`no`) and 8006B460 (0.76/0.80) mean no cut.
- `Serena_Die`: called only by main Serena_Update, so it is a static of main. Counterparts
  80066D74 and 8006BB44 are `no`. Not a cut.
- `Serena_Actions`: called only by 800730A8, so it is a static of main. Level-specific statics sit
  at this position in every module. Not a cut.
- `Serena_LockedUpdate`, `Serena_WalkPath`: counterparts 80071684 and 80071720 are `no`. 800759A0 calls
  main and is called by 800744D8 and 80075BA8 on both sides. Not a cut.

Name for the template (suggestion only): these could become `src/game/level_<name>` once the
level ids 1–5 are tied to level names (the pause-menu Level Select table in tu_77150 lists them).

## src/game/ui/pause

Purpose: pause menu. Its .data (unlabelled, starting at 800B7810) holds menu entries with labels
and handler pointers: `PAUSED`, `Level Select 1/2/3`, `Inventory` → Pause_OpenInventory, `Map` →
Pause_OpenMap, `Vital Statistics` → Pause_OpenStats, plus three debug level-select tables
`gLevelSelect1`/`gLevelSelect2`/`gLevelSelect3` (`Farm`, `Forest Path`, …, `Room 25`) whose entries
all point to LevelSelect_Go. Every non-start function is `no`. No candidates.

```
src/game/ui/pause Pause_Update candidate pad; pause menu (PAUSED / Level Select / Inventory / Map / Vital Statistics)
```

Odd: in us `sSerenaStepBPlayed` is a single word of tu_72FD0 (read and written by Serena_Footsteps), but the
splat label runs 800B780C–800B7A58 and swallows the start of tu_77150's menu table at
**800B7810**. That address is 16-aligned and is the right .data start for tu_77150. A data label
`gPauseMenu` (owner tu_77150) should be added so that `sSerenaStepBPlayed` is 4 bytes. The same likely
applies in the other versions: check with `data_map.py`.

Names (suggestions): `Pause_LevelSelect1`/`Pause_LevelSelect2`/`Pause_LevelSelect3` open Level Select 1/2/3
(each a 0x34 wrapper around PauseMenu_Draw, stored next to those labels). LevelSelect_Go is the
level-select item handler. TU file name `src/game/ui/pause` or `src/game/pausemenu` (based on strings).

## src/game/core/sched

Purpose: the game's own RCP/VI scheduler (separate from libultra `sched` at A8070). It is
derived from the SGI demo `sched.c` design: VI/SP/DP event messages 666/667/668 (0x29A–0x29C) and
PRE-NMI 669 (0x29D), a client list guarded by `osSetIntMask`, and `osViSetMode(&osViModeTable[mode])`
(osViModeTable is the VI mode table, 0x50 per entry). It runs three threads: event dispatch
(80079510), audio/SP task (800796F0, uses yield), and gfx task + swap (80079830). One struct
(fields up to +0x678). Its .data `gScRetraceCount` (retrace counter) is this TU's only .data.

```
src/game/core/sched scCreate candidate pad; game scheduler (3 threads, client list, 666-669 msgs)
```

Rejected (all `ro ok`; this TU has no rodata, so .rodata gives no evidence and the judgment rests
on calls and the shared struct):
- `scGetAudioTaskQ`: a 2-line getter (`return sc+4`) paired with scGetGfxTaskQ (`sc+0x3C`), which is
  `no`. Not a cut.
- `scEventThread`, `scAudioThread`, `scGfxThread`: thread entry points whose only reference is
  scCreate (osCreateThread). They are statics of the create function. Not cuts.
- `scAddClient`/`scBroadcast`: add-client and broadcast-to-clients on the same `+0x668` list as
  scRemoveClient (`no`). Not cuts.

Names (suggestions; behaviour equals SGI `sched.c`, but the code is a modified copy, so mark
them `named` with a note rather than `lib`): scAddClient ≈ `osScAddClient` (same body),
scRemoveClient ≈ `osScRemoveClient` (same body), scGetAudioTaskQ ≈ `osScGetCmdQ`, scCreate ≈
create-scheduler. Using the SDK names would claim identity with sched.c. Safer: `scAddClient`,
`scRemoveClient`, `scGetAudioTaskQ`, `scCreate`. TU file: `src/game/core/sched` (behaviour only).

## src/game/core/gfxtask

Purpose: graphics-task client of the tu_79F10 scheduler. Gfx_InitClient creates queue `sGfxClientQ`,
registers it with scAddClient and caches the task queue via scGetGfxTaskQ. Gfx_SendTask fills an
OSTask (rspboot `D_800860D0..D_800861A0`, ucode pairs from the `gGfxUcodes` table, buffers
`gDramStack`/`gYieldBuffer`, framebuffer `gFramebuffers[gFramebufferIndex]`) and sends it; with flag 0x40 it
flips the framebuffer index. Gfx_WaitFrame waits for the done messages. Its .data
`gGfxUcodes..D_800B814C` starts 16-aligned. No candidates.

```
src/game/core/gfxtask Gfx_InitTaskMsgs candidate pad; gfx task submit (scheduler client)
```

## src/game/gfx/effects

Purpose: special effects. Effect-object spawners that set an update callback at `+0x170`, with
the callbacks next to their spawners. The `pgen`/`ptmgr` particle generator dispatches 9 generator
types through ParticleGen_Create → ParticleGen_Update (strings `Unknown pgen type(a)/(b)`,
`Unknown ptmgr state`), and ParticleGen_Create is called from 15 TUs. Ambient effects at
Ambient_Create (`Invalid amb type:%d\n`). Small level hooks are at the end.

```
src/game/gfx/effects LightningSpell_Create candidate pad; effects: spawners + pgen/ptmgr particles + ambient
```

Rejected:
- `FireSpell_Update`: update callback installed by FireSpell_Create (`temp->unk170 = FireSpell_Update`),
  its only reference, which sits just before it. Not a cut (high).
- `Splash_Update`: update callback of Splash_Create (its only reference, right after it, and
  8007DF00 cannot start a TU). A cut here would also strand Ripple_Update, the callback installed
  only by Ripple_Create before the cut, and Sprite_Animate, a frame-advance helper also called by
  8007D2B8/8007D66C/8007DBE4 before the cut. They share the effect-object layout (+0xFC pos,
  +0x154 scale, +0x170/+0x174 callbacks) and the `gDeltaTicks` frame-time scaling. Not a cut (high).

Evidence that this is one object even though its parts look different: the last function
Ambient_InitArea (called from tu_0A450) is the only caller of both Weather_Create (early effects part)
and Ambient_Create (ambient part), and CyclopsShockwave_Create is the only caller of CyclopsShockwave_Update. The
part boundaries 8007E248, 80081BA8 and 800820A4 are all `no` in .text anyway. Its .data
800B8160–800B8194 starts 16-aligned.

## src/game/actors/witch and src/game/actors/harpy — two actor modules from one template

Each is one actor type. A spawn function calls `ModelActor_Create(0x21|0x22, x, y, z)`, sets the
type (0x10/0x11), stores the instance in `gWitch`/`gHarpy`, and installs an AI callback
(80083FE0 / 800853DC). There is a damage/hit handler called from tu_2E080, tu_56610 and the three
level modules (80084AF0 / 80085A8C), plus random-wander helpers (800845C8 ≈ 800858B4, 0.98).
Spawn functions match at 0.97 (80083E90 vs 80085010). This parallel layout also supports the
existing tu_84A90 start at 80083E90, which has no padding in any version (evidence `rodata`
only). Neither TU has `ro ok` candidates.

```
src/game/actors/witch Witch_Create candidate rodata; actor module (type 0x10, spawn id 0x21)
```
```
src/game/actors/harpy Harpy_Create candidate pad; actor module (type 0x11, spawn id 0x22)
```

**Library check for tu_85C10** (last game TU before rspboot at 86CD0): **no library code.** All 8
functions are gcc-compiled game code. They call game functions (tu_24270, tu_2E080, tu_3E260,
tu_7A8B0 pgen) and `guRandom`, use the game actor struct layout (+0xFC pos, +0x170 callback,
+0xB4 hp), and are called from game TUs. The last function `Obj_PlayAnimCycleSfx` (called by tu_47630 and
800853DC) picks sound/effect parameters by actor kind (`switch (+0xA4)` over 0x23/0x2A/0x36 …)
and calls `Audio_PlaySfxAt`. It ends with `jr ra` plus 8 bytes of padding before 86CD0. Nothing
resembles libc, libsn or hand-written asm.

---

## Things for the coordinator

1. No `tu_split.py` changes from batch F. Every candidate is rejected. Statuses can stay
   `candidate`. The level-module and actor-module templates are good evidence for promoting
   tu_66C50/tu_6BA50/tu_72FD0 and tu_84A90/tu_85C10 to `split`.
2. Data label fix: add `gPauseMenu` (tu_77150 pause-menu table). It is currently inside
   `sSerenaStepBPlayed`, which is a 4-byte tu_72FD0 variable.
3. Optional names (all suggestions, evidence above): `eulertoquat`, `arccos` (tu_63690);
   `ChainDialog`, `DisplayDialog` (tu_63E70); scheduler names for tu_79F10 (decide between
   SDK-style `osSc*` and local `sc*`). TU file names `quat`, `dialog`, `pause`, `sched`.
