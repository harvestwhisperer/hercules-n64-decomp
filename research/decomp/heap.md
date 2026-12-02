# src/game/core/heap — game heap allocator

## Summary

The game's heap: a first-fit allocator with 8-byte block headers over `main_BSS_END .. 0x803FFFF0`.

- Strings: `"unaligned calloc !!!"`, `"zero calloc !!!"`, `"unaligned malloc !!!"`, `"zero malloc !!!"`,
  `"OUT OF MEMORY !!!"`, `"OLD LENGTH TOO SMALL"` (all reported via `fatal_error`).
- Block header (two words before the returned pointer): word 0 = data size in bytes (multiple of 8)
  with bit 0 set when the block is free; word 1 = the tag `gAllocTag` at allocation time (0 when
  free). The list ends with a header word of `-2` (`0xFFFFFFFE`).
- Tag: `gAllocTag` (`.data` of `src/game/core/resource`) is set by `SetAllocTag` and read by
  `GetAllocTag`; `Resource_FreeTag(tag)` frees the resource table entries with that tag, then calls
  `Heap_FreeTag(tag)` to free every heap block with that tag. So tags group allocations by owner.
- Lazy init: the first allocation calls `Heap_Init(main_BSS_END, 0x803FFFF0)`. The heap then
  reserves `0x801B5000..0x80296000` (0xE1000 bytes) as a permanently allocated block
  (`Heap_Reserve`). `mainproc` checks `main_BSS_END` against `0x801DA800` ("CODE TOO BIG"). The hole is
  six 320×240 16-bit buffers (6 × 0x25800 = 0xE1000): slot 1 `0x801DA800` is the Z buffer, slots
  2–3 `0x80200000`/`0x80225800` the two framebuffers (`mainproc`, `main.c`); slots 0
  (`0x801B5000`), 4 and 5 (`0x8024B000..0x80296000`) are referenced by no code in any version
  (only `Heap_Init` builds `0x801B5000`): reserved but unused. The "CODE TOO BIG" check compares
  `main_BSS_END` with the Z buffer, not with the reservation start, so `.bss` may run into slot 0.
- Callers: `malloc` from ~20 game functions (incl. `Memory_Init` in MEMORY.c), `free` from ~18,
  `calloc` from zlib `zcalloc`, `free` from zlib `zcfree`; `Heap_GetLargestFree` from `ParticleGen_Update`;
  `Heap_Shrink` from `ModelSlot_LoadWithGeom`/`ModelSlot_Load` (resource loader, shrink to used length);
  `Heap_FreeTag` from `Resource_FreeTag`. `Heap_GetFreeTotal` and `Heap_Check` have no callers
  (debug statistics).
- Data owned: `.data` `sHeapInitialized` (initialised flag), `sHeapBytesUsed` (bytes allocated; followed by 8
  bytes of zero padding, the "pad" boundary); `.bss` `sHeapEnd` (heap end), `sHeapBytesFree` (bytes
  free), `sHeapStart` (first block header), `sHeapLargestBlock` (largest header word, set by
  `Heap_Check`). Bookkeeping is approximate: `malloc` counts the rounded size only, headers of
  split blocks are not counted; `Heap_Reserve` counts 16 bytes of headers.
- `.rodata`: the six strings above (`D_80001410..D_80001474`) plus 4 bytes of zero padding at
  `0x8000148C`.

## Functions (ROM order)

| Function | What | Callers | Status | Proposed name |
|---|---|---|---|---|
| `free` | NULL-safe; marks the block free, updates the counters, then coalesces (`Heap_Coalesce`) | many, zlib `zcfree` | matching | (keep) |
| `Heap_GetFreeTotal` | sum of the sizes of free blocks | none | matching | `Heap_GetFreeTotal` (tentative) |
| `Heap_GetLargestFree` | size of the largest free block (unsigned) | `ParticleGen_Update` (checks room before two mallocs) | matching | `Heap_GetLargestFree` (tentative) |
| `calloc` | `Heap_Alloc(n*size)`, alignment/NULL checks, `memset` 0 | zlib `zcalloc` | matching | (keep) |
| `malloc` | `Heap_Alloc(size)`, alignment/NULL checks | many | matching | (keep) |
| `Heap_Alloc` | core first-fit allocator: lazy heap init, round to 8, exact fit or split (needs size+8), tags the block; "OUT OF MEMORY !!!" and NULL at the end marker | `malloc`, `calloc` | matching | `Heap_Alloc` (tentative) |
| `Heap_Init` | heap init: align [start,end) to 8, one free block + end marker, then reserve 0x801B5000/0xE1000 | `Heap_Alloc` | matching | `Heap_Init` (tentative) |
| `Heap_Reserve` | carve a fixed allocated block at `ptr` (size bytes) out of the first free block (no tag written) | `Heap_Init` | matching (needs an unused 8-byte local for the frame) | `Heap_Reserve` (tentative) |
| `Heap_FreeTag` | free all allocated blocks with a tag; restarts the walk after each free; returns count or -1 if the list does not end in -2 | `Resource_FreeTag` | matching | `Heap_FreeTag` (tentative) |
| `Heap_Coalesce` | coalesce runs of adjacent free blocks | `free` | NON_MATCHING: register allocation (block/word in a0/a2 swapped) | `Heap_Coalesce` (tentative) |
| `Heap_Shrink` | shrink an allocation to `size` bytes (fatal "OLD LENGTH TOO SMALL" if larger), re-tags it, frees the tail | `ModelSlot_LoadWithGeom`, `ModelSlot_Load` | matching: the parameter is stepped back to the header in place (`block = (s32 *)block - 2`) and a copy is returned, so cse does not fold the header stores into `ptr-8` | `Heap_Shrink` (tentative; it is a shrinking `realloc`) |
| `Heap_Check` | walk all blocks, count them, record the largest raw header word in `sHeapLargestBlock`; -1 if corrupt | none | matching | `Heap_Check` (tentative) |

