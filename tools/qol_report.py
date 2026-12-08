#!/usr/bin/env python3
"""List what the working tree changes in the compiled code relative to a base, per function.

    tools/qol_report.py [--base REV] [-j N] [file.c ...]

For branch dev-qol, whose code differs from the matching build on purpose: every C file under
src/ and lib/ (or the files given) is compiled to cc1n64 assembly in each version this branch builds (us, pal), from the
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
import same_code  # noqa: E402
from same_code import ROOT, VERSIONS, base_tree, compile_c, git  # noqa: E402

_flags = same_code.flags


def _build_flags(rel: str, root: Path, ver: str, nm: bool) -> list[str]:
    # the build's generated headers (image data as assets/code/<sym>.inc.c)
    return _flags(rel, root, ver, nm) + [f"-I{ROOT}/build/{ver}/include"]


same_code.flags = _build_flags
VERSIONS = {v: d for v, d in VERSIONS.items() if v in ("us", "pal")}  # the versions dev-qol builds


def insns(lines: list[str]) -> int:
    return sum(1 for ln in lines if re.match(r"^\s+[a-z][a-z0-9.]*(\s|$)", ln) and not ln.strip().startswith("."))


DIRECTIVE = re.compile(r"^\s*\.(globl|ent|local|weak|extern|text|data|rdata|sdata|bss|section|align|previous)\b")


def symbols(asm: str) -> dict[str, list[str]]:
    """Each top-level symbol of cc1 assembly with the lines that make it, ready to compare.

    cc1 numbers its local labels file-wide ($L12) and emits a function's string literals ($LC3)
    and the next symbol's .globl/.ent ahead of its label, so neighbours of a removed symbol would
    look changed. Here a literal reference becomes the literal's text, local labels are numbered
    per symbol, section and announcement directives are dropped, and each .comm/.lcomm is a
    symbol of its own."""
    lines = asm.splitlines()
    literals: dict[str, str] = {}
    cur = None
    for ln in lines:
        m = re.match(r"^(\$LC\d+):", ln)
        if m:
            cur = m[1]
            literals[cur] = ""
        elif cur and re.match(r"^\s+\.(ascii|asciiz|word|half|byte|float|double|space)\b", ln):
            literals[cur] += ln.strip() + "\n"
        else:
            cur = None
    out: dict[str, list[str]] = {}
    sym, in_literal = None, False
    for ln in lines:
        m = re.match(r"^\s*\.(l?comm)\s+(\w+)\s*,\s*(.*)$", ln)
        if m:
            out[m[2]] = [f".{m[1]} {m[3]}"]
            continue
        m = re.match(r"^([A-Za-z_.][\w.]*):", ln)
        if m:
            sym, in_literal = m[1], False
            out[sym] = []
            continue
        if re.match(r"^\$LC\d+:", ln):
            in_literal = True
            continue
        if sym is None or not ln.strip() or DIRECTIVE.match(ln):
            continue
        if in_literal and re.match(r"^\s+\.(ascii|asciiz|word|half|byte|float|double|space)\b", ln):
            continue
        in_literal = False
        out[sym].append(ln)
    for k, v in out.items():
        seen: dict[str, str] = {}
        v[:] = [re.sub(r"\$LC\d+", lambda m: repr(literals.get(m[0], m[0])),
                       re.sub(r"\$L\d+", lambda m: seen.setdefault(m[0], f"$L#{len(seen)}"), ln))
                for ln in v]
    return out


def compare(rel: str, base: Path, ver: str) -> dict[str, str] | str:
    a = compile_c(rel, base, ver, False) if (base / rel).exists() else None
    b = compile_c(rel, ROOT, ver, False) if (ROOT / rel).exists() else None
    if a is not None and a.startswith("ERROR") and (b is None or b.startswith("ERROR")):
        if re.match(r"lib/libmus/src/player_\w+\.c$", rel):
            return {}  # not a TU on its own: player.c includes it
        return a
    if b is not None and b.startswith("ERROR"):
        return b
    if a is None:
        return "added"
    if b is None:
        return "removed"
    fa, fb = symbols(a), symbols(b)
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
