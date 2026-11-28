#!/usr/bin/env python3
"""Place library .bss symbols from the library objects themselves and name them in the atlas.

    tools/bss_lib.py [--apply] [--ultralib A] [--zlib-src DIR] [--libmus-src DIR]

.bss is laid out in link order: each object's statics, then the commons it is the first to declare
(16-aligned object starts; commons 8-aligned at most). Each library object's .bss comes from
  libultra  the 2.0I libgultra.a the build links (ultralib submodule,
            tools/setup/setup_ultralib.sh): statics at their offsets; commons (COM symbols) are
            placed separately, since the SN linker orders them its own way. tools/ultralib.py
            places every libultra symbol exactly, from the link layout and the ROM's relocations
  libmus    lib/libmus/src (tools/setup/setup_libmus.py), compiled like the game (tools/src_check.py);
            modern-asn64 lays out statics then commons exactly as the ROM has them
  zlib      zlib 1.0.8 source + research/zlib patch, same (skipped if the source is missing)
Per version, each object's start is the 16-aligned address that puts the most references at the
start of one of its symbols, then the most inside one, then the fewest of its own references below
it (first from the object's own code only; objects still ambiguous then also count references to
their globals from the other library objects that mention them). It must be unique. libultra
commons are then matched to the labels left (solve_commons); commons the references cannot tell
apart stay unplaced. A span still unexplained that one object's unplaced commons fill exactly
(from its 16-aligned start) is that object's: a single common is placed there, several only give
the span's labels their owner (plus an object-start row).

Report: research/tu/bss_lib.tsv (one line per placed symbol, every version). --apply then, in the
atlas: the label at a symbol's start is renamed to the library name (journaled, status lib); a
symbol without a label gets a new row; labels inside a symbol (member accesses) are deleted, so the
asm refers to `sym + offset`; size, tu and scope (static/global, from the symbol's binding) are set. Function-local statics (`retrace.4`) and
statics whose name another library object also uses are prefixed with the object name.
"""
from __future__ import annotations

import argparse
import collections
import csv
import re
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402
import data_map  # noqa: E402
import src_check  # noqa: E402

ULTRALIB = ROOT / "ultralib/build/I/libgultra/libgultra.a"


@dataclass
class Sym:
    name: str
    off: int
    size: int
    common: bool
    glob: bool = False  # global binding (a common, or a global defined in .bss)


@dataclass
class Obj:
    tu: str
    syms: list[Sym] = field(default_factory=list)
    size: int = 0
    mentions: set[str] = field(default_factory=set)  # global names it defines or references
    commons: list[tuple[str, int, int]] = field(default_factory=list)  # (name, size, alignment)


def read_obj(tu: str, path: Path) -> Obj:
    """The object's .bss symbols and its COM symbols."""
    sects = {}
    for ln in subprocess.run(["mips-linux-gnu-readelf", "-SW", str(path)], capture_output=True, text=True,
                             check=True).stdout.splitlines():
        f = ln.replace("[ ", "[").split()
        if len(f) > 6 and f[0].startswith("[") and f[0][1:-1].isdigit():
            sects[f[0].strip("[]")] = (f[1], int(f[5], 16))
    bss = [k for k, (n, _) in sects.items() if n == ".bss"]
    o = Obj(tu, size=sects[bss[0]][1] if bss else 0)
    for ln in subprocess.run(["mips-linux-gnu-readelf", "-sW", str(path)], capture_output=True, text=True,
                             check=True).stdout.splitlines():
        f = ln.split()
        if len(f) < 8 or not f[0].rstrip(":").isdigit() or f[3] in ("SECTION", "FILE", "FUNC"):
            continue
        val, size, ndx, name = int(f[1], 16), int(f[2]), f[6], f[7]
        if f[4] == "GLOBAL":
            o.mentions.add(name)
        if ndx in bss:
            o.syms.append(Sym(name, val, size, False, f[4] == "GLOBAL"))
        elif ndx == "COM":
            o.commons.append((name, size, val))  # COM: value is the alignment
    o.syms.sort(key=lambda s: s.off)
    asm = path.with_suffix(".s")  # modern-asn64 symbols have no size: take it from the compiler output
    if asm.exists():
        size = {m[1]: int(m[2]) for m in re.finditer(r"^\s*\.l?comm\s+([\w.$]+),\s*(\d+)", asm.read_text(), re.M)}
        for sy in o.syms:
            sy.size = sy.size or size.get(sy.name, 0)
    return o


