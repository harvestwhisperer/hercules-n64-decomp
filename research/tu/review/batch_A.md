# TU cut review, batch A

TUs: `tu_08C90`, `tu_0A450`, `memory`, `tu_11E80`, `tu_13540` (context: `tu_09BD0`, hand-written libsn asm).
All `open ro ok` candidates have gap 0 in every version (`game_text.tsv`), so every judgement below rests on
content, call graph and .data/.rodata evidence, not padding.

## lib/libsn/src/host_io (us 8C90-9BD0)

**Purpose.** This is the C half of the SN libsn debug stub, not game code. It contains:
- interrupt save/restore through `tu_09BD0`'s getsr/setsr: `host_lock`, `host_unlock`
- PI-safe word write/read with a PI busy-wait: `80F8`, `8130`
- a busy delay on the first .bss word `spin_count`: `816C`
- byte and block copy/fill between RAM and the dev-cart window `0xB1FE0000`/`0xB1FF0000`: `81B4`…`8650`
- region transfer driven by the address-range table `host_mem_map` (the first .data label): `86C4`
- stub init, which installs the exception vector via `host_install_vectors`: `8874`
- the debugger command loop, called from the asm exception handler `host_exc_handler`. It owns the first .rodata label, `jtbl_80000440`: `88E0`
- host call (writes `0xB1FFFFE0..EC` and polls): `8B0C`
- private strlen: `8BE0`
- host file API with command codes 0x101…0x707: `8C00`…`8F60`

No game code calls anything in `tu_08C90`/`tu_09BD0`. The only entry points are the vector installed by `tu_09BD0`. So the whole block was linked explicitly, not pulled from an archive by references.

```
lib/libsn/src/host_io host_lock candidate libsn C part (host I/O, debug monitor); no cut
```

**Cuts.** None proposed. The `ro ok` candidates:
- `pi_read32`: reject. This is the PI read paired with the write `80F8`, which is `no`, so the cut would split the read/write pair.
- `ram_poke_u8`: reject. It sits in the middle of the byte-copy family; its only caller is `830C`, which follows it.
- `cart_poke_u8`: reject. This "PI-write helpers" boundary would separate the write helpers from the read helpers, and both feed the same `86C4`.
- `cart_copy_bytes`: reject. Its only caller is `86C4`, which follows it; it reads as a static helper inside the same file.
- `host_monitor_service`: reject (low). The only reason for a cut here is that it holds the first rodata. It uses `80F8`, `8130` and `816C` from before.
- `host_strlen`: **alternative, low confidence.** It would start a "PC file I/O" object: the private strlen plus PCinit…PClseek, all unreferenced. The functions form a clean API family, and the private strlen suggests a self-contained file. But there is no second kind of evidence: no .data, .bss or rodata of its own, and no strings. Default is no cut.
- `host_connect`: reject. It would leave `8BE0`, whose only callers are `8C4C`/`8CDC`, in the previous object.
- `host_fseek`: reject. PClseek is the same pattern as its siblings; `8DD4`/`8E98` before it are `no`.

**Coordinator note.** This TU (and `tu_09BD0`) should probably move to `lib/libsn/src/...` with category `lib` rather than staying in `src/game/`. Supporting this: its .data/.bss/.rodata are the first of their sections, and no game code calls it.

