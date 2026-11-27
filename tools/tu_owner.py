#!/usr/bin/env python3
"""Assign .rodata and .data labels to TUs and record the result.

    tools/tu_owner.py [--apply]     writes research/tu/owners.tsv; --apply fills atlas `tu` for data rows

Both sections are laid out in object order (merged per class), but not necessarily in the same
object order as .text (libgcc's .rodata precedes libultra's). .rodata is file-local: a label
referenced from code belongs to the referencing TU. .data can be referenced from any TU.

Assignment (per section, us): labels in address order get TUs in .text order, never going back
(dynamic programming). Score: +1 per label assigned to a TU that references it; a TU change at a
label that is not 16-aligned costs 0.5 (objects start 16-aligned; a reference outweighs it). Per label:
  ref        assigned TU references it (rodata: the only TU that does)
  inside     unreferenced, with the same TU on both sides
  edge       unreferenced, between two different TUs (owner uncertain)
  conflict   referenced, but not by the assigned TU (cross-TU use, or a wrong cut)
--apply writes the TU into atlas/symbols.csv for `ref` and `inside` labels. An `edge` label keeps
an existing TU if it is one of its two neighbours (object starts set by tools/sect_split.py);
other labels are cleared. Symbols with status `lib` keep their TU (known from library source).
"""
from __future__ import annotations

import argparse
import collections
import csv
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402
import data_map  # noqa: E402


def assign(labels, users, order):
    """Monotone TU assignment maximizing agreement with references."""
    n, m = len(labels), len(order)
    NEG = -10 ** 9
    best = [[NEG] * m for _ in range(n)]
    back = [[0] * m for _ in range(n)]
    for j in range(m):
        best[0][j] = int(order[j] in users[0])
    for i in range(1, n):
        aligned = labels[i].vram % 16 == 0
        run_j, run_v = 0, NEG  # max over k < j of best[i-1][k]
        for j in range(m):
            stay = best[i - 1][j]
            move = run_v - (0 if aligned else 0.5)
            if stay >= move:
                best[i][j], back[i][j] = stay, j
            else:
                best[i][j], back[i][j] = move, run_j
            best[i][j] += int(order[j] in users[i])
            if best[i - 1][j] > run_v:
                run_v, run_j = best[i - 1][j], j
    j = max(range(m), key=lambda k: best[n - 1][k])
    out = [0] * n
    for i in range(n - 1, -1, -1):
        out[i] = j
        j = back[i][j]
    return [order[k] for k in out]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", action="store_true")
    a = ap.parse_args()

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    tu_of = {int(r["us"], 16): r["tu"] for r in rows if r["kind"] == "func" and r["us"] and r["tu"]}
    tus = [r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS) if r["us"]]
    order = [r["tu"] for r in sorted(tus, key=lambda r: int(r["us"].split("-")[0], 16))
             if r["category"] not in ("boot", "rsp")]
    V = data_map.Version("us")

    result = {}
    out = ROOT / "research/tu/owners.tsv"
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["us_vram", "name", "section", "tu", "basis", "referenced_by"])
        for kind in ("rodata", "data"):
            users = collections.defaultdict(set)
            for f, ins in V.funcs.items():
                for _, t in ins:
                    lab = V.label_of(t)
                    if lab and lab.kind == kind and f in tu_of:
                        users[lab.vram].add(tu_of[f])
            labs = [l for l in V.labels if l.kind == kind]
            us = [users.get(l.vram, set()) for l in labs]
            own = assign(labs, us, order)
            c = collections.Counter()
            for i, (lab, t) in enumerate(zip(labs, own)):
                if us[i]:
                    basis = "ref" if t in us[i] else "conflict"
                else:
                    prev_t = own[i - 1] if i else None
                    next_t = own[i + 1] if i + 1 < len(own) else None
                    basis = "inside" if prev_t == t == next_t else "edge"
                c[basis] += 1
                nb = {own[i - 1] if i else None, own[i + 1] if i + 1 < len(own) else None, t}
                result[lab.vram] = (t, basis, nb)
                w.writerow([f"{lab.vram:08X}", lab.name, kind, t, basis, " ".join(sorted(us[i]))])
            print(f"{kind}: {len(labs)} labels -> " + ", ".join(f"{k} {v}" for k, v in sorted(c.items())))
    print(f"wrote {out.relative_to(ROOT)}")

    if a.apply:
        n = 0
        for r in rows:
            if r["kind"] in ("rodata", "data") and r["us"]:
                t, basis, nb = result.get(int(r["us"], 16), ("", "", set()))
                if r["status"] == "lib" and r["tu"]:
                    continue  # owner known from library source
                if basis in ("ref", "inside"):
                    new = t
                elif basis == "edge" and r["tu"] in nb:
                    new = r["tu"]
                else:
                    new = ""
                if r["tu"] != new:
                    r["tu"] = new
                    n += 1
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
        print(f"atlas: tu updated on {n} data/rodata row(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
