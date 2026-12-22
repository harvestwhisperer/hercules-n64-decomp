# Assets

`tools/libherc/` is the asset library: one Python package that reads every asset format of the
game, writes the editable files the build packs back (**build**, below), and writes the
research views (**export**: PNG, WAV, MIDI, glTF, JSON, the rest of this page). Run its tools
from the repo root as `PYTHONPATH=tools python3 -m libherc.<tool>`.

## Build: split to editable files, pack back

`make split` (splat, with the segment types in `tools/splat_ext/`) writes each asset as files
under `assets/<ver>/` (generated, gitignored), and the build packs them back into the bytes the
spec links. On `master` every version rebuilds byte-identical from them; on `dev` the padding
is zeros (below), so the assets differ from the ROM's in it. An edited file changes the ROM:
`make` sees the edit and packs again what holds it (on `master` the build then reports the ROM
differs; on `dev` and `dev-qol` it is the ROM, and `make verify` reports an edit only in the image
data in the C, which is before the end of the code). `make setup` is the whole extraction: `make
split`, then the research export (**Export**, below; about a minute a version).

| ROM data | splat segment | files in `assets/<ver>/` | packed by |
|---|---|---|---|
| resource archive | `rsc` (`rsc.py`) | `rsc/NNNN_<type>[_<name>].<ext>` + `rsc/rsc.json` | `libherc.rsc_pack` |
| libmus wave banks 1–4 | `audiobank` + `audiobankwave` | `audio/bankN/bank.json` + `samples/NNN.aifc` | `libherc.banks pack` |
| libmus songs (`seq_00`..`seq_17`) | `song` (`song.py`) | `audio/seq_NN.mus` | `libherc.mus pack` |
| libmus sound effect banks (`bank2_tbl`..`bank4_tbl`) | `fxbank` (`fxbank.py`) | `audio/bankN_tbl.mus` | `libherc.mus pack` |
| image data in the C (fonts, texgen texture, frame TLUT) | (`make split` runs `libherc/code_inc.py --split`) | `code/<sym>.<format>.png` | `code_inc.py` → `build/<ver>/include/assets/code/<sym>.inc.c` |
| p1999 extra audio, header (p2000), IPL3, ROM padding | `bin` | `.bin` | (linked as is) |
| RSP microcode | `textbin`, `databin` | `asm/<ver>/data/rsp/` | (assembled as is) |

Resource archive (`libherc.rsc_split`, `rsc_pack`, `archive`, `codecs`, `deflate`): one file per
resource, in the format of its type (`codecs.py`):

| type | file |
|---|---|
| `tlut` | 16x16 RGBA PNG, one pixel per color (RGBA16: 5 bits per channel, alpha bit = alpha ≥ 128) |
| `ci8` | indexed PNG: the indices are the texels; the palette is the TLUT the game draws it with (images below), for viewing only |
| `i8` | greyscale PNG |
| `image` | RGBA PNG; RGBA16 or RGBA32 (`bpp`) and the header's fourth word (`w3`) are in `rsc.json` |
| `strings` | text, one `<n>\t<string>` line per string (`n` of `Strings_Get`), in the font's characters (`\xNN` for a byte without a glyph, `\\` for a backslash) |
| `texbank` | directory `NNNN_texbank_<level>/`: `index.json` (per entry its PNG, format, flags, TLUT colors, padding) and a PNG per entry; a CI4/CI8 entry is an indexed PNG whose palette **is** its TLUT |
| `dialog` | script text: the logic of a prefix's dialogs once, `<prefix>.dlg` (per dialog its face, conditions, camera, sound, animations, changes, `goto`, choices; variables by `DialogVars` field, items by `ITEM_*` macro), and per language `NNNN_dialog_<prefix>_<lang>.txt` (pages, question and choice texts, and the fields where that language differs). A language whose logic differs otherwise has its own logic file (`<prefix>_<lang>.dlg`: `en2` in us/p1999/p2000; PAL translations that add dialogs). `libherc/dlgscript.py` has the syntax, `dialogfile.py` the layout; a file the scripts do not rebuild would stay JSON (none does) |
| `mojo` | JSON: the level's chunks in order, `t` the chunk type, its fields by type (`position`, `rotation`, `key`/`value`, `name`/`model`, ...; research/decomp/mojo.md) |
| `ska` | JSON: header fields and, per key and node, the offset from the bind pose in stream units (`r` rotation, `t` translation, `s` scale); the encoder derives every width and presence bit as the original tool did (`Ska` docstring) |
| `model` | directory `NNNN_model_<name>/`: `model.json` (header fields, nodes, texture table, vertices `[x, y, z, flag, s, t, c0..c3]`; `libherc/modelfile.py` has the layout), `commands.txt` (the command stream, one command per line: `mtx`, `vtx`, `rgba`, `st`, `tri`, `tri2`, `tex`, `end`; node and texture names in comments; `libherc/modelcmd.py` has the syntax) and a PNG per texture of its own (`tex_NN_<format>.png`). Also `model.gfx.c`, the display list the game builds from it (**Models** below): a view, never read; the packer rewrites it whenever the model or its texture bank (`texbank` in `rsc.json`) changes |
| `text_c` | `.h`: the C source as it is (CRLF lines) |
| `ska_le` | JSON as `ska` (its header words are little-endian, the stream is the same) |
| `tab_le` | JSON: magic, version, GUID, header words, records |

