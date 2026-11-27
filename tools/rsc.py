#!/usr/bin/env python3
"""Resource archive (`rsc` segment) index, extraction and cross-version comparison.

    tools/rsc.py index   [-v us]          -> research/assets/<ver>_rsc_index.tsv
    tools/rsc.py extract [-v us]          -> assets/<ver>/rsc/NNNN.bin (inflated; gitignored)
    tools/rsc.py diff    <verA> <verB>    align resources by content, report inserted/removed/changed

Format (little-endian, see docs/rom_layout.md):
    u32 count, u32 count                   count includes a final terminator entry
    { u32 offset, u32 size }[count]        offset from archive start; size = unpadded length
    entry i = zlib stream at offset[i]; inflates to size rounded up to 8 bytes
The terminator has size 0 and offset = end of the last stream.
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


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    for c in ("index", "extract"):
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
    else:
        cmd_diff(args.a, args.b)
    return 0


if __name__ == "__main__":
    sys.exit(main())
