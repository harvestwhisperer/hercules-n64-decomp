# src/game/world/collision — object movement against the world: floor, walls, segment test

## Summary

Moves game objects against the collision triangles gathered by src/game/world/geometry. Evidence:

- Every function that is not a small box helper calls `Geom_GatherSubset` (geometry) with a box
  around a move, then walks `gGeomSubset`, rebuilding each candidate triangle in world space
  from `gModelSlotTris[obj->unk_10]` (triangles) and `gModelSlotVtx[obj->unk_10]` (`Vtx`) plus the
  owner's position `unk_FC`, and tests it with the vecmath helpers (`Vec3_TriNormal`,
  `Vec3_Dot`, `Vec3_Cross`, `Vec3_Sub`, ...): plane crossing `d0 >= 0 > d1`, `t = d0 / (d0 - d1)`,
  then the point inside the three edges (`(edge x dir) . (p - v) >= 0`).
- `Obj_MoveAndLand(obj, fallOnly)` is the per-frame "move and land" step of every walking actor
  (minotaur, witch, harpy, mnem, tu_63160, the player in tu_0A450/tu_304C0, ~40 callers): callers
  put the floor height in `gFloorY` before and read it back after
  (`gFloorY = unk_138; Obj_MoveAndLand(obj, 0); unk_FC[1] = unk_138 = gFloorY`).
- Results go to globals of tu_0A450's `.bss`: `gFloorY` floor y, `gFloorObject`/`gLastFloorObject`
  floor object, `gFloorNormal[3]` floor normal (also copied to `Object.unk_13C`), `gSurfaceObject`
  object with `unk_C0 == -1` found under the body, `gWallObject` wall object, `gWallNormal[3]`
  wall normal, `gScrollWallObject` wall object drawn by `Obj_DrawModelScroll`; `Collision_SegmentBlocked` writes
  `gSegmentHitObject` (object hit) and its own `.bss` `sSegmentHit` (hit point).
- Object fields: `unk_FC` position, `unk_160` position before this frame's move (the delta
  `unk_FC - unk_160` is the move), `vel[1]` vertical speed, `unk_128` radius, `unk_12C` height,
  `unk_C0` (1 or -1 = has collision triangles, see geometry.md; -1 objects are handled apart:
  the body can stand inside them, `gSurfaceObject`, and an `unk_C0 == -1` body is moved onto a wall
  instead of having its velocity changed), `unk_10` model slot.
- Constants: 0.8 = wall threshold on the normal's y (floors >= 0.8 are skipped by the wall
  pass), player wall radii 101/151/201 (squares 10201/22801/40401 in the corner pass; 151 for
  player model 5, 201 when `unk_128 > 101`), the floor ray from the body down 25000 units.
- `.bss` owned: `D_80146030` (8 bytes, unreferenced: object start), `sPlayerWallRadius` (f32 written
  only: the player radius matching the radius² passed to `Obj_CollideWalls`), `sSegmentHit`
  (`Vec3f`, `Collision_SegmentBlocked` hit point, written only).
- `.rodata` 0x80001AE0..0x80001BDF: float/double constants of the functions and the jump table
  `jtbl_80001B78` of `Obj_PushOutOfBox` (emitted by the compiler now).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `SwapF32` | swap two floats | `Obj_MoveAndLand`, `Obj_CollideWalls` | matching | `SwapF32` (tentative) |
| `Box_Translate` | box `in` translated by (x, y, z) (`Box3f` min/max) | `Obj_MoveAndLand`, `Obj_CollideWalls` | matching | `Box_Translate` (tentative) |
| `Box_Union` | box enclosing two boxes | `Obj_MoveAndLand` | matching | `Box_Union` (tentative) |
| `Obj_MoveAndLand` | move obj from `unk_160` to `unk_FC`: unless `fallOnly`, wall response (`Obj_CollideWalls`, `delta` adjusted, then `unk_FC = unk_160 + delta` unless `unk_C0 == -1`); then a ray from the body (player: previous y + height; others: y + max(height - 100, 50)) 25000 down: floor = highest hit below the head for the player / nearest for others, ceiling while the player rises; lands (returns 1) when at or below the floor and not rising; no floor at all → back to `unk_160`, returns 1; ceiling → pushed down, `vel[1] = -50` | ~40 (actors, player) | matching | `Obj_MoveAndLand` (tentative) |
| `Collision_SegmentBlocked` | segment a-b vs the solid (`unk_C0 > 0`) objects' triangles, from b to a (and also a to b when `gFallTimer == -50`); first hit → `gSegmentHitObject`, `sSegmentHit`, returns 1 | tu_272F0/tu_2A3A0 area (`Camera_BehindPlayerClear`, `Camera_RaysBlocked`, `Camera_UpdateFromEye`), tu_304C0 (`Obj_InView`, `Obj_FindNearest`, `Obj_UpdateVisible`, `Obj_CanMoveBack`, `Obj_CanMoveForward`) | NON_MATCHING: `pass` and `&hit` swap `$s1`/`$s2` (12 insns) | `Collision_SegmentBlocked` (tentative; used as line-of-sight) |
| `Obj_PushOutOfBox` | push obj out of `other`'s model bounding box (`gModelSlotBoundsMin`/`gModelSlotBoundsMax` + `other->unk_FC`, widened by radius/2): onto the top (+1) when coming from above, else back out of the side it came from (by `unk_160`); returns 1 on contact | tu_0A450 `MovingTrap_Update` | matching | `Obj_PushOutOfBox` (tentative) |
| `Obj_CollideWalls` | wall response: for each non-floor triangle (normal y < 0.8) within `unk_128` that the body approaches, or crossed by the move: slide `vel` along the wall and push out to radius - 10 (factor 0.2 for the player / type 0x4A, else 0.4); records `gWallObject`/`gWallNormal`; `unk_C0 == -1` walls drawn by `Obj_DrawModelScroll` only set `gScrollWallObject`. Modes 1 (player) / 2: also pushes away from triangle corners in the body's height band within the radius (`*radiusSq`, nearest wins). Body lifted by 130 (player) or height/2 during the test | `Obj_MoveAndLand` | matching (after the `modern-asn64.py` fix below) | `Obj_CollideWalls` (tentative) |

