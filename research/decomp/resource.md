# src/game/core/resource — resource table, model/ska slots, sectors, texture bank (RESOURCE.c)

## Summary

`D:/Dev/Hercules/RESOURCE.c` (`__FILE__` in `rsc_get_data`, line 331). The TU keeps the table of
loaded resources (resource ID = archive entry index, `docs/resources.md`), the allocation tag used
by the heap, the model slots (RSP models converted to display lists), the animation (ska) slots,
the level texture bank, and loads level sectors from `#` models.

- Resource table `gResources`: 0x8B6 × `ResourceSlot {void *data; s32 size; s32 tag}`, indexed by
  resource ID. Filled by `Resource_SetLoaded` (called from `Rsc_Read`, the archive reader in
  `src/game/core/rsc`, after inflating), so `Resource_Read` (size via `Rsc_GetSize`, `malloc`,
  `Rsc_Read`) need not store anything itself. `tag` = `gAllocTag` at load time;
  `Resource_FreeTag(tag)` frees the resources with that tag and then `Heap_FreeTag(tag)`.
- Allocation tag `gAllocTag` (`.data`): set by `SetAllocTag` (27 callers: level/dialog/front-end
  setup), read by `GetAllocTag`; `Heap_Alloc` stores it in each block header.
- Model slots (0x267): `gModelSlotRsc[slot]` resource ID, `gModelSlotDL[slot]` display list (`Gfx *`,
  right after the model file in the same heap block; `ModelSlot_GetDL` returns it and callers store it
  at object `+0x17C`), and per-slot data copied when a slot is instanced: `gModelSlotVtx`,
  `gModelSlotBoundsMin[3]`, `gModelSlotBoundsMax[3]`, `gModelSlotTriBounds`, `gModelSlotTris`, `gModelSlotTriCount` (set by the converters
  `Model_Convert`/`Model_ConvertMode2` in `src/game/gfx/model`; `gModelSlotTriCount[slot]` sizes the two optional
  buffers `gModelSlotTriBounds` (4 bytes each) and `gModelSlotTris` (8 bytes each) filled by `Geom_BuildModelTris`).
  Loading a resource that is already loaded copies the slot that holds it ("Instancing failed on
  file: %d" if none does). A fresh load mallocs `size + extra` (`extra` = `0x1C00`, or
  `(size/1024 + 5) KB` for files of 2 KB and more), converts the command stream into a display list
  placed after the 64-byte-aligned file ("RSP decode exceeds available memory" if it overruns
  `extra`), and shrinks the block (`Heap_Shrink`); `gModelBytes` accumulates the bytes kept.
  `ModelSlot_LoadWithGeom` additionally moves the display list down over the (no longer needed) command
  stream and can reserve the `gModelSlotTriBounds`/`gModelSlotTris` buffers.
- Ska slots `gSkaSlots[slot]` (16 bytes each, 380 slots in `.data` up to `0x800ADEB8`): word 0 =
  ska resource ID, word 3 = `Resource_LoadSka`'s third argument.
- Texture bank: `TexBank_Set(id)` keeps `rsc_get_data(id)` in `gTexBank` and adds the resource size
  to `gTexBankBytes`; `TexBank_Get(i)` = bank + (word `i+1` rounded down to 4) — the bank starts with a
  table of byte offsets.
- Sectors (`gSectors`, 24 bytes each, in `src/game/world/game`'s `.bss`; `gSectorMax` is the last valid
  index, bound `gSectorMax + 1`): `Sector_Load(sector, id, arg)` loads a `#` model, checks version
  `0x103` ("wrong rsp vers. Need:%d Is:%d"), relocates the header offsets, and builds a closed
  polygon of `(x, z)` points: point `i` is the vertex whose color byte 0 (`Vtx.cn[0]`) is `i`
  ("Sector[%d] pt %d not found!"); point 0's `cn[1]`/`cn[2]` give the sector number (`+0x00`, 999
  until set) and `+0x0C`, point 1's `cn[1]` gives `+0x10` (-1 when 0). `Sector_Translate` translates
  a sector's points ("Sector out of range:%d"). Both are called only from `Mojo_LoadLevel`.
- `gTexList` (`.data`, 8 bytes, zero): read as `[i][0]` (resource ID → `rsc_get_data`,
  `TexList_GetData`) and `[i][1] & 7` (`TexList_GetRenderClass`) with a variable index by `DlConv_TexRGBA32`,
  `DlConv_TexRGBA16`, `DlConv_TexRenderMode`; the next word is already `gAllocTag`, so only index 0 lies in this
  table. Purpose unknown.
