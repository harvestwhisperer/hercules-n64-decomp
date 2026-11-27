# Version differences

Function-level comparison from `tools/version_map.py` (reports in `research/version_map/`).
Names are atlas names (retail-based placeholders until identified).

## Summary

| | functions | identical | immediates only | changed | added / dropped |
|---|---|---|---|---|---|
| p1999 vs us | 1505 / 1505 | 1489 | 16 | 0 | 0 / 0 |
| p2000 vs us | 1505 / 1505 | 1484 | 17 | 4 | 0 / 0 |

No function or TU was added or dropped between any two versions; the function order is identical.

## Resource IDs (p1999, p2000 → us)

The same 16 functions load resource IDs that are 2 lower in both prototypes (e.g. `0x808` → `0x80A`),
matching the two extra entries in the retail resource archive: `func_800099A8`, `func_8000CAC8`,
`func_8000CBF8`, `func_8002736C`, `func_80035610`, `func_80037EA4`, `func_8003B684`,
`func_8003C4CC`, `func_8005F0C4`, `func_800609C8`, `func_8007711C`, `func_8007A19C`,
`func_8007A510`, `func_8007CE1C`, `func_8007DA5C`, `func_8007DBE4`.

## Data (p1999, p2000 → us)

- Songs table (`D_800B4A54` in us): 18 cart-address pairs that follow the audio region's ROM
  position (us = p1999 + 0x60).
- Level table near `D_800B54C6`: big-endian `u16` resource IDs ≥ 2006 bumped by 2.

## Resource archive (p1999 = p2000 → us)

Retail inserted two resources (type head `01030000`) at indices 2006–2007. Of the other
2,195 resources, 2,154 are unchanged, 36 differ only in embedded `u16` resource IDs ≥ 2006
(+2), and five have real edits: #555 (`MOJO`, 0x860 → 0x7C0 bytes), #556 (`MOJO`, 0x78C → 0x80C),
#614 (head `0027b802`, 247 halfwords), #1857 (`01030000`, 32 halfwords), #1942 (`MOJO`,
0xC84 → 0xCD4). Indices are p1999's; retail's are +2 from 2006 on. Reproduce with
`tools/rsc.py diff p1999 us`.

## Audio

The four libmus banks and 18 sequences are byte-identical in all versions. p1999 alone
carries `audio/p1999_extra` (nine further banks, 12.7 MB).

## Code present only in p2000

- `func_80067F3C`, `func_8006D908`, `func_80072F54` (+20, +23, +20 insns): the same block in each —
  test bit `0x20` of a global flag word, clear it and set a global mode variable to 2; later, when
  that mode is 2, store a different float into field `0x10C` of the object. Retail stores one
  constant unconditionally.
- `func_80076550` (+12 insns): an extra bit-`0x20` test feeding the state switch, and a different
  tail: p2000 sets fields `0x24`, `0x84`, `0x16C` (a function pointer) and a global, where retail
  calls two functions and clears `0x48` and a global.

These four account for the +0x130 `.text` growth of p2000 (the +0x10 `.rodata` growth is not yet
attributed).

## Not a code difference

- `func_8000913C` (libsn, hand-written asm) embeds a jump table in `.text`; its absolute entries
  differ only by the +0x10 layout shift.
