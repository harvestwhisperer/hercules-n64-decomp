#!/usr/bin/env python3
"""List the code and data no path from the entry point reaches.

    tools/dead_code.py [-v VER ...] [--all] [--tsv OUT]

Reads the linked ELF of each version (build/<ver>/hercules.<ver>.elf, built with --emit-relocs)
and builds a graph: every symbol of the main segment is a node covering the bytes up to the next
symbol, every relocation an edge from the symbol holding it to the symbol its target falls in
(the target is read from the relocated instruction or word, so relocations against a section
symbol count too). Everything reachable from `entrypoint` is live. Strings and other unnamed
data fall inside the symbol before them, which can only keep more alive, never less.

Prints the unreachable symbols of src/ and lib/ TUs (libultra is linked as whole archive
members and is not listed unless --all), with kind, size and TU from the atlas; with several
versions, a symbol is dead when it is unreachable in every version that has it.
"""
from __future__ import annotations

import argparse
import bisect
import csv
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CROSS = "mips-linux-gnu-"
VRAM_TO_ROM = 0x7FFFF400
VERSIONS = ["us", "pal", "p1999", "p2000"]


def sh(*cmd: str) -> str:
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def graph(ver: str):
    elf = ROOT / f"build/{ver}/hercules.{ver}.elf"
    rom = (ROOT / f"build/{ver}/hercules.{ver}.z64").read_bytes()
    syms: dict[int, str] = {}
    kinds: dict[str, str] = {}
    entries = []
    for ln in sh(f"{CROSS}readelf", "-sW", str(elf)).splitlines():
        p = ln.split()
        if len(p) < 8 or not p[0].rstrip(":").isdigit() or p[3] in ("SECTION", "FILE"):
            continue
        addr, size, name, ndx = int(p[1], 16), int(p[2], 0), p[7], p[6]
        if ndx in ("UND", "ABS") or not 0x80000400 <= addr < 0x80400000:
            continue
        if name.endswith(("_ROM_START", "_ROM_END", "_VRAM", "_VRAM_END", "_START", "_END")) \
                or ".NON_MATCHING" in name:
            continue
        entries.append((addr, size, name, p[3]))
    rank = {"FUNC": 0, "OBJECT": 1}
    # a bare label inside a sized function or object is part of it (jump targets, aliases)
    spans = sorted((a, a + n) for a, n, _, t in entries if t in rank and n)
    starts = [a for a, _ in spans]

    def inside(a: int) -> bool:
        i = bisect.bisect_right(starts, a) - 1
        return any(s < a < e for s, e in spans[max(0, i - 4):i + 1])

    for addr, size, name, typ in entries:
        if typ not in rank and inside(addr):
            continue
        # one node per address: a function's name over an object's over a label's
        if addr not in syms or rank.get(typ, 2) < rank.get(kinds[syms[addr]], 2):
            syms[addr] = name
        kinds[name] = typ
    def word(a: int) -> int:
        o = a - VRAM_TO_ROM
        return int.from_bytes(rom[o:o + 4], "big")

    # (site, target) of every relocation, the target read from the relocated word
    names = set(kinds)
    pairs = []
    hi: dict[str, int] = {}
    reloc = re.compile(r"^([0-9a-f]{8})\s+[0-9a-f]+\s+R_MIPS_(\w+)\s+([0-9a-f]+)\s+(\S+)")
    for ln in sh(f"{CROSS}readelf", "-rW", str(elf)).splitlines():
        m = reloc.match(ln)
        if not m:
            continue
        site, typ, symval, sym = int(m[1], 16), m[2], int(m[3], 16), m[4]
        if site - VRAM_TO_ROM >= len(rom) or site < 0x80000400:
            continue
        w = word(site)
        if typ == "26":
            target = (site & 0xF0000000) | ((w & 0x3FFFFFF) << 2)
        elif typ == "HI16":
            hi[sym] = (w & 0xFFFF) << 16
            continue
        elif typ == "LO16":
            lo = w & 0xFFFF
            target = hi.get(sym, symval & 0xFFFF0000) + (lo - 0x10000 if lo & 0x8000 else lo)
        elif typ == "32":
            target = w
        else:
            continue
        # a relocation against a named symbol refers to that symbol whatever its addend
        pairs.append((site, target, symval if not sym.startswith(".") and sym in names else None))
    # every input section starts a node (nothing spans two objects); unnamed .rodata the code
    # points at through a section symbol (jump tables, strings, float constants) is a node too
    sys.path.insert(0, str(ROOT / "tools"))
    from shift_check import input_sections
    rodata, rw = [], []
    for (obj, sec), (a, n) in input_sections(ROOT / f"build/{ver}/hercules.{ver}.map").items():
        if not n or not 0x80000400 <= a < 0x80400000:
            continue
        if a not in syms:
            syms[a] = f"{Path(obj).stem}({sec})"
            kinds[syms[a]] = "SECTION"
        if sec == ".rodata":
            rodata.append((a, a + n))
        elif sec in (".data", ".bss", "COMMON"):
            rw.append((a, a + n))
    for _, t, named in pairs:
        if named is None and t not in syms and not inside(t) and any(a <= t < b for a, b in rodata):
            syms[t] = f"anon_{t:08X}"
            kinds[syms[t]] = "ANON"
    addrs = sorted(syms)

    def owner(a: int) -> str | None:
        i = bisect.bisect_right(addrs, a) - 1
        return syms[addrs[i]] if i >= 0 else None

    edges: dict[str, set[str]] = {}
    for site, target, named in pairs:
        src = owner(site)
        if named is not None:
            dsts = {owner(named)}
        else:
            # a section-relative data address can be one past the end of the object before it
            # (a stack top) or a little before an array indexed from 1: link those too
            i = bisect.bisect_right(addrs, target) - 1
            dsts = {owner(target)}
            if any(a <= target <= b for a, b in rw):
                if i > 0 and addrs[i] == target:
                    dsts.add(syms[addrs[i - 1]])
                if i + 1 < len(addrs) and addrs[i + 1] - target <= 16:
                    dsts.add(syms[addrs[i + 1]])
        for dst in dsts:
            if src and dst and src != dst:
                edges.setdefault(src, set()).add(dst)
    live, todo = set(), ["entrypoint"]
    while todo:
        s = todo.pop()
        if s in live:
            continue
        live.add(s)
        todo.extend(edges.get(s, ()))
    sizes = {syms[a]: (addrs[i + 1] - a if i + 1 < len(addrs) else 0) for i, a in enumerate(addrs)}
    return set(syms.values()), live, sizes, kinds


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", action="append", choices=VERSIONS)
    ap.add_argument("--all", action="store_true", help="also list libultra and unknown symbols")
    ap.add_argument("--tsv")
    args = ap.parse_args()
    vers = args.v or VERSIONS
    atlas = {r["name"]: r for r in csv.DictReader(open(ROOT / "atlas/symbols.csv"))}
    seen: dict[str, set[str]] = {}
    dead: dict[str, set[str]] = {}
    size: dict[str, int] = {}
    for v in vers:
        allsyms, live, sizes, kinds = graph(v)
        for s in allsyms:
            seen.setdefault(s, set()).add(v)
            if s not in live:
                dead.setdefault(s, set()).add(v)
                size.setdefault(s, sizes[s])
    rows = []
    for s in sorted(dead, key=lambda s: (atlas.get(s, {}).get("tu", "~"), s)):
        if dead[s] != seen[s]:
            continue
        tu = atlas.get(s, {}).get("tu", "")
        if not args.all and not tu.startswith(("src/", "lib/")):
            continue
        rows.append((s, atlas.get(s, {}).get("kind", "?"), size[s], tu, ",".join(v for v in vers if v in seen[s])))
    out = open(args.tsv, "w") if args.tsv else sys.stdout
    out.write("symbol\tkind\tsize\ttu\tversions\n")
    for r in rows:
        out.write(f"{r[0]}\t{r[1]}\t0x{r[2]:X}\t{r[3]}\t{r[4]}\n")
    if args.tsv:
        print(f"{len(rows)} unreachable symbols -> {args.tsv}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