- `.rodata`: `"NULL guid(%d) %s %d"`, `"D:/Dev/Hercules/RESOURCE.c"` (rsc_get_data);
  `sInstancingFailedFmt` `"Instancing failed on file: %d"` and `sRspDecodeNoMemMsg` `"RSP decode exceeds available
  memory"` (both shared by `ModelSlot_LoadWithGeom`/`ModelSlot_Load`, now named `static const char[]` in C);
  `"Sector out of range:%d\n"` (`Sector_Translate`); `"wrong rsp vers..."`, `"Sector[%d] pt %d not
  found!\n"` and 4 bytes of zero padding (`Sector_Load`'s asm).

## Functions (ROM order)

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `ModelSlots_Clear` | `memset` 0 of `gModelSlotDL` and `gModelSlotRsc` (0x99C bytes each) | `Game_Reinit` | matching | `ModelSlots_Clear` (tentative) |
| `Resource_LoadModel` | `ModelSlot_Load(slot, id, 0, 0, 1)`, returns 1 | 12 (actor/level loaders) | matching | (keep) |
| `Resource_LoadSka` | ska slot = `Resource_Load(id)`, word 3 = arg2; returns 1 | 13 | matching | (keep) |
| `Resource_GetSka` | `rsc_get_data` of a ska slot | 7 in `src/game/gfx/model` (`ModelActor_SetAnim`…`ModelActor_SetAnimAt`) | matching | `Resource_GetSka` (tentative) |
| `Resource_Read` | size, `malloc`, read+inflate (`Rsc_Read`), returns data and size | `Resource_Load` | matching | `Resource_Read` (tentative) |
| `Resource_SetLoaded` | stores data/size/`gAllocTag` in the resource table | `Rsc_Read` | matching | `Resource_SetLoaded` (tentative) |
| `Resource_Free` | frees one resource, clears data and tag | `DisplayDialog`, `StoryPicture_Update`, 3 more | matching | `Resource_Free` (tentative) |
| `SetAllocTag` | `gAllocTag = tag` | 27 | matching | `SetAllocTag` (tentative) |
| `GetAllocTag` | returns `gAllocTag` | 9 | matching | `GetAllocTag` (tentative) |
| `Resource_FreeTag` | frees every resource with `tag`, then `Heap_FreeTag(tag)` | 20 | matching | `Resource_FreeTag` (tentative) |
| `Resource_FreeAll` | frees every resource | `Game_Reset` | matching | `Resource_FreeAll` (tentative) |
| `Resource_Init` | zeroes the resource table | `Memory_Init` (MEMORY.c init) | matching | `Resource_Init` (tentative) |
| `Resource_Load` | loads unless loaded; returns `id` | 26 | matching | (keep) |
| `Resource_GetLoaded` | data pointer of a resource or NULL (used as "is loaded") | `ModelSlot_LoadWithGeom`, `ModelSlot_Load` | matching | `Resource_GetLoaded` (tentative) |
| `rsc_get_data` | data pointer; fatal `NULL guid` if `id < 0` or not loaded | many | matching | `Resource_GetData` (named: RESOURCE.c string) — optional |
| `Resource_GetSize` | size of a resource | `TexBank_Set` | matching | `Resource_GetSize` (tentative) |
| `TexList_GetRenderClass` | `gTexList[i][1] & 7` | `DlConv_TexRenderMode` | matching | — |
| `ModelSlot_GetDL` | display list of a model slot | `TargetMarker_Update`, `Obj_CreateModel`, `ModelActor_Create` (store at object `+0x17C`) | matching | `ModelSlot_GetDL` (tentative) |
| `func_8001B010` | empty | `Area_Leave` | matching | — |
| `Resource_LoadModelMode0` | `ModelSlot_Load(slot, id, a2, a3, 0)` | 16 | matching | — |
| `TexList_GetData` | `rsc_get_data(gTexList[i][0])` | `DlConv_TexRGBA32`, `DlConv_TexRGBA16`, `DlConv_TexRenderMode` | matching | — |
| `ModelSlot_LoadWithGeom` | model slot load with display-list compaction and optional `gModelSlotTriBounds`/`gModelSlotTris` buffers (6th arg) | `Mojo_LoadLevel`, `Game_LoadSharedResources`, `CollapsingHut_Create`, `Mnem_Create` | matching (all 4) | `ModelSlot_LoadWithGeom` (tentative) |
| `Sector_Translate` | translates sector points by (dx, dz) | `Mojo_LoadLevel` | matching | `Sector_Translate` (tentative) |
| `Sector_Load` | loads a sector polygon from a `#` model | `Mojo_LoadLevel` | matching: the vertex-0/1 handling is `if (i == 0) ... else if (i == 1)` (a `switch` lays the blocks out differently and loses the ROM's second pointer register), the found test `if (!found) error; else found = FALSE;` | `Sector_Load` (tentative) |
| `ModelSlot_Load` | model slot load (convert, shrink); returns early if the slot already holds `id` | `Resource_LoadModel`, `Resource_LoadModelMode0` | matching (all 4) | `ModelSlot_Load` (tentative) |
| `TexBank_Set` | current texture bank = resource data; adds its size to `gTexBankBytes` | `Mojo_LoadLevel` | matching | (keep) |
| `TexBank_Get` | entry `i` of the bank | `Model_Convert`, `Model_ConvertMode2` | matching | (keep) |

All 27 functions match. All four versions
build OK; no function of this TU differs between versions (`research/version_map/us_*.tsv`: all
`same`), so no `#if` and no `docs/version_diffs.md` line.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `ModelSlots_Clear` | `ModelSlots_Clear` | tentative | clears the model slot ID and display-list tables |
| `Resource_GetSka` | `Resource_GetSka` | tentative | `rsc_get_data` of the ska slot set by `Resource_LoadSka` |
| `Resource_Read` | `Resource_Read` | tentative | size + malloc + archive read |
| `Resource_SetLoaded` | `Resource_SetLoaded` | tentative | fills the table entry, called by the archive reader |
| `Resource_Free` | `Resource_Free` | tentative | frees one entry |
| `SetAllocTag` | `SetAllocTag` | tentative | writes `gAllocTag` |
| `GetAllocTag` | `GetAllocTag` | tentative | reads `gAllocTag` |
| `Resource_FreeTag` | `Resource_FreeTag` | tentative | frees entries with the tag + `Heap_FreeTag` |
| `Resource_FreeAll` | `Resource_FreeAll` | tentative | frees every entry |
| `Resource_Init` | `Resource_Init` | tentative | zeroes the table at memory init |
| `Resource_GetLoaded` | `Resource_GetLoaded` | tentative | data or NULL, used as a loaded test |
| `Resource_GetSize` | `Resource_GetSize` | tentative | returns the entry size |
| `ModelSlot_GetDL` | `ModelSlot_GetDL` | tentative | returns `gModelSlotDL[slot]`, stored at object `+0x17C` |
| `Sector_Translate` | `Sector_Translate` | tentative | "Sector out of range" + adds dx/dz to every point |
| `Sector_Load` | `Sector_Load` | tentative | "Sector[%d] pt %d not found!" |
| `gResources` | `gResources` | tentative | resource table |
| `gModelSlotRsc` | `gModelSlotRsc` | tentative | resource ID per model slot |
| `gModelSlotDL` | `gModelSlotDL` | tentative | display list per model slot |
| `gTexBank` | `gTexBank` | tentative | `TexBank_Set`/`TexBank_Get` |
| `gTexBankBytes` | `gTexBankBytes` | tentative | sum of texture bank sizes |
| `gModelBytes` | `gModelBytes` | tentative | sum of kept model buffer sizes |
| `gSkaSlots` | `gSkaSlots` | tentative | ska slot table |
| `gSectors` | `gSectors` | tentative | sector table (also used by `ObjectisInSector`) |
| `gSectorMax` | `gSectorMax` | tentative | last valid sector index |

The `gResources+0x4`/`gResources+0x8`, `gSkaSlots+0xC`, `D_800ADEBC`, `gModelSlotBoundsMax+0x4`/`F18`,
`gModelSlotBoundsMin+0x4`/`F0`, `D_800BD6CC`…`D_800BD6DC` labels are fields of the arrays above (other
`INCLUDE_ASM` code still references some of them by label).

## Proposed atlas changes

- New types added to `include/types/`: `ResourceSlot` (resource table entry, 0xC), `Sector`
  (sector, 0x18), `ModelHeader` (RSP model header, 0x28, from `docs/resources.md`; descriptive names
  could be `RscEntry`, `Sector`, `RspModel` once accepted).
- `tu_0A450.h`: added `extern s32 gSectorMax;` and `extern Sector gSectors[];`.
- Sizes: `gResources` 0x6888 (0x8B6 × 0xC); `gModelSlotRsc`, `gModelSlotDL`, `gModelSlotVtx`, `gModelSlotTriBounds`,
  `gModelSlotTris`, `gModelSlotTriCount` 0x99C (0x267 × 4); `gModelSlotBoundsMax` 0x1CD4 and `gModelSlotBoundsMin` 0x1CD4
  (0x267 × 12); `gSkaSlots` 0x17C0 (380 × 16); `gSectors` element 0x18.
- `Object` (`types/object.h`): `+0x17C` holds the model display list from `ModelSlot_GetDL`
  (`Gfx *`), if that range is still a pad.

## Other headers touched

- `src/game/core/rsc.h` (new here): `Rsc_Read(s32 id, void *dst)`,
  `Rsc_GetSize(s32 id)` (the rest of that TU's prototypes were added with it).
- `src/game/gfx/model.h` (new): `u8 *Model_Convert(s32 slot, ModelHeader *model, u8 *dl)`,
  `u8 *Model_ConvertMode2(s32 slot, ModelHeader *model)`.
- `src/game/world/geometry.h` (new): `void Geom_BuildModelTris(ModelHeader *model, u8 *, u8 *)`.

## Toolchain / matching notes

- A string literal in a C function that follows `INCLUDE_ASM` landed in `.text`: cc1n64 believed it
  was still in `.rodata` (last output: the `static const char[]` strings) while the inline asm had
  switched to `.text`, so it emitted no section change. Fixed by placing the static strings before a
  C function (`Resource_GetSize`), so the compiler's section state is `.text` when `INCLUDE_ASM`
  follows. Worth a line in `docs/compiler.md`: after a file-scope `static const` definition, the
  next thing should be a C function, not `INCLUDE_ASM`.
- `ModelSlot_LoadWithGeom`/`ModelSlot_Load`: unused 0x20-byte locals (`u8 unused[0x20]`) reproduce the 0x58
  frames; `from = -1` goes inside the "already loaded" branch; `Heap_Shrink(model, end - model)` with
  the size re-derived for the counter; the mode dispatch is a `switch` (`case 0: case 1: default:` /
  `case 2:`), which gives the ROM's `bltz`/`slti`/`beq` tree. Remaining: the stored
  `model + size` goes to `$v0` instead of `$a2` (tried a local, casts, a reused parameter, arm
  order).
- `Sector_Load`: `count = vtxCount + 1` with both loops bounded by `count - 1` (CSE reduces the
  guards to `vtxCount`, as in the ROM); relocation order textures, commands, vertices, nodes;
  `case 1` before `case 0`; `!= 0` test for the `-1` default (this keeps `-1` in `$fp` and spills
  `verts`, as in the ROM). Remaining: the ROM inner loop has the vertex pointer in `$a1` and a copy
  in `$v1`, incremented at the end; `vtx = p++` gets the copy but increments early, `&verts[j]`
  gets no copy.
- `TexBank_Get`: `bank + (bank[i + 1] >> 2)` on an `s32 *` gives the `sra`/`sll` pair.

## Identification pass (data)

- The model slot tables are declared once in `resource.h` with their real types (as used by
  model/geometry/collision/ska): `gModelSlotBoundsMax`/`gModelSlotBoundsMin` `s32[0x267][3]` bounds max/min,
  `gModelSlotTris` `GeomTri *[]` collision triangles, `gModelSlotTriCount` triangle count, `gModelSlotTriBounds`
  `s8 (*[])[4]` triangle x/z bounds, `gModelSlotVtx` `Vtx *[]`. Proposed names `gModelSlotBoundsMax/Min`,
  `gModelSlotTris`, `gModelSlotTriCount`, `gModelSlotTriBounds`, `gModelSlotVtx`.
- With these types `ModelSlot_LoadWithGeom` and `ModelSlot_Load` match in all four versions (no longer
  `NON_MATCHING`). Proposed names `ModelSlot_LoadWithGeom` / `ModelSlot_Load` (tentative).
- `ResourceSlot` → `ResourceSlot` (data/size/tag per resource ID).
- `gTexList` (texture list read by `TexList_GetRenderClass`/`TexList_GetData`, tu_11E80) holds one zero entry
  in `.data`; not named.

## Naming pass (remaining placeholders)

- `TexList_GetRenderClass` (tentative): `gTexList[i][1] & 7`. Only caller the
  dead converter `DlConv_TexRenderMode` (dlconv), which uses the result 0/1/2 to pick
  `G_RM_AA_ZB_OPA_SURF` / `G_RM_AA_ZB_TEX_EDGE` / `G_RM_AA_ZB_XLU_SURF` for the texture just loaded.
  Dead code (no caller of the converters in any version); `gTexList` holds a single zero entry.
- `func_8001B010` (kept): empty; only caller `Area_Leave` (between the HUD item reset and
  `Level_DestroyObjects(gCurrentArea)`). No effect, no string: nothing to name it by.
- `Resource_LoadModelMode0` (tentative): `ModelSlot_Load(slot, id, arg2, arg3, 0)`,
  no return value. ~100 callers (game, level, mojo, effects, hercules), all with `arg2 = arg3 = 0`
  (both unused by `ModelSlot_Load`). `Resource_LoadModel` is the same with mode 1 and returns TRUE;
  `ModelSlot_Load` converts modes 0 and 1 identically (`Model_Convert`), so the two loaders behave
  the same.
- `TexList_GetData` (tentative): `rsc_get_data(gTexList[i][0])`; the result is
  loaded with `gDPLoadTextureBlock` as a 32x32 RGBA texture by `DlConv_TexRGBA32`, `DlConv_TexRGBA16`,
  `DlConv_TexRenderMode` (dlconv, dead). With these two names `gTexList` would be `gTexList`
  (`{resource ID, render class}` pairs).