`rsc.json` lists every resource in ID order (ID, type, file, codec parameters). The split keeps
the `.bin` of any resource whose file, encoded, does not decode back to the same file
(`raw_because`; none in any version). The packer encodes each file, compresses it with **zlib 1.0.8** deflate at
level 6 and writes the archive (`docs/rom_layout.md`), padded to 32 bytes; an entry whose files,
manifest row and encoders are unchanged is reused from `build/<ver>/rsc_cache/`. A split of one
version takes about 20 s (each converted file is checked by encoding it back), a full pack about
10 s. zlib 1.0.8 is vendored in `tools/deflate108/` (its
deflate side; the game links its inflate side, `lib/zlib`) and built as the host tool
`build/tools/deflate108`: modern zlib produces the same streams for about 97% of the resources,
but 1.0.8's `_tr_tally` also ends a block early when the block looks compressible, which later
versions compile only with `TRUNCATE_BLOCK` (56 resources in us depend on it).

Wave banks (`libherc.banks`): every sample as an AIFC (VADPCM unchanged, codebook, loop; as
exported below) and `bank.json` (header fields; per sample its file, type, base note, detune).
Every bank of every version has one layout, which the packer writes: the module docstring.

Songs and sound effect banks (`libherc.mus`): libmus 3.14 command streams as text, one command
or note per line (`wave 31`, `c4 v100 l48`), the volume streams as runs (`110x768`: 110 for 768
ticks), the song's or bank's tables as keyword lines; song and effect macros of
`include/ids/audio.h` are comments. The format, the layout the assembler writes (every song and
bank of every version has it) and the player state it tracks (velocity mode, fixed length: a note
written without the velocity or length the player reads is an error) are in the module docstring.
Effects that call others (`startfx N`) and song markers keep their numbers.

Image data in the C (`libherc/code_inc.py`): the arrays a `.c` fills with
`#include "assets/code/<sym>.inc.c"`. `make split` writes each as a PNG in its texel format:
`gFont0Glyphs.i8.png` (16 px wide, the 16x12 glyph cells one under the other from `' '`),
`gFontDigitsGlyphs.i8.png` (8x10 cells `' ' + - /` then `0`–`9`), `gTexGenTexture.i4.png` (32x32,
the 16 levels as multiples of 17), `sFrameTlut.rgba16.png` (16x16, a pixel per colour). The build
writes the initializer from the PNG; its size must stay the array's.