**Name suggestions** (SN libsn API, as known from SN's PSX libsn; command codes are sequential and argument shapes match):
| func | suggestion | evidence |
|---|---|---|
| host_connect | `PCinit` | host cmd 0x101, no args |
| host_fopen | `PCopen` | cmd 0x202, (name, mode); name copied to host buffer with strlen |
| host_fcreate | `PCcreat` | cmd 0x303, (name, mode) |
| host_fclose | `PCclose` | cmd 0x404, (fd) |
| host_fread | `PCread` | cmd 0x505, (fd, buf, len), 0x8000-byte chunks copied from host buffer |
| host_fwrite | `PCwrite` | cmd 0x606, (fd, buf, len), copies to host buffer first |
| host_fseek | `PClseek` | cmd 0x707, (fd, offset, mode) |

These names need libsn source/header confirmation before `atlas.py rename`. Use descriptive notes for the rest. `8BE0` is a strlen clone (keep it static/private).

## src/game/world/game (us A450-11C70)

**Purpose.** Game-session/level manager, about 30 KB:
- player setup: `Area_Enter` "Unknown player type:%d"; `Player_Switch` "Unknown player idx free/set:%d"
- game init: `Game_Start`
- in-game HUD: `Hud_Update` "Time Left: ", registered as a task callback by `Hud_Create`; bar helpers `A570`/`A724`/`A8E8`
- level display-list naming: `Area_MakeDialogNames` builds "DLROOM_%d_%d", "DLV%s_%d", "DLCHEST_%s_%d"
- object position save/restore helpers: `B6C8`/`B6FC`/`B75C`, used by about 20 TUs

```
src/game/world/game DelayLoop candidate pad; no cut
```

**Cuts.** None (medium-high confidence). Only 2 of 68 functions are aligned in all versions.
- `Hud_Update`: reject. Its helpers `A724` and `A8E8` (`no` cuts, so they share an object with `A570`) are called only by `AA30`. They are textbook static helpers placed before their caller, so they belong to `AA30`'s file.
- `Hud_DrawHealthBar`: reject. The code before and after it is cross-linked by single-caller helpers:
  - `Hud_Create` is called only by `A418`.
  - `Area_MakeDialogNames`, `F0D8`, `F208` and `F264` are called only by `9F54`.
  - `Breakables_LoadModels` is called only by `99A8`; `CAC8` is called by `99A8`/`10938`.
  - `DelayLoop` is called by `C1B4`/`DB3C`/`F0D8`/`10938`.

  A cut would force all of these to be cross-file globals.

**Names** (suggestions): keep placeholders. The strings give only partial roles (player setup, HUD); none names a function. Possible notes: `Hud_Update` "HUD draw (Time Left)"; `Area_MakeDialogNames` "build DLROOM/DLV/DLCHEST names".

## src/game/core/memory (us 11C70-11E80, MEMORY.c)

**Purpose.** Per-frame dynamic vertex stack and buffers. The vertex index is `gDynVtxTop` (max 0x400). The functions:
- `DynVtx_Begin`: room check, "USING TOO MANY VERTICIES"
- `DynVtx_Commit`: allocate, "Dynamic Vertex stack overrun … MEMORY.c"
- `Memory_Init`: allocates two 0x18000 buffers via `malloc` into `gDisplayListLimits..E4`
- `Memory_BeginFrame`: per-frame reset of the vertex stack, of `gDynVtxFrameBase..F4`/`D_800CCB70..78`, and of rot_num `rot_num` ("rot_num overflow")

```
src/game/core/memory DynVtx_Begin candidate pad MEMORY.c __FILE__ string (DynVtx_Commit); no cut
```

**Cuts.** None (high confidence).
- `Memory_Init`: reject. `111A8` (`no`, so it would go with `11120`) resets `gDynVtxTop` and `gDynVtxFrameBase`, the exact state of `11070`/`110C4`. The .bss cluster `gDisplayListLimits–D_800CC1F4` is shared by `11070`, `11120` and `111A8`, and its rodata `D_80000C70` sits right after the MEMORY.c strings.

**Note.** `gTexGenMode` (.data, between memory's `D_800A86C0` and tu_11E80's `sDlConvLightColors`) is used only by `RenderState_Set` in tu_13540. That is fine if it is a global defined in MEMORY.c or the tu_11E80 file. `owners.tsv` marks it as a conflict.

## src/game/gfx/dlconv (us 11E80-13540)

**Purpose.** Five structurally identical converters from a model command stream (u16 opcodes `0x70xx`) to F3DEX2 GBI. They emit `0x01` G_VTX, `0x05` G_TRI1 and `0x06` G_TRI2, plus `E200001C` othermode. Each has one jump table (`jtbl_80000C90…DD0`). None is referenced from code or data, so they are dead code linked in. `DlConv_LightColor` uses `sDlConvLightColors..8700`; three of them call `TexList_GetRenderClass`/`B038` (tu_1B7A0).

```
src/game/gfx/dlconv DlConv_LightColor candidate pad; no cut
```

**Cuts.** None (medium-high confidence).
- `DlConv_TexRenderMode`: reject. It is the 4th of five variants of the same routine, with the same switch skeleton, and its callee set matches `1176C`/`11B6C`. The 0x50-byte jump tables are naturally 16-aligned, so rodata says nothing.

## src/game/gfx/objdraw (us 13540-18AA0)

**Purpose.** 2D/3D draw primitives on the dynamic vertex stack. The `__FUNCTION__`-style messages name four of them:
- `DrawTrailEffect` "DrawTrailEffect() no more vtxs"
- `DrawScreenGourQuad` "DrawScreenGourQuad()"
- `Draw3DSprite` "Draw3DSprite()"
- `DrawGourBall` "DrawGourBall()"

Then comes render-state setup:
- `RenderState_Pack` packs render flags (called about 100 times from 19 TUs); `RenderState_Set` applies them as combine/othermode/texture DL commands
- `RenderState_Apply` resets the cached state

Then MATRIX.c (matrix pool `gRotMats`, count rot_num `rot_num`, max 0x140).

Correction to the brief/roadmap: the MATRIX.c users are `RotMat_LoadIdentity`, `RotMat_Load`, `RotMat_LoadObj` and `RotMat_LoadObjF`; there is no `func_8001724C`. All four pass "MAX NUMBER OF ROT_MATS EXCCEDED %d MAX=%d %s %d" (`sRotMatOverflowFmt`) and "D:/Dev/Hercules/MATRIX.c" (`sMatrixFileName`), with `__LINE__` 0x93, 0xCC, …, 0x1AB (monotonic). `string_xref.tsv` misses `sMatrixFileName` because splat emitted it as `.word`.

```
src/game/gfx/objdraw Obj_InViewRange candidate pad; Draw* primitives (DrawTrailEffect, DrawScreenGourQuad, Draw3DSprite, DrawGourBall)
src/game/gfx/renderstate RenderState_Apply candidate render-state setup; own .data run gCombineModes-sTexGenScale used only by 16A20/16B58
src/game/math/matrix func_80017120 candidate MATRIX.c __FILE__ (RotMat_LoadIdentity..80017A50); rodata starts 16-aligned at sRotMatOverflowFmt
```

**Cut at `func_80017120` → `src/game/math/matrix` (MATRIX.c): high confidence.**
- .rodata: the MATRIX.c labels start at `sRotMatOverflowFmt`, which is 16-aligned, directly after `DrawGourBall`'s last labels (`D_80000F54..F5C`). `sRotMatOverflowFmt`/`F94` are shared by all four MATRIX users, so they are one object.
- The first MATRIX user `17128` is `no`, so the object must start at or before it. `func_80017120` is an empty function (`jr ra; nop`) called only by `727C`/`751C`/`7A50`, i.e. a static stub of the MATRIX file.
- The functions before it (`17098`, `170E0`) are display-list helpers of the draw code, with callers `15A28` and tu_1FCA0.
- `__LINE__` 147 for the first error site leaves room for the includes plus the stub.
- The file ends at the TU end, `RotMat_Build` (float matrix → `Mtx` s15.16 conversion, guMtxF2L-like), which fits MATRIX.c.
- MATRIX has no .data of its own; it uses only the shared `gDisplayListIndex`.

**Cut at `RenderState_Apply` → `src/game/gfx/renderstate`: medium confidence.**
- .data: the run `gCombineModes–sTexGenScale` (combine-mode and othermode tables plus cached-state words initialised to −1) is used only by `16A20`/`16B58`. The preceding draw code (`12940..164B8`, about 13 KB) uses no .data at all. Words `D_800A8768–8794` (inside the region `owners.tsv` gives to tu_11E80's `D_800A8700`) look like more combine-mode entries of the same tables. That suggests this group's .data starts around `0x800A8760`, right after tu_11E80's.
- Call locality and subsystem:
  - `16A20` is called only by `16B58`, which directly follows it: a static helper at the head of its file.
  - The group (`16A20`, `16B0C`, `16B58`, `17098`, `170E0`) is a render-state API used by 19 TUs.
  - The functions before it are consumers (Draw*) that share the vertex-stack globals `gDynVtxTop`/`gDynVtx..DF` with MEMORY.c.
- Counter: the Draw* functions are the main in-TU callers of `16B58`, and there is no string or rodata to confirm the boundary.

**Rejected:** `RenderState_ClearPrimDepth` would split it from its twin `RenderState_SetPrimDepth` (`no`); both are set-prim-depth/othermode DL emitters with the same callers (`15A28`, tu_1FCA0:5 each).

**Name suggestions** (strings name the functions directly):
| func | suggestion | evidence |
|---|---|---|
| DrawTrailEffect | `DrawTrailEffect` | its own overflow message "DrawTrailEffect() no more vtxs" |
| DrawScreenGourQuad | `DrawScreenGourQuad` | "DrawScreenGourQuad() no more vtxs" |
| Draw3DSprite | `Draw3DSprite` | "Draw3DSprite() no more vtxs" |
| DrawGourBall | `DrawGourBall` | "DrawGourBall() no more vtxs" |
| rot_num | `rot_num` (or `gRotNum`) | "rot_num overflow" in memory `111A8`, which resets it; incremented/checked against 0x140 ("MAX NUMBER OF ROT_MATS") in MATRIX.c |
| gDynVtxTop | dynamic vertex stack index (note only) | "Dynamic Vertex stack overrun stack=%d max=%d" in `110C4` |
| func_80017120 | keep placeholder | empty stub, no evidence for a name |

The rodata typo "EXCCEDED" and "VERTICIES" are as in the ROM.
