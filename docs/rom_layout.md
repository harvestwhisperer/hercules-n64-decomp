# ROM layout

All offsets are ROM file offsets. `p1999` has the same main-segment layout as `us`; `p2000`
is shifted (see the last column). The authoritative split is `config/<ver>/splat.<ver>.yaml`;
per-TU ranges live in `atlas/tus.csv`.

## Boot

| Range (us) | Contents |
|---|---|
| `0x0000–0x0040` | header (CIC 6102/7101, entry `0x80000400`, game code `NHCE`) |
| `0x0040–0x1000` | IPL3 |
| `0x1000–0x1040` | entry stub: `$sp = 0x800F3ED0`, zero `.bss`, `jal 0x80018850` |

IPL3 copies ROM `0x1000–0x101000` to `0x80000400`, so the whole main segment is resident and
**`vram = rom + 0x7FFFF400`**. There is no further code DMA (no overlays).

## Main segment (`0x80000440`)

The SN linker merged each section class across all objects in link order:
all `.rodata`, then all `.text`, then all `.data`, then `.bss`.

| Range (us) | Section | Contents | p2000 |
|---|---|---|---|
| `0x1040–0x8C90` | `.rodata` | game TUs; zlib, libmus?, libgcc `__clz_tab`, libultra at the end | `0x1040–0x8CA0` |
| `0x8C90–0x86CD0` | `.text` | game, SN libsn (host I/O, first TU), zlib inflate | `0x8CA0–0x86E10` |
| `0x86CD0–0x86DA0` | `.text` | rspboot | +0x140 |
| `0x86DA0–0x8DA70` | `.text` | RSP microcode text (ends with a `0xBEEF` marker word) | +0x140 |
| `0x8DA70–0x95A60` | `.text` | CPU library, suspected libmus (command table at `.data` `0xBACB0`) | +0x140 |
| `0x95A60–0xA8BF0` | `.text` | libgultra 2.0I objects (see `atlas/tus.csv`) | +0x140 |
| `0xA8BF0–0xA9230` | `.text` | libgcc (`__udivdi3` etc.) | +0x140 |
| `0xA9230–0xBCBC0` | `.data` | rmon/libultra data first; ucode data and strings ("F3DEX fifo 2.06", "F3DLX.Rej", "F3DLP.Rej") at the end | +0x140 |
| vram `0x800BBFC0–0x80184FB0` | `.bss` | size `0xC8FF0` (same in all versions) | vram +0x140 |

Notes:

- Library `.rodata` order (libmus → libgcc → libultra) differs from library `.text` order
  (libmus → libultra → libgcc); relevant when cutting rodata per TU.
- Code references to ucode: `0x86CD0`/`0x86DA0` (rspboot start/end) from game code; a ucode
  descriptor at `.data` `0xB8D40` points to text `0x89360` / data `0xB99B0`. Per-ucode
  boundaries inside `0x86DA0–0x8DA70` are not cut yet.
- Inter-object padding observed so far is zero-filled (e.g. before rspboot, between libultra
  objects); step 4 checks this across game TUs.

## Resource archive (`rsc`, us `0xBCBC0–0x77EE54`)

Little-endian (built on the PC host), referenced by `RESOURCE.c`:

```
u32 count; u32 count;              // repeated
struct { u32 offset; u32 size; } entries[count];   // offset from archive start
```

Every entry is a zlib stream (inflated by the linked zlib 1.0.8). The second field does not
always equal the inflated size (1,192 of 2,198 differ); its meaning is open. Counts: us 2,198;
p1999 and p2000 2,196 — the two extra retail entries shift resource IDs by +2 in code.

## Audio (`audio`)

libmus banks starting with the header string `N64 PtrTablesV2`, followed by `N64 WaveTables`.

| | first bank | bank headers | end of data | ROM size / pad |
|---|---|---|---|---|
| us | `0x77EE60` | 4 | `0xFFE45E` | 16 MB, `0xFF` |
| p1999 | `0x77EE00` | 13 | `0x1C1A720` | 32 MB, `0x00` |
| p2000 | `0x77EF40` | 4 | `0xFFE53E` | 24 MB, `0xFF` |