Behaviour details worth keeping:
- `Obj_CollideWalls` corner pass has an original bug: for the third vertex the "below/above the band"
  test reads `v0.y` instead of `v2.y`.
- `Obj_CollideWalls`'s 5th parameter (`arg4`, a `Vec3f *` on `Obj_MoveAndLand`'s stack) is unused.
- `Obj_MoveAndLand` returns 1 both when landing and when no floor was found at all.

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `SwapF32` | `SwapF32` | tentative | 3 instructions, swaps `*a`/`*b` |
| `Box_Translate` | `Box_Translate` | tentative | min/max + (x, y, z) |
| `Box_Union` | `Box_Union` | tentative | componentwise min/max |
| `Obj_MoveAndLand` | `Obj_MoveAndLand` | tentative | floor ray + landing, callers' `gFloorY` protocol |
| `Collision_SegmentBlocked` | `Collision_SegmentBlocked` | tentative | segment/triangle test, returns hit flag |
| `Obj_PushOutOfBox` | `Obj_PushOutOfBox` | tentative | model bounding box push-out |
| `Obj_CollideWalls` | `Obj_CollideWalls` | tentative | normal-y < 0.8 triangles, velocity slide |
| `gFloorNormal` | `gFloorNormal` | tentative | set to the floor triangle's normal, copied to `unk_13C` |
| `gWallNormal` | `gWallNormal` | tentative | negated wall normal |
| `gFloorY` | `gFloorY` | tentative | in/out floor height |
| `gWallObject` | `gWallObject` | tentative | wall triangle owner (declared `s32` in tu_0A450.h) |
| `gFloorObject` | `gFloorObject` | tentative | floor triangle owner |
| `sSegmentHit` | `sSegmentHit` | tentative | hit point of `Collision_SegmentBlocked` |

## Proposed atlas changes

- Done (pad split, offsets kept): `Object.unk_134` f32 (surface y of an `unk_C0 == -1` object
  found below), `Object.unk_13C[3]` f32 floor normal, `Object.unk_160[3]` f32 previous position.
- New type `Box3f` (`{Vec3f min; Vec3f max;}`, 0x18) in `include/types/math.h`; a name like
  `Box3f` would fit.
- Types: `gFloorNormal` and `gWallNormal` are `f32[3]` (the following `gFloorNormal+0x4`/`D0` and
  `D_800BCC9C`/`A0` rows are their elements); `gWallObject` holds an `Object *` (tu_0A450.h
  declares `s32`; I store `(s32)other`), `gScrollWallObject`, `gLastFloorObject`, `gSegmentHitObject` are `Object *`
  (declared file-locally here; tu blank in the atlas, `.bss` of tu_0A450 by address).
  `sPlayerWallRadius` f32 (size 4, rest of its 0x18 is padding to `sSegmentHit`), `sSegmentHit` `Vec3f`.
- `Obj_DrawModelScroll` (tu_13540) returns `s32` (1 when drawn) and is used as an `update` callback;
  prototype added to `tu_13540.h`.

## Toolchain / matching notes

- `Obj_CollideWalls`: cc1n64 emits `c.lt.s $f0,$f6` / label `$L223:` / `.set noreorder` / `bc1fl`.
  The ROM has the FP-compare hazard `nop` after the label; `tools/modern-asn64/` now inserts it
  (a `bc1*` right after a compare with no `#nop` in between), and the C matches.
- `Obj_MoveAndLand`: unused `Vec3f` locals reproduce the stack layout (the ROM frame has gaps of
  0x10 between used vectors; same in `Obj_CollideWalls`); `best = 2.0f` after the `Vec3_Sub` call;
  `if (best != 2.0)` written twice as in the ROM; the last floor-normal component is stored after
  `gFloorObject = NULL` on the plain exit; `h` and `ceiling` are one variable.
- Reusing `d0`/`d1` for the edge tests (`e1`, `e2`) matches the ROM's float registers in both
  segment loops.
- A struct-typed `lo`/`hi` copy loads as `lw`/`sw`; the ROM's element copies are `lwc1`/`swc1`.
- Swap tests `if (lo.y > hi.y)` (load order) vs `if (hi.x < lo.x)` for x.
- `Obj_PushOutOfBox`: two `s32` temporaries (`dx`, `dz`) rather than one reused.

## Identification pass

- `gWallObject` is `Object *` (declared so in tu_0A450.h now; users' casts removed).
- `gLastFloorObject` = floor object not cleared on the "no floor" exit (unlike `gFloorObject`);
  `gSegmentHitObject` = object hit by `Collision_SegmentBlocked`; `gSurfaceObject` = `unk_C0 == -1` object under
  the body (its unk_48/4C/50 are a colour: coloured ground, footprints, splash).
- `Box3f` = axis-aligned box (`Box3f` proposed). `D_80146030` 8 bytes (object start).
  `sSegmentHit`, `sPlayerWallRadius` keep blank sizes: a size leaves an unlabelled gap that splat labels
  with a version-local auto name, which collides in p2000.

## Object vars views

Obj_CollideWalls reads the player's 0x48 as `vars.player.groundState`.