def objects(a) -> list[Obj]:
    tus = [r["tu"] for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)]
    out = []
    tmp = Path(tempfile.mkdtemp())
    subprocess.run(["mips-linux-gnu-ar", "x", str(a.ultralib)], cwd=tmp, check=True)
    for tu in tus:
        if tu.startswith("lib/libultra/") and (tmp / (tu.rsplit("/", 1)[1] + ".o")).exists():
            out.append(read_obj(tu, tmp / (tu.rsplit("/", 1)[1] + ".o")))
    for lib, src in (("libmus", a.libmus_src), ("zlib", a.zlib_src)):
        src_dir = src or src_check.LIBS[lib]["src"]
        if not src_dir.is_dir():
            print(f"{lib}: source {src_dir} missing, skipped")
            continue
        d = tmp / lib
        d.mkdir()
        for name, path in src_check.build(lib, src_dir, src_check.LIBS[lib]["include"], d).items():
            o = read_obj(src_check.LIBS[lib]["tu"] + name, path)
            o.syms = [s for s in o.syms if s.name not in ("gcc2_compiled.", "__gnu_compiled_c")]
            out.append(o)
    return out


def fit(o: Obj, refs: dict[str, set[int]], users: dict[str, set[str]], claimed, labels: list[int],
        referenced: set[int]):
    """Best 16-aligned start; returns (start, score, problem). Without `claimed`, a symbol counts the
    references from its own object only; with it (a predicate on addresses already placed), also
    those from the other library objects that mention it, outside placed objects."""
    eligible = {}
    for s in o.syms:
        e = set(refs[o.tu])
        if claimed is not None:
            for t in users.get(s.name, set()) - {o.tu}:
                e |= {r for r in refs[t] if not claimed(r)}
        eligible[s.name] = e

    def score(b):  # (references at a symbol's start, inside a symbol, minus own references below b)
        h = {}
        for s in o.syms:
            for r in eligible[s.name]:
                if b + s.off <= r < b + s.off + max(s.size, 1):
                    h[r] = h.get(r, False) or r == b + s.off
        return sum(h.values()), len(h), -sum(1 for r in refs[o.tu] if r < b)
    cands = {r - s.off for s in o.syms for r in eligible[s.name] if (r - s.off) % 16 == 0}
    if not cands:
        return None, (0, 0, 0), "no references"
    ranked = sorted(((score(b), b) for b in cands), reverse=True)
    if len(ranked) > 1 and ranked[0][0] == ranked[1][0]:
        return None, ranked[0][0], f"ambiguous: {' '.join(f'{b:08X}' for _, b in ranked[:3])}"
    sc, b = ranked[0]
    stray = [x for x in labels if b <= x < b + o.size and x in referenced
             and not any(b + s.off <= x < b + s.off + max(s.size, 1) for s in o.syms)]
    return b, sc, f"labels outside symbols: {' '.join(f'{x:08X}' for x in stray)}" if stray else ""


