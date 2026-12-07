# src/game/core/zlib_hook — zlib yield hook

## Summary

One function, `zlib_YieldHook`: `if (sZlibYield) osYieldThread();`. It is called only from the
vendored zlib (`lib/zlib`, ten call sites in `inflate`, `inflate_blocks`, `inflate_codes`,
`huft_build`; see `lib/zlib/README.md`), so decompression can give the CPU to other threads.

- `sZlibYield` (this TU's `.bss`) is never written in any of the four versions (only this
  function references it), so the hook never yields.
- `.bss` piece: `D_80145E80` (8 bytes, unreferenced), `sZlibYield`, and `D_80145EEC` (global,
  cleared by tu_0A450 `Area_ResetState`; its `tu` column is blank, it falls into this piece by
  address).

## Functions

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `zlib_YieldHook` | yield while `sZlibYield` is set | zlib only | matching | (keep) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `sZlibYield` | `sZlibYield` | tentative | flag tested by the hook |
| TU `src/game/core/zlib_hook` | `src/game/core/zlib_hook` | tentative | only function is the zlib hook |

## Proposed atlas changes

- New header `src/game/core/zlib_hook.h` (`void zlib_YieldHook(void)`); `lib/zlib`
  keeps its own `OF(())` declaration in `zutil.h`.
