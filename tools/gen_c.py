#!/usr/bin/env python3
"""Create the C file of every `c` TU with INCLUDE_ASM stubs, shared by all versions.

    tools/gen_c.py            create missing C files (never overwrites)
    tools/gen_c.py --check    report C files whose INCLUDE_ASM list disagrees with the atlas

A TU's functions come from atlas/symbols.csv (`tu` column), in ROM order. Functions missing from
some versions are wrapped in `#if defined(VERSION_...)`. The folder argument is the TU id;
include/include_asm.h adds `asm/<version>/nonmatchings/`.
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


def c_tus() -> list[str]:
    """TUs that are `c` subsegments in at least one config."""
    out = []
    for ver in atlas.VERSIONS:
        for ln in (ROOT / "config" / ver / f"splat.{ver}.yaml").read_text().splitlines():
            m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, c, ([^\]]+)\]", ln)
            if m and m[1] not in out:
                out.append(m[1])
    return out


def ordered_funcs(rows: list[dict], tu: str) -> list[dict]:
    """Merge each version's address order into one sequence."""
    fs = [r for r in rows if r["kind"] == "func" and r["tu"] == tu]
    seq: list[dict] = []
    for ver in atlas.VERSIONS:
        vs = sorted((r for r in fs if r[ver]), key=lambda r: int(r[ver], 16))
        prev = None
        for r in vs:
            if r not in seq:
                seq.insert(seq.index(prev) + 1 if prev is not None else 0, r)
            prev = r
        # order of functions shared with earlier versions must agree
        shared = [r for r in seq if r[ver]]
        if shared != vs:
            sys.exit(f"{tu}: function order differs in {ver}")
    return seq


def guard(r: dict, tu_vers: list[str]) -> str | None:
    have = [v for v in tu_vers if r[v]]
    if len(have) == len(tu_vers):
        return None
    lack = [v for v in tu_vers if not r[v]]
    if len(have) <= len(lack):
        return " || ".join(f"defined({MACRO[v]})" for v in have)
    return " && ".join(f"!defined({MACRO[v]})" for v in lack)


def render(tu: str, funcs: list[dict], tu_vers: list[str]) -> str:
    lines = ['#include "common.h"', ""]
    cur = None
    for r in funcs:
        g = guard(r, tu_vers)
        if g != cur:
            if cur is not None:
                lines.append("#endif")
            if g is not None:
                lines.append(f"#if {g}")
            cur = g
        lines.append(f'INCLUDE_ASM("{tu}", {r["name"]});')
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
    a = ap.parse_args()

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    created = problems = 0
    for tu in c_tus():
        funcs = ordered_funcs(rows, tu)
        if not funcs:
            print(f"{tu}: no functions in the atlas")
            problems += 1
            continue
        tu_vers = [v for v in atlas.VERSIONS if tus[tu][v]]
        path = ROOT / f"{tu}.c"
        if a.check:
            if not path.exists():
                print(f"{tu}: missing {path.relative_to(ROOT)}")
                problems += 1
                continue
            text = path.read_text()
            stubs = re.findall(r'INCLUDE_ASM\("([^"]+)", (\w+)\)', text)
            defined = set(re.findall(r"^\s*(?:static\s+)?[\w\s\*]+?\b(\w+)\s*\([^;]*\)\s*\{", text, re.M))
            for folder, name in stubs:
                if folder != tu:
                    print(f"{path.relative_to(ROOT)}: INCLUDE_ASM folder {folder} != {tu}")
                    problems += 1
            names = {n for _, n in stubs} | defined
            for r in funcs:
                if r["name"] not in names:
                    print(f"{path.relative_to(ROOT)}: {r['name']} neither INCLUDE_ASM'd nor defined")
                    problems += 1
            continue
        if path.exists():
            continue
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(render(tu, funcs, tu_vers))
        created += 1
    if a.check:
        print(f"gen_c: {problems} problem(s)")
    else:
        print(f"gen_c: {created} file(s) created")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
