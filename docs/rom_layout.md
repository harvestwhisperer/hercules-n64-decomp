# ROM layout

All offsets are ROM file offsets. `p1999` has the same main-segment layout as `us`; `p2000`
is shifted (see the last column); `pal` has `.rodata` +0x80, game `.text` growing to +0x620,
and everything from rspboot on at exactly +0x620 (`.bss` at vram `0x800BC5E0`, same size;
resource archive at `0xBD1E0`; audio at us −0xE220). The authoritative split is `config/<ver>/splat.<ver>.yaml`;
per-TU ranges live in `atlas/tus.csv`. The link follows `spec` (object order, section classes),
which `tools/mkldscript.py` turns into the linker script; it reproduces this layout, and a
`SHIFTABLE=1` build (branch `dev`) lets it move (`docs/roadmap.md` step 10).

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
all `.rodata`, then all `.text`, then all `.data`, then `.bss`. The configs cut `.rodata` and
`.data` per TU as well (`tools/sect_split.py`), and `.bss`.

| Range (us) | Section | Contents | p2000 |
|---|---|---|---|
| `0x1040–0x8C90` | `.rodata` | game TUs, libmus, zlib, libgcc, libultra (owners: `research/tu/owners.tsv`) | `0x1040–0x8CA0` |
| `0x8C90–0x86CD0` | `.text` | libsn (`lib/libsn/*`), then the game: 58 TUs `src/game/*` | `0x8CA0–0x86E10` |
| `0x86CD0–0x86DA0` | `.text` | rspboot | +0x140 |
| `0x86DA0–0x8DA70` | `.text` | RSP microcode text, six objects (table below) | +0x140 |
| `0x8DA70–0x95A60` | `.text` | `src/tu_8DA70` (1 function), libmus 3.14-era objects `lib/libmus/src/{player,player_fx,aud_dma,aud_sched,aud_thread,aud_samples,lib_memory}` (`jumptable` at `.data` `0xBACB0`), then zlib 1.0.8 `lib/zlib/*` from `0x924B0` | +0x140 |
| `0x95A60–0xA8BD0` | `.text` | libgultra 2.0I, 163 objects (5 data-only), linked from the ultralib archive (`atlas/tus.csv`) | +0x140 |
| `0xA8BF0–0xA9230` | `.text` | libgcc (`__udivdi3` etc.) | +0x140 |
| `0xA9230–0xBCBC0` | `.data` | per object, in the `.text` object order: libsn, game, RSP microcode data (`0xB8DB0–0xBACB0`), libmus, zlib, libultra | +0x140 |
| vram `0x800BBFC0–0x80184FB0` | `.bss` | size `0xC8FF0` (same in all versions) | vram +0x140 |

Notes:

- Each class is in object order, but the order can differ per class: libgcc's `.rodata` comes
  before libultra's, its `.text` after. Every object's `.text`, `.rodata` and `.data` piece
  starts 16-aligned.
- `.rodata` is file-local: all 1,976 code-referenced game/lib labels are used by one TU only
  (except two libultra pairs), and game `.rodata` follows the game TU order exactly.
- `.data` is in object order but shared across TUs, so owners are inferred (monotone assignment
  agreeing with references; `tools/tu_owner.py`, basis per label in `research/tu/owners.tsv`).
- `.bss` is in object order like the other classes: each object's statics (`.lcomm`), then the
  commons (`.comm`, tentative/uninitialized globals) it is the first object to declare. The SN
  linker orders an object's commons its own way, but they stay inside that object's region, so
  every common has a definite owner. Game code follows the same rule: `tu_0A450`, the first game
  object, carries the bulk of the shared globals (`0x800BC970–0x800C81C0`), then the other game
  objects' statics and commons follow in TU order, then `tu_8DA70`, libmus, zlib and libultra.
  Library `.bss` is placed and named from the library objects (`tools/bss_lib.py`); game `.bss`
  owners come from the same in-order assignment as `.data` (`tools/tu_owner.py`). The boot `$sp`
  (`0x800F3ED0`) points into a `resource` array: the boot code borrows game `.bss` as its stack.
  libsn's stack and save area are commons of `host_io` (its hand-written `.s` has no `.bss`).
