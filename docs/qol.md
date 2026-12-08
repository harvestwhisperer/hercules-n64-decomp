# dev-qol: changes to the game

Branch `dev-qol` is `dev` (the matching source, built shiftable) plus changes to the game's code:
dead code removed, fake matches rewritten as plain C, bugs fixed, and quality-of-life changes. Its
ROM does not match the retail one. Mods branch from it.

## Rules

- All four versions (`us`, `pal`, `p1999`, `p2000`) keep building, and each passes
  `make shift-check`: `make all-versions` runs split, build and shift-check for each. A change
  applies to every version unless it touches a version difference.
- Changes edit the code directly (no `BUGFIX`-style switches): the matching code is on `master`
  and `dev`. Comments describe the code as it is now (CLAUDE.md rule 8); what changed and why is
  logged here.
- The atlas describes the ROM: symbols removed here keep their rows, and symbols that exist only
  on this branch (new static helpers) get no row.
- The vendored libraries (libultra from the `ultralib` archive, libmus, zlib, libgcc) are not
  edited, and libultra stays whole: its exception handler is entered by the hardware, not by a
  call, and references the debugger, 64DD and other pieces the game never uses, so by archive
  rules (keep what a linked object references) only two tiny objects could go.
- Every change is checked with `tools/qol_report.py`, which compiles each C file from `dev` and
  from the working tree in all four versions and lists the functions and data each change
  removed, added or changed: it must list exactly what the change meant to touch.

## Tools

- `tools/dead_code.py [-v VER] [--all] [--tsv OUT]`: what no path from `entrypoint` reaches, from
  the linked ELF's relocations (a symbol is dead when it is unreachable in every version that has
  it). It over-links where an address is ambiguous (one past an object's end, an array indexed
  from 1), so it can miss dead data but does not report live code as dead; removing a symbol that
  is still named somewhere fails the build. `research/qol/dead_code.tsv` is its output for `dev`.
- `tools/qol_report.py [--base REV] [file.c ...]`: the per-function change list against `dev`.

## Log

Each entry: what changed, where, and why. Versions are all four unless noted.

### Dead code

Everything `tools/dead_code.py` finds unreachable in all four versions, outside the vendored
libraries (`research/qol/dead_code.tsv` keeps the full list, libraries included):

- Whole objects: `lib/libsn` (`host_io`, `host_exc`: the SN debugger's host I/O and exception
  monitor, never installed), `src/game/gfx/dlconv` (command stream to display list converters
  with no caller), `src/game/gfx/spritetex` (`LoadSpriteTex32`, used only by the unused
  `Draw3DSprite`), `src/tu_8DA70` (`func_8008CE70`). Their types and headers went with them
  (`include/types/libsn.h`, `Sprite3DVars`).
- Functions: `Pak_Check`, `Rumble_MotorInit` (cont); `Heap_Check`, `Heap_GetFreeTotal` (heap);
  `TexList_GetData`, `TexList_GetRenderClass` (resource); `Rsc_RawRead`, `Rsc_Swap16` (rsc);
  `atof`, `atoi`, `ftoa`, `isalpha`, `isdigit`, `isprint`, `stricmp`, `strlwr`, `strnicmp`,
  `tolower`, `toupper` (string); `Tlut_ClearAlphaAll` (draw2d); `Sprite_DrawGlow` (effects);
  `Draw3DSprite`, `Obj_InViewRange` (objdraw); `Game_FreeSharedResources` (which ran `destroy`
  on free object slots), `func_80010AB8` (game); `ipow` (motion); `find_hole_after` (object).
- Data nothing reads: 11 display lists in `main.c` and the table of pointers to them, a zeroed
  0x3004-byte array and other blobs there, `gTexList`, `sHeapLargestBlock`, and 50-odd unnamed
  `.bss`/`.data` placeholders (`D_…`) in main, game, camera, resource, memory and others.

### Fake matches rewritten

(none yet)

### Bug fixes

(none yet)
