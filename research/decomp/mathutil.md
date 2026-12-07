# `src/game/math/mathutil` — math helpers

## Summary

A self-contained math TU (22 functions, us `.text` 0x1C7E0–0x1D580): integer helpers
(`sign`, `abs`, rounding shifts, integer square root), random numbers on libultra `guRandom`,
a float arctangent family (`atanf` by Taylor series, `atan2f`, `tanf` on libultra
`sinf`/`cosf`), a 16-bit-angle `atan2`, and a 1.15 fixed-point (`0x7FFF` = 1.0) 3x3 matrix
kit on `s32[3][3]` with 16-bit angles (0x10000 = full turn) built on libultra `sins`/`coss`.
The fixed-point rotation functions are the integer twins of `vecmath`'s
`Mtx3_RotateX/Y/Z` (same element layout, same cos-then-sin call order; the identity is also
stored column by column like `Mtx3_Identity`).

Evidence:
- Library calls: `guRandom`, `sinf`, `cosf`, `sins`, `coss`, builtin `sqrtf` (`sqrt.s` + NaN
  fallback). No strings. No calls into other game code; nothing here calls resource code.
- Data it owns (`.data` 0x800ADED0–0x800ADFE0, us):
  - `sPi` = `0x40490FDA` = 3.1415925f (pi, one ulp below the correctly rounded float
    pi). Used by `atanf`, `atan2f`, `atan2s` only.
  - `sTanTable`: `s32[65]`, `sTanTable[i]` ≈ `tan(i * pi / 256) * 0x8000`, i = 0..64
    (0, 0x192, 0x324, … 0x7CE4, 0x7FFF). `sTanTable+0x4` (= `&sTanTable[1]`) and
    `sTanTable+0xFC` (= `&sTanTable[63]`) are interior labels created by splat from
    `%hi/%lo(sTanTable+4)` / `+0xFC` relocations in `iatan`, not separate symbols.
  - 0x800ADFD8–0x800ADFE0: two zero words, end-of-object padding.
- `.rodata` (0x80001360–0x80001410): float/double literals of `atanf` (1.0, -1.0, 0.5,
  -0.5, 3, 5, 7, 9, 11, 2 per branch), `atan2f` (3, 2, 2) and `atan2s` (65536.0).
- Heavy users: `RandRange` (58 callers), `atan2s` (57), `MulCos` (65),
  `MulSin` (64); the fixed-point matrix kit is used by the drawing code
  (`Draw3DSprite`, `ModelActor_Draw`, `Obj_DrawModel`, `Obj_DrawModelPulse`, …) and `matrix.c`.
- All four versions are identical at the C level (only addresses shift).

## Functions (ROM order)

