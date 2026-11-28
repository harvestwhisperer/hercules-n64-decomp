# src/game/model — model actors: creation, animation control, drawing, RSP model conversion

## Summary

The TU owns everything between a model resource and a drawn, animated actor:

1. **RSP model conversion** (`Model_Convert`, `Model_ConvertMode2`): called only by `src/game/resource`
   (`func_8001B068`, `func_8001B828`) after a `model` resource is read into a model slot buffer.
   Strings: `wrong rsp vers. Need:%d Is:%d` (version `0x103`), `-1 tbk index` (texture bank index
   of -1), `BAD RSP COMMAND2` / `BAD RSP COMMAND3`, debug prints `MTXLOAD`, `VTXLOAD num=%d
   from=%d`, `MDUV index=%d val=%d,%d`, `TRI %d,%d,%d`, `TLOD %d %d 0x%x`. Both relocate the header
   offsets (textures, commands, vertices, nodes), record the slot's vertices (`D_800F95B0`),
   bounding box (`D_800F4BE8` min, `D_800F2F10` max) and triangle count (`D_800F78A0`, counted in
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
   RGBA16 textures `D_800B5AB0 + 1` times as tall (set by `func_8003F874` from `Mojo_LoadLevel`,
   `actor_type_load`, …) and RGBA32 as 32x32.
   The unreferenced strings `version=%x`, `flags=%d`, `#vtxs=%d`, `#dls=%d`, `#textures=%d`,
   `#nodes=%d` (`D_80002B6C`, first in `Model_ConvertMode2`'s `.rodata`) are debug prints of the
   header that the compiler folded away (a local `debug = 0` is known before the command loop
   but not inside it, so only the in-loop prints survive as dead calls).
2. **Model actors** (`ModelActor_Create` create, `ModelActor_Destroy` destroy, `ModelActor_Draw` update):
   an `Object` (type 1 at creation, render state `RenderState_Pack(1, 1, 0, 3, 0, 0, 1, 0)`) with
   model slot `unk_10`, display list `unk_17C` (`ModelSlot_GetDL`), skeletal animation state
   `unk_178` (`SkaAnim_Create`: 0x60 bytes, `ska_anim_init`) and per-node matrices `unk_188`
   (`Mtx[2][nodeCount]`, one set per frame buffer, allocated on first draw, freed when culled).
   About 45 functions call `ModelActor_Create` (every NPC, enemy and boss creator, `Mojo_LoadLevel`).
3. **Animation control** (`ModelActor_AnimLoop` … `func_800400D8`, about 140 callers for `ModelActor_SetAnim`):
   start/switch/restart an animation (ska slot via `Resource_GetSka`, `ska_load`), advance it by
   `speed / 256 * gDeltaTime / 0.03` frames (`unk_194` = speed, 256 = normal, 33.3 fps base),
   looped (`ModelActor_AnimLoop`, returns 1 on wrap) or once (`ModelActor_AnimOnce`, returns 1 at the end),
   or set it to a fraction / range position. `unk_A4`/`unk_A8` = current animation, `unk_124` =
   copy of the animation time.
4. **Drawing**: `ModelActor_Draw` (per model slot: distance fade and cull, shadow queue
   `gShadowObjects` (max 50, `Too many shadows. Max %d`), player blink and first-person hiding,
   skeleton pose via `Model_BuildNodeMatrices`, node matrices exported to the model matrix table
   `D_800BDEA8` for attachments, translucency and hit flash), `func_8003F3F4` (simpler skinned
   draw, exports two held-item nodes), `func_8003EF08` (single-matrix model draw; type 0x20 objects
   instead re-pose their owner's skeleton around `D_800BD354`). Matrices go to segment 1
   (`gSPSegment(1, …)` = `0xDB060004`), which the converted display lists' `gSPMatrix` read.

The TU name `src/game/model` (tentative) fits: model actor objects, their animation interface,
their drawing and the model resource converter. No `__FILE__` string.

Data: `.data` `D_800B5AB0` (= 1). `.rodata`: strings, float/double pools and jump tables of
the functions; `D_80002B00`/`D_80002B20`/`D_80002B30` (strings shared by the two converters) and
`D_80002B6C` (folded debug strings) stay `INCLUDE_RODATA` stubs while the converters are
`INCLUDE_ASM`.

No version differences (all 23 functions `same` in p1999, p2000, PAL).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `CheckRdramAddr` | fatal error unless the address is in RDRAM `0x80000000..0x80400000` (`below 0x%x` / `above 0x%x`) | `ModelActor_Draw`, `func_8003F3F4` (model data) | matching | `CheckRdramAddr` (tentative) |
| `SkaAnim_Create` | malloc 0x60 + `ska_anim_init(anim, model)` | `ModelActor_Create` | matching | `SkaAnim_Create` (tentative) |
| `ModelActor_Draw` | model actor update/draw (above) | `ModelActor_Create` (as `update`); also stored as `update` by creators (npc, tu_54760, …) | NON_MATCHING: written with macros for the 30 per-slot fade cases; the ROM repeats the code per case (C 0x14B8 bytes vs 0x1808) | (keep) |
| `func_8003EF08` | draw an object's model at its matrix ×16; type 0x20 with `unk_34 == 0` draws its owner's (`unk_88` or `gItemModelActors[unk_30]`) skeleton re-posed at `D_800BD354` | `Obj_PickUp`, `func_8004B750`, `func_8004B7D8` | matching | `Obj_DrawModel` (tentative) |
| `func_8003F3F4` | skinned draw with held-item nodes 0/1 (slots 14-18, 20-22, 29-32) or 8/9 (23-28) exported to `D_800BCC80`/`D_800BDCE4` | `Obj_PickUp`, `Actor_Grabbed`, `func_8004B7D8` | NON_MATCHING: store order of `D_800BCC80` and `rot_num` (4 insns) | `ModelActor_DrawSkinned` (tentative) |
| `func_8003F874` | sets `D_800B5AB0` (RGBA16 texture repeat count − 1 for mode-2 conversion) | `Mojo_LoadLevel`, `actor_type_load`, `Game_LoadSharedResources`, `func_8000CBF8` and 7 more | matching | — |
| `ModelActor_Destroy` | destroy: free node matrices, `ska_anim_free`, free anim, `Obj_Free` | `ModelActor_Create` (as `destroy`), `Iolaus_Destroy` | matching | `ModelActor_Destroy` (tentative) |
| `ModelActor_Create` | create a model actor for model slot at (x, y, z) | about 45 (creators, `Mojo_LoadLevel`) | matching | `ModelActor_Create` (tentative) |
| `ModelActor_AnimLoop` | advance looping animation; 1 on wrap | about 60 | matching | `ModelActor_AnimLoop` (tentative) |
| `ModelActor_AnimOnce` | advance one-shot animation, stop on last frame; 1 at end | about 60 | matching | `ModelActor_AnimOnce` (tentative) |
| `func_8003FB64` | set animation to fraction `t` of its length | `Hercules_Update` | NON_MATCHING: ROM converts the frame count to float twice | `ModelActor_AnimSetFraction` (tentative) |
| `func_8003FC00` | set animation to `value`'s position in `[lo, hi]` | `Serena_Update` | NON_MATCHING: same double conversion, clamp branch layout | — |
| `ModelActor_SetAnim` | start animation unless playing (double speed for `unk_88 + 0xC0`, model 9 blends 8 frames) | about 140 | matching | `ModelActor_SetAnim` (tentative) |
| `func_8003FD98` | start animation from 0 without blend unless playing | 36 | matching | — |
| `ModelActor_RestartAnim` | restart animation from 0 | 34 | matching | `ModelActor_RestartAnim` (tentative) |
| `func_8003FED4` | rewind the current animation | `func_8000E438` | matching | — |
| `func_8003FF54` | switch animation keeping the time | 13 | matching | — |
| `func_80040014` | switch animation at time + offset with blend | 5 | matching | — |
| `func_800400D8` | start animation at a time with blend | 8 | matching | — |
| `Model_Convert` | RSP model → display list (modes 0/1) | `func_8001B068`, `func_8001B828` | NON_MATCHING: readable GBI-macro version (0xF98 vs 0x103C bytes) | `Model_Convert` (tentative) |
| `Model_ConvertMode2` | RSP model → display list (mode 2) | same | NON_MATCHING (0xCF8 vs 0xE44 bytes) | `Model_ConvertMode2` (tentative) |
| `func_80042004` | returns its display-list argument (empty hook called with texture flag bit 2) | `Model_Convert` | matching | — |
| `Obj_OutsideCameraBox` | camera-space position into `obj->pos`; 1 when any coordinate is beyond `range` | `ModelActor_Draw` | matching | `Obj_OutsideCameraBox` (tentative) |

`ModelActor_Draw` per model slot (`unk_10`), fade between `near` and `near + 1300` of camera
distance `unk_B0` (alpha `unk_18`; first a frame in update pass 3), cull beyond (frees node
matrices): 1-5 3000 (the player instead: `Obj_OutsideCameraBox(10000)`, blink with `D_800C818C`, fade by
`Obj_Distance` distance 5000..8000 when `D_800BDB2C == -50`), 10-13 5000, 14-19 `unk_64`
(19: no fade during animation 0x113), 20 3000, 21/23-32 2200, 22 none, 33 3000, 35/37 2400, 36
1600, 38 6500, 39-48 2200 (42 only when `unk_78`; 39 casts no shadow), 9/51/default: box cull
30000 / 26000 / 20000, 121 none. Exported node indices (model matrix table): player 1/2 nodes
2, 1 → `D_800BCD04`, `D_800BD354`, and after placing 2, 1, 0 → `D_800BDB28`, `D_800BCC54`,
`D_800BDD40`; player 3/4 node 28 → `D_800BD2E8`; 6 → `D_800BD460`, `D_800BDAC0`, `D_800BDD54`;
9 → `D_800C81AC`; 10-12 → `D_800BDCE8`; held items as in `func_8003F3F4`; model 0x79 copies
nodes `D_800BD368`/`D_800C8198` to `D_800BD300`/`D_800C8130`.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| TU `src/game/model` | `src/game/model` | tentative | model actor create/destroy/draw, animation API, RSP model converter (strings above) |
| `CheckRdramAddr` | `CheckRdramAddr` | tentative | `below 0x%x` / `above 0x%x`, bounds 0x80000000/0x80400000 |
| `SkaAnim_Create` | `SkaAnim_Create` | tentative | malloc(0x60) + `ska_anim_init` |
| `ModelActor_Destroy` | `ModelActor_Destroy` | tentative | installed as `destroy` by the creator; frees the actor's buffers |
| `ModelActor_Create` | `ModelActor_Create` | tentative | `Obj_Create` + `ModelActor_Draw` as update |
| `ModelActor_AnimLoop` | `ModelActor_AnimLoop` | tentative | advances, returns wrap |
| `ModelActor_AnimOnce` | `ModelActor_AnimOnce` | tentative | advances, clamps, returns end |
| `ModelActor_SetAnim` | `ModelActor_SetAnim` | tentative | `ska_load` of `Resource_GetSka(anim)` unless current |
| `ModelActor_RestartAnim` | `ModelActor_RestartAnim` | tentative | always reloads at frame 0 |
| `Model_Convert` | `Model_Convert` | tentative | `wrong rsp vers`, `BAD RSP COMMAND2`, emits F3DEX2 |
| `Model_ConvertMode2` | `Model_ConvertMode2` | tentative | `BAD RSP COMMAND3`, mode 2 in `func_8001B068` |
| `Obj_OutsideCameraBox` | `Obj_OutsideCameraBox` | tentative | `Mtx3_MulVec` by the camera rotation, `fabsf` against range |
| `gModelTriCount` | `gModelTriCount` | tentative | reset per conversion, += 1/2 per triangle command, stored to `D_800F78A0[slot]` |

## Proposed atlas changes

- **Prototype changes made in `tu_3E260.h`** (own header): `Model_ConvertMode2(s32 slot,
  Unk_8001B5A4 *model, u8 *dl)` — it reads the display list start from `$a2`; both resource
  callers leave `(u8 *)model + size` in `$a2` (set for the `gModelSlotDL` store). The
  `NON_MATCHING` bodies in `src/game/resource.c` (lines 248, 428) must pass `(u8 *)model + size`
  as third argument. `func_800400D8`/`func_80040014` last parameter is `f32 blend` (passed on to
  `ska_anim_blend`; the one C caller passes 0). `func_80042004` is `Gfx *(Gfx *, s32)`.
- `Object` (pad splits only, made): `unk_A8` (s32, animation), `unk_178` (`Unk_80042120 *`),
  `unk_188` (`Mtx *`, node matrices), `pad_18C[4]`. **Not made (existing fields):** `unk_AC` is an
  `s32 *` (index into `D_800BDEA8`, e.g. `&D_800BDD40`), read as `*(s32 *)obj->unk_AC` here (and in
  tu_13540 for `unk_30`); `unk_88` holds the owner `Object *` for type 0x20 objects.
- `Unk_8001B5A4` (not made): `vertices` → `Vtx *`, `nodes` → `Unk_800411C0 *`, `textures` →
  `Unk_80040184 *`; `unk_08` is the display-list count (`#dls=%d`); `unk_24` the skeleton scale
  (copied into `Unk_800449F8.scale`); `unk_0E` the root node (`Model_BuildNodeMatrices` with node -1).
- New types in `types/unknown.h` (made): `Unk_800449F8` (node transform: scale, translation,
  rotation; 0x24), `Unk_80042120` (skeletal animation state, 0x60: `ska` +0x00, `model` +0x10,
  `frame` +0x1C, `pose` +0x20), `Unk_800411C0` (model node, 0x28), `Unk_80040184` (model texture
  entry, 0xC). **The ska worker (src/game/ska) may define the first two too; merge into one.**
- `ska.h` (made): prototypes for `ska_anim_init`, `ska_anim_free`, `ska_anim_blend(anim, f32
  blend)`, `ska_load`, `ska_anim_set_time(anim, f32 frame)`, `Model_BuildNodeMatrices(model, pose, node, xf,
  f32 (*rot)[3], Mtx *out)` (6 arguments; `rot` NULL = `sIdentity3`).
- `resource.h` (made): `extern s32 gModelSlotRsc[0x267]`. Worth adding there too: `D_800F2F10`,
  `D_800F4BE8` (`s32 [0x267][3]` bbox max/min), `D_800F78A0` (triangle count), `D_800F95B0`
  (vertices; `src/game/resource.c` declares it `s32`, collision.c and this TU `Vtx *`).
- Globals declared locally here that other TUs also use (candidates for `tu_0A450.h` or the
  owner's header): `D_800BCC80`, `D_800BDCE4` (held-item node matrix indices), `D_800BD354`,
  `D_800BC9E8` (`Mtx`), `gItemModelActors` (`Object *[]`), `gShadowObjects` (`Object *[]`, shadow
  queue), `D_800BD9DC`, `D_800BDB2C`, `D_800BCD04`, `D_800BD2E8`, `D_800BD460`, `D_800BDAC0`,
  `D_800BDD54`.
- `docs/resources.md` "model": command 6 format and texture formats as in the summary.

Line for `docs/version_diffs.md`: none (no differences).

## Toolchain / matching notes

- `*(D_800BDEA8[i] + gDisplayListIndex)` gives the ROM's `(i * 128 + j * 64) + base` address
  order (struct copy into or out of the model matrix table); `D_800BDEA8[i][j]` gives
  `(i * 128 + base) + j * 64` here (`func_8003EF08` matches with it).
- A float constant argument chosen by a test (`ModelActor_SetAnim`: 8.0f or 0.0f) is two calls in
  an if/else: the ROM builds the constant in `$a1` with `lui` and shares one `jal`.
- `ModelActor_AnimLoop`/`ModelActor_AnimOnce`: the step `obj->unk_194` is converted before the NULL test and
  scaled in three statements (`step = step / 256.0; step = step * gDeltaTime; step = step /
  0.03;`) for the double/float conversions; `frame = anim->frame; frame = frame + step;` for the
  register choice; the `unk_124` store and `return` are written in both branches.
- `func_8003F3F4`: `D_800BCC80 = rot_num++;` gives the registers, but the ROM stores
  `D_800BCC80` before `rot_num` (two statements store in that order but swap registers).
- `func_8003FB64`/`func_8003FC00`: the ROM converts `frame count - 1` to float twice (once for
  the multiply, once for the compare); every C form tried is CSE'd into one conversion.
- Segment 1 (`0xDB060004`), not 6: `gSPSegment(dl, 1, …)`.
