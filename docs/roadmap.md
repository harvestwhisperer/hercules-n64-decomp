# Roadmap

Priorities: clean structure first (TU boundaries, code purpose, asset identification), then
readable C, then byte-matching C. Every step keeps all four versions building byte-identical.

## 1. Splat, library detection, compiler — done

- [x] splat configs for us/p1999/p2000; main segment mapped (`docs/rom_layout.md`)
- [x] libgultra 2.0I objects identified (ultra64) and split per object
- [x] compiler: SN cc1n64 2.7.2 Build 0001, `-O2 -G0`, asn64 (`docs/compiler.md`)
- [x] resolve identical-code libultra objects from call sites and globals (all 157 identified)
- [x] `lib/libmus` confirmed via its command table (`Fstop`/`Fwave`) and bank format
- [ ] split `lib/libmus` into objects (player vs synthesizer code)
- [x] p2000: 1484/1505 functions byte-identical to us, so the same toolchain is implied
  (confirm on one of its four changed functions when C exists)

## 2. Prototype research — done

- [x] version relationships and chronology hypothesis (`docs/versions.md`)
- [x] resource archive format and per-version counts
- [x] cross-version function mapping into `atlas/symbols.csv` (`tools/version_map.py`): 1480
  functions in every version, 2 PAL-only; differences in `docs/version_diffs.md`
- [x] string → function inventory (`tools/string_xref.py`, `research/strings/`)
- [x] resource archive format, size field, terminator, cross-version diff (`tools/rsc.py`)
- [x] audio: four libmus banks + 18 sequences located from code/data, split per piece
- [ ] decode resource types (`MOJO`, `01030000`, …) and `bankN_tbl`; identify p1999's extra banks
- [x] map `.rodata`/`.data`/`.bss` labels across versions (`tools/data_map.py`): all 3,707 us
  labels named once in the atlas; 3,701–3,707 paired per version, version-only labels tagged
  (`D_pal_…`); every data label in every version now comes from the atlas
- [ ] cart addresses in the songs table (`D_800B4A54`) still resolve to per-version
  `D_B0…` auto symbols; tie them to the audio segments' ROM symbols

## 3. Matching build — asm-only done

- [x] `make all-versions`: disassembly + bins rebuild all four ROMs byte-identically (PAL added)
- [ ] wire C: `cc1n64 → modern-asn64 → as`, `INCLUDE_ASM`, per-version `-DVERSION_*`
- [ ] convert `asm` subsegments to `c` with `INCLUDE_ASM` once TUs are cut

## 4. TU boundaries — next

- [ ] cut `game` into TUs. Evidence, strongest first:
  - inter-object padding: zero words after a function's last `jr $ra` slot up to a 16-byte
    boundary (43 in us `.text`; the linker zero-fills, verified in all versions). A pad is a
    sure boundary, but **no pad proves nothing**: a TU can end exactly on a 16-byte boundary
    (254 functions in us do), so padding finds only a subset of the splits;
  - cross-version spacing: two functions whose relative distance differs between versions
    must have an object boundary between them (padding appears/disappears when a TU's size
    changes by a non-multiple of 16; p2000's +0xBC/+0xC0 deltas and PAL's many deltas);
  - `.rodata` ownership: merged `.rodata` is in object order, so the first `.rodata` symbol a
    function references orders TUs (splat "may belong to" hints, `tools/string_xref.py`);
    steps in the per-version `.rodata` delta (`research/version_map/data_us_*.tsv`) mark
    object-alignment padding, e.g. 8 zero bytes in p2000 before the `DLHIND_*` strings;
  - `__FILE__` strings (`MEMORY.c`, `MATRIX.c`, `RESOURCE.c`) and debug-string families;
  - call locality and `static`-looking helpers (called only from neighbours);
  - final pass: semantic review of each TU to find the remaining pad-less splits
- [ ] cut merged `.rodata`/`.data` per TU (`.rodata` subsegments, `subalign: 4` on `main`)
- [ ] per-ucode split of RSP text/data
- [ ] record TUs added/dropped/moved per version in `atlas/tus.csv`

## 5. Decompilation and atlas building

m2c baseline per function (`python3 <m2c>/m2c.py -t mips-gcc-c`), structs/prototypes/globals
into `atlas/include` and `atlas/symbols.csv`, version differences as `#if` blocks.

## 6. Humanized C

Readable rewrites on top of a compiling m2c baseline; non-matching allowed (kept under
`#ifdef NON_MATCHING` until step 7).

## 7. Matching C

`tools/compare_func.py` per function; grow the matching set until every TU compiles byte-exact
in all versions.
