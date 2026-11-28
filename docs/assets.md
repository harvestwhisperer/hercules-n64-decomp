# Asset extraction

`tools/assets/extract.py` reads a ROM and writes each asset's original bytes, plus a converted
file where a standard format exists. Output goes to `assets/extract/<ver>/` (gitignored,
regenerated at will). It is not under `assets/<ver>/` because `make split` empties that folder
(splat's `asset_path`) before writing its own `.bin` segments.

```
python3 tools/assets/extract.py [-v us|pal|p1999|p2000|all] [images|audio|models|ska|all] [-o DIR]
```

Defaults: `-v us`, `all`. A full run of all four versions takes about 4 to 5 minutes (VADPCM
decoding and animation sampling in pure Python). The exit status is 1 if any asset could not be converted (listed at
the end). ROM offsets come from `config/<ver>/splat.<ver>.yaml` (top-level segments: `rsc`,
`audio/bankN_ptr|wave|tbl`, `audio/seq_NN`, `audio/p1999_extra`) and table addresses from
`atlas/symbols.csv`; the tool has no version-specific offsets. Dependencies: `n64img`, `pypng`
and `PyYAML`, all installed with splat (`tools/requirements.txt`).

Modules: `romdata.py` (ROM, splat segments, atlas lookups; the archive through `tools/rsc.py`),
`images.py`, `audio.py`, `vadpcm.py` (bank parser, VADPCM decoder, AIFC/WAV writers, ported from
hm64-decomp's `tools/libhm64/audio/wavetable`), `models.py` (model replay, node matrices,
glTF writer, which code loads which model), `ska.py` (animation decoder, which model an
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
- `seq/seq_NN.bin`: the 18 libmus songs, raw, cut to `gSongTable`'s end address (checked against
  the segments). No MIDI conversion.
- p1999 only, `p1999_extra/`: the nine single-sample banks found by their magics, paired with the
  WaveTables block their sample fills (`bank_<ptr rom>/`, same files as above), and the data with
  no bank header, raw: `unbanked_10E0000.bin` (headerless VADPCM and a small table) and
  `unbanked_1920630.bin` (3 MB after the last extra sample, not identified).
- `banks.tsv`: ROM offset and size of every bank's pieces.

Playback rate: libmus samples carry no rate; a sample plays at the synthesizer output rate at
its base note, and `Audio_InitMusic` sets `syn_output_rate = 22050`, so every WAV/AIFC says
22050 Hz. All base notes and detunes are 0 in banks 1–4 of every version. The p1999 extra banks
are not used by any code, so their rate is unknown; 22050 Hz is an assumption there (one of them,
`bank_180EC50`, has base note 12).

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
model loaders (`Resource_LoadModel`, `func_8001B018`, `ModelSlot_LoadWithGeom`,
`ModelSlot_Load`) with a constant ID in `$a1` (function addresses from the atlas), and takes the
nearest model load with that node count in the same function (`actor_type_load` cases,
`Hercules_LoadPlayer`, …), else around a call of that function (`func_8005175C` and
`func_8005154C` from `actor_type_load`), else in the same TU. Without a code reference, a node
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
| songs (raw) | 18 | 18 | 18 | 18 |
| models / glTF | 1010 / 1010 | 1013 / 1013 | 1008 / 1008 | 1008 / 1008 |
| SKA / JSON / on a known model | 389 / 389 / 358 | 389 / 389 / 358 | 389 / 389 / 358 | 389 / 389 / 358 |
| model glTF with animations | 37 | 37 | 37 | 37 |

(The 50 `texbank` resources have no PNG of their own; their entries do.)

## Raw only, and gaps

- Not extracted by this tool: `mojo`, `dialog`, `strings` and the leftovers (engine formats with
  no common equivalent; `tools/rsc.py extract` writes every resource raw).
- 31 animations have no known model: JSON only, relative to the bind pose (above).
- Songs: libmus song format, raw; no MIDI conversion.
- The headerless VADPCM in `p1999_extra/unbanked_10E0000.bin` is not decoded (no codebook).
- No font was identified among the archive images; fonts elsewhere in the ROM are not extracted.
- Sound effects are extracted per sample; the effect scripts (`fxdata`) that play them are not
  interpreted.
