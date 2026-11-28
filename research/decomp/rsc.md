# src/game/core/rsc — resource archive (.RSC) reader

## Summary

The low-level reader of the resource archive (`rsc` segment, us ROM `0xBCBC0`, cart `0xB00BCBC0`;
format in `docs/rom_layout.md` / `tools/rsc.py`). It loads the archive index once, then inflates
single entries with zlib's `uncompress`. All 6 functions are C; 4 match, 2 tiny byte-swap helpers
are `NON_MATCHING`.

- String: `"(%d):Too many files in .RSC num=%d max set=%d\n"` (`D_80001490`, the TU's only
  `.rodata`), reported through `fatal_error` when the archive count exceeds `0x8B6`. `0x8B6` is also
  the slot count of the resource table `gResources` in `src/game/core/resource` (`docs/resources.md`).
  The first `%d` is the return value of `osPiRawReadIo`.
- Index load (`Rsc_LoadIndex`): waits for the PI (`osPiGetStatus`), reads the first word of the archive
  with `osPiRawReadIo(CART(rsc_ROM_START))`, byte-swaps it (the archive is little-endian, built on
  the PC host), `malloc(count * 8)`, `PiDmaRead(CART(rsc_ROM_START) + 8, ...)` the
  `{offset, size}` entries, swaps both words of each entry and adds `CART(rsc_ROM_START)` to the
  offset. The count read is the first `u32`; the second header word (the repeated count) is
  skipped. The count includes the terminator entry, which `Rsc_Read` needs as `entry[id + 1]`.
- Entry inflate (`Rsc_Read(id, dst)`): compressed length = `entry[id + 1].offset -
  entry[id].offset`; DMAs that many bytes into a temporary `malloc` buffer, `uncompress(dst,
  &len, buf, srcLen)` with `len = entry[id].size`, registers `dst`/size with the resource table
  (`Resource_SetLoaded(id, dst, size)`: slot `{data, size, gAllocTag}`), frees the buffer, returns the size.
- Data owned: `.data` `sRscIndexLoaded` (index-loaded flag; 0x10 bytes in the piece, the rest padding),
  `.bss` `sRscCount` (entry count), `sRscIndex` (index pointer; the 0xC bss piece is 4 bytes +
  padding).
- Callers: `mainproc` (`Rsc_LoadIndex` at boot), `src/game/core/resource`: `Resource_Read`,
  `ModelSlot_LoadWithGeom`, `Sector_Load`, `ModelSlot_Load` (all `Rsc_GetSize` + `Rsc_Read`).
  `Rsc_Swap16` and `Rsc_RawRead` have no callers.

## Functions (ROM order)

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `Rsc_Swap32` | swaps the bytes of a `u32` in place, returns it | `Rsc_LoadIndex` | matches (all four versions). The ROM reads byte 2 again with `lbu 2(a0)` (`((u8 *)word)[2]`); `v >> 8` goes in its own temporary so it is emitted, and scheduled, before `v >> 24` | `Rsc_Swap32` (tentative) |
| `Rsc_Swap16` | swaps the bytes of a 16-bit value in place | none | matches (all four versions): the `s16` widened into a `u32` keeps the signed `lh` (an `s32` or `u16` temporary gives `lhu`); `lo`/`hi` temporaries give the low-byte-first order | `Rsc_Swap16` (tentative) |
| `Rsc_LoadIndex` | loads and swaps the archive index once (flag `sRscIndexLoaded`) | `mainproc`, `Rsc_Read`, `Rsc_GetSize` | matching | `Rsc_LoadIndex` (tentative) |
| `Rsc_RawRead` | copies `(size + 3) / 4` words from a cart address with `osPiRawReadIo` | none | matching | `Rsc_RawRead` (tentative; unused) |
| `Rsc_Read` | inflates resource `id` into `dst`, registers it, returns its size | resource loaders (above) | matching | `Rsc_Read` (tentative) |
| `Rsc_GetSize` | inflated size of resource `id` | resource loaders (above) | matching | `Rsc_GetSize` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Rsc_Swap32` | `Rsc_Swap32` | tentative | in-place 32-bit byte swap, used on the little-endian archive header/index |
| `Rsc_Swap16` | `Rsc_Swap16` | tentative | 16-bit counterpart, unreferenced |
| `Rsc_LoadIndex` | `Rsc_LoadIndex` | tentative | `.RSC` string; reads count + `{offset,size}` index at `CART(rsc_ROM_START)` |
| `Rsc_RawRead` | `Rsc_RawRead` | tentative | word loop over `osPiRawReadIo`; unreferenced |
| `Rsc_Read` | `Rsc_Read` | tentative | DMA + zlib `uncompress` of entry `id` into the caller's buffer |
| `Rsc_GetSize` | `Rsc_GetSize` | tentative | returns `index[id].size` (inflated size, `docs/rom_layout.md`) |
| `sRscIndexLoaded` | `sRscIndexLoaded` | tentative | set to 1 after the index load, tested on entry |
| `sRscCount` | `sRscCount` | tentative | entry count from the header |
| `sRscIndex` | `sRscIndex` | tentative | `malloc`'d `RscEntry[count]` |
| TU `src/game/core/rsc` | `src/game/core/rsc` | tentative | `.RSC` string; whole TU is the archive reader (no `__FILE__` string) |

## Proposed atlas changes

- New type `RscEntry` (`include/types/rsc.h`, 8 bytes `{u32 offset; u32 size;}`) — named
  from the documented archive format and the `.RSC` string; rename to `Unk_80101194` if a
  placeholder is preferred.
- Sizes: `sRscIndexLoaded` 0x4, `sRscCount` 0x4, `sRscIndex` 0x4 (the rest of each piece is padding).
- Scope: `sRscIndexLoaded`, `sRscCount`, `sRscIndex` are only referenced here → `static`.
- `D_80001490` is now an inline literal in `Rsc_LoadIndex` (the compiler emits it at the same place).
- New header `lib/zlib/src/uncompr.h` with `uncompress` (u8/u32 stand-ins for zlib's
  `Bytef`/`uLongf`; the zlib headers clash with `ultra64.h`'s types).
- `osPiRawReadIo` comes from ultralib's `PRinternal/piint.h` (2.0I maps `__osPiRawReadIo` to it;
  no public prototype exists).

## Toolchain / matching notes

- `CART(rsc_ROM_START)` reproduces `lui/addiu %hi/%lo(D_B00BCBC0)`; `+ 8` folds into the `addiu`.
- The 8-byte frame of `Rsc_Swap32` is the usual unused `s32[2]`.
- `Rsc_Swap32`: the `srl 8`/`srl 24` order is a scheduler tie (equal priority, `-dS` dump), broken
  by RTL order, so `v >> 8` must be emitted first while the `or` keeps `(v >> 24) | ...` first:
  a `mid = v >> 8` temporary does it. Reordering the `|` terms instead (all 24) changes
  register allocation. Union locals (`union { u32; u8[4]; }`) stay in
  registers under SN 2.7.2 and give no frame; the frame needs an array local.
- `Rsc_Swap16`: `u32 v = *half` keeps `lh` + `srl`; with an `s32` or `u16` temporary (~20 variants)
  gcc narrows to `lhu`. `Swap16`-style unions (`u8 byte[2]` / `u16`) do leave an unused 8-16 byte
  frame here, but also load with `lhu`.
- No version differences (all four versions `same` in `research/version_map`).
