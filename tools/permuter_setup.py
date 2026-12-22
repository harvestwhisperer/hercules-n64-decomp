#!/usr/bin/env python3
"""Set up a decomp-permuter directory for one NON_MATCHING function.

    tools/permuter_setup.py <file.c> <func> [ver] [outdir]     (default build/permuter/<func>-<ver>)
    python3 $PERMUTER_DIR/permuter.py build/permuter/<func>-<ver> -j4 --best-only

PERMUTER_DIR is a checkout of github.com/simonlindholm/decomp-permuter.

base.c   : the TU preprocessed with -DNON_MATCHING -DPERMUTER, pruned to the function
target.o : the ROM asm of the function (asm/<ver>/nonmatchings/<tu>/<func>.s) assembled by GNU as
compile.sh: SN cc1n64 2.7.2 -O2 -G0 + modern-asn64 + GNU as (the build's path)
"""
import os, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if "PERMUTER_DIR" not in os.environ:
    sys.exit("set PERMUTER_DIR to a checkout of github.com/simonlindholm/decomp-permuter")
PERM = Path(os.environ["PERMUTER_DIR"])
sys.path.insert(0, str(PERM))
import importlib.util
spec = importlib.util.spec_from_file_location("perm_import", PERM / "import.py")
pi = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pi)

VM = {"us": "VERSION_US", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000", "pal": "VERSION_PAL"}

src, func = Path(sys.argv[1]), sys.argv[2]
ver = sys.argv[3] if len(sys.argv) > 3 else "us"
out = Path(sys.argv[4]) if len(sys.argv) > 4 else ROOT / "build/permuter" / f"{func}-{ver}"
out.mkdir(parents=True, exist_ok=True)
# as the Makefile: game code (src/) is built with -fno-builtin
opt = "-O2 -fno-builtin" if str((ROOT / src).resolve().relative_to(ROOT)).startswith("src/") else "-O2"

cpp = ["cpp", "-P", "-undef", "-nostdinc", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips", "-D__mips__",
       "-D__mips", "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB",
       "-D__CHAR_UNSIGNED__", f"-D{VM[ver]}", "-DBUILD_VERSION=VERSION_I", "-DF3DEX_GBI_2",
       "-DNON_MATCHING", "-DPERMUTER", f"-I{ROOT/'include'}", f"-I{ROOT}", f"-I{ROOT/'ultralib/include'}",
       *pi.STUB_FN_MACROS, str(ROOT / src)]
source = subprocess.check_output(cpp, encoding="utf-8")
pruned, _ = pi.prune_source(source, True, func)
(out / "base.c").write_text(pruned)

tu = str((ROOT / src).resolve().relative_to(ROOT).with_suffix(""))
asm = ROOT / "asm" / ver / "nonmatchings" / tu / f"{func}.s"
(out / "target.s").write_text(f'.include "{ROOT}/include/macro.inc"\n.set gp=64\n.section .text\n' + asm.read_text())
subprocess.check_call(["mips-linux-gnu-as", "-EB", "-march=vr4300", "-mtune=vr4300", "-G0",
                       str(out / "target.s"), "-o", str(out / "target.o")])

kit = ROOT / "tools/sn/gcc-2.7.2-sn0001"
(out / "compile.sh").write_text(f"""#!/usr/bin/env bash
set -e
INPUT="$(realpath "$1")"
OUTPUT="$(realpath -m "$3")"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
cp "$INPUT" "$T/in.i"
cd "$T"
wibo {kit}/cc1n64.exe -quiet {opt} -G0 in.i -o out.s
python3 {ROOT}/tools/modern-asn64/modern-asn64.py mips-linux-gnu-as out.s -EB -march=vr4300 -mtune=vr4300 -G0 -o "$OUTPUT"
""")
(out / "compile.sh").chmod(0o755)
(out / "settings.toml").write_text(f'func_name = "{func}"\ncompiler_type = "gcc"\n')
print(out)
