# Resources

The resource archive (`rsc`, container format in `docs/rom_layout.md`) holds every model,
animation, texture, level and dialog file. A **resource ID is the archive entry index**. Entry
contents are big-endian (only the archive index is little-endian). `tools/rsc.py types -v <ver>`
classifies every entry from its own layout and names the entries that the level table, the dialog
prefix table, the story picture and dialog face tables and MOJO objects point at:
`research/assets/<ver>_rsc_types.tsv`. `tools/assets/extract.py` writes the images (as PNG), the
audio banks (as AIFC/WAV), the models (as glTF) and the animations (as JSON and glTF) of a
version: `docs/assets.md`.

| type | us | pal | what | confidence |
|---|---|---|---|---|
| `model` | 1010 | 1013 | RSP model, version `0x0103` | high (code checks the version) |
| `ska` | 389 | 389 | skeletal animation, version 1.00 | high (code checks version and nodes) |
| `dialog` | 231 | 198 | dialog script, one entry per language | high |
| `ci8` | 190 | 190 | headerless CI8 texels; size gives the dimensions (table below) | high (draw calls); 2 unreferenced icons by size |
| `tlut` | 130 | 130 | 256-color RGBA16 palette (`0x200` bytes) | high (loaded beside `ci8`, `gDPLoadTLUT`) |
| `image` | 117 | 118 | RGBA16/RGBA32 image with a 16-byte header | high |
| `mojo` | 54 | 54 | level layout (`MOJO` chunks) | high |
| `texbank` | 50 | 50 | level texture bank | high (format of its entries inferred) |
| `strings` | 21 | 18 | NUL-separated text, one entry per language | high (three consumers traced) |
| `i8` | 2 | 2 | headerless 8-bit intensity texels | high (draw code sets `G_IM_FMT_I`) |
| `text_c`, `ska_le`, `tab_le` | 1, 1, 1 | 1, 1, 1 | leftovers: a C `enum` of dialog labels; a little-endian SKA; a PC-side table | low (unreferenced) |

p1999 and p2000 have the us set minus two `model` entries. PAL has 6 instead of 7 entries per
dialog prefix and per `strings` set (no second English), 3 more models and 1 more image.

## Loading (`src/game/core/resource`, RESOURCE.c)

- `gResources`: 0x8B6 slots of `{void *data; s32 size; s32 tag}`, indexed by resource ID.
- `Resource_Load(id)` loads a resource on demand (`Resource_Read`: size from `Rsc_GetSize`,
  `malloc`, inflate with `Rsc_Read`) and returns `id`. `rsc_get_data(id)` returns the data
  pointer (`NULL guid(%d) %s %d` with `RESOURCE.c` if it is not loaded). The slot's `tag` is the
  current allocation tag (`SetAllocTag`/`GetAllocTag`); `Resource_FreeTag(tag)` frees every
  resource with that tag.
- Model slots (0x267): `Resource_LoadModel(slot, id)` / `Resource_LoadModelMode0` / `ModelSlot_LoadWithGeom` load a
  `model` into its own buffer and convert it (`Model_Convert`, or `Model_ConvertMode2` when the mode
  argument is 2), keeping per-slot bounds, display list and vertex pointers (`gModelSlotDL`,
  `gModelSlotBoundsMin`…, `gModelSlotVtx`, `gModelSlotTriBounds`, `gModelSlotTris`). Loading a resource already in a slot
  copies the slot.
- Animation slots: `Resource_LoadSka(slot, id, x)` loads a `ska` into `gSkaSlots[slot]` (16 bytes
  per slot); `Resource_GetSka(slot)` returns its data for `ska_load`.

Every `Resource_LoadModel` call site passes a `model` ID and every `Resource_LoadSka` call site a `ska`
ID (constant arguments in `actor_type_load`, `Game_LoadSharedResources`, `Breakables_LoadModels`, `Mojo_LoadLevel`…).

## `model` (RSP model, version `0x0103`)

