#!/usr/bin/env python3
"""Write a compiler context for one function (for decomp.me or a scratch compile).

    tools/ctx.py <file.c> <func> [-v ver] [-o out.c] [--matching]

Preprocesses the TU as the build does (version define, -DM2CTX to empty INCLUDE_ASM,
-DNON_MATCHING unless --matching), prunes it with decomp-permuter to the types, prototypes and
globals the function uses, and replaces the function's body with a prototype. Default output: build/ctx/<func>-<ver>.c.

Needs decomp-permuter (its checkout in $PERMUTER_DIR) for its C pruner. Its
pycparser pass leaves Vtx/Mtx/Gfx as incomplete unions: fine for pointers, not for values.
"""
import argparse, importlib.util, os, re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if "PERMUTER_DIR" not in os.environ:
    sys.exit("set PERMUTER_DIR to a checkout of github.com/simonlindholm/decomp-permuter")
PERM = Path(os.environ["PERMUTER_DIR"])
VM = {"us": "VERSION_US", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000", "pal": "VERSION_PAL"}


def load_permuter_import():
    sys.path.insert(0, str(PERM))
    spec = importlib.util.spec_from_file_location("perm_import", PERM / "import.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def strip_body(source, func):
    """Replace the definition of `func` (pycparser layout: braces at column 0) with a prototype."""
    lines = source.splitlines()
    sig = re.compile(rf"^[^;{{}}]*\b{re.escape(func)}\s*\(")
    for i, line in enumerate(lines):
        if sig.match(line) and not line.rstrip().endswith(";") and i + 1 < len(lines) and lines[i + 1] == "{":
            end = next(j for j in range(i + 2, len(lines)) if lines[j] == "}")
            return "\n".join(lines[:i] + [line.rstrip() + ";"] + lines[end + 1:]) + "\n"
    sys.exit(f"ctx: no C definition of {func} (an INCLUDE_ASM stub? without --matching the "
             "NON_MATCHING C is used)")


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("file")
    ap.add_argument("func")
    ap.add_argument("-v", "--version", default="us", choices=VM)
    ap.add_argument("-o", "--out", type=Path)
    ap.add_argument("--matching", action="store_true", help="do not define NON_MATCHING")
    a = ap.parse_args()

    pi = load_permuter_import()
    cpp = ["cpp", "-P", "-undef", "-nostdinc", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips", "-D__mips__",
           "-D__mips", "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB",
           "-D__CHAR_UNSIGNED__", f"-D{VM[a.version]}", "-DBUILD_VERSION=VERSION_I", "-DF3DEX_GBI_2", "-DM2CTX",
           *([] if a.matching else ["-DNON_MATCHING"]),
           f"-I{ROOT/'include'}", f"-I{ROOT}", f"-I{ROOT/'ultralib/include'}",
           *pi.STUB_FN_MACROS, str(Path(a.file).resolve())]
    source = subprocess.check_output(cpp, encoding="utf-8")
    pruned, _ = pi.prune_source(source, True, a.func)
    ctx = strip_body(pruned, a.func)

    out = a.out or ROOT / "build/ctx" / f"{a.func}-{a.version}.c"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(ctx)
    print(out)


if __name__ == "__main__":
    main()
