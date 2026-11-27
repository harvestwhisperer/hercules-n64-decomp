#!/usr/bin/env python3
"""Write the C file of every `c` TU as INCLUDE_ASM / INCLUDE_RODATA stubs, shared by all versions.

    tools/gen_c.py            create missing C files and rewrite files that are still pure stubs
    tools/gen_c.py --check    report C files that disagree with the atlas and the split asm

Needs `make split` for every version (it reads asm/<ver>/nonmatchings/). For a new TU, splat files
the asm under matchings/ until the C file exists: run gen_c, split again, then gen_c once more.

A TU's functions come from atlas/symbols.csv (`tu` column), in ROM order. Splat migrates each
function's .rodata into the function's asm file; .rodata it cannot migrate (shared by several
functions, or unreferenced) is a file of its own in the TU's nonmatchings folder and gets an
INCLUDE_RODATA stub, placed before the first function whose migrated .rodata lies above it (the
C object's .rodata is emitted in include order). Items missing from some versions are wrapped in
`#if defined(VERSION_...)`. A file that holds anything besides stubs (real C) is never rewritten;
--check then only verifies that every function and .rodata symbol is still covered. A file with
no INCLUDE_ASM/INCLUDE_RODATA left is complete and skipped (the ROM match checks it).

    tools/gen_c.py --typed SYM [--type TYPE] [--dry-run]

replaces SYM's INCLUDE_RODATA stub with a typed C definition (tools/typed_rodata.py): the type from
SYM's `extern` in atlas/include, or --type for file-local data (`f32[3]`, `char[]`, `Unk_X[4]`);
values from every version's ROM, checked by compiling. Data used outside its TU must be declared
`extern const` in the atlas first; file-local data becomes `static`.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

MACRO = {"us": "VERSION_US", "pal": "VERSION_PAL", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000"}
STUB_LINE = re.compile(r'^\s*(#include "common.h"|INCLUDE_(ASM|RODATA)\("[^"]+", \w+\);|#if .*|#endif|)\s*$')
ADDR = re.compile(r"/\* [0-9A-F]+ ([0-9A-F]{8}) ")


def c_tus() -> list[str]:
    """TUs that are `c` subsegments in at least one config."""
    out = []
    for ver in atlas.VERSIONS:
        for ln in (ROOT / "config" / ver / f"splat.{ver}.yaml").read_text().splitlines():
            m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, c, ([^\]]+)\]", ln)
            if m and m[1] not in out:
                out.append(m[1])
    return out


def rodata_of(path: Path) -> int | None:
    """Address of the first .rodata item in an asm file (None if it has none)."""
    in_ro = False
    for ln in path.read_text(errors="replace").splitlines():
        if ln.startswith(".section"):
            in_ro = ln.split()[1].startswith(".rodata")
        elif in_ro and (m := ADDR.search(ln)):
            return int(m[1], 16)
    return None


def version_items(tu: str, ver: str, funcs: list[str]) -> list[tuple[str, str]] | None:
    """This version's include sequence [(kind, name)], or None when the asm is missing."""
    d = ROOT / "asm" / ver / "nonmatchings" / tu
    if not d.is_dir():
        # a TU whose C file did not exist at split time: splat filed its asm under matchings/
        d = ROOT / "asm" / ver / "matchings" / tu
        if not d.is_dir():
            return None
    fro = {f: rodata_of(d / f"{f}.s") for f in funcs if (d / f"{f}.s").exists()}
    loose = sorted((rodata_of(p), p.stem) for p in d.glob("*.s")
                   if p.stem not in fro and not re.search(r"^glabel ", p.read_text(errors="replace"), re.M))
    seq: list[tuple[str, str]] = []
    li = 0
    last = -1
    for f in funcs:
        r = fro.get(f)
        if r is not None:
            if r < last:
                sys.exit(f"{tu} ({ver}): .rodata of {f} lies below an earlier function's")
            while li < len(loose) and loose[li][0] < r:
                seq.append(("RODATA", loose[li][1]))
                li += 1
            last = r
        seq.append(("ASM", f))
    seq += [("RODATA", n) for _, n in loose[li:]]
    return seq


def c_only_rodata(tu: str, label: str, defined: set[str], vers: list[str]) -> bool:
    """A loose .rodata label referenced only by functions written in C (splat does not always
    migrate it into the function's own asm file)."""
    ref = re.compile(rf"%(?:hi|lo)\({re.escape(label)}\)")
    users = set()
    for ver in vers:
        for sub in ("nonmatchings", "matchings"):
            d = ROOT / "asm" / ver / sub / tu
            if d.is_dir():
                users |= {p.stem for p in d.glob("*.s") if p.stem != label and ref.search(p.read_text(errors="replace"))}
    return bool(users) and users <= defined