Checked by `Model_Convert`, `Model_ConvertMode2` and `Sector_Load` (`wrong rsp vers. Need:%d Is:%d`,
need `0x103`). The loaders relocate the offsets below, then translate the command stream into
F3DEX2 display-list words appended after the file (`ModelHeader`, `ModelNode`, `ModelTexture` in
`include/types/model.h`).

```
+00 u16 version            0x0103
+02 u16 flags              bit 1: vertex cn bytes are normals, else colors; bits 0 and 2: set in
                           every model with nodes (us: 0 ×933, 2 ×7, 5 ×22, 7 ×48)
+04 s32 vertex count
+08 s32 display-list count ("#dls=%d" debug print)
+0C s16 node count         table at +14, 0x28 bytes each (below); 0 in static models
+0E s16 root node          Model_BuildNodeMatrices starts there
+10 s16 texture count      table at +18, 0x0C bytes each: +00 name offset, +04 texture offset,
                           or 0 and +08 s16 = index into the level texture bank (TexBank_Get)
+12 u16 (unknown)
+14 u32 offset of the node table
+18 u32 offset of the texture table
+1C u32 offset of the vertices (16-byte Vtx: s16 x, y, z; u16 flag; s16 s, t; u8 cn[4])
+20 u32 offset of the command stream
+24 f32 model scale        node translations and the skeleton are scaled by it (1.0 in static
                           models; 0.0625 in 62, 0.125 in 2 and 1.0 in 6 of the 70 with nodes)
```

Node: `+00` name offset (3ds Max names: `Bip01 L Calf`, `!Sheath`, `!Weapon`…), `+04` s16 parent
(-1 for the root), `+06` s16 child count, `+08` offset of the s16 child indices, `+10` f32
translation[3], `+1C` f32 rotation[3] (radians). Texture data has the texture bank entry layout
(`texbank` below), whether in the model or in the bank.

Command stream (`Model_Convert`; first byte = command, `BAD RSP COMMAND2/3` otherwise):

| cmd | bytes | effect |
|---|---|---|
| 0 | 3 | `G_MTX` load of node matrix `b1 \| b2 << 8` (segment 1 = the node matrices of this frame) |
| 1 | 2 | `G_VTX`: the next `b1 & 0x3F` vertices of the table into the vertex buffer after the previous load (from entry 0 after a triangle) |
| 2 | 6 | `G_MODIFYVTX` `G_MWO_POINT_RGBA` of buffer entry `b1` to `b2..b5` |
| 3 | 6 | `G_MODIFYVTX` `G_MWO_POINT_ST` of buffer entry `b1` to s16 `b2b3`, `b4b5` (not in model slot 0x85) |
| 4 | 3 | one triangle: u16 `b1b2`, three 5-bit buffer indices |
| 5 | 5 | two triangles |
| 6 | 8 | texture `b2` (format, size and TLUT from its header), S clamp/mirror `b4 & 3`, T `(b4 >> 2) & 3` (not loaded in model slots 0x6A–0x71) |
| `0xFF` | 1 | end |

Every stream in every version parses to the end, starts with a node matrix when the model has
nodes, and loads exactly `vertex count` vertices. An unreferenced string
`version=%x flags=%d #vtxs=%d #dls=%d #textures=%d #nodes=%d` describes the same header.