Some dialog files and models hold leftover bytes of the original tools in their padding (struct
padding, the alignment between blocks, longer gaps in models), and so do two audio files
(`seq_17` ends with `FF FF`, bank 3 has a `0x95` before its wave table); the game never reads
them. On `dev` the formats write zeros there: 369 resources in us pack to other bytes than the
ROM's (the split reports them as `with zero padding`), and the archive shrinks by 0x11DA0 bytes,
so the audio after it moves. `tools/verify_code.py` checks such a ROM: everything before the
assets must match, apart from the code's references to the moved segments and the header CRCs.
Every resource is converted (2197 of 2197 in us), and every song and sound effect bank. Still
`.bin`: p1999's extra audio (unreferenced: wave banks, pointer banks and pieces of song data from
the tools, none in the layout the bank packer writes; the export below takes its samples apart),
and the header, IPL3 and ROM padding.

## Overrides (mods)

A file under `overrides/<ver>/` replaces the file at the same path under `assets/<ver>/` when the
build packs (`make split` never touches `overrides/`). A mod branch commits only the files it
changes there; `master` and `dev` have none.

- Resources: `overrides/<ver>/rsc/<file>` with the name the split writes
  (`overrides/us/rsc/0529_strings_credits_en.txt`). To add or retype resources, also put a full
  `rsc.json` there (it replaces the split's; new entries go at the end, with the next IDs).
- Dialogs: `overrides/<ver>/rsc/<prefix>.dlg` changes the logic of every language that uses it
  (a new dialog with text needs a `[NAME]` section in each language's `.txt`; one without is
  silent there); `NNNN_dialog_<prefix>_<lang>.txt` changes one language's texts.
- Wave banks: `overrides/<ver>/audio/bankN/samples/NNN.aifc`, and `bank.json` to add samples or
  change their parameters.
- Songs and sound effect banks: `overrides/<ver>/audio/seq_NN.mus`, `audio/bankN_tbl.mus` (or a
  `.bin` with the bytes).
- Image data in the C: `overrides/<ver>/code/<sym>.<format>.png`.
- A size change moves what follows in ROM, so it needs `dev` or a branch from it (always
  shiftable).

The build lists the override files in `build/<ver>/overrides.list`, so adding or removing one
rebuilds what it packs into.

## Export

`make extract` (part of `make setup`) or `PYTHONPATH=tools python3 -m libherc.extract` reads a ROM and writes each asset's original bytes, plus a converted
file where a standard format exists. Output goes to `assets/extract/<ver>/` (gitignored,
regenerated at will). It is not under `assets/<ver>/` because `make split` empties that folder
(splat's `asset_path`) before writing its own files. The export formats are views of the ROM: the
build does not read them, and an edit under `assets/<ver>/` does not change them (only each
model's `model.gfx.c` there follows the edits).

```
PYTHONPATH=tools python3 -m libherc.extract [-v us|pal|p1999|p2000|all] [KIND ...|all] [-o DIR]
```

Kinds: `images`, `audio`, `songs`, `mojo`, `dialog`, `strings`, `models`, `ska`. Defaults: `-v us`,
`all`. A full run of all four versions takes about 5 minutes (VADPCM decoding and animation
sampling in pure Python). The exit status
is 1 if any asset could not be converted (listed at the end). ROM offsets come from
`config/<ver>/splat.<ver>.yaml` (top-level segments: `rsc`, `audio/bankN_ptr|wave|tbl`,
`audio/seq_NN`, `audio/p1999_extra`) and table addresses from `atlas/symbols.csv`; the tool has
no version-specific offsets. A few code tables are read from the C in `src/` (named below).
Dependencies: `n64img`, `pypng` and `PyYAML`, all installed with splat
(`tools/requirements.txt`); the MIDI, SoundFont and JSON writers are plain Python.

Modules: `romdata.py` (ROM, splat segments, atlas lookups; the archive through `tools/rsc.py`),
`images.py`, `audio.py`, `vadpcm.py` (bank parser, VADPCM decoder, AIFC/WAV writers, ported from
[hm64-decomp](https://github.com/harvestwhisperer/hm64-decomp)'s `tools/libhm64/audio/wavetable`), `songs.py`, `mojo.py`, `dialog.py`,
`strings.py` (also the font's text decoding, shared with `dialog.py`), `models.py` (model
replay, node matrices, glTF writer, which code loads which model), `gfx.py` (the F3DEX2 display
list `Model_Convert` builds, as gbi macros), `ska.py` (animation decoder, which model an
animation plays on).

## Images (`assets/extract/<ver>/images/`)

Formats: `docs/resources.md`. Each `image`, `ci8`, `tlut`, `i8` and `texbank` resource is written
as `<id>_<type>[_<name>].bin` (the inflated resource, unchanged) and converted with n64img:

| type | PNG |
|---|---|
| `image` | RGBA (RGBA16 or RGBA32 from the header); `.bin` keeps the 16-byte header |
| `ci8` | indexed PNG with the TLUT's 256 colors; the TLUT's alpha bit becomes `tRNS` |
| `tlut` | 128×128 swatch, 16×16 colors |
| `i8` | greyscale |
| `texbank` | the bank is one `.bin`; every entry also goes to `texbank/<id>_texbank_<name>/<k>_<fmt>.{bin,png}` (CI4/CI8 indexed with the entry's own TLUT, RGBA16, RGBA32) with an `index.tsv` |

Names come from the level table (`level <name> textures`), MOJO objects, `gStoryPictureIds`
(`story picture NN`) and `gDialogFaceIds` (`face NN`). `index.tsv` lists, per resource, the ROM
offset, size, type, name, format, dimensions, the TLUT used and the evidence for it.

CI8 dimensions are the draw calls' width and height, keyed by size (`rsc.CI8_SIZES`; every
size is exact). TLUT for a CI8 (`images.tlut_pairs`):

- dialog faces: `gDialogFaceTlutIds`, read from the version's ROM;
- story pictures (`gStoryPictureIds`): TLUT us 874 (`StoryPicture_Draw`);
- code evidence in `images.TLUT_US`, us IDs: save menu dev/legal pictures 1672/2116 → 874
  (`save.c`), dialog box 1993 → 1994 (`dialog.c`), pause arrows 414 → 412 (`pause.c`), icons
  367–374 → 372;
- otherwise the nearest `tlut` before the CI8, past other CI8s (this covers the shared TLUTs
  of the file select titles and the empty save slot pictures).

us IDs are carried to the other versions by aligning their archives with us by content (the
same `difflib` alignment as `tools/rsc.py diff`), so PAL gets 1641/2084 → 844 and 1961 → 1962,
as its `#if` blocks in `save.c`/`dialog.c` say.

Alpha is as stored: each TLUT has one transparent color, which some screens show opaque by
setting every alpha bit at run time (`Tlut_SetAlphaAll`), e.g. the white snow in the language
select background 1464.

## Audio (`assets/extract/<ver>/sound/`)

Formats: `docs/resources.md` ("Audio banks"), `vadpcm.py` docstring.

- `bank1` (music instruments) … `bank4`: `ptr.bin` and `wave.bin` (the `audio/bankN_ptr` and
  `audio/bankN_wave` segments) and, for the effect banks 2–4, `fx.bin` (`audio/bankN_tbl`,
  `fx_header_t`) with `fx.tsv` (effect number → `fxdata` offset, priority). Each sample becomes
  `samples/<n>.aifc` (the VADPCM bytes unchanged with the codebook and loop, Nintendo SDK AIFC:
  `VAPC` compression, `VADPCMCODES`/`VADPCMLOOPS` application chunks) and `samples/<n>.wav`
  (decoded 16-bit mono; the loop as a `smpl` chunk, play count 0 = forever). `samples.tsv`
  gives offset, size, sample count, seconds, codebook order/predictors, loop, base note, detune.
- p1999 only, `p1999_extra/`: the nine single-sample banks found by their magics, paired with the
  WaveTables block their sample fills (`bank_<ptr rom>/`, same files as above), and the data with
  no bank header, raw: `unbanked_10E0000.bin` (headerless VADPCM and a small table) and
  `unbanked_1920630.bin` (3 MB after the last extra sample, not identified). The headerless
  VADPCM is also decoded to `unbanked_10E0000.wav` with an **estimated** codebook (its pointer
  bank is gone): `tools/libherc/vadpcm_estimate.py` searches the order-2 predictors for which the
  predictor in each frame header is the one that best fits the decoded frame, as it nearly always is
  with the true codebook (the encoder picks each frame's predictor by its error). The estimate agrees in 99.3% of the 84,435 frames (the best
  codebook borrowed from any bank: 94.5%). Over four independent runs the coefficients of
  predictors 1–3 vary by less than 0.1; predictor 0's first one (8% of the frames) by up to 1,
  so those frames may sound coloured. The coefficients are in `ESTIMATED_BOOKS` (`tools/libherc/audio.py`).
- `banks.tsv`: ROM offset and size of every bank's pieces.

Playback rate: libmus samples carry no rate; a sample plays at the synthesizer output rate at
its base note, and `Audio_InitMusic` sets `syn_output_rate = 22050`, so every WAV/AIFC says
22050 Hz. All base notes and detunes are 0 in banks 1–4 of every version. The p1999 extra banks
are not used by any code, so their rate is unknown; 22050 Hz is an assumption there (one of them,
`bank_180EC50`, has base note 12).

## Songs (`assets/extract/<ver>/songs/`)

Format: `docs/resources.md` ("Songs"); the interpreter in `songs.py` follows libmus 3.14's
`player.c`/`player_commands.c`.

- `seq_NN.bin`: the 18 libmus songs, raw, cut to `gSongTable`'s end address (checked against the
  segments).
- `seq_NN.mid`: Standard MIDI File, format 1, 48 ticks per quarter note (a libmus tick). Track 0
  holds the song name, the tempo (`Ftempo`, nominal bpm) and `loopStart`/`loopEnd` markers;
  then one track per libmus channel, on MIDI channels 0–8 and 10–15 (channel 9, General MIDI
  percussion, only for a 16th channel: `seq_17`). Every song loops forever, so the file is one
  pass, ending where each channel's endless `Fnext` jumps back (all channels end on the master
  track's length; checked). Mapping: program change (with bank select CC0 = sample >> 7) =
  **bank1 sample number** (`Fwave` through the song's wave table), note = libmus note + 12 (note
  48, a sample's own rate, is MIDI 60), velocity = the note's velocity, CC7 = the channel volume
  stream (one value per tick), CC10 = `Fpan` / 2, CC91 = `Freverb`. Note off: at the envelope's
  release point (`Fcutoff` ticks after the start, or `Fendit` ticks before the end), or when the
  next note starts.
- `bank1.sf2`: SoundFont 2 of the music bank, so the MIDI files play with their own
  instruments: preset bank `n >> 7`, program `n & 0x7F` = bank1 sample `n` (the same decoded
  PCM as `sound/bank1/samples/<n>.wav`), root key 60, 22050 Hz, the bank's loop. No synthesizer
  was available to audition the result; the files were checked by parsing them back.
- `index.tsv`: per song ROM offset, size, channels, waves, bpm, length in ticks and 4/4 bars,
  notes, and where the game plays it: `Audio_PlayAreaSong`'s area → song switch (areas named
  from `gLevelTable`) and the other `Audio_SendCmd(3, n)` calls, read from the C in `src/`.
- `waves.tsv`: each song's wave table: song wave → bank1 sample, and the channels that play it.

Not carried over (MIDI has no equivalent, or the songs do not use it): the per-note ADSR
envelopes (`Fenvelope`, the song's `env_table`) and the release tail after note off; vibrato,
wobble, portamento, pitch-bend streams, drum maps, random commands (none used; the converter
reports them in `index.tsv` if a song had them). Tempo is the nominal bpm (the player's integer
`channel_tempo` makes 133 bpm about 132.7 at 60 Hz).

## Levels (`assets/extract/<ver>/mojo/`)

Format: `docs/resources.md` ("mojo") and `research/decomp/mojo.md` (the full chunk, property,
kind and draw-class tables). Each `mojo` resource is written as `<id>_mojo_<level>.bin` (raw)
and `.json`, named after `gLevelTable` (`areas` lists every area that loads it, with its texture
bank). The JSON follows `Mojo_LoadLevel`: `sections` (`player`, `scenery`, `objects`, `actors`)
hold groups, one per template (chunk 0x01, or a new 0x31 actor type):

- model chunk: `chunk`, `name`, `model` (resource ID; `model_type` is its `rsc.py` type, always
  `model`), `loading` (what the name's first/third character makes the loader do: level model
  slot, `Sector_Load` point list and mode, …) and `name_effects` (cut-out, no collision, `unk_D8`);
- `draw_class` (chunk 0x04) with its meaning; `properties` (every 0x03 chunk in order: key, its
  meaning, value), `kind` (property 4) with its meaning;
- actors: `actor_type` (chunk 0x31) and `actor`, the creator `actor_spawn` calls for it (read from
  `src/game/world/mojo.c`);
- `params`: the eleven parameters p0–p10 in effect when the instances were created (the template
  keeps them until the next reset, so an instance lists its own when they differ);
- `instances`: `position` (s32 x, y, z) and `rotation` (degrees, chunk 0x02); story-script objects
  (kinds 0x5A/0x55) also get `stored_in`, the variable `Mojo_LoadLevel` stores them in for the
  level's area and p1 (read from its switch in `src/game/world/mojo.c`: `gForestDoor1L`, …).

`index.tsv` lists ID, ROM offset, size, level, areas, texture banks and the number of groups.
Every chunk of every level is decoded; an unknown chunk would be kept as hex in `unread_chunks`
and reported.

## Dialog (`assets/extract/<ver>/dialog/`)

Format: `docs/resources.md` ("dialog"), `include/types/dialog.h`. Each `dialog` resource is
written as `<id>_dialog_<prefix>_<lang>.bin` (raw) and `.txt`, a script listing each dialog as
`Dialog_Update` interprets it:

```
[2] DLCAT_GETCAT
    face player left
    animate actor 3 anim 126 speed 256 once
    page 1: "Come here, Lucy."
    after the last page: give item 4 ("Lucy the Cat") = 1
    goto [3] DLCAT_GETCAT_2
```

Lines, in order: face (`gDialogFaceIds` index; `player` = 28, chosen by the player character) and
side, box, conditions (`if var 23 (catSearch) == 1: goto [n] NAME`; variables named from
`DialogVars` in `include/types/dialog.h`, items from the item-name strings of the file's
language; a right-hand item is the item's index, as in `if var 50 (currentItem) == item 18
("Medium-Sized Key")`), the changes when there are no pages, camera cut (only the first entry is
used), sound, animations, pages, the changes after the last page, `goto` (`next`) or the question
and choices with their own changes, conditions and target, `end`. Changes print as `= n`, `+= n`
or `= x * mul + add`. The game's quirks are spelled out where a file triggers them (a right-hand
variable reference that is always out of range, unused extra camera entries, pages with choices).
Text is decoded with the font table (`docs/resources.md` "strings"). `index.tsv`: ID, ROM offset,
size, prefix, language, dialog count, bytes outside the font.

## Strings (`assets/extract/<ver>/strings/`)

Each `strings` resource is written as `<id>_strings_<set>_<lang>.bin` (raw) and `.txt`: UTF-8,
one line per string, `<index>\t<text>`, the index being `Strings_Get`'s `n`. Sets: `credits`,
`items`, `system` (`docs/resources.md`); a set is a run of consecutive `strings` entries, one
per language, named in archive order after the us runs (us 529, 1322, 1954). Bytes are decoded
with the font table; bytes past the font are decoded as Windows-1252 and listed in `index.tsv`.
## Models (`assets/extract/<ver>/models/`)

Format: `docs/resources.md` (`model`). Each `model` resource is written as
`<id>_model[_<name>].bin` (unchanged) and `.glb` (glTF 2.0 binary, written with struct/json; every
file, and every animation file below, passes the Khronos glTF validator 2.0.0-dev.3.10 without
errors or warnings). The name is the MOJO object
that places the model, or `loaded_by_<function>` for a model the code loads with a constant ID.

The command stream is replayed as `Model_Convert` builds its display list: a 32-entry vertex
buffer, vertex color and texture coordinate edits on buffer entries, triangles grouped into one
glTF primitive per (texture, S/T clamp-mirror) pair.

- Geometry: positions; normals (flag bit 1) or vertex colors (`COLOR_0`; materials then use
  `KHR_materials_unlit`, as `Mojo_SetDrawClass` draws level objects unlit); `TEXCOORD_0` = texel
  coordinates (vertex s, t × 0.5 for `gSPTexture(0x8000)`, or the edited values) / texture size.
- Output space: X is negated and the winding reversed, so models look as the game shows them
  (it mirrors X with a negative perspective aspect and culls `G_CULL_FRONT`); materials are
  single-sided. Units are the game's (models with nodes include their model scale).
- Nodes: one glTF node per model node (names from the model, local transforms derived from
  `Model_BuildNodeMatrices`' bind pose), under a root node named after the resource ID. The mesh
  is a skin: vertices in bind-pose model space, joint = the node whose matrix the vertex was
  loaded with, weight 1, inverse bind matrices from the bind pose.
- Textures: embedded RGBA PNGs (CI4/CI8 with their TLUT, RGBA16, RGBA32), linear filtering,
  `REPEAT`/`MIRRORED_REPEAT`/`CLAMP_TO_EDGE` from the command's flags; alpha mode `MASK` (cutoff
  0.5) when the texture has transparent texels (`Model_Convert` sets `G_AC_THRESHOLD`), `BLEND`
  for partial alpha. Bank textures come from the level texture bank of the MOJO that places the
  model (`Mojo_LoadLevel` chunk 0x13; one bank per model in every version); for the six models
  no MOJO places and no code loads (us 405, 861, 862, 1578, 1826, 2123) the bank of the nearest
  placed model in the archive (inferred, `texbank_evidence` says so).
- `index.tsv`: ROM offset, size, name, loading functions, flags, shading, vertex, triangle, node
  and texture counts, texture bank and its evidence, notes.
- `.gfx.c`: the F3DEX2 display list `Model_Convert` builds from the model, as gbi macros
  (`libherc/gfx.py`, which encodes the words as the game does and disassembles them with pygfxd,
  the library form of gfxdis). Pointers are named: `&node_mtx[n]` (segment 1), `&vtx[k]`,
  `tex_NN` and `tex_NN_tlut` (bank textures resolved as for the glTF). The same listing, of the
  model as packed, is `model.gfx.c` in the model's split directory. For one model:
  `PYTHONPATH=tools python3 -m libherc.gfx assets/us/rsc/0404_model/` (a split directory or a
  `.bin`).

To view a model in Blender: File > Import > glTF 2.0 on its `.glb`, or on
`ska/<model>_model_anims.glb` for the model with its animations (one glTF animation each). The
skin is imported as an armature.

Not reproduced: vertex alpha (`Model_Convert` sets it to `0x80`), the per-object render state
(translucency, fog, scrolling textures), mode 2's 32×32 wrap of RGBA textures
(`Model_ConvertMode2`, which the MOJO draw class selects; the glTF uses the texture's own size),
and the model slot exceptions (no texture loads in slots 0x6A–0x71, no coordinate edits in
0x85). Sector and marker models are converted like the others (4-vertex shapes).

## Animations (`assets/extract/<ver>/ska/`)

Format: `docs/resources.md` (`ska`). Each `ska` resource is written as `<id>_ska.bin`
(unchanged) and `<id>_ska.json`: header (keys, frames per key, frame count, rotation unit, scale
range, the model and the evidence), the channel codes per node (with the model's node names),
then `poses`: per frame `0 … (keys − 1) × frames per key`, per node `[rx, ry, rz, tx, ty, tz]`
(`+ [sx, sy, sz]` with scale keys) as `ska_anim_set_time` produces them: rotations in radians,
translations in model units. Frames between keys are the game's linear interpolation; `key`
gives the key of a key frame.

The decoder is a port of `ska_decode_key`; it ends exactly at the end of every resource. The
values start at the model's bind pose, so they are absolute only when the model is known;
otherwise they are relative to the bind pose (model scale 1) and the JSON says so.

Which model (`index.tsv` `model`, `model_evidence`, `models_seen`): `ska_load` requires the
model's node count. The tool scans the version's code for calls of `Resource_LoadSka` and the
model loaders (`Resource_LoadModel`, `Resource_LoadModelMode0`, `ModelSlot_LoadWithGeom`,
`ModelSlot_Load`) with a constant ID in `$a1` (function addresses from the atlas), and takes the
nearest model load with that node count in the same function (`actor_type_load` cases,
`Hercules_LoadPlayer`, …), else around a call of that function (`Warrior_LoadAnimSet1` and
`Warrior_LoadAnimSet2` from `actor_type_load`), else in the same TU. Without a code reference, a node
count that only one skeleton has (same node names and parents) gives the model. In every version
358 of 389 animations get a model (283 from the same function, 64 through a caller, 11 by node
count); the other 31 have no constant-ID load and share their node count with several
skeletons (28; the note lists the candidates) or have 27 nodes, which no model has (3).

`<model>_model_anims.glb`: the model as in `models/`, with one glTF animation per SKA (`ska
<id>`) sampled at every frame, 0.03 s per frame (`ModelActor_AnimLoop` at speed 256), linear,
translation/rotation/scale per node. glTF composes node rotations as matrices, the game as
summed Euler angles, so each sample is the game's node matrix (`Model_BuildNodeMatrices` with
the pose) relative to its parent's; between samples the glTF interpolates the quaternion.

## Counts (each version)

| | us | pal | p1999 | p2000 |
|---|---|---|---|---|
| image resources (.bin) / PNG | 489 / 439 | 490 / 440 | 489 / 439 | 489 / 439 |
| texbank entries / PNG | 1246 / 1246 | 1246 / 1246 | 1246 / 1246 | 1246 / 1246 |
| samples / WAV | 577 / 577 | 577 / 577 | 586 / 586 | 577 / 577 |
| songs (.bin) / MIDI; bank1 SoundFont | 18 / 18; 1 | 18 / 18; 1 | 18 / 18; 1 | 18 / 18; 1 |
| levels (`mojo`) / JSON; object groups | 54 / 54; 1719 | 54 / 54; 1724 | 54 / 54; 1714 | 54 / 54; 1714 |
| dialog files / scripts; dialogs | 231 / 231; 9940 | 198 / 198; 8975 | 231 / 231; 9940 | 231 / 231; 9940 |
| strings entries / text; strings | 21 / 21; 1424 | 18 / 18; 1224 | 21 / 21; 1424 | 21 / 21; 1424 |
| models / glTF | 1010 / 1010 | 1013 / 1013 | 1008 / 1008 | 1008 / 1008 |
| SKA / JSON / on a known model | 389 / 389 / 358 | 389 / 389 / 358 | 389 / 389 / 358 | 389 / 389 / 358 |
| model glTF with animations | 37 | 37 | 37 | 37 |

(The 50 `texbank` resources have no PNG of their own; their entries do. The `mojo`, `dialog` and
`strings` counts equal `research/assets/<ver>_rsc_types.tsv`.)

## Raw only, and gaps

- Not extracted by this tool: the leftovers (`make split` writes every resource to `assets/<ver>/rsc/`).
- 31 animations have no known model: JSON only, relative to the bind pose (above).
- Songs: the MIDI files leave out the libmus envelopes (above).
- The headerless VADPCM in `p1999_extra/unbanked_10E0000.bin` decodes only with an estimated
  codebook (above), so its WAV is approximate.
- No font was identified among the archive images; the fonts are in the code (`gFont0Glyphs`,
  `gFontDigitsGlyphs`): `assets/<ver>/code/` (above), not in this export.
- Sound effects are extracted per sample; the effect scripts (`fxdata`) that play them are not
  interpreted.
