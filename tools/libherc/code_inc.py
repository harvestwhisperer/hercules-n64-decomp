#!/usr/bin/env python3
"""Write the initializers of the image data that lives in the game's C (fonts, textures, TLUTs).

    PYTHONPATH=tools python3 -m libherc.code_inc VERSION [--out DIR]

Every `#include "assets/code/<NAME>.inc.c"` in src/ names a data symbol of the atlas. This writes
`<out>/assets/code/<NAME>.inc.c` (default out: build/<VERSION>/include) with the symbol's bytes
from the version's ROM: its address and `size` from the atlas, the element type from the line
that declares the array (`u8`, `u16` or `u32`). The bytes stay out of the repository like every
other extracted asset; the build generates them before compiling.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

VRAM_TO_ROM = 0x7FFFF400
BASEROMS = {"us": "baserom.z64", "p1999": "prototype-1999.z64", "p2000": "prototype-2000.z64",
            "pal": "baserom-pal.z64"}
INC = re.compile(r'^\s*(?:static\s+)?(u8|u16|u32)\s+(\w+)\s*\[[^\]]*\]\s*=\s*\{\s*\n#include "assets/code/(\w+)\.inc\.c"',
                 re.M)


def uses() -> dict[str, str]:
    """NAME -> element type of every asset include in src/."""
    out = {}
    for c in sorted((ROOT / "src").rglob("*.c")):
        for m in INC.finditer(c.read_text()):
            if m[2] != m[3]:
                sys.exit(f"{c}: {m[2]} includes assets/code/{m[3]}.inc.c (the file must carry the symbol's name)")
            out[m[2]] = m[1]
    return out


def render(data: bytes, elem: str) -> str:
    n = {"u8": 1, "u16": 2, "u32": 4}[elem]
    words = [int.from_bytes(data[i:i + n], "big") for i in range(0, len(data), n)]
    per = {1: 16, 2: 12, 4: 8}[n]
    lines = []
    for i in range(0, len(words), per):
        lines.append(", ".join(f"0x{w:0{2 * n}X}" for w in words[i:i + per]) + ",")
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("version", choices=list(BASEROMS))
    ap.add_argument("--out", type=Path)
    a = ap.parse_args()
    out = (a.out or ROOT / "build" / a.version / "include") / "assets" / "code"
    rows = {r["name"]: r for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)}
    rom = (ROOT / BASEROMS[a.version]).read_bytes()
    out.mkdir(parents=True, exist_ok=True)
    for name, elem in uses().items():
        r = rows.get(name)
        if r is None or not r["size"]:
            sys.exit(f"{name}: no atlas row with a size")
        if not r[a.version]:
            continue
        o = int(r[a.version], 16) - VRAM_TO_ROM
        text = render(rom[o:o + int(r["size"], 16)], elem)
        p = out / f"{name}.inc.c"
        if not p.exists() or p.read_text() != text:
            p.write_text(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
