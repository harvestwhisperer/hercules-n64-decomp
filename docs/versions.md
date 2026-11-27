# Versions

| id | file | sha1 | notes |
|---|---|---|---|
| `us` | `baserom.z64` | `5c3c4345be505763fc51a9e3713f5787e4044646` | US retail (`NHCE`), 16 MB |
| `p1999` | `prototype-1999.z64` | `be4b9ea4c81b1555d1099fb4815409e56d09368e` | prototype dump labelled 1999, 32 MB |
| `p2000` | `prototype-2000.z64` | `f00eca97139ba1df4b1ca97c69e2cd5c6960f4a3` | prototype dump labelled 2000, 24 MB; header name/ID blank |
| `pal` | `baserom-pal.z64` | `d2e26f4aecf488f87e1ab36395280385b060d229` | Europe retail (`NHCP`), 16 MB |

The year labels come from the dump file names; no build date strings exist in any ROM.

## How they relate

| | code (1480 functions in us) | resource archive | audio (4 shared banks) |
|---|---|---|---|
| p2000 | +4 functions with extra code (+0x130 `.text`), +0x10 `.rodata` | 2,195 resources, identical to p1999 | identical |
| p1999 | identical to us except 16 resource-ID immediates | 2,195 resources | identical, plus ~12 MB of extra banks |
| us | — | 2,197: two inserted at 2006–2007, IDs ≥ 2006 renumbered, 5 edited | identical |
| pal | 2 functions added, 22 changed, 57 immediates-only; `spsetpc` linked earlier | 2,165: 1,977 identical in order, 108 replaced, 9 removed, 1 inserted | identical (−0xE220) |

**p1999 vs us** — same main-segment layout to the byte; no function added, dropped or changed
except 16 that load resource IDs ≥ 2006 (2 lower in p1999). `.rodata` is identical; `.data`
differs only in the songs cart-address table (−0x60, following the audio region) and resource
IDs in the level table (−2).
Retail inserted two resources at indices 2006–2007; 36 resources differ only by embedded
big-endian `u16` IDs ≥ 2006 bumped by 2; five have real edits (#555, #556, #614, #1857, #1942).

**p2000 vs us** — same function list and order. Four game functions carry extra code that
p1999/us lack (`docs/version_diffs.md`), shifting `.text` by +0x130 and everything after it
(libultra exactly +0x140; `.bss` start +0x140, size unchanged). `.rodata` is +0x10 (unattributed).
The resource archive and audio banks are byte-identical to p1999's. Header name/ID are blank.

**p1999 extra audio** — after the four shared banks (ending at `0xFFE3FE`, the same total length
as retail's), p1999 carries nine more `N64 PtrTablesV2` banks up to `0x1C1A720`. Neither p2000 nor
retail has them, so they don't fit a simple timeline; possibly content dropped for the 16 MB
retail cart.

**pal vs us** — European release built from the retail code base: `.rodata` +0x80 and
`.text` +0x620 by the end of game code; everything after is shifted by exactly +0x620. Two
PAL-only functions, one of which prints "This game is not designed / for use on this system."
(region lockout); changes in the boot path starting at `func_80018850` (the entry stub's C
entry) and in 20 more game functions. Library code is identical except that `spsetpc` is
linked before `sptask` instead of after `spsetstat` — link order can differ between builds.

**Working chronology hypothesis: p2000 → p1999 → us.** Code was removed between p2000 and
p1999 (p1999 = retail code), and resources were added between p1999 and retail (p2000 = p1999
resources). The reverse order would need the four code blocks to be added after retail and
the two resources removed again. Still a hypothesis: no `<`/`>` version ordering in `#if`s.

## Tracking differences

- Function/TU presence and addresses per version: `atlas/symbols.csv`, `atlas/tus.csv`
  (blank address = absent in that version).
- Implementation differences: `#if` blocks in `src/` (see CLAUDE.md) plus a short entry in
  `docs/version_diffs.md`.
