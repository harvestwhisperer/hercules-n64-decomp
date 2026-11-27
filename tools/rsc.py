#!/usr/bin/env python3
"""Resource archive (`rsc` segment) index, extraction and cross-version comparison.

    tools/rsc.py index   [-v us]          -> research/assets/<ver>_rsc_index.tsv
    tools/rsc.py extract [-v us]          -> assets/<ver>/rsc/NNNN.bin (inflated; gitignored)
    tools/rsc.py diff    <verA> <verB>    align resources by content, report inserted/removed/changed
    tools/rsc.py types   [-v us]          -> research/assets/<ver>_rsc_types.tsv (type of every entry)

Format (little-endian, see docs/rom_layout.md):
    u32 count, u32 count                   count includes a final terminator entry
    { u32 offset, u32 size }[count]        offset from archive start; size = unpadded length
    entry i = zlib stream at offset[i]; inflates to size rounded up to 8 bytes
The terminator has size 0 and offset = end of the last stream.
A resource ID is the entry index. Entry contents are big-endian; types: docs/resources.md.
"""
from __future__ import annotations

import argparse
import csv
import difflib
import hashlib
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ROMS = {"us": ("baserom.z64", 0xBCBC0), "p1999": ("prototype-1999.z64", 0xBCBC0),
        "p2000": ("prototype-2000.z64", 0xBCD00), "pal": ("baserom-pal.z64", 0xBD1E0)}


def load(ver: str) -> list[dict]:
    rom, base = ROMS[ver]
    d = (ROOT / rom).read_bytes()
    count, count2 = struct.unpack_from("<II", d, base)
    if count != count2:
        sys.exit(f"{ver}: header counts differ ({count} vs {count2})")
    ents = [struct.unpack_from("<II", d, base + 8 + i * 8) for i in range(count)]
    out = []
    for i, (off, size) in enumerate(ents[:-1]):  # last entry is the terminator
        blob = d[base + off:base + ents[i + 1][0]]
        data = zlib.decompress(blob)[:size]
        out.append(dict(index=i, offset=off, rom=base + off, size=size, zsize=len(blob), data=data,
                        sha1=hashlib.sha1(data).hexdigest()))
    return out


def head(data: bytes) -> str:
    h = data[:4]
    return h.decode() if len(h) == 4 and all(32 <= b < 127 for b in h) else h.hex()


def cmd_index(ver: str) -> None:
    ents = load(ver)
    out = ROOT / "research/assets" / f"{ver}_rsc_index.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["index", "rom", "size", "zsize", "head", "sha1"])
        for e in ents:
            w.writerow([e["index"], f"{e['rom']:X}", f"{e['size']:X}", f"{e['zsize']:X}", head(e["data"]),
                        e["sha1"][:12]])
    print(f"{ver}: {len(ents)} resources; wrote {out.relative_to(ROOT)}")


def cmd_extract(ver: str) -> None:
    d = ROOT / "assets" / ver / "rsc"
    d.mkdir(parents=True, exist_ok=True)
    ents = load(ver)
    for e in ents:
        (d / f"{e['index']:04d}.bin").write_bytes(e["data"])
    print(f"{ver}: extracted {len(ents)} resources to {d.relative_to(ROOT)}")


def cmd_diff(a: str, b: str) -> None:
    ea, eb = load(a), load(b)
    sm = difflib.SequenceMatcher(None, [e["sha1"] for e in ea], [e["sha1"] for e in eb], autojunk=False)
    same = 0
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            same += i2 - i1
            continue
        da = ", ".join(f"{a}#{e['index']}({head(e['data'])},0x{e['size']:X})" for e in ea[i1:i2]) or "-"
        db = ", ".join(f"{b}#{e['index']}({head(e['data'])},0x{e['size']:X})" for e in eb[j1:j2]) or "-"
        print(f"{tag:8} {da}  ->  {db}")
    print(f"{same} identical resources in order ({len(ea)} in {a}, {len(eb)} in {b})")


# --- entry types (docs/resources.md) -------------------------------------------------------

LANGS = ("en", "fr", "de", "it", "nl", "es", "en2")  # dialog: one ID per language (6 in pal, 7 otherwise)


def atlas_addr(name: str, ver: str) -> int | None:
    with (ROOT / "atlas/symbols.csv").open() as fh:
        for row in csv.DictReader(fh):
            if row["name"] == name and row[ver]:
                return int(row[ver], 16)
    return None


def rom_bytes(ver: str) -> bytes:
    return (ROOT / ROMS[ver][0]).read_bytes()


def vram_to_rom(va: int) -> int:
    return va - 0x7FFFF400


def u16(d: bytes, o: int) -> int:
    return struct.unpack_from(">H", d, o)[0]


def u32(d: bytes, o: int) -> int:
    return struct.unpack_from(">I", d, o)[0]


def is_text(d: bytes) -> bool:
    ok = sum(1 for b in d if 32 <= b < 127 or b in (0, 9, 10, 13) or b >= 0xA0)
    return len(d) > 0 and ok >= 0.97 * len(d) and d.count(0) < len(d) // 2 and sum(
        1 for b in d if 65 <= b <= 122) > len(d) // 3


