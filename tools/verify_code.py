#!/usr/bin/env python3
"""Check a build against the original ROM where it must match: everything up to the end of the code.

    tools/verify_code.py ROM ELF ORIGINAL

The assets are packed from the editable files with zeros in their padding, where some of the
ROM's files hold leftover bytes, so the segments after the main one (resource archive, audio)
differ from the ROM's and the later ones move. Up to the end of the main segment the build must
match the ROM, except:

- a word the linker relocated against a symbol of a later segment (`audio_bank1_ptr_ROM_START`:
  the code loads where each asset segment starts, and those moved);
- the header checksums at 0x10, recomputed (tools/romfix.py).

The ELF must keep its relocations (--emit-relocs). Exit status 1 on any other difference.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

CROSS = "mips-linux-gnu-"
MAIN_VRAM_TO_ROM = 0x7FFFF400
CRC = range(0x10, 0x18)


def sh(*cmd: str) -> str:
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def main() -> int:
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    rom_path, elf, orig_path = sys.argv[1:]
    rom, orig = Path(rom_path).read_bytes(), Path(orig_path).read_bytes()
    syms = {}
    for ln in sh(f"{CROSS}nm", elf).splitlines():
        p = ln.split()
        if len(p) == 3:
            syms[p[2]] = int(p[0], 16)
    end = syms["main_ROM_END"]
    # ROM offset -> symbol of every relocation against a later segment's ROM address
    moved = {}
    for ln in sh(f"{CROSS}readelf", "-rW", elf).splitlines():
        m = re.match(r"^([0-9a-f]{8})\s+[0-9a-f]+\s+R_MIPS_\w+\s+([0-9a-f]+)\s+(\w+)", ln)
        if m and m[3].endswith(("_ROM_START", "_ROM_END")) and int(m[2], 16) >= end:
            moved[int(m[1], 16) - MAIN_VRAM_TO_ROM] = m[3]
    problems, relocated = [], 0
    for k in range(0, end, 4):
        a, b = rom[k:k + 4], orig[k:k + 4]
        if a == b or k in CRC:
            continue
        if k in moved:
            relocated += 1
        else:
            problems.append(f"  0x{k:07X}: {b.hex().upper()} -> {a.hex().upper()}")
    if problems:
        print(f"MISMATCH  {rom_path} differs from {orig_path} before the end of the code (0x{end:X}):")
        print("\n".join(problems[:20]) + (f"\n  ... {len(problems) - 20} more" if len(problems) > 20 else ""))
        return 1
    same = rom == orig
    print(f"OK  {rom_path}: header, boot code, code and data match {orig_path} up to 0x{end:X}"
          + ("; the whole ROM matches" if same else
             f" ({relocated} words load a moved asset segment); assets rebuilt, "
             f"0x{len(rom) - end:X} bytes vs 0x{len(orig) - end:X}"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