def solve_commons(objs, users, lib_refs, labels, spans, start, end, ver) -> dict[tuple[str, str], int]:
    """Place GCC commons (libultra) whose label the references and sizes determine.

    The SN linker puts a common after the statics of the first object declaring it, but in an order
    of its own, so commons are matched to labels. A common may start at a label when every library
    function touching the label (or anything up to the common's end) is in an object that mentions
    the common, the label is aligned as the common requires (at most 8, the linker's maximum), and
    the common ends before the next placed object. The labels of each gap between placed objects
    are covered in address order, by a common starting there (covering the labels up to its end)
    or by nothing; the cheapest covers leave the fewest referenced labels uncovered, then fill the
    most bytes (.bss is allocated without holes). A placement shared by all of a gap's cheapest
    covers, and found in no other gap, is kept; the search repeats with kept commons fixed."""
    labels = [x for x in labels if start <= x < end and not any(a <= x < b for a, b in spans)]
    commons = {}
    for o in objs:
        for name, size, al in o.commons:
            commons.setdefault(name, (o.tu, size, al))  # owner: first declaring object in .text order
    gaps: list[tuple[list[int], int]] = []  # (labels, end of the gap)
    for L in labels:
        if gaps and not any(gaps[-1][0][-1] < b <= L for a, b in spans):
            gaps[-1][0].append(L)
        else:
            gaps.append(([L], min([a for a, b in spans if a > L] + [end])))

    def ok(name, L, gap_end):
        tu, size, al = commons[name]
        if L % min(al, 8) or L + size > gap_end or not lib_refs.get(L, set()) <= users[name]:
            return False
        return all(lib_refs.get(m, set()) <= users[name] for m in labels if L < m < L + size)
    opts = {L: [n for n in commons if ok(n, L, ge)] for gap, ge in gaps for L in gap}
    fixed: dict[str, int] = {}
    while True:  # commons settled in one gap leave the other gaps' options; search again
        found: dict[str, set[int]] = collections.defaultdict(set)
        for gap, _ in gaps:
            o = {L: [n for n in opts[L] if n not in fixed or fixed[n] == L] for L in gap}
            for n, L in cover(gap, o, commons, lib_refs, ver).items():
                found[n].add(L)
        new = {n: next(iter(Ls)) for n, Ls in found.items() if len(Ls) == 1}
        if new == fixed:
            break
        fixed = new
    return {(n, commons[n][0]): L for n, L in fixed.items()}


def fill_regions(objs, commons_placed, labels, lib_refs, users, spans, start, end):
    """Spans no placed symbol explains, each given to the one object whose unplaced commons fill
    it exactly from its 16-aligned start. Returns [(tu, start, end, names)]."""
    sizes, owner = {}, {}
    for o in objs:
        for n, size, al in o.commons:
            sizes.setdefault(n, size)
            owner.setdefault(n, o.tu)
    covered = sorted(spans + [(a, a + sizes[n]) for (n, _), a in commons_placed.items()])
    holes, cur = [], start
    for a, b in covered:
        if a > cur:
            holes.append((cur, a))
        cur = max(cur, b)
    if cur < end:
        holes.append((cur, end))
    left = collections.defaultdict(list)
    for n, tu in owner.items():
        if not any(n == m for m, _ in commons_placed):
            left[tu].append(n)
    out = []
    for x, y in holes:
        x16 = (x + 15) & ~15
        fits = [tu for tu, ns in left.items()
                if x16 + sum(sizes[n] for n in ns) == y
                and all(lib_refs.get(m, set()) <= set().union(*(users[n] for n in ns))
                        for m in labels if x <= m < y)]
        if len(fits) == 1:
            out.append((fits[0], x16, y, left[fits[0]]))
    return out


