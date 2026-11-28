#!/usr/bin/env python3
"""Assign .rodata, .data and game .bss labels to TUs and record the result.

    tools/tu_owner.py [--apply]     writes research/tu/owners.tsv; --apply fills atlas `tu` (and .bss scope)

Both sections are laid out in object order (merged per class), but not necessarily in the same
object order as .text (libgcc's .rodata precedes libultra's). .rodata is file-local: a label
referenced from code belongs to the referencing TU. .data can be referenced from any TU.

Assignment (per section, us): labels in address order get TUs in .text order, never going back
(dynamic programming). Score: per label, the number of distinct addresses in it that the assigned TU
references (a struct or array used field by field counts once per field, whether or not the atlas
splits it into labels); a TU change at a label that is not 16-aligned costs 0.5 (objects start
16-aligned; a reference outweighs it). Per label:
  ref        assigned TU references it (rodata: the only TU that does)
  inside     unreferenced, with the same TU on both sides
  edge       unreferenced, between two different TUs (owner uncertain)
  conflict   referenced, but not by the assigned TU (cross-TU use, or a wrong cut)
--apply writes the TU into atlas/symbols.csv for `ref` and `inside` labels. An `edge` label keeps
an existing TU if it is one of its two neighbours (object starts set by tools/sect_split.py);
other labels are cleared. Symbols with status `lib` keep their TU (known from library source), and
RSP microcode data keeps its `rsp/` TU (basis `rsp`; not part of the assignment).

.bss: only the labels before the first `lib` row (game code, libsn, tu_8DA70; library .bss comes
from tools/bss_lib.py), over the TUs linked before libmus; a hand-written TU whose .s has no .bss
section owns none. Each object holds its statics, then the commons it is the first to declare. A
label used by two TUs, or by a TU other than its owner, cannot be a static: --apply sets its scope
to `global` (a common); the others keep a blank scope.
"""
from __future__ import annotations

import argparse
import collections
import csv
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402
import data_map  # noqa: E402


def hasm_without_bss() -> set[str]:
    """Hand-written TUs whose committed .s has no .bss section (they cannot own .bss)."""
    out = set()
    for ln in (ROOT / "config/us/splat.us.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, hasm, ([^\]]+)\]", ln)
        if m and not re.search(r"^\s*\.section\s+\.bss|^\s*\.bss\b", (ROOT / f"{m[1]}.s").read_text(), re.M):
            out.add(m[1])
    return out


def assign(labels, users, order):
    """Monotone TU assignment maximizing agreement with references. users[i]: TU -> distinct
    addresses referenced in label i."""
    n, m = len(labels), len(order)
    NEG = -10 ** 9
    best = [[NEG] * m for _ in range(n)]
    back = [[0] * m for _ in range(n)]
    for j in range(m):
        best[0][j] = len(users[0].get(order[j], ()))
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
            best[i][j] += len(users[i].get(order[j], ()))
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
    rsp_tus = {r["tu"] for r in tus if r["category"] == "rsp"}
    rsp_owned = {int(r["us"], 16): r["tu"] for r in rows if r["tu"] in rsp_tus and r["us"]}
    V = data_map.Version("us")

    result = {}
    scope: dict[int, str] = {}
    out = ROOT / "research/tu/owners.tsv"
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["us_vram", "name", "section", "tu", "basis", "referenced_by"])
        for kind in ("rodata", "data", "bss"):
            users = collections.defaultdict(lambda: collections.defaultdict(set))  # label -> TU -> addresses
            for f, ins in V.funcs.items():
                for _, t in ins:
                    lab = V.label_of(t)
                    if lab and lab.kind == kind and f in tu_of:
                        users[lab.vram][tu_of[f]].add(t)
            labs = [l for l in V.labels if l.kind == kind and l.vram not in rsp_owned]
            lines = [[f"{l.vram:08X}", l.name, kind, rsp_owned[l.vram], "rsp",  # owner: microcode layout
                      " ".join(sorted(users.get(l.vram, {})))]
                     for l in V.labels if l.kind == kind and l.vram in rsp_owned]
            kind_order = order
            if kind == "bss":
                lib_start = min(int(r["us"], 16) for r in rows if r["kind"] == "bss" and r["status"] == "lib" and r["us"])
                labs = [l for l in labs if l.vram < lib_start]
                first_lib = min(i for i, t in enumerate(order) if t.startswith("lib/libmus/"))
                kind_order = [t for t in order[:first_lib] if t not in hasm_without_bss()]
            weights = [users.get(l.vram, {}) for l in labs]
            own = assign(labs, weights, kind_order)
            us = [set(wt) for wt in weights]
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
                result[(kind, lab.vram)] = (t, basis, nb)
                lines.append([f"{lab.vram:08X}", lab.name, kind, t, basis, " ".join(sorted(us[i]))])
            w.writerows(sorted(lines, key=lambda ln: int(ln[0], 16)))
            if kind == "bss":  # used by two TUs, or by a TU other than its owner: not a static
                for i, (lab, t) in enumerate(zip(labs, own)):
                    if len(us[i]) > 1 or us[i] - {t}:
                        scope[lab.vram] = "global"
            print(f"{kind}: {len(labs)} labels -> " + ", ".join(f"{k} {v}" for k, v in sorted(c.items())))
    print(f"wrote {out.relative_to(ROOT)}")

    if a.apply:
        n = 0
        for r in rows:
            if r["kind"] in ("rodata", "data", "bss") and r["us"]:
                if (r["kind"], int(r["us"], 16)) not in result:
                    continue  # library .bss (tools/bss_lib.py)
                t, basis, nb = result[(r["kind"], int(r["us"], 16))]
                if r["status"] == "lib" and r["tu"] or r["tu"] in rsp_tus:
                    continue  # owner known from library source / the microcode layout
                if basis in ("ref", "inside"):
                    new = t
                elif basis == "edge" and r["tu"] in nb:
                    new = r["tu"]
                else:
                    new = ""
                if r["tu"] != new:
                    r["tu"] = new
                    n += 1
                if r["kind"] == "bss" and r["status"] != "lib":
                    r["scope"] = scope.get(int(r["us"], 16), "")
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
        print(f"atlas: tu updated on {n} rodata/data/bss row(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