- Nodes (high): a vertex is transformed by the node matrix selected before its load, so the
  vertices of a model with nodes are in their node's space, and triangles join vertices of
  different nodes (rigid skinning, one node per vertex). `Model_BuildNodeMatrices` builds the
  node matrices from the root down: rotations add up as Euler angles (the node's angles plus its
  parent's accumulated angles, applied x, y, z), translations are rotated by the parent's
  accumulated rotation and scaled by its scale, starting from the model scale
  (`ModelActor_Draw`). 70 models have nodes (us): characters, animals, chests, barrels, the
  breakable statues and walls. The others (static) have no matrix command.
- Vertex shading (high): the cn bytes of the 55 models with flag bit 1 are unit normals (all of
  them, length ~127); the others are colors. The converter sets cn[3] to `0x80` on load.
- Texture coordinates (high): objects are drawn with `gSPTexture(0x8000, 0x8000)` (texture state
  `0x57` of `Obj_SetDrawState`), so a vertex's s, t are twice its texel coordinates (s10.5);
  `G_MWO_POINT_ST` values are already scaled. Triangles mapped with edited coordinates have the
  same texel density as those mapped with vertex coordinates (median ratio 1.0 over 348 model
  textures).
- Winding (high): triangles are counter-clockwise around their vertex normals (18475 of the
  18647 triangles of the models with normals, us). The game draws them mirrored: `guPerspective` with aspect `-4/3` (`main.c`) flips X on
  screen, and `RenderState_Set` culls `G_CULL_FRONT`. The front-end title model (us 2110) reads
  "HERCULES" only when mirrored.
- Mode 2 (`Model_ConvertMode2`, MOJO objects of draw classes 4, 5, 6, 11 and 12: scrolling
  water and clouds) loads RGBA16 textures `gModelRgba16Repeat + 1` heights tall and RGBA32 ones as 32×32,
  both with 32×32 wrap masks, and omits the alpha-compare prelude.
- Texture bank (high): 543 models (us) take some textures from the bank (`TexBank_Get`), which
  is the bank of the level being loaded. Every such model that a MOJO places is placed by levels
  with one bank only; six are placed by no MOJO and loaded by no code (us 405, 861, 862, 1578,
  1826, 2123), each among one level's objects in the archive.

The same format serves for level geometry, objects, characters and placement markers. MOJO
objects whose name starts with `#` (sectors) are loaded by `Sector_Load`, which reads only the
vertices: byte +0C of each vertex is the point number (`Sector[%d] pt %d not found!`), +0D/+0E
extra data. 177 models are 4-vertex placement markers (mostly 0xE0 bytes: `FIRE`, `WARP`,
`SOUND`, `#…` sectors, `@…` camera points).

## `ska` (skeletal animation, version 1.00)

`ska_load` (`src/game/gfx/ska`) checks `SKA is version %d.%02d - expecting version %d.%02d` and
`SKA has %d nodes - parser has %d nodes` (the node count must be the model's).

```
+00 u16 version            0x0100
+02 u16 key count
+04 u16 node count
+06 u8  low nibble: frames per key - 1; high nibble: rotation shift - 1 (rotation unit
        2π / 2^shift)
+07 u8  flags; bit 0: scale keys, and f32 scale range[2] at +08 (scale = [0] + value × [1];
        otherwise sSkaDefaultScaleRange, 1.0 and 0.0)
+08/+10 bit stream, least significant bit first
```

Bit stream (`ska_load`, `ska_decode_key`; high: the decoder ends exactly at the end of all 389
resources in every version): per node a 6-bit channel code (bit 5 scale, bit 4 translation,
bits 0–3 the largest rotation width, 15 meaning 17). Then per key: 4-bit widths (15 = 17) of
scale (with flag bit 0 only), rotation and translation values, then per node:

- scale (scale channel, nonzero width): a presence bit, then three signed values;
- rotation (nonzero width): a 3-bit axis mask, then per axis a signed value of
  min(key width, channel width) bits; values ≥ 0 get + 1 (a present axis is never 0);
- translation (translation channel, nonzero width): a presence bit, then three signed values.

The values are second differences: keys 0 and 1 set the per-node delta, later keys add to it,
and the delta adds to the value. Values start (`ska_rewind`) at the model's bind pose, in
stream units: translation × model scale, rotation × 2^shift / 2π (truncated). A pose is
scale, rotation in radians and translation / model scale per node; `ska_anim_set_time`
interpolates linearly between keys `frames per key` frames apart and wraps after key count −
1 intervals. `ModelActor_AnimLoop` advances `speed / 256 × Δt / 0.03` frames, so a frame
lasts 0.03 s at speed 256. In all versions: rotation shift 9 (512 units per turn) for all 389,
1 frame per key for 384 and 4 for 5, scale keys in 9.

## `mojo` (level layout)

`"MOJO"`, then chunks `{u16 type; u16 length (bytes, header included, bit 0 ignored); ...}`
until type `0xFFFF`. Parsed by `Mojo_LoadLevel` (`src/game/world/mojo`), which starts after the magic
without checking it. Chunk types in the levels (all versions): 0x01–0x04, 0x10–0x13, 0x1F, 0x20,
0x21, 0x24, 0x2F, 0x30, 0x31, 0x33, 0x3F, 0x50, 0x51, 0x53, 0x5F; the loader also handles 0x22
and 0x52, which no level uses. Every chunk is described in `research/decomp/mojo.md` (chunk table,
property keys, object kinds, draw classes, actor types); in short:

- Sections: 0x50…0x5F player start, 0x10…0x1F scenery, 0x20…0x2F objects, 0x30…0x3F actors.
  Inside a section, 0x01 resets the object template (`tmpl`), then 0x04 (draw class), the model
  chunk or 0x31 (actor type) and 0x03 properties (`s32 key, value`) build it, and each position
  chunk (0x12 scenery, 0x24 object, 0x33 actor, 0x53 player; `s32 x, y, z`) creates one instance,
  rotated by a following 0x02 (`s32` degrees). The template is reset only by 0x01, 0x10 and 0x20,
  so actor groups that repeat 0x31/0x03/0x33 without 0x01 keep the earlier parameters.
- 0x11/0x21/0x22 (20 bytes): `char name[10]` (its first and third characters select the
  handling: `#` `@` `(` `'` point lists via `Sector_Load` modes 0/1/2/3, third character `'`
  mode 4, `$` `%` `~` model slot variants, `)` cut-out, `-` no collision), `u16` model resource
  ID, 4 zero bytes. `rsc.py types` names models after these objects.
- 0x13 (20 bytes): `TexBank_Set` of the level table's bank (`gLevelTable[area].texbank_id`); the
  chunk's own 16 bytes, the level name (`alpsius`), are not read.
- 0x51 (12 bytes): the current object is the player (`gPlayer`); its 8 bytes are zero and unread.
- 0x03 keys 11–21 are the eleven parameters p0–p10 (`MojoParams`), each set only when non-zero.

`gLevelTable` (us `0x800B549C`): 64 × `{s32 mojo_id; s32 texbank_id; char name[12]}`.

## `texbank` (level texture bank)

```
u32 count; u32 offset[count];      // offset[0] = (4 + 4*count) rounded up to 8
entry: u8 format; u8 (flags?); u8 log2 width; u8 log2 height; u8 tlut colors - 1; u8 pad[3];
       [tlut, RGBA16] texels       // entries 8-aligned
```

`TexBank_Set` keeps the bank (`gTexBank`); `TexBank_Get(i)` returns entry `i`. Entry
format (high: the model converters' texture command in `src/game/gfx/model`, sizes all fit):
1 = CI4 and 3 = CI8, each with a TLUT of `byte4 + 1` colors at +8 and the texels after it
padded to a multiple of 4 colors (`+8 + ((byte4 + 4) & ~3) * 2`); 4 = RGBA16, 5 = RGBA32,
texels at +8. Byte 1 bit 1 is passed to `func_80042004`. One bank (`titlelev`) is empty
(`count = 0`).

## `dialog`

`Dialog_LoadByName` finds the dialog name prefix in `gDialogPrefixes` (`{s32 id; char prefix[8]}`, ends
with `POOPY`), loads `id + gLanguage` (the language index), relocates it with
`Dialog_Relocate` and opens the dialog whose name equals the full name. One ID per language: en,
fr, de, it, nl, es, and in us/p1999/p2000 a seventh English copy (`en2`; PAL has none).

Layout (`include/types/dialog.h`; every pointer is an offset from the file start until
`Dialog_Relocate`): `DialogFile` `{s16 count; u16 (unknown); u32 dialogs}`, then `Dialog`s of
0x4C bytes: name, box (`unk_4`), face (`gDialogFaceIds` index, 28 = the player's face, out of
range = no face), face side, `next`, sound and bank, then (count, offset) pairs of `DialogOp`
variable changes, `DialogOp` item changes, `DialogCond` conditions, `DialogAnim` animations,
`DialogCam` camera cuts, pages (`char *[]`), and choices (question + `DialogChoice[]`, 0x20 bytes,
each with its own changes, conditions and `next`). Ops are `value = value * mul + add` on a
`gDialogVars` word or a `gItems` count (item 2: the player's health); conditions compare a
variable or item count with a constant (`==` `<` `<=` `>` `>=` `&` `&&` `|` `||` `!=`) and jump
to a dialog. `Dialog_Update` (`src/game/ui/dialog`) runs them; `tools/assets/extract.py dialog`
writes each file as a script in that order (`docs/assets.md`).

Names: in the six shipped languages only the dialogs started by name carry their full name
(`DLAPHRO_FIRSTCONTACT`); dialogs reached only through `next`, conditions and choices are labelled
by their suffix alone (`1`, `NEXT`), 501 of the 1493 us dialogs having a full name. `en2` has full
names throughout but is an earlier script: 982 dialogs, different text and faces (us `DLAPHRO`:
"Iolaus! Thank the gods!" with face 11 where `en` has "Thank the gods!" with face 12).

Text uses the font 0 glyph table (below, `strings`).

## `image` (16-byte header)

```
u32 width; u32 height; u32 bpp (16 = RGBA16, 32 = RGBA32); u32 (≤ width; unknown); texels
```

Read by `DrawImage` (+0 width, +4 height, switch on +8), `DrawScrollingTile` and
`Draw3DSprite` (+8 selects 16/32-bit). Sizes match `0x10 + width·height·bpp/8` for all 117.

## `tlut`, `ci8` and `i8` (headerless 8-bit images)

`DrawImageCI8(texels, tlut, x, y, ?, first_row, rows, width, height, u8 rgba[4])` draws a CI8
image with a 256-color RGBA16 TLUT (`G_IM_FMT_CI`, `G_IM_SIZ_8b` tiles), `rows` rows (all if 0)
starting at row `first_row`; `DrawImageCI8Plain` takes the same arguments without the color.
`DrawImageCI8Scaled` (scaled), `Dissolve_Update` and `DrawScrollingPanorama` also draw CI8. `Tlut_SetAlphaAll` /
`Tlut_ClearAlphaAt` set/clear the alpha bit of all 256 colors. Callers pass `rsc_get_data` of a `ci8`
ID and of a `tlut` ID, usually the one just before it (some TLUTs are shared). The dimensions are
the draw calls' `width`/`height` arguments and match every size exactly (us IDs):

| size | W×H | IDs | drawn by / use |
|---|---|---|---|
| `0x13380` | 328×240 | 456, 875, 1464, 1671 | `FrontEnd_Init`/`FrontEnd_Draw`, `StoryPicture_Draw`, save screens: full-screen backgrounds |
| `0x12C00` | 320×240 | 1385, 2157 | pause screens (`Pause_DrawStats`, `Pause_DrawInventory`) |
| `0x126B0` | 328×230 | 1500 | pause screen `Pause_DrawMap` |
| `0x13000` | 512×152 | 2114 | `DrawScrollingPanorama`: title panorama, 38 strips of 4 rows, texels from +0x10, S scrolled by 2 per frame (`sPanoramaScrollS`) |
| `0x99C0` | 328×120 | 1897–1936 | story pictures (below) |
| `0x5300` | 256×83 | 1993 | dialog box (`Dialog_Update`) |
| `0x3CC0`, `0x2820` | 96×162, 96×107 | 1672, 2116 | save menus (`DevScreen_Draw`, `Legal_Draw`) |
| `0x2B58` | 152×73 | 522 | front end (`FrontEnd_Draw`) |
| `0x2900` | 128×82 | 1177, 1206, 1450 | pause (`Pause_DrawStats`) |
| `0x26C0` | 320×31 | 1069 | HUD bar (`Hud_Update`) |
| `0x21C0` | 96×90 | 1884–1896 (even), 2030–2036 | save slot pictures: one per level (`FrontEnd_MenuUpdate` switch on the slot's level), `2030 + language` for an empty slot ("Start A New Game"); TLUTs 1883… and 2029 |
| `0x1000` | 64×64 | 483, 795, 906, 1260, 1496 | HUD, top right (`Hud_Update`) |
| `0xC30` | 48×65 | 803–853 (odd) | dialog faces (below) |
| `0xB40` | 96×30 | 432, 434, 439, 441, 450, 473 | front-end menu (`FrontEnd_LanguageMenuUpdate` loads, `FrontEnd_Draw` draws) |
| `0xF00` | 128×30 | pal 434 | PAL only: the fifth front-end menu item, drawn wider |
| `0xA20` | 144×18 | 1945–1951 | `1945 + language`: "PLEASE SELECT A FILE" title (`FrontEnd_Draw`) |
| `0x900` | 64×36 | 1540, 1542 | pause tabs |
| `0x880` | 128×17 | 1298–1304, 1502–1510, 1727–1733 (even) | localized pause titles, PAL only (below) |
| `0x800` | 64×32 | 1676 | `Dissolve_Update`: fade dissolve; the TLUT's alpha bits are switched one color per step |
| `0x400` | 32×32 | 367–374, 537, 539, 1306–1446 | icons (below) |
| `0x260` | 32×19 | 1528–1538 (even) | pause icons |
| `0x100` | 16×16 | 413, 414, 1408–1418 (even) | pause icons |

Icons (high): `gIconTable` is an icon table of resource IDs, `[k]` the image and `[k + 1]` its
TLUT. `Item_LoadIcon(k)` loads item icons (immediate IDs in a switch), `Hud_LoadPictures` and
`Pause_OpenStats` the rest; the pause screens draw `gIconTable[icon]` with `gIconTable[icon + 1]` at
32×32, 32×19 or 16×16. The item table `gItems+0x10` (91 × 0x18 bytes) holds the name pointer at +0
and the icon index at +4. Indices 15–21 (us 367–374 without 372) share TLUT 372 at index 22 and
are drawn 32×32 by `Hud_Update` as `gIconTable[gPlayer->unk34]`. us 1330 and 1399 are
32×32 icons that no code loads (inferred from size and content).

Story pictures (high): `gStoryPictureIds` holds 41 IDs: us 456, then 1897–1936. `StoryPicture_Update` (an
actor set up by `StoryPicture_Init`, which loads frame 875 and TLUTs 874 and 528) loads
`gStoryPictureIds[n]` when a dialog script sets the picture number `n` (`gDialogVars+0xB0`; the dialogs are
`gStoryDialogs`, `DLSTR00_START`…`DLSTR07_START`; the writer of `gDialogVars+0xB0` is not traced) and
cross-fades from the previous one. `StoryPicture_Draw` draws 120 rows of frame 875 from row 121 at y = 120,
then the picture at the top with TLUT 874: 328×120, or 328×240 for picture 0 (numbers ≥ 41, past
the table, would use TLUT 528 at full height). The 39 `0x99C0`
entries are these pictures, not animation frames. Entry 14 of the table is us 1910 (`ska_le`,
0x50 bytes) in every version, so picture 14 cannot be shown correctly; the scripts probably never
select it (inferred).

Dialog faces (high): `gDialogFaceIds`/`gDialogFaceTlutIds` are 30 face/TLUT ID pairs (us 803–853 with
802–852; 851 and 827 serve several entries). `Dialog_LoadFace(i)` loads pair `i` into
`gDialogFaceRsc[i]`/`gDialogFaceTlutRsc[i]` on first use; `Dialog_Update` draws it with `DrawImageCI8Plain`, 48×65,
at x = 52 or 225, y = 143. The index comes from a switch on the speaker that fails with
`Uknown player->vid for face:(%d)`. `DisplayDialog` frees them.

Localized pause titles (high, from PAL code): PAL `Pause_OpenInventory`, `Pause_OpenMap` and
`Pause_OpenStats` pick a 128×17 title by `gLanguage` (none for English, whose title is part of the
background) into `D_pal_800BD5E0`/`D_pal_800BD5E4`; the pause draw functions draw it at
(95, 16) or (99, 206). Content: "INVENTAIRE", "INHALT", "INVENTARIO" (it and es),
"Inventarisboek"; "CARTE", "KARTE", "PROGRAMMA", "PLATTEGROND", "MAPA"; "PROFIL" (fr and de),
"PROFILO", "PROFIEL", "PERFIL" (pal 1268–1274, 1471–1479, 1696–1702). us, p1999 and p2000 carry
the same entries but never load them.

`i8` (high): two entries are drawn as `G_IM_FMT_I` 8-bit textures without TLUT: us 1952
(`0x100`, 16×16, loaded by `Game_LoadSharedResources` into `gIconTable+0x6C`, textured triangles in
`Shadow_Draw`) and us 1489 (`0x1000`, 64×64, loaded and drawn with `DrawI8Mask` by
`Fade_DrawEmblem` in `src/game/gfx/fade`). `rsc.py` recognises them by content hash.

## `strings`

NUL-separated string tables, one entry per language (`base + gLanguage`; 7 in us/p1999/p2000,
6 in PAL). `Strings_Get(table, n)` returns the `n`-th string.

Text encoding (strings and dialog text): bytes are glyphs of font 0 (`gFont0Glyphs`, 16×12 I8
cells; `Text_PutChar` draws byte `c` as cell `c - 0x20`). The cells are ASCII except for the
accented letters, read from the cell images: `$` ê, `&` é, `<` è, `>` à, `[` ç, `]` ô, `^` û,
`_` î, `` ` `` ñ, `{` È, `|` ò, `}` ù, `~` ì, 0x7F ¿, 0x80 ¡, 0x81 â, 0x82 ö, 0x83 ü, 0x84 ä,
0x85 ß, 0x86 ó, 0x87 í, 0x88 á, 0x89 ú, 0x8A Ï, 0x8B ï, 0x8C œ (the last cell; `Text_SetFont`
measures 108 cells in us/p1999/p2000, so 0x8C has no width there, 109 in PAL). A few texts hold
bytes past the font, Windows-1252 left over from the source (0x93/0x94 quotes, 0x9C œ, 0xC1 Á,
0xEB ë: us items fr/nl/es, system nl, some dialogs); the game draws them with cells past the
font's end. The Spanish credits spell "Dise o" (the ñ was lost before the ROM).

- Credits, us 529–535 (high): `Story_Command(5)` loads `529 + language` (`gCreditsStringsId`/
  `gCreditsStrings`); each `Story_Command(6)` takes the next of its 13 groups, whose first string
  starts with the line count (`4Programming`), into `gCreditsLines[]`/`gCreditsLineCount`;
  `Story_Command(7)` clears it.
  `StoryPicture_Draw` draws the group over the story picture with `Credits_Draw`: centered lines
  10 px apart, a dark shadow (`0x4A, 0x23, 0x0F`) then white.
- Item names, us 1322–1328 (high): `Items_LoadNames` (called by `Level_SetupEnvironment`) stores
  string `i` of `1322 + language` as the name pointer of item `i` of `gItems+0x10`, `i` < 91. The
  tables hold 87 strings (the last ones `@`); items 87–90 get empty strings from the entry's zero
  padding (inferred).
- System messages, us 1954–1960 (high): not only the legal screen. `gSystemStringsId`/`gSystemStrings`
  hold the ID and data; `NoController_State` loads the English 1954 once at boot,
  `PakCheck_State` and `FrontEnd_MenuUpdate` load `1954 + language`. 55 strings (51 in the seventh,
  English set 1960): the warning and
  licence text, missing-controller, Controller Pak and Rumble Pak messages, the note manager and
  file select (`Select File`, `Delete File`, `Cancel` = 52–54); read by the `src/game/ui/save`
  screens (`PakDamaged_Draw`, `NoController_Draw`, `Legal_Draw`, `DevScreen_Draw`, …) and the file
  select `FrontEnd_Draw`.

## Leftovers

- `text_c` (us 674): a C header, `enum { DLAPHRO_FIRSTCONTACT, … }`, the dialog label enum.
- `ska_le` (us 1910): a SKA whose header is still little-endian (version bytes `00 01`); it sits in
  the story picture table (above).
- `tab_le` (us 2158, pal 2126, identical in all versions, 0x170 bytes): little-endian. `u16
  0x1234`, `u16 1`, a 16-byte GUID `{CFE68054-DED6-11D1-9608-00A0C9B3F350}` (version 1,
  timestamp 1998-04-28), `u32 0x88DCDFB3`, `u32 0x358F`, `u32 0`, then 21 records
  `{u32 id (0x3590…0x35A4), u32, u32, u32 1}`. No code loads it (no immediate, table or
  arithmetic yields its ID in any version). A file from the PC build tools packed by mistake
  (inferred; low).

## Audio banks (outside the archive)

- `bank1` is the libmus music bank (`ptr_bank_t` "N64 PtrTablesV2" + "N64 WaveTables"), given to
  `MusInitialize` by `Audio_InitMusic`.
- `bank2_tbl`…`bank4_tbl` are libmus sound-effect banks (`fx_header_t`, `player.h`):
  `number_of_components`, `number_of_effects`, `num_waves` (0x92/0x95/0x5E, repeated), `flags`,
  `ptr_addr` = 0, `wave_table` (offset), then `fx_t effects[]` = `{fxdata offset, priority 100}`.
  `Audio_LoadFxBanks` loads each with its pointer bank: `MusPtrBankInitialize`,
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
    an assumption). `tools/assets/extract.py -v p1999 audio` extracts and decodes them
    (`docs/assets.md`).

## Songs (`audio/seq_NN`, outside the archive)

18 libmus songs, byte-identical in all versions, listed in `gSongTable` (`{cart start, cart
end, size}`) and started with `MusStartSong` (`Audio_ThreadMain` command 3). Format from the
libmus 3.14 source that Hercules' libmus was built from (`docs/compiler.md`; `player.c`,
`player_commands.c`, `player.h` `song_t`):

```
+00 u32 version (0x215)   +04 s32 num_channels (6..16)   +08 s32 num_waves
+0C u32 data_list, +10 volume_list, +14 pbend_list      u32[num_channels] offsets, 0 = none
+18 u32 env_table (7 bytes per envelope: speed, initial, attack speed, peak, decay speed,
        sustain, release speed), +1C drum_table, +20 wave_table (u16[num_waves]: song wave ->
        bank1 sample, 0xFFFF = none), +24 master_track, +28 flags, reserved[3]
```

Channel data: a byte ≥ 0x80 is a command (`jumptable[c & 0x7F]`, 0x80 `Fstop` … 0xAC
`Flength0`, 45 slots), otherwise a note: note number (96 = rest), a velocity byte while velocity
is on (≥ 0x80: becomes the default and turns it off), and a length in ticks unless `Flength`
set a fixed one (≥ 0x80: 15 bits in two bytes). Volume streams hold one value per tick,
run-length coded (`value | 0x80`, then count − 2 in one or two bytes); `Ffor`/`Fnext` save and
restore the stream position with the data position. Timing: a channel advances `channel_tempo`
per video frame and a tick is 256 units, so ticks run at `bpm × 96 / 120` per second (48 per
quarter note); without `Ftempo` 96 per second (120 bpm). Pitch: `base_note = note + (basenote −
48) + detune / 100 + transpose`, played at `2^(base_note / 12)` × the output rate (22050 Hz);
`frequency > 2.0` is clamped and silences the note. Bank1's base notes and detunes are all 0, so
note 48 plays a sample at its own rate.

What the songs use (all 18): every channel and the master track are one `Ffor 255` … `Fnext`
loop (forever); the master track holds the tempo (`Ftempo`) and one rest as long as the song.
Commands used: `Fwave` (10204 times: the instruments are multi-sampled, the notes stay within
41..59 and the sample changes with the pitch), `Fenvelope` (2 envelopes per song), `Fpan`,
`Fvelon`, `Freverb`, `Flength`/`Flength0`, `Fendit` (1 tick), `Ffor`/`Fnext` (some finite inner
loops), `Ftrans` (−12, twice), `Fport` (always 0, off), `Ftempo`. No pitch-bend streams, drum
maps, vibrato, gotos or markers. `tools/assets/extract.py songs` converts them to MIDI
(`docs/assets.md`).
