# src/game/math/mtxf — decompilation notes

## Summary

Five 4x4 float matrix helpers (`f32 m[4][4]`, row-vector convention: translation in row 3,
`out = a * b` with `out[i][j] = sum a[i][k] * b[k][j]`). Angles are radians (`sinf`/`cosf` from
libultra). The atlas already had tentative `mtxf_*` names; the code confirms them.

Evidence: `sinf`/`cosf` calls and the matrix element pattern; `mtxf_premul` copies a 64-byte
local back with a word loop (a struct assignment); the camera (`Camera_UpdateFollow`,
`Camera_RaysBlocked`) builds its view rotation with `mtxf_rotate_y`, `mtxf_rotate_x`, `mtxf_premul`.

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `mtxf_rotate_x` | m = rotation about x (`m[1][2] = s`, `m[2][1] = -s`) | camera `Camera_UpdateFollow`, `Camera_RaysBlocked` | matching | — (keep) |
| `mtxf_rotate_y` | m = rotation about y (`m[0][2] = -s`, `m[2][0] = s`) | camera (2), `WarpFx_Update`, `Player_FindAimTarget` | matching | — |
| `mtxf_premul` | m = a * m via a temp and a struct copy | camera (2) | matching | — |
| `mtxf_get_translation` | out = m[3][0..2] | `Obj_GetMtxWorldPos`, `Obj_DrawAttached` | matching | — |
| `mtxf_mul` | out = a * b, written out (16 sums) | `mtxf_premul` | matching | — |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `src/game/math/mtxf` (TU) | `src/game/math/mtxf` | tentative | the TU is exactly the five `mtxf_*` functions |
| `MtxF` (type) | `MtxF` | tentative | 4x4 float matrix wrapper used for struct copy |

## Proposed atlas changes

- New type `MtxF { f32 m[4][4]; }` (size 0x40) in `include/types/math.h`, needed for the
  struct copy in `mtxf_premul`.
- New header `src/game/math/mtxf.h` with the five prototypes.

## Toolchain / matching notes

- Everything matched on the first attempt with natural C. `mtxf_premul`'s `lw/sw` 16-byte loop
  is SN gcc's block move for a 64-byte struct assignment (float element copies would use
  `lwc1/swc1`).
- The two `1.0f` constants (`D_80004210`, `D_80004214`) are one per function (asn64 pools per use).

## Identification pass

- `src/game/math/matrix` (`MATRIX.c`): the table is the "ROT_MATS" of its overflow message
  (`gRotMats` → `gRotMats`); its loaders → `RotMat_LoadIdentity`, `RotMat_Load`,
  `RotMat_LoadObj`, `RotMat_LoadObjF`, `RotMat_Build` (rename map). `vecmath`'s
  `Mtx3_FlushTiny` → `Mtx3_FlushTiny`.