def cover(labels, opts, commons, lib_refs, ver) -> dict[str, int]:
    """Placements shared by all cheapest covers of one gap's labels (see solve_commons)."""
    best = [(len(labels) + 1, 0), []]  # cost (uncovered referenced labels, -bytes), solutions

    def dfs(i, used, miss, filled, sol):
        if miss > best[0][0] or len(best[1]) > 20000:
            return
        if i == len(labels):
            cost = (miss, -filled)
            if cost < best[0]:
                best[0], best[1] = cost, []
            if cost == best[0]:
                best[1].append(dict(sol))
            return
        L = labels[i]
        for n in opts[L]:
            if n in used:
                continue
            j = i
            while j < len(labels) and labels[j] < L + commons[n][1]:
                j += 1
            used.add(n)
            sol[n] = L
            dfs(j, used, miss, filled + commons[n][1], sol)
            used.discard(n)
            del sol[n]
        dfs(i + 1, used, miss + bool(lib_refs.get(L)), filled, sol)
    dfs(0, set(), 0, 0, {})
    sols = best[1]
    if len(sols) > 20000:
        print(f"{ver}: common placement search truncated at {labels[0]:08X}")
        return {}
    return {n: L for n, L in sols[0].items() if all(s.get(n) == L for s in sols)} if sols else {}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--ultralib", type=Path, default=ULTRALIB)
    ap.add_argument("--zlib-src", type=Path)
    ap.add_argument("--libmus-src", type=Path)
    a = ap.parse_args()

    objs = objects(a)
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    users = collections.defaultdict(set)
    for o in objs:
        for n in o.mentions:
            users[n].add(o.tu)
    place: dict[tuple[str, str], dict[str, int]] = collections.defaultdict(dict)  # (tu, sym) -> ver -> addr
    regions: dict[str, dict[str, tuple[int, int]]] = collections.defaultdict(dict)  # tu -> ver -> span
    problems = 0
    for ver in atlas.VERSIONS:
        V = data_map.Version(ver)
        tu_of = {int(r[ver], 16): r["tu"] for r in rows if r["kind"] == "func" and r[ver] and r["tu"]}
        refs = collections.defaultdict(set)
        for f, ins in V.funcs.items():
            for _, t in ins:
                lab = V.label_of(t)
                if lab and lab.kind == "bss" and f in tu_of:
                    refs[tu_of[f]].add(t)
        labels = [l.vram for l in V.labels if l.kind == "bss"]
        referenced = set().union(*refs.values())
        fixed: dict[str, int] = {}
        todo = [o for o in objs if o.syms and tus[o.tu][ver]]
        for pass_ in (1, 2):
            spans = [(fixed[o.tu], fixed[o.tu] + o.size) for o in todo if o.tu in fixed]
            claimed = None if pass_ == 1 else (lambda r: any(a <= r < b for a, b in spans))
            for o in todo:
                if o.tu in fixed:
                    continue
                b, sc, prob = fit(o, refs, users, claimed, labels, referenced)
                if b is not None and not prob:
                    fixed[o.tu] = b
                elif pass_ == 2:
                    print(f"{ver} {o.tu}: {prob} ({sc[0]} refs at symbol starts, {sc[1]} inside symbols)")
                    problems += 1
                    if b is not None:
                        fixed[o.tu] = b
        for o in todo:
            if o.tu in fixed:
                for s in o.syms:
                    place[(o.tu, s.name)][ver] = fixed[o.tu] + s.off
        spans = [(fixed[o.tu], fixed[o.tu] + o.size) for o in todo if o.tu in fixed]
        start = max(b for o, (a, b) in zip([o for o in todo if o.tu in fixed], spans)
                    if not o.tu.startswith("lib/libultra/"))
        lib_refs = collections.defaultdict(set)
        for t, rs in refs.items():
            if t.startswith("lib/"):
                for r in rs:
                    lib_refs[r].add(t)
        end = V.sym.get("main_BSS_END", labels[-1] + 0x10)
        # atlas labels (not splat's padding labels) and referenced addresses (also inside named symbols)
        points = sorted({int(r[ver], 16) for r in rows if r["kind"] == "bss" and r[ver]} | set(lib_refs))
        placed = solve_commons(objs, users, lib_refs, points, spans, start, end, ver)
        for (name, tu), addr in placed.items():
            place[(tu, name)][ver] = addr
        for tu, x, y, names in fill_regions(objs, placed, points, lib_refs, users, spans, start, end):
            if len(names) == 1:  # one common fills its object's region
                place[(tu, names[0])][ver] = x
            else:  # several, in an unknown order: the region's owner only
                regions[tu][ver] = (x, y)

    # names: function statics and duplicates get the object prefix
    count = collections.Counter(s.name.split(".")[0] for o in objs for s in o.syms if "." in s.name or
                                not any(s.name in x.mentions for x in objs if x is not o))
    taken = {r["name"] for r in rows}
    out = ROOT / "research/tu/bss_lib.tsv"
    by_us = {int(r["us"], 16): r for r in rows if r["kind"] == "bss" and r["us"]}
    plan = []
    syms = {}
    for o in objs:
        for sy in o.syms:
            syms[(o.tu, sy.name)] = (sy.size, "global" if sy.glob else "static")
    for o in objs:
        for n, size, _ in o.commons:
            syms.setdefault((o.tu, n), (size, "global"))
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["name", "source_name", "tu", "size", "scope", *atlas.VERSIONS, "label", "inner_labels"])
        for (tu, sname), addr in sorted(place.items(), key=lambda kv: kv[1].get("us", 0)):
            if "us" not in addr:
                continue
            size, scope = syms[(tu, sname)]
            base = sname.split(".")[0]
            local = "." in sname or count[base] > 1
            name = f"{tu.rsplit('/', 1)[1]}_{base}" if local else base
            us = addr["us"]
            lab = by_us.get(us)
            inner = [r for v, r in by_us.items() if us < v < us + size]
            plan.append((tu, size, scope, sname, name, addr, lab, inner))
            w.writerow([name, sname, tu, f"0x{size:X}", scope,
                        *[f"{addr[v]:08X}" if v in addr else "" for v in atlas.VERSIONS],
                        lab["name"] if lab else "", " ".join(r["name"] for r in inner)])
    for tu, span in regions.items():
        print(f"region {tu}: " + " ".join(f"{v} {x:08X}-{y:08X}" for v, (x, y) in span.items()))
    print(f"wrote {out.relative_to(ROOT)}: {len(plan)} symbols in {len(objs)} objects; {problems} problem(s)")

    if not a.apply:
        return 1 if problems else 0
    renames, n_new, n_del = [], 0, 0
    drop = set()
    for tu, size, scope, sname, name, addr, lab, inner in plan:
        for r in inner:
            drop.add(r["name"])
        if lab:
            for v in atlas.VERSIONS:
                want = f"{addr[v]:08X}" if v in addr else ""
                if lab[v] and lab[v] != want:
                    print(f"{lab['name']}: {v} {lab[v]} but object gives {want or '-'}; left as is")
            if lab["name"] != name:
                if name in taken:
                    sys.exit(f"{name} already in the atlas")
                renames.append(f"{lab['name']}\t{name}\tlib\tlibrary .bss: {sname} in {tu}")
        else:
            rows.append({"name": name, "kind": "bss", "size": "", "tu": "", "status": "lib", "notes": "",
                         **{v: f"{addr[v]:08X}" if v in addr else "" for v in atlas.VERSIONS}})
            n_new += 1
    rows = [r for r in rows if r["name"] not in drop]
    n_del = len(drop)
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
    if renames:
        m = Path(tempfile.mkstemp(suffix=".tsv")[1])
        m.write_text("\n".join(renames) + "\n")
        subprocess.run([sys.executable, str(ROOT / "tools/atlas/atlas.py"), "rename", "--map", str(m)], check=True)
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    info = {name: (tu, size, scope) for tu, size, scope, sname, name, *_ in plan}
    for r in rows:
        if r["name"] in info:
            tu, size, scope = info[r["name"]]
            r["size"], r["tu"], r["scope"], r["status"] = f"0x{size:X}", tu, scope, "lib"
    n_reg = 0
    for tu, span in regions.items():
        if "us" not in span:
            continue
        for r in rows:
            if r["kind"] == "bss" and r["us"] and span["us"][0] <= int(r["us"], 16) < span["us"][1] and r["tu"] != tu:
                r["tu"] = tu
                n_reg += 1
        if not any(r["kind"] == "bss" and r["us"] and int(r["us"], 16) == span["us"][0] for r in rows):
            rows.append({"name": f"D_{span['us'][0]:08X}", "kind": "bss", "tu": tu, "status": "auto",
                         "notes": "object start; commons in unknown order",
                         **{v: f"{span[v][0]:08X}" if v in span else "" for v in atlas.VERSIONS}})
            n_new += 1
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, sorted(rows, key=atlas.sort_key))
    print(f"atlas: {len(renames)} renamed, {n_new} added, {n_del} inner label(s) deleted, "
          f"{n_reg} label(s) given a region owner")
    return 0


if __name__ == "__main__":
    sys.exit(main())
