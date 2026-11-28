# Asset extraction

`tools/assets/extract.py` reads a ROM and writes each asset's original bytes, plus a converted
file where a standard format exists. Output goes to `assets/extract/<ver>/` (gitignored,
regenerated at will). It is not under `assets/<ver>/` because `make split` empties that folder
(splat's `asset_path`) before writing its own `.bin` segments.

```
python3 tools/assets/extract.py [-v us|pal|p1999|p2000|all] [images|audio|all] [-o DIR]
```

Defaults: `-v us`, `all`. A full run of all four versions takes about 1.5 minutes (VADPCM
decoding in pure Python). The exit status is 1 if any asset could not be converted (listed at
the end). ROM offsets come from `config/<ver>/splat.<ver>.yaml` (top-level segments: `rsc`,
`audio/bankN_ptr|wave|tbl`, `audio/seq_NN`, `audio/p1999_extra`) and table addresses from
`atlas/symbols.csv`; the tool has no version-specific offsets. Dependencies: `n64img`, `pypng`
and `PyYAML`, all installed with splat (`tools/requirements.txt`).

Modules: `romdata.py` (ROM, splat segments, atlas lookups; the archive through `tools/rsc.py`),
`images.py`, `audio.py`, `vadpcm.py` (bank parser, VADPCM decoder, AIFC/WAV writers, ported from
hm64-decomp's `tools/libhm64/audio/wavetable`).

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

## Counts (each version)

| | us | pal | p1999 | p2000 |
|---|---|---|---|---|
| image resources (.bin) / PNG | 489 / 439 | 490 / 440 | 489 / 439 | 489 / 439 |
| texbank entries / PNG | 1246 / 1246 | 1246 / 1246 | 1246 / 1246 | 1246 / 1246 |
| samples / WAV | 577 / 577 | 577 / 577 | 586 / 586 | 577 / 577 |
| songs (raw) | 18 | 18 | 18 | 18 |

(The 50 `texbank` resources have no PNG of their own; their entries do.)

## Raw only, and gaps

- Not extracted by this tool: `model`, `ska`, `mojo`, `dialog`, `strings` and the leftovers
  (engine formats with no common equivalent; `tools/rsc.py extract` writes every resource raw).
- Songs: libmus song format, raw; no MIDI conversion.
- The headerless VADPCM in `p1999_extra/unbanked_10E0000.bin` is not decoded (no codebook).
- No font was identified among the archive images; fonts elsewhere in the ROM are not extracted.
- Sound effects are extracted per sample; the effect scripts (`fxdata`) that play them are not
  interpreted.
