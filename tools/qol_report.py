#!/usr/bin/env python3
"""List what the working tree changes in the compiled code relative to a base, per function.

    tools/qol_report.py [--base REV] [-j N] [file.c ...]

For branch dev-qol, whose code differs from the matching build on purpose: every C file under
src/ and lib/ (or the files given) is compiled to cc1n64 assembly in all four versions, from the
base commit's tree (default `dev`) and from the working tree (tools/same_code.py's compile), and
each function and data object is compared. Prints, per file, the symbols removed, added and
changed (with their instruction counts), and the versions where each differs; files that exist
only on one side are listed whole. Use it to check that a change touched only what it meant to.
"""
from __future__ import annotations

import argparse
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from same_code import ROOT, VERSIONS, base_tree, compile_c, functions, git  # noqa: E402


def insns(lines: list[str]) -> int:
    return sum(1 for ln in lines if re.match(r"^\s+[a-z][a-z0-9.]*(\s|$)", ln) and not ln.strip().startswith("."))


def compare(rel: str, base: Path, ver: str) -> dict[str, str] | str:
    a = compile_c(rel, base, ver, False) if (base / rel).exists() else None
    b = compile_c(rel, ROOT, ver, False) if (ROOT / rel).exists() else None
    if a is not None and a.startswith("ERROR") and (b is None or b.startswith("ERROR")):
        return {}  # not a TU on its own (libmus includes its player_*.c into player.c)
    if b is not None and b.startswith("ERROR"):
        return b
    if a is None:
        return "added"
    if b is None:
        return "removed"
    fa, fb = functions(a), functions(b)
    out = {}
    for k in sorted(set(fa) | set(fb)):
        if k == "(file start)":
            continue
        if k not in fb:
            out[k] = f"removed ({insns(fa[k])} insns)" if insns(fa[k]) else "removed"
        elif k not in fa:
            out[k] = f"added ({insns(fb[k])} insns)" if insns(fb[k]) else "added"
        elif fa[k] != fb[k]:
            na, nb = insns(fa[k]), insns(fb[k])
            out[k] = f"changed ({na} -> {nb} insns)" if na or nb else "changed"
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--base", default="dev")
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
    args = ap.parse_args()
    if args.files:
        files = [str(Path(f).resolve().relative_to(ROOT)) for f in args.files]
    else:
        here = set(git("ls-files", "--", "src/*.c", "lib/*.c").split())
        here |= set(git("ls-files", "--others", "--exclude-standard", "--", "src/*.c", "lib/*.c").split())
        there = set(git("ls-tree", "-r", "--name-only", args.base, "--", "src", "lib").split())
        files = sorted(here | {f for f in there if f.endswith(".c")})
    base = base_tree(args.base)
    jobs = [(f, v) for f in files for v in VERSIONS]
    with ThreadPoolExecutor(args.j) as ex:
        results = list(ex.map(lambda j: compare(j[0], base, j[1]), jobs))
    per: dict[str, dict[str, dict[str, list[str]]]] = {}
    errors = []
    for (f, v), r in zip(jobs, results):
        if isinstance(r, str):
            if r.startswith("ERROR"):
                errors.append(f"{f} [{v}]: {r[:400]}")
            else:
                per.setdefault(f, {}).setdefault(f"(file {r})", {}).setdefault("", []).append(v)
            continue
        for sym, what in r.items():
            per.setdefault(f, {}).setdefault(sym, {}).setdefault(what, []).append(v)
    for e in errors:
        print(e)
    n = 0
    for f in sorted(per):
        print(f)
        for sym, whats in per[f].items():
            for what, vers in whats.items():
                tag = "" if len(vers) == len(VERSIONS) else f"  [{','.join(vers)}]"
                print(f"  {sym:40s} {what}{tag}")
                n += 1
    print(f"{len(files)} file(s) against {args.base}: {len(per)} differ, {n} change(s)"
          + (f", {len(errors)} compile error(s)" if errors else ""))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