## Proposed renames

| old | new | status | evidence |
|---|---|---|---|
| `Heap_GetFreeTotal` | `Heap_GetFreeTotal` | tentative | sums free-flagged block sizes |
| `Heap_GetLargestFree` | `Heap_GetLargestFree` | tentative | max free block size; caller compares it with sizes before malloc |
| `Heap_Alloc` | `Heap_Alloc` | tentative | "OUT OF MEMORY !!!"; malloc/calloc wrap it |
| `Heap_Init` | `Heap_Init` | tentative | builds first free block + end marker |
| `Heap_Reserve` | `Heap_Reserve` | tentative | marks a fixed address range allocated |
| `Heap_FreeTag` | `Heap_FreeTag` | tentative | frees blocks whose tag matches; called by the resource tag purge |
| `Heap_Coalesce` | `Heap_Coalesce` | tentative | merges adjacent free blocks; called by free |
| `Heap_Shrink` | `Heap_Shrink` | tentative | "OLD LENGTH TOO SMALL" |
| `Heap_Check` | `Heap_Check` | tentative | counts blocks, -1 if end marker wrong |
| `sHeapInitialized` | `sHeapInitialised` | tentative | set on first alloc before init |
| `sHeapBytesUsed` | `sHeapBytesUsed` | tentative | += size on alloc, -= on free |
| `sHeapEnd` | `sHeapEnd` | tentative | set from `end & ~7` |
| `sHeapBytesFree` | `sHeapBytesFree` | tentative | end-start at init, -= alloc, += free |
| `sHeapStart` | `sHeapStart` | tentative | first block header; all walks start here |
| `sHeapLargestBlock` | `sHeapLargestWord` | tentative | written only by `Heap_Check` |
| `gAllocTag` (resource TU) | `gHeapTag` / `gAllocTag` | tentative | stored in each new block; set/get by `SetAllocTag`/`GetAllocTag`; purge by tag in `Resource_FreeTag` |
| `D_80184FB0` | `main_BSS_END` (alias) | — | same address as the linker symbol `main_BSS_END` (us 0x80184FB0, p2000 0x801850F0); see below |
| TU `src/game/core/heap` | `src/game/core/heap` | tentative | no file-name string; contents are the heap only |

## Proposed atlas changes

- `D_80184FB0` (and p2000's `D_801850F0`) is not a data label but the end of `.bss`
  (`main_BSS_END` in the splat linker script; `boot/entry.s` already uses it). The C uses
  `main_BSS_END` directly so all four versions link. `mainproc` (tu_19450) references the same
  address; when it is written in C it should use `main_BSS_END` too. Ideally the generated asm would
  also say `main_BSS_END` (e.g. an atlas `const`/alias row), but that is a coordinator/tooling call.
- `sHeapBytesUsed` size 4 (the next 8 bytes are object padding), `sHeapInitialized` size 4; `.bss`
  `sHeapEnd..sHeapLargestBlock` 4 bytes each, all `static` scope in this TU.
- No struct added: the header `{s32 size_free; s32 tag}` is used through `s32 *` (matching needed
  index/byte arithmetic that a struct would not express better). A future `HeapBlock` type could
  be added if other TUs walk the heap (none do).
- New header declarations: `src/game/core/heap.h` (all 12 prototypes),
  `extern s32 gAllocTag` added to `src/game/core/resource.h`.

## Toolchain / matching notes

- Loops: GCC 2.7.2 rotates `while (cond)` loops; the walks with an unrotated top test plus `j` back
  (`Heap_FreeTag`, `Heap_Check`, `Heap_Alloc`) needed `while (TRUE) { word = ...; if (...) break; ... }`.
  The ones with `bgtzl` at the bottom (`Heap_GetFreeTotal`, `Heap_GetLargestFree`) are plain `while`.
- Pointer arithmetic forms matter: `block += (word + 8) >> 2` (sra/sll then add),
  `(s32 *)((u8 *)&block[word >> 2] + 8)` (sll, addu, addiu 8), `(u8 *)block + (word + 8)` (addiu
  then addu), and `block = heap; block += (word >> 2) + 2;` (srl/sll/addiu 8/addu with a fresh
  pointer) each reproduce a different ROM sequence.
- `if (word == END) return count; return -1;` gives the `beq` + delay-slot `count` shape; the
  ternary does not.
- `free`: computing the header pointer `(s32 *)ptr - 2` inside the `if` is needed for the reload
  of the header after the counter stores.
- `Heap_Alloc`: the split path keeps `found = block` and returns `found + 2` (ROM's
  `addu v0,a1,zero; addiu v0,v0,8`).
- `Heap_Reserve` has an 8-byte frame with nothing stored: matched with an unused `s32 unused[2]`
  local (a fake-match; the original probably had some dead local).

## Identification pass (data)

`sHeapLargestBlock` → `sHeapLargestBlock` (tentative): only written by `Heap_Check`, the largest header word.