def classify(d: bytes) -> tuple[str, str]:
    """(type, detail) from the entry's own layout. Evidence for each rule: docs/resources.md."""
    n = len(d)
    if n == 0:
        return "empty", ""
    if d[:4] == b"MOJO":
        return "mojo", ""
    if n >= 0x2C and u16(d, 0) == 0x0103:
        offs = [u32(d, o) for o in (0x14, 0x18, 0x1C, 0x20)]
        if all(o <= n for o in offs):
            return "model", (f"flags={u16(d, 2)} vtx={u32(d, 4)} n08={u32(d, 8)} nodes={u16(d, 0xC)} "
                             f"tex={u16(d, 0x10)}")
    if n >= 8 and u16(d, 0) == 0x0100 and 0 < u16(d, 4) <= 0x100:
        return "ska", f"n02={u16(d, 2)} nodes={u16(d, 4)}"
    if n >= 8 and d[0:2] == b"\x00\x01" and 0 < d[4] and d[5] == 0:
        return "ska_le", f"n02={d[2] | d[3] << 8} nodes={d[4]} (little-endian)"
    if n >= 4:
        cnt = u32(d, 0)
        if cnt == 0 and n == 4:
            return "texbank", "count=0"
        if 0 < cnt < 0x400 and 4 + 4 * cnt <= n and u32(d, 4) == (4 + 4 * cnt + 7) & ~7:
            offs = [u32(d, 4 + 4 * k) for k in range(cnt)]
            if offs == sorted(offs) and offs[-1] < n:
                return "texbank", f"count={cnt}"
    if n >= 0x10 and u32(d, 4) == 8 and 0 < u16(d, 0) < 0x1000 and 8 + 0x4C * u16(d, 0) <= n:
        name = u32(d, 8)
        if name < n and 0 in d[name:]:
            return "dialog", f"count={u16(d, 0)} first={d[name:d.index(0, name)].decode('latin-1')}"
    if n >= 0x10:
        w, h, bpp, x = struct.unpack_from(">4I", d, 0)
        if bpp in (16, 32) and 0 < w <= 1024 and 0 < h <= 1024 and n == 0x10 + w * h * bpp // 8:
            return "image", f"{w}x{h} rgba{bpp} n0C={x}"
    if n == 0x200:
        return "tlut", "256 x rgba16 (by size)"
    if is_text(d):
        if b"enum" in d[:16]:
            return "text_c", "C enum source"
        return "strings", d[:d.index(0)].decode("latin-1") if 0 in d[:40] else d[:24].decode("latin-1")
    return "raw", "headerless texels (by elimination)"


def names(ver: str, ents: list[dict]) -> dict[int, str]:
    """Names for entries referenced by the level table, the dialog prefix table and MOJO objects."""
    rom = rom_bytes(ver)
    out: dict[int, str] = {}
    lt = atlas_addr("gLevelTable", ver)
    if lt is not None:
        o = vram_to_rom(lt)
        for k in range(64):
            mojo, bank = struct.unpack_from(">ii", rom, o + k * 0x14)
            nm = rom[o + k * 0x14 + 8:o + k * 0x14 + 0x14].split(b"\0")[0].decode()
            if mojo >= 0:
                out.setdefault(mojo, f"level {nm}")
                out.setdefault(bank, f"level {nm} textures")
    dp = atlas_addr("D_800B5D10", ver)
    if dp is not None:
        o = vram_to_rom(dp) + 4
        pre = []
        while True:
            rid = struct.unpack_from(">i", rom, o)[0]
            nm = rom[o + 4:o + 12].split(b"\0")[0].decode()
            if nm == "POOPY" or rid < 0:
                break
            pre.append((rid, nm))
            o += 12
        ids = sorted({r for r, _ in pre})
        stride = min(b - a for a, b in zip(ids, ids[1:]))
        for rid, nm in pre:
            for k, lang in enumerate(LANGS[:stride]):
                out.setdefault(rid + k, f"dialog {nm} {lang}")
    for e in ents:
        d = e["data"]
        if d[:4] != b"MOJO":
            continue
        o = 4
        while o + 4 <= len(d):
            t, ln = struct.unpack_from(">HH", d, o)
            if t in (0x11, 0x21, 0x22) and o + 0x10 <= len(d):
                rid = u16(d, o + 0xE)
                out.setdefault(rid, "object " + d[o + 4:o + 0xE].split(b"\0")[0].decode("latin-1"))
            if ln & ~1 == 0:
                break
            o += ln & ~1
    return out


def cmd_types(ver: str) -> None:
    ents = load(ver)
    nm = names(ver, ents)
    out = ROOT / "research/assets" / f"{ver}_rsc_types.tsv"
    counts: dict[str, int] = {}
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["index", "size", "type", "name", "detail"])
        for e in ents:
            t, det = classify(e["data"])
            counts[t] = counts.get(t, 0) + 1
            w.writerow([e["index"], f"{e['size']:X}", t, nm.get(e["index"], ""), det])
    summary = ", ".join(f"{t} {c}" for t, c in sorted(counts.items(), key=lambda kv: -kv[1]))
    print(f"{ver}: {len(ents)} resources: {summary}; wrote {out.relative_to(ROOT)}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for c in ("index", "extract", "types"):
        p = sub.add_parser(c)
        p.add_argument("-v", "--version", default="us", choices=list(ROMS))
    p = sub.add_parser("diff")
    p.add_argument("a", choices=list(ROMS))
    p.add_argument("b", choices=list(ROMS))
    args = ap.parse_args()
    if args.cmd == "index":
        cmd_index(args.version)
    elif args.cmd == "extract":
        cmd_extract(args.version)
    elif args.cmd == "types":
        cmd_types(args.version)
    else:
        cmd_diff(args.a, args.b)
    return 0


if __name__ == "__main__":
    sys.exit(main())
