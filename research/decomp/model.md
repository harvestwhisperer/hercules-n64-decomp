# src/game/gfx/model — model actors: creation, animation control, drawing, RSP model conversion

## Summary

The TU owns everything between a model resource and a drawn, animated actor:

1. **RSP model conversion** (`Model_Convert`, `Model_ConvertMode2`): called only by `src/game/core/resource`
   (`ModelSlot_LoadWithGeom`, `ModelSlot_Load`) after a `model` resource is read into a model slot buffer.
   Strings: `wrong rsp vers. Need:%d Is:%d` (version `0x103`), `-1 tbk index` (texture bank index
   of -1), `BAD RSP COMMAND2` / `BAD RSP COMMAND3`, debug prints `MTXLOAD`, `VTXLOAD num=%d
   from=%d`, `MDUV index=%d val=%d,%d`, `TRI %d,%d,%d`, `TLOD %d %d 0x%x`. Both relocate the header
   offsets (textures, commands, vertices, nodes), record the slot's vertices (`gModelSlotVtx`),
   bounding box (`gModelSlotBoundsMin` min, `gModelSlotBoundsMax` max) and triangle count (`gModelSlotTriCount`, counted in
   `gModelTriCount`), resolve textures (`TexBank_Get` for bank-indexed ones) and translate the command
   stream into F3DEX2 words with the SDK GBI macros (`gSPMatrix` from segment 1, `gSPVertex`,
   `gSPModifyVertex` RGBA/ST, `gSP1Triangle`/`gSP2Triangles` with 5-bit indices,
   `gDPLoadTextureBlock` + `gDPLoadTLUT_pal16/pal256` for CI4/CI8 and RGBA16/RGBA32 loads). The
   command format in `docs/resources.md` is confirmed, plus: command 6 (8 bytes) loads texture
   `cmd[2]` with clamp/mirror bits `cmd[4]` (cms = bits 0-1, cmt = bits 2-3) and the texture's
   log2 width/height as masks; texture data formats 1 (CI4), 3 (CI8), 4 (RGBA16), 5 (RGBA32);
   2, 6, 7 load nothing. `Model_Convert` also emits `gDPSetAlphaCompare(G_AC_THRESHOLD)` and a
   zero blend color first, skips texture loads in model slots 0x6A..0x71 and ST edits in slot 0x85.
   `Model_ConvertMode2` (model mode 2) omits the tile sizes, forces 32x32 wrap masks for RGBA, loads
   RGBA16 textures `gModelRgba16Repeat + 1` times as tall (set by `Model_SetRgba16Repeat` from `Mojo_LoadLevel`,
   `actor_type_load`, …) and RGBA32 as 32x32.
   The unreferenced strings `version=%x`, `flags=%d`, `#vtxs=%d`, `#dls=%d`, `#textures=%d`,
   `#nodes=%d` (`D_80002B6C`, first in `Model_ConvertMode2`'s `.rodata`; the C emits them from the dead calls) are debug prints of the
   header that the compiler folded away (a local `debug = 0` is known before the command loop
   but not inside it, so only the in-loop prints survive as dead calls).
2. **Model actors** (`ModelActor_Create` create, `ModelActor_Destroy` destroy, `ModelActor_Draw` update):
   an `Object` (type 1 at creation, render state `RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0)`) with
   model slot `unk_10`, display list `unk_17C` (`ModelSlot_GetDL`), skeletal animation state
   `unk_178` (`SkaAnim_Create`: 0x60 bytes, `ska_anim_init`) and per-node matrices `unk_188`
   (`Mtx[2][nodeCount]`, one set per frame buffer, allocated on first draw, freed when culled).
   About 45 functions call `ModelActor_Create` (every NPC, enemy and boss creator, `Mojo_LoadLevel`).
3. **Animation control** (`ModelActor_AnimLoop` … `ModelActor_SetAnimAt`, about 140 callers for `ModelActor_SetAnim`):
   start/switch/restart an animation (ska slot via `Resource_GetSka`, `ska_load`), advance it by
   `speed / 256 * gDeltaTime / 0.03` frames (`unk_194` = speed, 256 = normal, 33.3 fps base),
   looped (`ModelActor_AnimLoop`, returns 1 on wrap) or once (`ModelActor_AnimOnce`, returns 1 at the end),
   or set it to a fraction / range position. `unk_A4`/`unk_A8` = current animation, `unk_124` =
   copy of the animation time.
4. **Drawing**: `ModelActor_Draw` (per model slot: distance fade and cull, shadow queue
   `gShadowObjects` (max 50, `Too many shadows. Max %d`), player blink and first-person hiding,
   skeleton pose via `Model_BuildNodeMatrices`, node matrices exported to the model matrix table
   `gRotMats` for attachments, translucency and hit flash), `ModelActor_DrawAttached` (simpler skinned
   draw, exports two held-item nodes), `Obj_DrawAttached` (single-matrix model draw; type 0x20 objects
   instead re-pose their owner's skeleton around `gHercSheathMtxLocal`). Matrices go to segment 1
   (`gSPSegment(1, …)` = `0xDB060004`), which the converted display lists' `gSPMatrix` read.

The TU name `src/game/gfx/model` (tentative) fits: model actor objects, their animation interface,
their drawing and the model resource converter. No `__FILE__` string.

Data: `.data` `gModelRgba16Repeat` (= 1). `.rodata`: strings, float/double pools and jump tables of
the functions; `D_80002B00`/`D_80002B20`/`D_80002B30` (strings shared by the two converters) and
`D_80002B6C` (folded debug strings) stay `INCLUDE_RODATA` stubs while the converters are
`INCLUDE_ASM`.

No version differences (all 23 functions `same` in p1999, p2000, PAL).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `CheckRdramAddr` | fatal error unless the address is in RDRAM `0x80000000..0x80400000` (`below 0x%x` / `above 0x%x`) | `ModelActor_Draw`, `ModelActor_DrawAttached` (model data) | matching | `CheckRdramAddr` (tentative) |
| `SkaAnim_Create` | malloc 0x60 + `ska_anim_init(anim, model)` | `ModelActor_Create` | matching | `SkaAnim_Create` (tentative) |
| `ModelActor_Draw` | model actor update/draw (above) | `ModelActor_Create` (as `update`); also stored as `update` by creators (npc, tu_54760, …) | matching (all versions); per-case code via macros, below | (keep) |
| `Obj_DrawAttached` | draw an object's model at its matrix ×16; type 0x20 with `unk_34 == 0` draws its owner's (`unk_88` or `gBreakableActors[unk_30]`) skeleton re-posed at `gHercSheathMtxLocal` | `Obj_PickUp`, `Warrior_Draw`, `Warrior_DrawHeld` | matching | `Obj_DrawModel` (tentative) |
| `ModelActor_DrawAttached` | skinned draw with held-item nodes 0/1 (slots 14-18, 20-22, 29-32) or 8/9 (23-28) exported to `gActorSheathMtx`/`gActorWeaponMtx` | `Obj_PickUp`, `Actor_Grabbed`, `Warrior_DrawHeld` | matching (all versions; `EXPORT_NODE` as `ModelActor_Draw`) | `ModelActor_DrawSkinned` (tentative) |
| `Model_SetRgba16Repeat` | sets `gModelRgba16Repeat` (RGBA16 texture repeat count − 1 for mode-2 conversion) | `Mojo_LoadLevel`, `actor_type_load`, `Game_LoadSharedResources`, `Breakables_LoadModels` and 7 more | matching | — |
| `ModelActor_Destroy` | destroy: free node matrices, `ska_anim_free`, free anim, `Obj_Free` | `ModelActor_Create` (as `destroy`), `Iolaus_Destroy` | matching | `ModelActor_Destroy` (tentative) |
| `ModelActor_Create` | create a model actor for model slot at (x, y, z) | about 45 (creators, `Mojo_LoadLevel`) | matching | `ModelActor_Create` (tentative) |
| `ModelActor_AnimLoop` | advance looping animation; 1 on wrap | about 60 | matching | `ModelActor_AnimLoop` (tentative) |
| `ModelActor_AnimOnce` | advance one-shot animation, stop on last frame; 1 at end | about 60 | matching | `ModelActor_AnimOnce` (tentative) |
| `ModelActor_AnimSetFraction` | set animation to fraction `t` of its length | `Hercules_Update` | NON_MATCHING: ROM converts the frame count to float twice | `ModelActor_AnimSetFraction` (tentative) |
| `ModelActor_AnimSetRange` | set animation to `value`'s position in `[lo, hi]` | `Serena_Update` | NON_MATCHING: same double conversion, clamp branch layout | — |
| `ModelActor_SetAnim` | start animation unless playing (double speed for `unk_88 + 0xC0`, model 9 blends 8 frames) | about 140 | matching | `ModelActor_SetAnim` (tentative) |
| `ModelActor_StartAnim` | start animation from 0 without blend unless playing | 36 | matching | — |
| `ModelActor_RestartAnim` | restart animation from 0 | 34 | matching | `ModelActor_RestartAnim` (tentative) |
| `ModelActor_RewindAnim` | rewind the current animation | `BreakAnim_Update` | matching | — |
| `ModelActor_SwitchAnim` | switch animation keeping the time | 13 | matching | — |
| `ModelActor_SwitchAnimBlend` | switch animation at time + offset with blend | 5 | matching | — |
| `ModelActor_SetAnimAt` | start animation at a time with blend | 8 | matching | — |
| `Model_Convert` | RSP model → display list (modes 0/1) | `ModelSlot_LoadWithGeom`, `ModelSlot_Load` | matching | `Model_Convert` (tentative) |
| `Model_ConvertMode2` | RSP model → display list (mode 2) | same | matching | `Model_ConvertMode2` (tentative) |
| `func_80042004` | returns its display-list argument (empty hook called with texture flag bit 2) | `Model_Convert` | matching | — |
| `Obj_OutsideCameraBox` | camera-space position into `obj->pos`; 1 when any coordinate is beyond `range` | `ModelActor_Draw` | matching | `Obj_OutsideCameraBox` (tentative) |

`ModelActor_Draw` per model slot (`unk_10`), fade between `near` and `near + 1300` of camera
distance `unk_B0` (alpha `unk_18`; first a frame in update pass 3), cull beyond (frees node
matrices): 1-5 3000 (the player instead: `Obj_OutsideCameraBox(10000)`, blink with `gPlayerInvulnTimer`, fade by
`Obj_Distance` distance 5000..8000 when `gFallTimer == -50`), 10-13 5000, 14-19 `unk_64`
(19: no fade during animation 0x113), 20 3000, 21/23-32 2200, 22 none, 33 3000, 35/37 2400, 36
1600, 38 6500, 39-48 2200 (42 only when `unk_78`; 39 casts no shadow), 9/51/default: box cull
30000 / 26000 / 20000, 121 none. Exported node indices (model matrix table): player 1/2 nodes
2, 1 → `gHercWeaponMtxLocal`, `gHercSheathMtxLocal`, and after placing 2, 1, 0 → `gHercWeaponMtx`, `gHercSheathMtx`,
`gHercGrabRootMtx`; player 3/4 node 28 → `gIolausStaffMtx`; 6 → `gMnemPalmMtxLocal`, `gMnemHeadMtxLocal`, `gMnemPalmMtx`;
9 → `gBraxisJawMtxLocal`; 10-12 → `gMinotaurAxeMtx`; held items as in `ModelActor_DrawAttached`; model 0x79 copies
nodes `D_800BD368`/`D_800C8198` to `D_800BD300`/`D_800C8130`.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/gfx/model` | `src/game/gfx/model` | tentative | model actor create/destroy/draw, animation API, RSP model converter (strings above) |
| `CheckRdramAddr` | `CheckRdramAddr` | tentative | `below 0x%x` / `above 0x%x`, bounds 0x80000000/0x80400000 |
| `SkaAnim_Create` | `SkaAnim_Create` | tentative | malloc(0x60) + `ska_anim_init` |
| `ModelActor_Destroy` | `ModelActor_Destroy` | tentative | installed as `destroy` by the creator; frees the actor's buffers |
| `ModelActor_Create` | `ModelActor_Create` | tentative | `Obj_Create` + `ModelActor_Draw` as update |
| `ModelActor_AnimLoop` | `ModelActor_AnimLoop` | tentative | advances, returns wrap |
| `ModelActor_AnimOnce` | `ModelActor_AnimOnce` | tentative | advances, clamps, returns end |
| `ModelActor_SetAnim` | `ModelActor_SetAnim` | tentative | `ska_load` of `Resource_GetSka(anim)` unless current |
| `ModelActor_RestartAnim` | `ModelActor_RestartAnim` | tentative | always reloads at frame 0 |
| `Model_Convert` | `Model_Convert` | tentative | `wrong rsp vers`, `BAD RSP COMMAND2`, emits F3DEX2 |
| `Model_ConvertMode2` | `Model_ConvertMode2` | tentative | `BAD RSP COMMAND3`, mode 2 in `ModelSlot_LoadWithGeom` |
| `Obj_OutsideCameraBox` | `Obj_OutsideCameraBox` | tentative | `Mtx3_MulVec` by the camera rotation, `fabsf` against range |
| `gModelTriCount` | `gModelTriCount` | tentative | reset per conversion, += 1/2 per triangle command, stored to `gModelSlotTriCount[slot]` |

## Proposed atlas changes

- **Prototype changes made in `tu_3E260.h`** (own header): `Model_ConvertMode2(s32 slot,
  ModelHeader *model, u8 *dl)` — it reads the display list start from `$a2`; both resource
  callers leave `(u8 *)model + size` in `$a2` (set for the `gModelSlotDL` store). The
  `NON_MATCHING` bodies in `src/game/core/resource.c` (lines 248, 428) must pass `(u8 *)model + size`
  as third argument. `ModelActor_SetAnimAt`/`ModelActor_SwitchAnimBlend` last parameter is `f32 blend` (passed on to
  `ska_anim_blend`; the one C caller passes 0). `func_80042004` is `Gfx *(Gfx *, s32)`.
- `Object` (pad splits only, made): `unk_A8` (s32, animation), `unk_178` (`SkaAnim *`),
  `unk_188` (`Mtx *`, node matrices), `pad_18C[4]`. **Not made (existing fields):** `unk_AC` is an
  `s32 *` (index into `gRotMats`, e.g. `&gHercGrabRootMtx`), read as `*(s32 *)obj->unk_AC` here (and in
  tu_13540 for `unk_30`); `unk_88` holds the owner `Object *` for type 0x20 objects.
- `ModelHeader` (not made): `vertices` → `Vtx *`, `nodes` → `Unk_800411C0 *`, `textures` →
  `ModelTexture *`; `unk_08` is the display-list count (`#dls=%d`); `unk_24` the skeleton scale
  (copied into `ModelNode.scale`); `unk_0E` the root node (`Model_BuildNodeMatrices` with node -1).
- New types in `include/types/model.h` (made): `ModelNode` (node transform: scale, translation,
  rotation; 0x24), `SkaAnim` (skeletal animation state, 0x60: `ska` +0x00, `model` +0x10,
  `frame` +0x1C, `pose` +0x20), `Unk_800411C0` (model node, 0x28), `ModelTexture` (model texture
  entry, 0xC). **The ska worker (src/game/gfx/ska) may define the first two too; merge into one.**
- `ska.h` (made): prototypes for `ska_anim_init`, `ska_anim_free`, `ska_anim_blend(anim, f32
  blend)`, `ska_load`, `ska_anim_set_time(anim, f32 frame)`, `Model_BuildNodeMatrices(model, pose, node, xf,
  f32 (*rot)[3], Mtx *out)` (6 arguments; `rot` NULL = `sIdentity3`).
- `resource.h` (made): `extern s32 gModelSlotRsc[0x267]`. Worth adding there too: `gModelSlotBoundsMax`,
  `gModelSlotBoundsMin` (`s32 [0x267][3]` bbox max/min), `gModelSlotTriCount` (triangle count), `gModelSlotVtx`
  (vertices; `src/game/core/resource.c` declares it `s32`, collision.c and this TU `Vtx *`).
- Globals declared locally here that other TUs also use (candidates for `tu_0A450.h` or the
  owner's header): `gActorSheathMtx`, `gActorWeaponMtx` (held-item node matrix indices), `gHercSheathMtxLocal`,
  `gCarryMtx` (`Mtx`), `gBreakableActors` (`Object *[]`), `gShadowObjects` (`Object *[]`, shadow
  queue), `gPlayerInvulnBlink`, `gFallTimer`, `gHercWeaponMtxLocal`, `gIolausStaffMtx`, `gMnemPalmMtxLocal`, `gMnemHeadMtxLocal`,
  `gMnemPalmMtx`.
- `docs/resources.md` "model": command 6 format and texture formats as in the summary.

Line for `docs/version_diffs.md`: none (no differences).

## Toolchain / matching notes

- `*(gRotMats[i] + gDisplayListIndex)` gives the ROM's `(i * 128 + j * 64) + base` address
  order (struct copy into or out of the model matrix table); `gRotMats[i][j]` gives
  `(i * 128 + base) + j * 64` here (`Obj_DrawAttached` matches with it).
- A float constant argument chosen by a test (`ModelActor_SetAnim`: 8.0f or 0.0f) is two calls in
  an if/else: the ROM builds the constant in `$a1` with `lui` and shares one `jal`.
- `ModelActor_AnimLoop`/`ModelActor_AnimOnce`: the step `obj->unk_194` is converted before the NULL test and
  scaled in three statements (`step = step / 256.0; step = step * gDeltaTime; step = step /
  0.03;`) for the double/float conversions; `frame = anim->frame; frame = frame + step;` for the
  register choice; the `unk_124` store and `return` are written in both branches.
- Node matrix exports (`EXPORT_NODE`, `ModelActor_Draw` and `ModelActor_DrawAttached`): `copy;
  index = rot_num; row = gRotMats[rot_num]; rot_num++;` with `row` never read. See "Node matrix
  exports" below.
- `ModelActor_AnimSetFraction`/`ModelActor_AnimSetRange`: the ROM converts `frame count - 1` to float twice (once for
  the multiply, once for the compare); every C form tried is CSE'd into one conversion.
- Segment 1 (`0xDB060004`), not 6: `gSPSegment(dl, 1, …)`.

## Identification pass (data)

- `ModelHeader` (→ `ModelHeader`): `nodes`, `textures`, `vertices` are now typed pointers
  (`ModelNode *`, `ModelTexture *`, `Vtx *`; the loaders relocate them through `u8 *`, same
  code). `unk_08` = display-list count (`#dls=%d`), `unk_0E` = root node (its node's parent is -1
  in every us model), `unk_24` = model scale (0.0625 in characters, 1.0 in markers).
- `ModelNode` (→ `ModelNode`): `+04` is the parent node index: every one of the 1313 non-root
  nodes of the us models is in its parent's child list; roots have -1. `+0C` is 0 in all models.
- Node names in the model data give the exported rot-mat indices their meaning: models
  0x49A/0x49B (Hercules, slots 1/2) nodes 0 `!GrabRoot`, 1 `!Sheath`, 2 `!Weapon`; 0x5AB/0x5AC
  (Iolaus, slots 3/4) node 28 `Staff00`; 0x834 (Mnemosyne, slot 6) 1 `!Bip01 Palm R`, 2
  `Bip01 Head`; 0x1D0 (Braxis, slot 9) 1 `Bip01 Jaw`; 0x610-0x612 (Minotaur, slots 10-12) 0
  `BattleAxe_Mesh`; the 23-node armed-humanoid models 0 `!Sheath`, 1 `!Weapon`, the 31-node ones
  (hair nodes first) 8 `!Sheath`, 9 `!Weapon`. Exports before `guMtxCatL` with the object matrix
  are model space (`...Local` names in the rename map), after it view space.
- `gRotMats` is the "ROT_MATS" table of `src/game/math/matrix` (`Mtx[0x140][2]`, index `rot_num`).
- `gModelRgba16Repeat` / `Model_SetRgba16Repeat`: always set to 0 or 1 (41 calls each) around model loads; with 1,
  mode-2 RGBA16 textures load twice their height. No name proposed.
- `D_800BD368` / `D_800C8198` (node indices of model 0x79) are never written by any C: always 0.
- Function names proposed (rename map): `Obj_DrawAttached`, `ModelActor_DrawAttached` (both draw
  at the rot-mat index `*obj->unk_AC`), and the animation setters `ModelActor_AnimSetFraction`,
  `ModelActor_AnimSetRange`, `ModelActor_StartAnim`, `ModelActor_RewindAnim`,
  `ModelActor_SwitchAnim`, `ModelActor_SwitchAnimBlend`, `ModelActor_SetAnimAt`.

## Object views

`ModelActor_Draw` reads `vars.actor.flashStep` (0x30) and `vars.actor.fadeDist` (0x64),
`ModelActor_SetAnim` / `ModelActor_SwitchAnim` `vars.actor.animBase` (0x88) (`types/vars_actor.h`).
Model slot 0x2A (the scribe) tests `vars.npc.distanceFade` (0x78); `Obj_DrawAttached` reads a type
0x20 object's `vars.throwable` `ownDl`, `ownerModel`, `kind`.

## Naming pass (remaining placeholders)

- `Model_SetRgba16Repeat` (tentative). Sets `gModelRgba16Repeat` (`.data`, initial
  1): `Model_ConvertMode2` loads RGBA16 textures `gModelRgba16Repeat + 1` times their height. About 40
  callers bracket model loads with `(0)` ... `(1)` (`Hercules_LoadModel`, `actor_type_load`,
  `Mojo_LoadLevel` spawner/cracked-wall models, `Game_LoadSharedResources`, `serena`, `iolaus`,
  `level`), but every bracketed load is `Resource_LoadModel` (mode 1 → `Model_Convert`, which
  never reads the variable); the only mode-2 loads (`Mojo_LoadLevel`, scrolling/cloud draw
  classes) happen outside the brackets with the value 1. The calls have no effect.
  `gModelRgba16Repeat` could become `gModelRgba16Repeat` (not renamed here).
- `func_80042004` — kept. `Gfx *(Gfx *dl, s32 flags)` returning `dl`: an empty display-list
  hook. `Model_Convert` calls it with -1 after the alpha-compare / blend-color prelude and with
  texture byte 1 bit 1 (`textures[idx].data[1] & 2`) after each texture load command;
  `Model_ConvertMode2` does not call it. Probably a per-texture render-mode hook whose body was
  compiled out; nothing says what the flag meant.

## ModelActor_Draw matching notes

Matches in all versions (relocations and branch targets in ROM order):
- Each case has its own copy of the code: the player block (`PLAYER_FADE`, in the Hercules, Iolaus
  and Serena cases), the solid tail and the shadow push (`QUEUE_SHADOW` inside
  `SOLID_WITH_SHADOW`, in ARES, the fleeing thief, the NPC group and BRAXIS). jump2 merges each
  case's shadow push into BRAXIS's (falling into `draw`) behind a new label, and jumps to a new
  label are not cross-jumped with each other, so the solid tails stay one per case as in the ROM.
- Case order as the ROM's blocks: ... actors 14-18, 23-32, 20, SKELETON (own case), ARES, CYCLOPS,
  wolves, THIEF, SATYR, WITCH, SCRIBE, NPCs, BIRD, BRAXIS, 121, default (`break` into `draw`);
  in the export switch MNEM last.
- One variable (`i`) for the player's camera distance, the actor fade distance (thief and actors
  14-18) and the node loop counter: the ROM keeps all three in `$s0`.
- `gHercGrabRootMtx = gHercSheathMtx = gHercWeaponMtx = gHercWeaponMtxLocal = -1` and
  `gActorWeaponMtx = gActorSheathMtx = -1` (innermost stored first); `gHercSheathMtxLocal` is node 0
  (the C had node 1).
- `hidden` set by `if (mode == 3 || mode == 4) hidden = TRUE;`; return test
  `hidden || (obj->alpha == 0 || alpha == 0)`; one `SetPrimColor` call per hit-flash colour.
- The exports through `EXPORT_NODE` (below).

## Node matrix exports

Each export after the first in a block shares a basic block with the previous export's
`index`/`rot_num` stores: load `rot_num` (`$a3`), `&gRotMats` (`$a2`), `rot_num + 1` (`$a1`), the
next entry's address `((rot_num + 1) << 7) + (dli << 6) + &gRotMats`, then the stores `index` and
`rot_num`.

- `index = rot_num; rot_num++;` gives that store order, but sched1 places the `&gRotMats` load just
  after the add (both are birthing insns at max priority, tie broken by LUID, and the add comes
  first in the RTL). Local-alloc then ranks `&gRotMats` (2 refs over 4 insns, 0.5) above `rot_num + 1`
  (3 refs over 7, the `index` store sits inside its life) and gives it `$a1`.
- `index = rot_num++` gives the registers (`rot_num + 1` lives 6 insns: a tie, the earlier-born qty
  wins) but expands the `rot_num` store before the `index` store (a postincrement of a MEM is not
  queued on MIPS: the add has no MEM operands).
- The address of a struct-copy LHS is expanded index-side-effects first, `&gRotMats` last
  (`break_out_memory_refs`), so no single-statement form puts the `&gRotMats` load before the add.
- Fix: `row = gRotMats[rot_num];` (never read) before `rot_num++`. cse reuses its `&gRotMats` register
  for the next copy's address, flow deletes the dead shift/add, and the `&gRotMats` load now sits
  before the add: it lives 5 insns (0.4), `rot_num + 1` 6 (0.5) and takes `$a1`. Also matching:
  a block-local `Mtx *m = gRotMats[rot_num];`, or `Mtx *m = gRotMats[0];` followed by `m++`. Not
  matching: an unused `Mtx (*m)[2] = gRotMats;` (deleted by the first jump pass, before cse), the
  bare `mtx = gRotMats[0];` (124 rows), `mtx = &gRotMats[rot_num][dli]` (30).
- Not this: a pointer local used in the address (`m[rot_num][dli]`, `*(m[rot_num] + dli)`) adds it
  before `dli << 6`, `m[rot_num * 2 + dli]` shifts the sum; `rot_num + 1` in the index folds `+128`
  into `&gRotMats`.

## Model_Convert / Model_ConvertMode2 codegen notes

- Frame: the ROM frames are 0x20 bytes larger than the C without a local at sp+0x10..0x2F. No
  instruction in either function touches that range, so it is an unreferenced 25-32 byte local
  declared before `min`; `s32 unused[8]` reproduces it.
- Command pointer: `cmd` is a loop biv with a second register `cmd + 4` (strength-reduced giv).
  Commands read after `cmd += n` (negative offsets) are written with a pointer copy that is set in
  one case only (`args`, `stCmd`, `triCmd`); a copy shared by two cases is not a giv and its reads
  stay on the copy.
- Triangle unpack: `a = b = c = packed; b = (u32)b >> 5; c >>= 10; a &= 0x1F; ...`. The chained
  assignment gives the ROM's copy of the packed value before the in-place `sra` and leaves `a`
  (the flag) with known nonzero bits, so its GBI mask is dropped in the flag >= 2 path while b and
  c keep theirs.
- Case 6: `flags = cmd[4]` in an `s32` gives the ROM's `sra` for `flags >> 2`; `width`/`height`
  computed from `data[2]`/`data[3]` before `masks`/`maskt` give the ROM's copies; `tlut` declared
  before `width`/`height` gives the spill-slot order (0x7C, 0x84).
- Cases 2/3: the four command bytes in variables shared by both cases
  (`b0 = cmd[2]; ...; w = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;`): local-alloc ties an output
  only to a dying input local to one block, so the shared bytes keep their own registers and load
  apart from their shifts as in the ROM. Case 2 advances `cmd` after `gSPModifyVertex`.
- Prologue: the parameter is `rsp`, copied into `ModelHeader *model = rsp;` after
  `Gfx *dl = (Gfx *)dlStart;`, which gives the ROM's copy order.
- Case 6: `texels = textures[arg].data; ... texels += 8;`; the CI palette size rounded in place
  (`palCount += 3; palCount &= 0xFFFC; texels += palCount * 2;`); `dl = func_80042004(dl, ...)`
  before `cmd += 8`. Mode2's RGBA16 case computes `width`/`height` from `textures[arg].data`
  directly, with no `data`/`masks`/`maskt`.
- Mode2's arg/args `$s` swap came from a third variable: shortening `stCmd`'s live range by two
  insns (the shared bytes) raised its global-alloc priority above `arg`'s, and the later
  assignments followed.