- RSP microcode (libultra 2.0I objects, linked after the game objects). Each is a `textbin` piece
  plus a `databin` piece (one `.s` per microcode). Same bytes and sizes in every version; p2000
  is at +0x140 and PAL at +0x620 for both text and data.

  | TU (`rsp/…`) | text (us) | data (us) | identified by |
  |---|---|---|---|
  | `rspboot` | `0x86CD0–0x86DA0` | – | `rspbootTextStart/End` (libmus `aud_sched`, game task setup) |
  | `gspF3DEX_fifo` | `0x86DA0–0x881D0` | `0xB8DB0–0xB95A0` | data string "F3DEX 1.23": no `.NoN` tag (NoN builds carry one, as `.Rej` builds do), and the code writes 1 (clear XBUS) to `DPC_STATUS`, so RDP output goes through DRAM: the plain fifo build, the only non-NoN F3DEX 1.x in libultra 2.0I |
  | `gspF3DEX2_Rej_fifo` | `0x881D0–0x89360` | `0xB95A0–0xB99B0` | "F3DEX.Rej fifo 2.06" |
  | `gspF3DEX2_fifo` | `0x89360–0x8A6F0` | `0xB99B0–0xB9DD0` | "F3DEX fifo 2.06"; the game's gfx task table (`.data` `0xB8D40`) |
  | `gspF3DLX2_Rej_fifo` | `0x8A6F0–0x8B880` | `0xB9DD0–0xBA1E0` | "F3DLX.Rej fifo 2.06" |
  | `aspMain` | `0x8B880–0x8C6A0` | `0xBA1E0–0xBA4B0` | libmus `__MusIntThreadProcess` (`aspMainTextStart/DataStart`) |
  | `gspF3DLP_Rej_fifo` | `0x8C6A0–0x8DA70` | `0xBA4B0–0xBACB0` | "F3DLP.Rej 1.23" |

  Bounds: code references (rspboot, F3DEX2 fifo, aspMain), the version string at the same
  offset in each data block (+0x146 in F3DEX2 data, +0x2AE in F3DEX 1.x data), and the overlay
  tables at the start of the F3DEX 1.x data (text sizes 0x1430 and 0x13C8; both texts end with
  the `0xBEEF` word, then padding). The two `.Rej` F3DEX2 data blocks are 0x410 bytes and almost
  identical. Only F3DEX2 fifo and aspMain are used; the other four are linked but unreferenced.
- Inter-object padding is zero-filled everywhere (all four versions).

## Resource archive (`rsc`, us `0xBCBC0–0x77EE54`)

Little-endian (built on the PC host). Read by `Rsc_LoadIndex` (RESOURCE.c region), which
builds the cart address `0xB00BCBC0` and checks the count ("Too many files in .RSC").

```
u32 count; u32 count;                               // repeated; includes the terminator
struct { u32 offset; u32 size; } entries[count];    // offset from archive start
```

- Entry *i* is a zlib stream (inflated by the linked zlib 1.0.8) at `offset[i]`; it inflates
  to `size` rounded up to 8 bytes, so `size` is the unpadded length.
- The last entry is a terminator: size 0, offset = end of the last stream.
- us: 2,197 resources; p1999 and p2000: 2,195 (identical to each other).
- Resources reference other resources by **big-endian `u16` resource ID** (seen in `MOJO`
  entries and in the level table in `.data` near `D_800B54C6`).
- Leading-bytes census and per-entry hashes: `research/assets/<ver>_rsc_index.tsv`
  (`tools/rsc.py index|extract|diff`). The resource ID is the entry index.
- Entry types (models, SKA animations, MOJO levels, texture banks, dialog, images, TLUTs) and
  their formats: `docs/resources.md`; per-entry types: `research/assets/<ver>_rsc_types.tsv`
  (`tools/rsc.py types`).

## Audio (libmus)

Bank cart addresses are built in code (`Audio_InitMusic`, `Audio_LoadFxBanks`, `lui 0xB0xx/addiu`);
the songs region is listed in `.data` (`gSongTable` in us: 18 `(cart start, cart end, 0)` triples).
Split per piece in the splat configs (`assets/<ver>/audio/`).

| piece (us) | range | contents |
|---|---|---|
| bank1 | ptr `0x77EE60`, wave `0x788280–0x9B7820` | `N64 PtrTablesV2` (libmus `ptr_bank_t`, 188 instruments) + `N64 WaveTables` |
| bank2 | ptr `0x9B7820`, wave `0x9BDCC0–0xBA5820`, tbl `–0xBA67E0` | as above + table |
| bank3 | ptr `0xBA67E0`, wave `0xBACAA0–0xD9C680`, tbl `–0xD9D6A0` | as above + table |
| bank4 | ptr `0xD9D6A0`, wave `0xDA1520–0xFD49E0`, tbl `–0xFD5420` | as above + table |
| seq_00–seq_17 | `0xFD5420–0xFFE460` | 18 contiguous blobs from the `.data` table (suspected songs) |

`bankN_tbl` (banks 2–4) are libmus sound-effect banks (`fx_header_t`), initialised by
`Audio_LoadFxBanks` with `MusFxBankInitialize` and attached to that bank's pointer table
(`docs/resources.md`).

All 29 pieces are byte-identical in us, p1999 and p2000 (p1999 offsets −0x60, p2000 +0xE0).
p1999 additionally has `audio/p1999_extra` (`0xFFE400–0x1C1A720`, 12.7 MB): nine
single-sample banks (one long ADPCM sample each) that no p1999 code addresses
(`docs/resources.md`).

| | end of data | ROM size / pad |
|---|---|---|
| us | `0xFFE460` | 16 MB, `0xFF` |
| p1999 | `0x1C1A720` | 32 MB, `0x00` |
| p2000 | `0xFFE540` | 24 MB, `0xFF` |
