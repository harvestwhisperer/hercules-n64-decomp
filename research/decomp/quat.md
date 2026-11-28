# src/game/math/quat

## Summary

Five quaternion routines, all called from `Camera_UpdateFollow` (`src/game/gfx/camera`), which turns two
pairs of binary angles into quaternions, slerps each pair, multiplies the results and converts the
product to a 4x4 float matrix (`eulertoquat` x4, `quatslerp` x2, `quatmul`, `quattomatrix`).

Evidence:
- Strings `"bad eulertoquat() type\n"` (D_80004BC0) and `"arccos parm out of range!\n"` (D_80004BF4)
  are passed to `DebugPrintf` (printf-style) by the functions themselves, so those two names are
  direct evidence.
- The other three follow from the maths. `quattomatrix` and `quatslerp` follow, almost line for
  line, the well-known public quaternion code (Shoemake, *Graphics Gems*; Nick Bobick, "Rotating
  Objects Using Quaternions", Gamasutra 1998): `x2 = x + x` doubling, `1.0 - (yy + zz)` diagonals,
  the `to1[4]` sign-flipped copy, `DELTA` = 0.0001, `sin((1 - t) * omega) / sinom`.
- Layout: a quaternion is `f32[4] = {w, x, y, z}` (w at offset 0; the slerp scratch copy holds
  x, y, z, w). Angles are binary s32: `a * pi / 32768 / 2` gives the half angle (0x8000 = pi).
- No `.data`/`.bss`. `.rodata` 0x80004BC0-0x80004C48: two strings and pooled float/double
  constants, all emitted by the C as written. Then 8 zero bytes (alignment pad) and 0x70 bytes of
  strings that belong to the next object (see "Proposed atlas changes").
- The "pad" in the TU note is the three `nop`s after `quatslerp` (0x80063264-0x8006326F, `.text`
  aligned to 16); the C build reproduces them.

## Functions (ROM order)

| Function | What it does | Callers | Status | Proposed name |
|---|---|---|---|---|
| `eulertoquat` (80062A90) | Quaternion from three binary angles; `order` 0/1/2 selects one of three rotation orders (sign patterns), anything else prints the error. | `Camera_UpdateFollow` | matching | — (already `named`) |
| `quattomatrix` (80062D10) | Unit quaternion to `f32[4][4]` rotation matrix (row-major as stored, last row/column 0 0 0 1). | `Camera_UpdateFollow` | matching | — (keep, tentative) |
| `quatmul` (80062E34) | Hamilton product `out = a * b` (w = a.w b.w - a.v.b.v; v = a.w b.v + b.w a.v + a.v x b.v), via three local 3-vectors. | `Camera_UpdateFollow` | matching | — (keep, tentative) |
| `arccos` (80062F84) | `atan(sqrt(1 - x*x) / x)` with range check, exact cases for 1 and -1; wrong by pi for x < 0 (only called with x >= 0). | `quatslerp` | matching | — (already `named`) |
| `quatslerp` (80063064) | Slerp a->b at t (clamped to [0, 1]) along the shorter arc; linear blend when 1 - cos < 0.0001. | `Camera_UpdateFollow` | matching | — (keep, tentative) |

Callees outside the TU: `sinf`, `cosf` (libultra), `DebugPrintf` (printf-style debug print),
`atanf` (`src/game/math/mathutil`).

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `atanf` | `atanf` | tentative | `arccos` computes acos(x) as `atanf(sqrt(1 - x*x) / x)`; `atan2f` (8001C000) calls it with `y / x` after folding signs into quadrant flags. Single float in, float out. |

The TU id `src/game/math/quat` and the three `tentative` function names are confirmed by the code
(quaternion maths, shapes match the classic routines); status could move from `candidate` to
`split` for the TU, and the function names may stay `tentative` (no string for them).

## Proposed atlas changes

- **Added** row `D_80004C48` (rodata, quat, all four versions; pal 80004C78): needed so the C's own
  pooled `1.0` (D_80004C40, `quatslerp`) is not duplicated by the trailing `INCLUDE_RODATA` stub.
  The stub now covers 0x80004C48-0x80004CC0.
- **TU boundary (.rodata)**: 0x80004C50-0x80004CBF (`"KaSerena"`, `"KaIolaus"`, `"KaHercules"`,
  `"Iolus"`, `"H&rcules"`, `"Iola\x83s"`, `"Iolao"`, `"Ercole"`, `"Hercule"`, `"Serena"`,
  `"Iolaus"`, `"Hercules"`: character names in several languages) is not referenced by any code;
  it is referenced only by pointers in `.data` at ROM 0xB6B9C-0xB6C24, inside the
  `src/game/ui/dialog` `.data` piece (starts 0xB6910). So it is `dialog`'s `.rodata`, emitted before
  its first string `"POOPY"` (0x80004CC0). Proposed: add `D_80004C50` (rodata, tu `src/game/ui/dialog`,
  pal 80004C80; same offsets in p1999/p2000) and rerun `tools/tu_owner.py --apply &&
  tools/sect_split.py`, which moves the quat/dialog `.rodata` cut from 0x58C0 to 0x5850 (us). Then
  quat's stub is only the 8-byte pad `D_80004C48`, which may disappear once the linker aligns
  dialog's `.rodata` (check whether the C object's 8-byte alignment yields it; otherwise keep the
  stub). Bytes are identical in all four ROMs at that spot (pal +0x30).
- `D_80004BC0`, `D_80004BF4` (strings), and the float constants `D_80004BD8`..`D_80004C40` are now
  literals in C; their rows can stay as documentation.

## Toolchain / matching notes

- `eulertoquat`: the half angle must be one expression `x * 3.1415927f / 32768.0f / 2.0f`; dividing
  by 2 in a separate statement swaps two FP registers.
- `quattomatrix`: needs the *Graphics Gems* declaration order (`wx wy wz`, `xx xy xz`, `yy yz zz`),
  row-major stores of the nine rotation entries, and the six zeros as one chained assignment
  (`m[0][3] = m[1][3] = ... = m[3][2] = 0.0f`), which keeps 0.0f in a register and stores
  `m[3][2]` first. Separate `= 0.0f` stores become `sw $zero`. Diagonals use the double `1.0`
  (`cvt.d.s` / `sub.d`), as in the original source.
- `quatmul`, `arccos`, `quatslerp` matched on the first natural write-up.
- `sqrtf` is the builtin via `common.h`; `fabsf` not used.
