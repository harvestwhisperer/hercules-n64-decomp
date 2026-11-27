# Resources

The resource archive (`rsc`, container format in `docs/rom_layout.md`) holds every model,
animation, texture, level and dialog file. A **resource ID is the archive entry index**. Entry
contents are big-endian (only the archive index is little-endian). `tools/rsc.py types -v <ver>`
classifies every entry from its own layout and names the entries that the level table, the dialog
prefix table and MOJO objects point at: `research/assets/<ver>_rsc_types.tsv`.

| type | us | pal | what | confidence |
|---|---|---|---|---|
| `model` | 1010 | 1013 | RSP model, version `0x0103` | high (code checks the version) |
| `ska` | 389 | 389 | skeletal animation, version 1.00 | high (code checks version and nodes) |
| `dialog` | 231 | 198 | dialog script, one entry per language | high |
| `raw` | 193 | 193 | headerless 8-bit color-indexed texels (paired with a `tlut`) | medium |
| `tlut` | 130 | 130 | 256-color RGBA16 palette (`0x200` bytes) | medium (by size, code loads 256-entry TLUTs) |
| `image` | 117 | 118 | RGBA16/RGBA32 image with a 16-byte header | high |
| `mojo` | 54 | 54 | level layout (`MOJO` chunks) | high |
| `texbank` | 50 | 50 | level texture bank | high (format of its entries inferred) |
| `strings` | 21 | 18 | NUL-separated text, one entry per language | medium (consumer not traced) |
| `text_c`, `ska_le` | 1, 1 | 1, 1 | leftovers: a C `enum` of dialog labels; a little-endian SKA | low (unreferenced) |

p1999 and p2000 have the us set minus two `model` entries. PAL has 6 instead of 7 entries per
dialog prefix and per `strings` set (no second English), 3 more models and 1 more image.

## Loading (`src/game/resource`, RESOURCE.c)

- `D_800FA8F0`: 0x8B6 slots of `{void *data; s32 size; s32 tag}`, indexed by resource ID.
- `Resource_Load(id)` loads a resource on demand (`func_8001AC94`: size from `func_8001D264`,
  `malloc`, inflate with `func_8001D190`) and returns `id`. `rsc_get_data(id)` returns the data
  pointer (`NULL guid(%d) %s %d` with `RESOURCE.c` if it is not loaded). The slot's `tag` is the
  current allocation tag (`func_8001AD8C`/`func_8001AD9C`); `func_8001ADAC(tag)` frees every
  resource with that tag.
- Model slots (0x267): `Resource_LoadModel(slot, id)` / `func_8001B018` / `func_8001B068` load a
  `model` into its own buffer and convert it (`func_80040184`, or `func_800411C0` when the mode
  argument is 2), keeping per-slot bounds, display list and vertex pointers (`D_800F8BE0`,
  `D_800F4BE8`…, `D_800F95B0`, `D_800F8240`, `D_800F6F00`). Loading a resource already in a slot
  copies the slot.
- Animation slots: `Resource_LoadSka(slot, id, x)` loads a `ska` into `D_800AC6F8[slot]` (16 bytes
  per slot); `func_8001AC64(slot)` returns its data for `ska_load`.

Every `Resource_LoadModel` call site passes a `model` ID and every `Resource_LoadSka` call site a `ska`
ID (constant arguments in `actor_type_load`, `func_800099A8`, `func_8000CBF8`, `Mojo_LoadLevel`…).

## `model` (RSP model, version `0x0103`)

Checked by `func_80040184`, `func_800411C0` and `func_8001B5A4` (`wrong rsp vers. Need:%d Is:%d`,
need `0x103`). The loaders relocate the offsets below, then translate the command stream into
F3DEX2 display-list words appended after the file.

```
+00 u16 version            0x0103
+02 u16 flags
+04 s32 vertex count
+08 s32 (unknown; 0x17 in the 4-vertex markers, 0x2F0 in a large model)
+0C s16 node count         table at +14, 0x28 bytes each; +00 and +08 are offsets (+00: name)
+0E s16 (unknown)
+10 s16 texture count      table at +18, 0x0C bytes each: +00 name offset, +04 texture offset,
                           or 0 and +08 s16 = index into the level texture bank (TexBank_Get)
+12 u16 (unknown)
+14 u32 offset of the node table
+18 u32 offset of the texture table
+1C u32 offset of the vertices (16-byte Vtx; s16 x, y, z used for the bounding box)
+20 u32 offset of the command stream
+24 f32 (1.0 in markers, 0.0625 in large models)
```

