#!/usr/bin/env python3
"""Cross-reference strings in splat's per-TU .rodata/.data dumps with the functions that use them.

    tools/string_xref.py [-v us]      -> research/strings/<ver>_string_xref.tsv

One row per string-bearing data symbol, in address order (= link/TU order for merged .rodata):
symbol, vram, strings ("|"-joined), referencing functions, and the asm file each lives in.
Run `make split VERSION=<ver>` first.
"""
from __future__ import annotations

import argparse
import csv
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DLABEL = re.compile(r"^dlabel (\w+)")
ENDD = re.compile(r"^enddlabel (\w+)")
ASCIZ = re.compile(r'\.asciz "(.*)"\s*$|\.ascii "(.*)"\s*$')
GLABEL = re.compile(r"^glabel (\w+)")
REF = re.compile(r"%(?:hi|lo)\((\w+)\)")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", "--version", default="us")
    a = ap.parse_args()
    base = ROOT / "asm" / a.version
    if not base.exists():
        sys.exit(f"run `make split VERSION={a.version}` first")

    strings: dict[str, list[str]] = defaultdict(list)
    section: dict[str, str] = {}
    for sect in ("rodata", "data"):
        cur = None
        lines = [ln for f in sorted((base / "data").rglob(f"*.{sect}.s"))
                 for ln in f.read_text(errors="replace").splitlines()]
        for ln in lines:
            m = DLABEL.match(ln)
            if m:
                cur = m.group(1)
                section[cur] = sect
                continue
            if ENDD.match(ln):
                cur = None
                continue
            m = ASCIZ.search(ln)
            if cur and m:
                s = m.group(1) if m.group(1) is not None else m.group(2)
                if s:
                    strings[cur].append(s)

    users: dict[str, set[str]] = defaultdict(set)
    func_file: dict[str, str] = {}
    for s in sorted(base.rglob("*.s")):
        if "/data/" in str(s):
            continue
        cur = None
        for ln in s.read_text(errors="replace").splitlines():
            m = GLABEL.match(ln)
            if m:
                cur = m.group(1)
                func_file[cur] = str(s.relative_to(base))
                continue
            if cur:
                for sym in REF.findall(ln):
                    if sym in strings:
                        users[sym].add(cur)

    def vram(sym: str) -> int:
        m = re.search(r"([0-9A-F]{8})$", sym)
        return int(m.group(1), 16) if m else 0

    out = ROOT / "research/strings" / f"{a.version}_string_xref.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["vram", "symbol", "section", "strings", "functions", "files"])
        for sym in sorted(strings, key=vram):
            fs = sorted(users.get(sym, ()))
            w.writerow([f"{vram(sym):08X}", sym, section[sym], " | ".join(strings[sym]), ",".join(fs),
                        ",".join(sorted({func_file[f] for f in fs}))])
    print(f"{len(strings)} string symbols, {sum(1 for s in strings if users.get(s))} referenced; wrote {out.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