| Function | What it does | Callers | Status | Proposed name |
|---|---|---|---|---|
| `sign` | -1/0/1 by sign of `x` | `PushBlock_Update`, `Serena_Update` | matching | (keep) |
| `RandRange` | `guRandom() % (max - min) + min`, random int in [min(a,b), max(a,b)); divides by zero when a == b | 58 game functions (AI/effects: `MnemTarget_Update`, `Sky_Draw`, …) | matching | `RandRange` (tentative) |
| `Rand` | `return guRandom();` | `OlympusPedestal_Update`, `OlympusKeyWarp_Update`, `Weather_Create`, `Weather_Draw`, `Ambient_Create`, `Ambient_Draw` | matching | `Rand` (tentative, low) |
| `atanf` | `atanf`: Taylor series to x^11; \|x\| >= 1 via pi/2 - atan(1/x); \|x\| > 0.5 halved with atan(x) = 2 atan(x / (1 + sqrt(1 + x^2))) | `atan2f`, `arccos` (`src/game/math/quat`) | matching | `atanf` (tentative; fits `tanf`/`atan2f`) |
| `atan2f` | atan2(y, x) in radians, range [0, 2 pi) (not the C library's (-pi, pi]); quadrant switch around `atanf(|y|/|x|)` | `atan2s` only | matching | (keep) |
| `atan2s` | `(u16)(atan2f(y, x) * 65536 / (2 pi))`: atan2 as 16-bit angle | 57 game functions | matching | `atan2s` (tentative; sins/coss-style angle) |
| `abs` | integer absolute value | `iatan2` | matching | (keep) |
| `tanf` | `sinf(x) / cosf(x)` | `Game_Update` | matching | (keep) |
| `Mtx3i_RotateX` | `out = in * Rx(angle)`, 1.15 fixed point | `Draw3DSprite`, `ModelActor_Draw`, `Obj_DrawModel`, `Obj_DrawModelPulse`, `Camera_SetViewRotation`, `Obj_DrawModelScroll`, `Obj_DrawModelTile32` | matching | `Mtx3i_RotateX` (tentative) |
| `DivPow2Away` | `x >> shift`, rounding toward +inf (`x > 0 ? -(-x >> s) : x >> s`) | `Camera_UpdateAim` | matching | — |
| `DivPow2` | `x >> shift`, rounding toward zero (like division by 2^s) | `Camera_UpdateFirstPerson` | matching | — |
| `isqrt` | `(s32)sqrtf(x)`, negative x treated as 0x7FFFFFFF | `DelayLoop`, `Player_Slide` | matching | `isqrt` (tentative) |
| `Mtx3i_RotateY` | `out = in * Ry(angle)` | as `Mtx3i_RotateX` plus `Sky_Draw` | matching | `Mtx3i_RotateY` (tentative) |
| `Mtx3i_RotateZ` | `out = in * Rz(angle)` | as `Mtx3i_RotateX` | matching | `Mtx3i_RotateZ` (tentative) |
| `Mtx3i_Mul` | `out = a * b`, each element `>> 15` | `RotMat_LoadObj`, `RotMat_Build` (`matrix.c`), the three rotations | matching | `Mtx3i_Mul` (tentative) |
| `Mtx3i_Identity` | 1.15 identity (0x7FFF diagonal), stored column by column | same 8 drawing functions | matching | `Mtx3i_Identity` (tentative) |
| `isin` | `return sins(angle);` (as int) | `Inventory_DrawCursor`, rotations | matching | — |
| `icos` | `return coss(angle);` (as int) | rotations only | matching | — |
| `MulCos` | `(v * coss(angle)) >> 15` | 65 game functions | matching | `MulCos` (tentative) |
| `MulSin` | `(v * sins(angle)) >> 15` | 64 game functions | matching | `MulSin` (tentative) |
| `iatan` | arctan of t/0x7FFF (\|t\| <= 0x7FFF) as 16-bit angle: binary search in `sTanTable`, 0x80 per entry, result ±0..0x2000 | `iatan2` only | NON_MATCHING: `i` and the table address swap registers ($v1/$a2); everything else (incl. the 8-byte frame) matches with the `goto` loop | `atans` (tentative) |
| `iatan2` | integer atan2(y, x) as 16-bit angle 0..0x10000 via `iatan` of the smaller/larger ratio and a quadrant switch | `Player_Slide`, `Iolaus_Update`, `Hercules_Update`, `Serena_Update` | matching | `atan2i` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `RandRange` | `RandRange` | tentative | `guRandom() % (hi - lo) + lo` with the two bounds sorted |
| `Rand` | `Rand` | tentative | bare `guRandom` wrapper |
| `atanf` | `atanf` | tentative | arctangent series + reduction identities; called by `atan2f` with y/x and by `arccos` |
| `atan2s` | `atan2s` | tentative | `atan2f * 65536 / 2pi`, 16-bit angle like `sins`/`coss` |
| `Mtx3i_RotateX` / `Mtx3i_RotateY` / `Mtx3i_RotateZ` | `Mtx3i_RotateX` / `Mtx3i_RotateY` / `Mtx3i_RotateZ` | tentative | fixed-point copies of `Mtx3_RotateX/Y/Z` (identical element layout) |
| `Mtx3i_Mul` | `Mtx3i_Mul` | tentative | 3x3 product, `>> 15` |
| `Mtx3i_Identity` | `Mtx3i_Identity` | tentative | 0x7FFF diagonal, column-wise stores like `Mtx3_Identity` |
| `isqrt` | `isqrt` | tentative | `(s32)sqrtf((f32)x)` |
| `MulCos` / `MulSin` | `MulCos` / `MulSin` | tentative | `(v * coss/sins(a)) >> 15` |
| `iatan` | `atans` | tentative | tangent-table binary search returning a 16-bit angle |
| `iatan2` | `atan2i` | tentative | integer atan2 in 16-bit angle units |
| `sPi` | `gPi` (or any project convention for constants) | tentative | value 3.1415925f; used only as pi |
| `sTanTable` | `TanTable` | tentative | 65 words = tan(i pi/256) * 0x8000 |

TU id: no file-name string. A behaviour name such as `src/game/fixmath` (tentative) would fit,
but `vecmath` already holds the float side; no strong proposal.

## Proposed atlas changes

- `sTanTable`: size `0x104` (`s32[65]`), scope `static` candidate (only this TU uses it).
- `sTanTable+0x4`, `sTanTable+0xFC`: interior labels of `sTanTable` (`[1]`, `[63]`). Delete the rows
  once `iatan` is C (while it is `INCLUDE_ASM` splat recreates them from its relocs).
- `sPi`: `f32`, size `0x4`, scope `static` candidate (only this TU references it).
- No struct types needed; matrices are plain `s32[3][3]` (1.15 fixed point).
- Existing prototype `void Mtx3i_Mul(s32 out[3][3], s32 a[3][3], s32 b[3][3])` confirmed.

## Toolchain / matching notes

- If/else order is inverted by cc1n64 2.7.2 here: to get the ROM's fall-through order write the
  branch GCC places *second* first (`RandRange`: `if (a < b)` first; `sign`: `if (x >= 0)`).
  `DivPow2Away/2A0` match only with the value kept in `x` (`x = -(-x >> s)` / `x >>= s`, then
  `return x`), giving the ROM's `addu v0,a0` + branch-likely shape.
- `RandRange`: the range must be a named local computed before the `guRandom()` call, so it
  lives in `$s0` (callee-saved) as in the ROM.
- `guRandom` returns `int` in `PR/gu.h`, so `%` is signed `div` as in the ROM.
- `atan2s`: the `(s32)` cast before the implicit conversion to the `u16` return value
  avoids GCC's unsigned float→int sequence.
- `iatan2` / `iatan`: the constants 0x10000 / 0x8000 / 0x2000 are `unit * 512`,
  `unit * 256`, `unit * 64` of a local `unit = 0x80` (GCC 2.7 keeps it in a register and
  emits `sll`), and `x < 0 ? 0x8000 : 0` / `y < 0 ? 0xC000 : 0x4000` give the ROM's
  `sra 31; andi` (+ `ori`) store-flag sequences.
- `iatan`: a `while` loop hoists the table address out of the loop; the ROM reloads it
  each pass and has an 8-byte empty frame, both reproduced by a `goto` loop. Remaining diff is
  only `$v1`/`$a2` swapped between `i` and the table address; declaration/assignment order,
  `step` type (`u32` needed for `srl`), and index spelling did not change it.
- `atanf`: matches with one if/else chain into a single `return r;`: each branch computes the
  series (`ATAN_SERIES(x, x2)`, a file-local macro) into the function-scope `r`, then applies its
  identity in place (`r = sPi / 2.0f - 2.0f * r;`, `r = 2.0f * r;`). `r` is then a global
  pseudo set by the last subtraction of every series and gets `$f0`; pi / 2 is a block-local
  temporary (`$f6`). Returning from each branch, or keeping pi / 2 in `r` across the series,
  gives `r` `$f2`. The series written with `x * x2 * ...` (left associative) is required for
  the ROM's incremental power `mul.s`; `2.0f * r` folds to `add.s r, r` as in the ROM.

## Identification pass

- TU name proposed: `src/game/math/mathutil` (random numbers, arctangents, 1.15 matrices).
- `MulCos`/`MulSin` → `MulCos`/`MulSin` (rename map).

## Naming pass (remaining placeholders)

- `DivPow2Away` (tentative): `x > 0 ? -(-x >> shift) : x >> shift`, i.e. `x / 2^shift`
  with the magnitude rounded up (away from zero: 5,1 → 3; -5,1 → -3). Only caller
  `Camera_UpdateAim` (old `Camera_UpdateAim`), always with shift 0 (identity). The C comment "rounding
  toward +infinity" is wrong (see below).
- `DivPow2` (tentative): `x < 0 ? -(-x >> shift) : x >> shift`, i.e. `x / 2^shift`
  truncated toward zero (C signed division). Only caller `Camera_UpdateFirstPerson` (old
  `Camera_UpdateFirstPerson`), stick value `>> 3`.
- `isin` (tentative): `return sins(angle);` (libultra, 16-bit angle, 1.15 result).
  Callers: `Mtx3i_RotateX/Y/Z`, `pause.c` (`CYCLE` colour pulse). Name in the style of `isqrt`/`iatan`.
- `icos` (tentative): `return coss(angle);`; callers `Mtx3i_RotateX/Y/Z`.
