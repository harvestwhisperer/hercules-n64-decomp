#!/usr/bin/env python3
"""The image data that lives in the game's C (fonts, textures, TLUTs): split to files, built back.

    PYTHONPATH=tools python3 -m libherc.code_inc VERSION --split   (make split)
    PYTHONPATH=tools python3 -m libherc.code_inc VERSION [--rom]   (make)

Every `#include "assets/code/<NAME>.inc.c"` in src/ names a data symbol of the atlas: its
address and `size` come from the atlas, the element type from the line that declares the array
(`u8`, `u16` or `u32`).

--split writes each symbol's bytes from the version's ROM to assets/<ver>/code/ as a PNG in the
symbol's format (FORMATS: `<NAME>.<format>.png`), or as `<NAME>.bin` for a symbol without one.
The build mode writes `build/<ver>/include/assets/code/<NAME>.inc.c` from that file, or from the
same path under overrides/<ver>/ (a mod's change); --rom takes the bytes from the ROM instead.
A file is rewritten only when its text changes.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/atlas"))
sys.path.insert(0, str(ROOT / "tools"))
import atlas  # noqa: E402
from libherc import codecs  # noqa: E402

VRAM_TO_ROM = 0x7FFFF400
BASEROMS = {"us": "baserom.z64", "p1999": "prototype-1999.z64", "p2000": "prototype-2000.z64",
            "pal": "baserom-pal.z64"}
INC = re.compile(r'^\s*(?:static\s+)?(u8|u16|u32)\s+(\w+)\s*\[[^\]]*\](?:\s*ALIGNED\(\d+\))?\s*=\s*\{\s*\n#include "assets/code/(\w+)\.inc\.c"',
                 re.M)

# symbol -> (texel format, image width); the height follows from the size. Fonts are their glyph
# cells one under the other (Text_PutChar loads cell k at k * width * height).
FORMATS = {
    "gFont0Glyphs": ("i8", 16),       # 16x12 cells from ' ' (gFont0)
    "gFontDigitsGlyphs": ("i8", 8),   # 8x10 cells " +-/0123456789" (gFontDigits)
    "gTexGenTexture": ("i4", 32),     # 32x32 I4 (RenderState texture generation)
    "sFrameTlut": ("rgba16", 16),     # 256 colours, 16 per row
}
BITS = {"i4": 4, "i8": 8, "rgba16": 16}


def uses() -> dict[str, str]:
    """NAME -> element type of every asset include in src/."""
    out = {}
    for c in sorted((ROOT / "src").rglob("*.c")):
        for m in INC.finditer(c.read_text()):
            if m[2] != m[3]:
                sys.exit(f"{c}: {m[2]} includes assets/code/{m[3]}.inc.c (the file must carry the symbol's name)")
            out[m[2]] = m[1]
    return out


def file_name(name: str) -> str:
    return f"{name}.{FORMATS[name][0]}.png" if name in FORMATS else f"{name}.bin"


def to_file(name: str, data: bytes) -> bytes:
    if name not in FORMATS:
        return data
    fmt, w = FORMATS[name]
    h = len(data) * 8 // BITS[fmt] // w
    if fmt == "i8":
        return codecs.write_png(w, h, data, greyscale=True)
    if fmt == "i4":
        return codecs.write_png(w, h, bytes(17 * (b >> s & 15) for b in data for s in (4, 0)), greyscale=True)
    return codecs.write_png(w, h, codecs.rgba16_pixels(data), alpha=True)


def from_file(name: str, blob: bytes) -> bytes:
    if name not in FORMATS:
        return blob
    fmt = FORMATS[name][0]
    if fmt == "rgba16":
        return codecs.rgba16_data(codecs.read_png(blob, "rgba")[2])
    px = codecs.read_png(blob, "grey")[2]
    if fmt == "i8":
        return px
    n = [(v + 8) // 17 for v in px]
    return bytes(a << 4 | b for a, b in zip(n[0::2], n[1::2]))


def render(data: bytes, elem: str) -> str:
    n = {"u8": 1, "u16": 2, "u32": 4}[elem]
    words = [int.from_bytes(data[i:i + n], "big") for i in range(0, len(data), n)]
    per = {1: 16, 2: 12, 4: 8}[n]
    lines = []
    for i in range(0, len(words), per):
        lines.append(", ".join(f"0x{w:0{2 * n}X}" for w in words[i:i + per]) + ",")
    return "\n".join(lines) + "\n"


def write_if_changed(p: Path, data: bytes) -> None:
    if not p.exists() or p.read_bytes() != data:
        p.write_bytes(data)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("version", choices=list(BASEROMS))
    ap.add_argument("--split", action="store_true", help="write assets/<ver>/code/ from the ROM")
    ap.add_argument("--rom", action="store_true", help="build from the ROM, not from assets/<ver>/code/")
    ap.add_argument("--out", type=Path)
    a = ap.parse_args()
    rows = {r["name"]: r for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)}
    rom = (ROOT / BASEROMS[a.version]).read_bytes()
    src = ROOT / "assets" / a.version / "code"
    override = ROOT / "overrides" / a.version / "code"
    out = a.out or (src if a.split else ROOT / "build" / a.version / "include" / "assets" / "code")
    out.mkdir(parents=True, exist_ok=True)
    for name, elem in uses().items():
        r = rows.get(name)
        if r is None or not r["size"]:
            sys.exit(f"{name}: no atlas row with a size")
        if not r[a.version]:
            continue
        o = int(r[a.version], 16) - VRAM_TO_ROM
        size = int(r["size"], 16)
        data = rom[o:o + size]
        if a.split:
            write_if_changed(out / file_name(name), to_file(name, data))
            continue
        if not a.rom:
            p = override / file_name(name)
            if not p.exists():
                p = src / file_name(name)
            if not p.exists():
                sys.exit(f"Missing {p}; run 'make split VERSION={a.version}' first")
            try:
                data = from_file(name, p.read_bytes())
            except ValueError as exc:
                sys.exit(f"{p}: {exc}")
            if len(data) != size:
                sys.exit(f"{p}: {len(data)} bytes, {name} holds {size}")
        write_if_changed(out / f"{name}.inc.c", render(data, elem).encode())
    return 0


if __name__ == "__main__":
    sys.exit(main())