Command stream (first byte = command, `BAD RSP COMMAND2/3` otherwise), inferred from the words
emitted: 0 → `G_MTX` (`0xDA380003`), 1 → `G_VTX` (count in the low 6 bits), 2/3 →
`G_MODIFYVTX` with `G_MWO_POINT_RGBA` / `G_MWO_POINT_ST` (`0x0210…`/`0x0214…`; the debug string
`MDUV index=%d val=%d,%d`), 4/5 → triangles (`0x06…`, `TRI %d,%d,%d`). An unreferenced string
`version=%x flags=%d #vtxs=%d #dls=%d #textures=%d #nodes=%d` describes the same header.

The same format serves for level geometry, objects, characters and placement markers. MOJO
objects whose name starts with `#` (sectors) are loaded by `func_8001B5A4`, which reads only the
vertices: byte +0C of each vertex is the point number (`Sector[%d] pt %d not found!`), +0D/+0E
extra data. 177 models are 4-vertex placement markers (mostly 0xE0 bytes: `FIRE`, `WARP`,
`SOUND`, `#…` sectors, `@…` camera points).

## `ska` (skeletal animation, version 1.00)

`ska_load` (`src/game/ska`) checks `SKA is version %d.%02d - expecting version %d.%02d` and
`SKA has %d nodes - parser has %d nodes`.

```
+00 u16 version            0x0100
+02 u16 (unknown; varies 0x0F..0xA2, probably frame count — inferred)
+04 u16 node count
+06 u8  two nibbles, each stored +1 in the parser
+07 u8  flags; bit 0: 8 more header bytes at +08
+08/+10 bitstream: per node a 6-bit code (3+1+4 bits), then key data
```

## `mojo` (level layout)

`"MOJO"`, then chunks `{u16 type; u16 length (bytes, header included, bit 0 ignored); ...}`
until type `0xFFFF`. Parsed by `Mojo_LoadLevel` (`src/game/mojo`), which starts after the magic
without checking it. Chunk types seen: 0x01–0x04, 0x10–0x13, 0x1F–0x24, 0x2F, 0x30, 0x31, 0x33,
0x3F, 0x50–0x53, 0x5F. Known from the parser:

- 0x13: load the level's texture bank (`TexBank_Set`, the second `gLevelTable` ID).
- 0x11/0x21/0x22: an object. +04 `char name[10]`, whose first character selects the handling
  (`#` `@` `(` `'` point lists via `func_8001B5A4` with modes 0/1/2/3, `$` `%` `~` model slots
  via `func_8001B068`), +0E u16 model resource ID. `rsc.py types` names models after these
  objects.
- 0x12: a position (s32 x, y, z) for the object being built.

`gLevelTable` (us `0x800B549C`): 64 × `{s32 mojo_id; s32 texbank_id; char name[12]}`.

## `texbank` (level texture bank)

```
u32 count; u32 offset[count];      // offset[0] = (4 + 4*count) rounded up to 8
entry: u8 format; u8 (flags?); u8 log2 width; u8 log2 height; u8 tlut colors - 1; u8 pad[3];
       [tlut, RGBA16] texels       // entries 8-aligned
```

`TexBank_Set` keeps the bank (`D_800F789C`); `TexBank_Get(i)` returns entry `i`. Entry
format, from sizes (all fit): 3 = CI8 with a TLUT of `byte4 + 1` colors, 4 = RGBA16,
5 = RGBA32; 1 = an 8-bit format without TLUT (unconfirmed). One bank (`titlelev`) is empty
(`count = 0`).

## `dialog`

`Dialog_LoadByName` finds the dialog name prefix in `D_800B5D18` (`{s32 id; char prefix[8]}`, ends
with `POOPY`), loads `id + D_800BDE58` (the language index) and relocates it with
`Dialog_Relocate`. One ID per language: en, fr, de, it, nl, es, and in us/p1999/p2000 a seventh
English copy that carries a label for every line (layout of an earlier script; inferred).

```
+00 s16 dialog count; +02 u16 (unknown); +04 u32 offset of the dialog table (8)
dialog (0x4C bytes): +00 name offset ("DLCAT_START"), then (count, offset) pairs at
+10/+14, +18/+1C, +20/+24, +28/+2C, +30/+34, +38/+3C (array of offsets), +40/+44/+48
(array of 0x20-byte records with offsets at +00, +08, +10, +18)
```

## `image` (16-byte header)

```
u32 width; u32 height; u32 bpp (16 = RGBA16, 32 = RGBA32); u32 (≤ width; unknown); texels
```

