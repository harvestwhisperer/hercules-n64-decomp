# src/game/world/geometry — collision triangles, candidate subset, segment intersection

## Summary

Builds per-model collision triangles when a model slot is loaded, gathers the triangles of solid
objects near a segment into a "subset" buffer, and intersects a segment with that subset.

- Strings: `"Subset buffer overflow"` (Geom_GatherSubset, at 4000 candidates), `"intersections array
  overflow!"` (Geom_IntersectSegment, at 128 hits), `"RSP decode error"` (Geom_BuildModelTris, unknown command in
  a model's command stream).
- **Triangles** (`GeomTri`, 8 bytes): `u16 v[3]` vertex indices with the lowest vertex (by y)
  first, `u16 flags`: 1 = floor (|normal y| >= 0.65 and normal y >= 0), 4 = wall (|normal y| < 0.65),
  0x8000 = hit (set by Geom_IntersectSegment with flag 2); bits 14-15 are cleared when built. Per triangle
  also 4 bytes of xz bounds `s8 {x min, x max, z min, z max}` in units of 128 (`>> 7` of the s16
  vertex coordinates). Both buffers belong to the model slot: `gModelSlotTris[slot]` and
  `gModelSlotTriBounds[slot]` (src/game/core/resource, reserved by `ModelSlot_LoadWithGeom` after the display list),
  counted by `gModelSlotTriCount[slot]`; vertices `gModelSlotVtx[slot]` (`Vtx`, `ob[]` read); slot bounding box
  `gModelSlotBoundsMin[slot]` (min) / `gModelSlotBoundsMax[slot]` (max), `s32[3]`.
- **Model command stream** (`ModelHeader.commands`, decoded by Geom_BuildModelTris): byte opcodes, 0xFF
  ends. 0: 3 bytes; 1: vertex load, 2 bytes, `cmd[1] & 0x3F` = vertex count (the following
  triangles index from the running sum of earlier loads); 2, 3: 6 bytes; 4: one triangle, 3 bytes,
  the 16-bit `cmd[1] << 8 | cmd[2]` holds three 5-bit vertex indices; 5: two triangles, 5 bytes;
  6: 8 bytes. Matches the display-list compaction in `ModelSlot_LoadWithGeom` (src/game/core/resource), which
  sizes the buffers from the same stream.
- **Subset** (`gGeomSubset`, `GeomCandidate[4000]`, count `gGeomSubsetCount`): `{Object *obj; u16 tri}`.
  Geom_GatherSubset walks the object pool (`Obj_First(0)`..`Obj_End(0)`) and takes objects with
  `unk_C0` 1 or -1, `type != 0` and both triangle buffers of model slot `obj->unk_10`; the segment
  box is made object-relative (`obj->unk_FC` = world position) and tested against the slot box
  (x, z) and then each triangle's xz bounds. It also keeps the world box of the segment in
  `gGeomSubsetMin` (min) / `gGeomSubsetMax` (max), `f32[3]` each.
- **Hits** (`gGeomHits`, `GeomHit[128]`, count `gGeomHitCount`): `{valid, start y - hit y (object
  space), unit normal, t, world point, object-space point, obj, tri}` (0x38 bytes). Geom_IntersectSegment
  tests each subset triangle: y-range reject using the lowest vertex, plane crossing from the front
  (`d0 >= 0 > d1`; flag 0x10 also from behind), `t` in [0, 1], then the point inside all three
  edges (`(edge x dir) . (p - v)` with the sign of the crossing). A segment end lying exactly on a
  vertex counts as a hit with `t` 0 or 1 without the plane test (the object-space point is then
  stale from an earlier triangle). Flags: 1 keep only the nearest hit (smallest `t`, stored in
  `gGeomHits[0]`; the count still counts every hit), 2 set triangle flag 0x8000 and count it in
  `gGeomMarkedCount`, 4 floors only, 8 no floors, 0x10 two-sided.
- Callers into the TU: `Geom_GatherSubset` from src/game/world/collision (`Obj_MoveAndLand`, `Collision_SegmentBlocked`,
  `Obj_CollideWalls`, which then read `gGeomSubset`/`gGeomSubsetCount` themselves) and src/game/gfx/ska
  `Shadow_Draw`; always with a third argument 1, which is unused. `Geom_CastDown` from
  `Shadow_Draw` (the object shadow, see object.md), which reads the hit's world y
  (`gGeomHits+0x1C` = `gGeomHits[0].pos.y`). `Geom_BuildModelTris` from `ModelSlot_LoadWithGeom`.
- Data owned: `.data` `gGeomSubsetCount` (subset count), `gGeomHitCount` (hit count), `gGeomMarkedCount` (marked
  count); the piece runs on to `0x800B5CEF` with 0x34 zero bytes, an identity 4x4 float matrix at
  `0x800B5CA0` and 0x10 zero bytes, none referenced from any code (an unused static, or mojo's data
  before its first label; not resolved). `.bss` `0x801466B0..0x8014FFCF`: subset (0x7D00), hits
  (0x1C00), box min/max (0x10 each). `.rodata` 0x80004170..0x8000420F: strings, the jump table
  `jtbl_800041A8` (still in Geom_BuildModelTris's asm) and float constants (100000.0, 0.01, 0.65, 1.0, -1.0).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Geom_GatherSubset` | gather subset triangles of solid objects near segment a-b; keep its box | collision `Obj_MoveAndLand`, `Collision_SegmentBlocked`, `Obj_CollideWalls`; ska `Shadow_Draw` | matching | `Geom_GatherSubset` (tentative) |
| `Geom_CastDown` | segment from pos 100000 units straight down, Geom_IntersectSegment | ska `Shadow_Draw` | matching | `Geom_CastDown` (tentative) |
| `Geom_BuildModelTris` | decode a model's command stream into collision triangles + bounds | resource `ModelSlot_LoadWithGeom` | matching | `Geom_BuildModelTris` (tentative) |
| `Geom_IntersectSegment` | segment-triangle intersection over the subset, hit records | `Geom_CastDown` | matching | `Geom_IntersectSegment` (tentative) |
| `Geom_InitTri` | fill one collision triangle: bounds, lowest-first order, floor/wall flags | `Geom_BuildModelTris` | matching | `Geom_InitTri` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Geom_GatherSubset` | `Geom_GatherSubset` | tentative | "Subset buffer overflow"; fills `gGeomSubset` |
| `Geom_CastDown` | `Geom_CastDown` | tentative | end point = pos - 100000 in y |
| `Geom_BuildModelTris` | `Geom_BuildModelTris` | tentative | "RSP decode error"; triangles from model commands |
| `Geom_IntersectSegment` | `Geom_IntersectSegment` | tentative | "intersections array overflow!" |
| `Geom_InitTri` | `Geom_InitTri` | tentative | behaviour |
| `gGeomSubset` | `gGeomSubset` | tentative | subset buffer |
| `gGeomSubsetCount` | `gGeomSubsetCount` | tentative | its count |
| `gGeomHits` | `gGeomHits` | tentative | intersections array |
| `gGeomHitCount` | `gGeomHitCount` | tentative | its count, returned |
| `gGeomMarkedCount` | `gGeomMarkedCount` | tentative | incremented with flag 0x8000 |
| `gGeomSubsetMin` / `gGeomSubsetMax` | `gGeomSubsetMin` / `gGeomSubsetMax` | tentative | segment box |

## Proposed atlas changes

- `src/game/core/resource` collision tables: resource.c declares `gModelSlotTriBounds`/`gModelSlotTris` as `u8 *[]`
  and `gModelSlotVtx` as `s32[]`; geometry.c declares them locally as `s8 (*[])[4]`,
  `GeomTri *[]` and `Vtx *[]`. Better: move them (with `gModelSlotTriCount`, `gModelSlotBoundsMax`,
  `gModelSlotBoundsMin`) into `resource.h` with these types, and give `Geom_BuildModelTris` typed parameters
  `(ModelHeader *model, s8 (*bounds)[4], GeomTri *tris)` (resource.c currently passes `u8 *`).
- Sizes: `gGeomSubset` 0x7D00 (`GeomCandidate[4000]`; `gGeomSubset+0x4` is `.tri` of entry 0),
  `gGeomHits` 0x1C00 (`GeomHit[128]`; `gGeomHits+0x4..gGeomHits+0x34` are fields of entry 0, and
  ska reads `gGeomHits+0x1C` = `[0].pos.y`), `gGeomSubsetMin`/`gGeomSubsetMax` `f32[3]` (0xC; `gGeomSubsetMin+0x4`/`B8`
  are fields). The field labels can go once collision/ska are C.
- `Object` (types/object.h): `unk_10` is used here as the model slot index into the resource
  tables (its comment says "type at creation"); `unk_C0` 1 or -1 marks an object whose triangles
  collide.
- New types in `include/types/math.h`: `Vec3f` (`{f32 x, y, z}`, copyable by assignment; generic, may
  deserve its own header), `GeomTri` (triangle), `GeomCandidate` (subset entry),
  `GeomHit` (hit).
- Header `src/game/world/geometry.h`: prototypes of all five functions and `gGeomSubsetCount`, `gGeomSubset`,
  `gGeomHits`.

## Toolchain / matching notes

- `Vec3f *` parameters instead of `f32 *` change scheduling: with a struct member access
  (`MEM_IN_STRUCT_P`) gcc 2.7 knows the load cannot alias a scalar global, so it moves the
  `gGeomSubsetCount = 0` store below the `b->x` load into the FP compare hazard slot (Geom_GatherSubset).
  The same holds for Geom_IntersectSegment's locals and arguments.
- A local declared in an inner block gets its pseudo register later, which orders spill slots:
  `f32 sign` in the plane-test block puts its spill slot after the hoisted `&v[0]` (Geom_IntersectSegment).
- `t = d0 - d1; t = d0 / t;` (the denominator kept in `t`) is what the ROM does; `d0 / (d0 - d1)`
  allocates differently. Three separate length temporaries (`len`, `len2`, `len3`) for the three
  normalisations.
- `minX >>= 7` before `bounds[0] = minX` (Geom_InitTri) shifts in place as the ROM does.
- Geom_GatherSubset: `max >= lo` / `lo <= max` operand order decides which load comes first; the inner
  loop indexes `bounds[i][k]` from a `s8 (*)[4]`; `first = Obj_First(0)` is a separate variable.
- Geom_IntersectSegment's unused box test is an empty `if` with eight comparisons; the ROM keeps the first
  four branches and the loads of the fifth.
- Geom_BuildModelTris (matched): the command loop is a `goto` loop behind an early return,
  `op = *cmd; if (op == 0xFF) return; next: switch (op) {...} op = *cmd; if (op != 0xFF) goto next;`.
  How the ROM's `lbu; j test` entry arises: without loop notes loop.c leaves the loop alone (no
  hoisted jump-table base, no `cmd` induction register); cse does not follow the bottom branch
  into `next:` (the label is not preceded by a barrier), so `op` stays live into the switch and
  gets `$a0`; sched2 puts `count = 0` between the preload and the guard's compare (load delay),
  and jump2 cross-jumps the guard (`beq` to the exit, which follows the opposing `bne next`) into
  `j` to the bottom compare, keeping the preload (see docs/nonmatching.md, "Loops"). `while` /
  `for` / `do`-`while` forms are optimised by loop.c, a `goto test` entry gets the preload
  cross-jumped into the bottom load. `u16 packed` (not `u32`) gives the in-place shifts in `$v1`
  with each index stored as computed. Typed parameters (`s8 (*)[4]`, `GeomTri *`, now in
  geometry.h) give the ROM's `$s2`/`$s3`. The empty string after "RSP decode error" in `.rodata`
  is the jump table's 8-byte alignment padding, not a string.

## Identification pass (data)

- Type names proposed: `GeomTri` (`GeomTri`), `GeomCandidate` (`GeomCandidate`), `GeomHit`
  (`GeomHit`). Sizes: `gGeomSubset` 0x7D00, `gGeomHits` 0x1C00, `gGeomSubsetMin/Max` 0xC.
- `Geom_BuildModelTris` takes typed parameters (`s8 (*bounds)[4]`, `GeomTri *tris`); resource.c
  still passes `(u8 *)` casts (an incompatible-pointer warning only) until it declares its model
  tables typed (`gModelSlotTriBounds` `s8 (*[])[4]`, `gModelSlotTris` `GeomTri *[]`, `gModelSlotVtx`
  `Vtx *[]`; reported to the resource owner).
