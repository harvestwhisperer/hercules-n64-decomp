#!/usr/bin/env python3
"""Collect .text TU-boundary evidence for a coarse code block, across every version.

    tools/tu_scan.py [--tu game]       writes research/tu/<tu>_text.tsv, prints a summary

For each pair of consecutive functions (atlas order in us), and in every version where both
exist and are adjacent:
  gap      bytes between the end of the first function's code (its last non-zero word, plus a
           delay slot if that word is a jump or branch) and the next function's start. The linker
           zero-fills between objects and functions inside an object are 4-aligned, so gap > 0
           means an object boundary.
  align16  whether the next function starts on a 16-byte boundary. Objects start 16-aligned in
           .text, so a start that is not 16-aligned in some version cannot begin a TU.
Verdicts:
  pad      gap > 0 in at least one version (sure boundary)
  open     16-aligned in every version, no padding anywhere (boundary possible, needs other evidence)
  no       not 16-aligned in some version (cannot be a boundary)
"""
from __future__ import annotations

import argparse
import csv
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

ROMS = {"us": "baserom.z64", "p1999": "prototype-1999.z64", "p2000": "prototype-2000.z64",
        "pal": "baserom-pal.z64"}
VRAM_OFF = 0x7FFFF400


def is_jump(w: int) -> bool:
    op = w >> 26
    if op == 0:
        return (w & 0x3F) in (0x08, 0x09)  # jr, jalr
    if op == 1:
        return True  # regimm branches
    return op in (2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17) or (op == 0x11 and (w >> 21) & 0x1F == 8)


def code_end(rom: bytes, start: int, end: int) -> int:
    """vram just past the last real instruction in [start, end)."""
    words = struct.unpack(f">{(end - start) // 4}I", rom[start - VRAM_OFF:end - VRAM_OFF])
    k = len(words) - 1
    while k >= 0 and words[k] == 0:
        k -= 1
    if k < 0:
        return start
    n = k + 1
    if is_jump(words[k]):
        n += 1  # its (zero) delay slot
    return start + 4 * min(n, len(words))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tu", default="game")
    a = ap.parse_args()

    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    tu = tus[a.tu]
    rng = {}
    for v in atlas.VERSIONS:
        if tu[v]:
            s, e = (int(x, 16) for x in tu[v].split("-"))
            rng[v] = (s + VRAM_OFF, e + VRAM_OFF)
    roms = {v: (ROOT / ROMS[v]).read_bytes() for v in rng}
    rows = [r for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS) if r["kind"] == "func"]

    # per version: ordered function starts inside the block
    order = {}
    for v, (s, e) in rng.items():
        fs = sorted((int(r[v], 16), r["name"]) for r in rows if r[v] and s <= int(r[v], 16) < e)
        order[v] = fs
    nxt = {v: {fs[i][1]: (fs[i + 1] if i + 1 < len(fs) else (rng[v][1], None)) for i in range(len(fs))}
           for v, fs in order.items()}
    addr = {v: dict((n, x) for x, n in fs) for v, fs in order.items()}

    out = ROOT / "research/tu" / f"{a.tu.replace('/', '_')}_text.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    counts = {"pad": 0, "open": 0, "no": 0}
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["us_next", "next", "prev", *[f"gap_{v}" for v in rng], *[f"a16_{v}" for v in rng],
                    "verdict"])
        names = [n for _, n in order["us"]]
        # the block start is a boundary by definition; scan each later function start
        for prev, cur in zip(names, names[1:]):
            gaps, al = {}, {}
            for v in rng:
                if cur not in addr[v] or prev not in addr[v]:
                    continue
                nx, nn = nxt[v][prev]
                if nn != cur:
                    continue  # not adjacent in this version (function added/moved)
                gaps[v] = nx - code_end(roms[v], addr[v][prev], nx)
                al[v] = nx % 16 == 0
            if any(gaps.values()):
                verdict = "pad"
            elif al and all(al.values()):
                verdict = "open"
            else:
                verdict = "no"
            counts[verdict] += 1
            w.writerow([f"{addr['us'][cur]:08X}", cur, prev,
                        *[gaps.get(v, "") for v in rng], *[int(al[v]) if v in al else "" for v in rng], verdict])
    print(f"{a.tu}: {len(order['us'])} functions; boundaries after the first: "
          f"pad {counts['pad']}, open {counts['open']}, impossible {counts['no']}")
    print(f"wrote {out.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