Read by `DrawImage` (+0 width, +4 height, switch on +8), `func_8001F8BC` and
`Draw3DSprite` (+8 selects 16/32-bit). Sizes match `0x10 + width·height·bpp/8` for all 117.

## `tlut` and `raw` (color-indexed images)

`DrawImageCI8(texels, tlut, ..., width, height, ...)` draws a CI8 image with a 256-color
RGBA16 TLUT; `func_800205C8`/`func_800205F0` set/clear the alpha bit of all 256 colors. The
`0x200`-byte entries are those TLUTs; 130 of the 193 `raw` entries sit next to one. Sizes
from code: `0x13380` = 328×240 (title backgrounds, `FrontEnd_Init`), `0xA20` = 144×18. Other
sizes (`0x400`, `0xC30`, `0x21C0`, `0x880`) have no traced consumer yet. The 39 `0x99C0`
entries (us 1897–1936) have no TLUT neighbour and no consumer found.

## `strings`

NUL-separated string tables, one entry per language like `dialog`: the credits
(`4Programming`…, 529–535), item names (`World Map`…, 1322–1328) and the legal screen
(`WARNING`…, 1954–1960). Consumers not traced.

## Leftovers

- `text_c` (us 674): a C header, `enum { DLAPHRO_FIRSTCONTACT, … }`, the dialog label enum.
- `ska_le` (us 1910): a SKA whose header is still little-endian (version bytes `00 01`).
- us 2158 (`34 12 01 00`, 0x170 bytes) is unidentified (`raw`).

## Audio banks (outside the archive)

- `bank1` is the libmus music bank (`ptr_bank_t` "N64 PtrTablesV2" + "N64 WaveTables"), given to
  `MusInitialize` by `func_8002461C`.
- `bank2_tbl`…`bank4_tbl` are libmus sound-effect banks (`fx_header_t`, `player.h`):
  `number_of_components`, `number_of_effects`, `num_waves` (0x92/0x95/0x5E, repeated), `flags`,
  `ptr_addr` = 0, `wave_table` (offset), then `fx_t effects[]` = `{fxdata offset, priority 100}`.
  `func_8002474C` loads each with its pointer bank: `MusPtrBankInitialize`,
  `MusFxBankInitialize`, `MusFxBankSetPtrBank`.
- p1999 `audio/p1999_extra` (`0xFFE400–0x1C1A720`): `0xFF` up to `0x10E0000`, then audio that no
  p1999 code addresses (no `lui 0xB0FF–0xB1C2`) and that appears nowhere else in any version.
  The `0xFF` run ending exactly at `0x10E0000` suggests the data beyond it was left over
  from an earlier, larger image (inferred).
  - `0x10E0000–0x119986B`: headerless VADPCM (a valid frame header every 9 bytes, one phase
    throughout), ~61 s at 22.05 kHz. Its bank header is missing, so it decodes only with a
    borrowed codebook. A small unparsed table follows it, up to the first "N64 WaveTables".
  - From `0x11998A0`: nine single-sample banks, each an "N64 WaveTables" block followed by its
    "N64 PtrTablesV2" (count 1, order-2 codebook with 4 predictors):

    | bank (PtrTables) | sample | length @22.05 kHz | loop | character |
    |---|---|---|---|---|
    | `0x12BC340` | `0x122A81` | 96.0 s | whole sample, forever | continuous (music) |
    | `0x13E9AB0` | `0x12D5DB` | 99.5 s | whole sample, forever | continuous (music) |
    | `0x13E9C30` | `0x12281D` | 95.9 s | whole sample, forever | continuous (music) |
    | `0x150C5E0` | `0x135EE5` | 102.4 s | whole sample, forever | continuous (music) |
    | `0x165EBA0` | `0x1C52A` | 9.4 s | none | gaps (jingle or speech) |
    | `0x165ECF0` | `0x1244A9` | 96.5 s | whole sample, forever | continuous (music) |
    | `0x180EC50` | `0x8B90E` | 46.1 s | none; basenote 12 | gaps (jingle or speech) |
    | `0x191EB60` | `0x10FDA3` | 89.8 s | whole sample, forever | continuous (music) |
    | `0x191ECE0` | `0x1854` | 0.5 s | none | short sound |

    "Loop forever" is loop start 16, end = last sample, count `0xFFFFFFFF`. Six ~1.5-minute
    endless loops are the shape of streamed background music, i.e. an abandoned approach to
    music beside the sequenced bank1 (inferred: the playback rate is not known, so 22.05 kHz is
    an assumption). `tools/rsc.py` does not extract them; decoded with hm64-decomp's VADPCM decoder
    (`tools/libhm64/audio/wavetable`).
