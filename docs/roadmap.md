# Roadmap

Priorities: clean structure first (TU boundaries, code purpose, asset identification), then
readable C, then byte-matching C. Every step keeps all three versions building byte-identical.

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
- [x] cross-version function mapping into `atlas/symbols.csv` (`tools/version_map.py`): 1505 functions
  in every version, none added/dropped; differences in `docs/version_diffs.md`
- [x] string → function inventory (`tools/string_xref.py`, `research/strings/`)
- [x] resource archive format, size field, terminator, cross-version diff (`tools/rsc.py`)
- [x] audio: four libmus banks + 18 sequences located from code/data, split per piece
- [ ] decode resource types (`MOJO`, `01030000`, …) and `bankN_tbl`; identify p1999's extra banks
- [ ] map `.data`/`.rodata` symbols across versions (data names are still per-version)

## 3. Matching build — asm-only done

- [x] `make all-versions`: disassembly + bins rebuild all three ROMs byte-identically
- [ ] wire C: `cc1n64 → modern-asn64 → as`, `INCLUDE_ASM`, per-version `-DVERSION_*`
- [ ] convert `asm` subsegments to `c` with `INCLUDE_ASM` once TUs are cut

## 4. TU boundaries — next

- [ ] cut `game` into TUs using inter-object padding (zero fill so far), rodata ownership
  (splat "may belong to" hints), function call locality, and `__FILE__` strings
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
