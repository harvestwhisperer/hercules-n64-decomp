# Roadmap

Priorities: clean structure first (TU boundaries, code purpose, asset identification), then
readable C, then byte-matching C. Every step keeps all three versions building byte-identical.

## 1. Splat, library detection, compiler — done

- [x] splat configs for us/p1999/p2000; main segment mapped (`docs/rom_layout.md`)
- [x] libgultra 2.0I objects identified (ultra64) and split per object
- [x] compiler: SN cc1n64 2.7.2 Build 0001, `-O2 -G0`, asn64 (`docs/compiler.md`)
- [ ] resolve identical-code libultra objects (`lib/ultra/unk_*` in `atlas/tus.csv`) from call sites
- [ ] confirm `lib/unk_8DA70` is libmus (coddog)
- [ ] probe p2000 with the compiler once its functions are mapped

## 2. Prototype research — started

- [x] version relationships and chronology hypothesis (`docs/versions.md`)
- [x] resource archive format and per-version counts
- [ ] cross-version function mapping (coddog / masked-bytes matcher) into `atlas/symbols.csv`
- [ ] main-segment string inventory per TU (`__FILE__` names, debug strings) to seed TU names
- [ ] resource archive: decode entry types; audio bank layout; p1999's extra banks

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