def merge(seqs: dict[str, list]) -> list:
    """Merge each version's order into one sequence (shared items must agree on order)."""
    out: list = []
    for ver, vs in seqs.items():
        prev = None
        for it in vs:
            if it not in out:
                out.insert(out.index(prev) + 1 if prev is not None else 0, it)
            prev = it
        shared = [it for it in out if it in vs]
        if shared != vs:
            sys.exit(f"order differs in {ver}: {[x for x, y in zip(shared, vs) if x != y][:2]}")
    return out


def guard(have: list[str], tu_vers: list[str]) -> str | None:
    if len(have) == len(tu_vers):
        return None
    lack = [v for v in tu_vers if v not in have]
    if len(have) <= len(lack):
        return " || ".join(f"defined({MACRO[v]})" for v in have)
    return " && ".join(f"!defined({MACRO[v]})" for v in lack)


def render(tu: str, items: list, have: dict, tu_vers: list[str]) -> str:
    lines = ['#include "common.h"', ""]
    cur = None
    for it in items:
        g = guard(have[it], tu_vers)
        if g != cur:
            if cur is not None:
                lines.append("#endif")
            if g is not None:
                lines.append(f"#if {g}")
            cur = g
        lines.append(f'INCLUDE_{it[0]}("{tu}", {it[1]});')
        lines.append("")
    if cur is not None:
        if lines[-1] == "":
            lines.pop()
        lines.append("#endif")
        lines.append("")
    return "\n".join(lines).rstrip("\n") + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--typed", metavar="SYM", help="replace SYM's INCLUDE_RODATA stub with typed C")
    ap.add_argument("--type", help="C type of SYM when the atlas has no extern for it, e.g. f32[3]")
    ap.add_argument("--dry-run", action="store_true", help="with --typed: print and verify, write nothing")
    a = ap.parse_args()
    if a.typed:
        import typed_rodata
        return typed_rodata.typed(a.typed, a.type, a.dry_run)

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    written = problems = 0
    for tu in c_tus():
        path = ROOT / f"{tu}.c"
        if path.exists() and not re.search(r"\bINCLUDE_(ASM|RODATA)\(", path.read_text()):
            continue  # complete C (no stubs left): the build's ROM match checks it
        tu_vers = [v for v in atlas.VERSIONS if tus[tu][v]]
        fs = [r for r in rows if r["kind"] == "func" and r["tu"] == tu]
        seqs = {}
        for v in tu_vers:
            funcs = [r["name"] for r in sorted((r for r in fs if r[v]), key=lambda r: int(r[v], 16))]
            s = version_items(tu, v, funcs)
            if s is None:
                sys.exit(f"asm/{v}/nonmatchings/{tu} missing: run `make split VERSION={v}`")
            seqs[v] = s
        items = merge(seqs)
        if not items:
            print(f"{tu}: no functions in the atlas")
            problems += 1
            continue
        have = {it: [v for v in tu_vers if it in seqs[v]] for it in items}
        text = render(tu, items, have, tu_vers)
        path = ROOT / f"{tu}.c"
        old = path.read_text() if path.exists() else None
        stub_only = old is not None and all(STUB_LINE.match(l) for l in old.splitlines())
        if a.check:
            if old is None:
                print(f"{tu}: missing {tu}.c")
                problems += 1
            elif stub_only:
                if old != text:
                    print(f"{tu}.c: stubs out of date (run tools/gen_c.py)")
                    problems += 1
            else:
                stubs = set(re.findall(r'INCLUDE_(?:ASM|RODATA)\("[^"]+", (\w+)\)', old))
                defined = set(re.findall(r"^(?:static[ \t]+)?\w[\w \t\*]*?\b(\w+)[ \t]*\([^;{}]*\)\s*\{", old, re.M))
                for kind, name in items:
                    if kind == "RODATA" and name not in stubs and c_only_rodata(tu, name, defined, tu_vers):
                        continue  # data of a C function (e.g. a local array's initializer): cc1n64 emits it
                    if name not in stubs and name not in defined and not (kind == "RODATA" and name in old):
                        print(f"{tu}.c: {name} neither included nor defined")
                        problems += 1
            continue
        if old is None or (stub_only and old != text):
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
            written += 1
    print(f"gen_c: {problems} problem(s)" if a.check else f"gen_c: {written} file(s) written")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
