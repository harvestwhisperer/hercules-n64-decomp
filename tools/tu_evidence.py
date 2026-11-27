#!/usr/bin/env python3
"""Per-function evidence sheet for reviewing where a coarse TU should be cut.

    tools/tu_evidence.py [TU ...]      default: every `game` TU; writes research/tu/review/<name>.txt

One line per function, in us ROM order, with:
  cut      boundary verdict before this function (research/tu/game_text.tsv: pad/open/no) and, for
           pad/open, whether cutting here is .rodata-feasible in every version: no .rodata label is
           referenced from both sides, every label of the earlier part lies below every label of the
           later part, and a 16-aligned address lies past the last non-zero byte of the earlier part's
           labels and at or below the later part's first label ("ro ok", "ro SHARED D_x",
           "ro ORDER", "ro ALIGN <ver>")
  size     us bytes; versions where the function is absent are listed
  callers  jal/address-taken references from inside the TU (names) and from other TUs (TU:count)
  callees  inside the TU (names) and other TUs (short TU names)
  ro/str   number of .rodata labels used, and the strings among them
Needs every version split and built (`make all-versions`); run tools/tu_scan.py first.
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
import tu_scan  # noqa: E402

JAL = re.compile(r"\s(?:jal|j)\s+(func_\w+|\w+)\s*$")


def short(tu: str) -> str:
    return tu.rsplit("/", 1)[-1]


def strings_by_label() -> dict[str, str]:
    p = ROOT / "research/strings/us_string_xref.tsv"
    out = {}
    if p.exists():
        for r in csv.DictReader(p.open(), delimiter="\t"):
            out[r["symbol"]] = r["strings"]
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tus", nargs="*")
    ap.add_argument("--outdir", default="research/tu/review")
    a = ap.parse_args()

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    funcs = [r for r in rows if r["kind"] == "func"]
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    targets = a.tus or [t for t, r in tus.items() if r["category"] == "game" and t.startswith("src/game/")]
    verdict = {r["next"]: r["verdict"]
               for r in csv.DictReader((ROOT / "research/tu/game_text.tsv").open(), delimiter="\t")}
    strs = strings_by_label()

    V = {v: data_map.Version(v) for v in atlas.VERSIONS}
    roms = {v: (ROOT / tu_scan.ROMS[v]).read_bytes() for v in atlas.VERSIONS}

    def content_end(v: str, lab) -> int:
        """Address past the last non-zero byte before the next label (trailing padding excluded)."""
        ver = V[v]
        i = ver.starts.index(lab.vram)
        end = ver.starts[i + 1] if i + 1 < len(ver.starts) else ver.sect[lab.kind][1]
        end = min(end, ver.sect[lab.kind][1])
        rom = roms[v]
        k = end
        while k > lab.vram and rom[k - 1 - tu_scan.VRAM_OFF] == 0:
            k -= 1
        return max(k, lab.vram + 1)
    name_at = {v: {int(r[v], 16): r["name"] for r in funcs if r[v]} for v in atlas.VERSIONS}
    tu_of = {r["name"]: r["tu"] for r in funcs}

    # call graph (us): jal targets from the asm, plus address-taken function refs in code and data
    calls = collections.defaultdict(set)    # caller -> callees
    callers = collections.defaultdict(set)  # callee -> callers (function names or data labels)
    for s in (ROOT / "asm/us/nonmatchings").rglob("*.s"):
        me = s.stem
        for ln in s.read_text(errors="replace").splitlines():
            m = JAL.search(ln)
            if m and m[1] in tu_of and m[1] != me:
                calls[me].add(m[1])
                callers[m[1]].add(me)
    us = V["us"]
    for fv, ins in us.funcs.items():
        me = name_at["us"].get(fv)
        for _, t in ins:
            if t in name_at["us"] and me and name_at["us"][t] != me:
                calls[me].add(name_at["us"][t])
                callers[name_at["us"][t]].add(me)
    for lab in us.labels:
        for t in lab.cells:
            if t in name_at["us"]:
                callers[name_at["us"][t]].add(lab.name)

    # per version: rodata labels used by each function
    ro_used = {}
    for v, ver in V.items():
        d = {}
        for fv, ins in ver.funcs.items():
            n = name_at[v].get(fv)
            if n:
                d[n] = {lab for _, t in ins if (lab := ver.label_of(t)) and lab.kind == "rodata"}
        ro_used[v] = d

    def ro_feasible(tu: str, first: str) -> str:
        for v in atlas.VERSIONS:
            if not tus[tu][v] or first not in ro_used[v]:
                continue
            order = sorted((int(r[v], 16), r["name"]) for r in funcs if r["tu"] == tu and r[v])
            names = [n for _, n in order]
            k = names.index(first)
            pre = set().union(*(ro_used[v].get(n, set()) for n in names[:k]))
            post = set().union(*(ro_used[v].get(n, set()) for n in names[k:]))
            both = pre & post
            if both:
                return "ro SHARED " + min(both, key=lambda l: l.vram).name
            if pre and post:
                last = max(pre, key=lambda l: l.vram)
                lo = min(l.vram for l in post)
                if last.vram > lo:
                    return "ro ORDER"
                if (lo & ~15) < content_end(v, last):
                    return f"ro ALIGN {v}"
        return "ro ok"

    outdir = ROOT / a.outdir
    outdir.mkdir(parents=True, exist_ok=True)
    for tu in targets:
        mine = sorted((r for r in funcs if r["tu"] == tu and r["us"]), key=lambda r: int(r["us"], 16))
        extra = [r["name"] for r in funcs if r["tu"] == tu and not r["us"]]
        names = {r["name"] for r in funcs if r["tu"] == tu}
        lines = [f"# {tu}  us {tus[tu]['us']}  {len(names)} functions"
                 + (f"  (not in us: {', '.join(extra)})" if extra else ""),
                 "# cut | func | us vram | size | absent | callers in TU | callers elsewhere | "
                 "callees in TU | callees elsewhere | ro labels | strings"]
        for i, r in enumerate(mine):
            n = r["name"]
            if i == 0:
                cut = "START"
            else:
                vd = verdict.get(n, "?")
                cut = vd if vd == "no" else f"{vd} {ro_feasible(tu, n)}"
            nxt = int(mine[i + 1]["us"], 16) if i + 1 < len(mine) else int(tus[tu]["us"].split("-")[1], 16) + 0x7FFFF400
            size = nxt - int(r["us"], 16)
            absent = ",".join(v for v in atlas.VERSIONS if not r[v]) or "-"
            cin = sorted(c for c in callers[n] if c in names)
            cout = collections.Counter(short(tu_of[c]) if c in tu_of else "data:" + c for c in callers[n] if c not in names)
            ein = sorted(c for c in calls[n] if c in names)
            eout = sorted({short(tu_of[c]) for c in calls[n] if c not in names})
            ro = ro_used["us"].get(n, set())
            st = [strs[l.name][:48] for l in sorted(ro, key=lambda l: l.vram) if l.name in strs]
            lines.append(" | ".join([
                cut, n, r["us"], f"0x{size:X}", absent,
                " ".join(cin) or "-",
                " ".join(f"{k}:{c}" for k, c in sorted(cout.items())) or "-",
                " ".join(ein) or "-", " ".join(eout) or "-",
                str(len(ro)), " || ".join(st) or "-"]))
        (outdir / f"{short(tu)}.txt").write_text("\n".join(lines) + "\n")
    print(f"wrote {len(targets)} sheet(s) to {outdir}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
