#!/usr/bin/env python3
"""Check that edited C compiles to the same assembly as a base commit, in every version.

    tools/same_code.py [--base REV] [-j N] [file.c ...]

Each file is compiled twice per version (us, pal, p1999, p2000), with and without
`-D NON_MATCHING`: once from the base commit's tree (src/, include/, lib/ of REV, default HEAD)
and once from the working tree, both to cc1n64 assembly with the build's flags. Any difference
is reported per function. Without files, it checks every C file under src/ and lib/ that differs
from REV, or every C file if a header differs.

Use it after edits that must not change code: constants spelled as macros or in decimal, comments,
renamed locals, reformatting. Exit status: 0 if all outputs are identical, 1 otherwise.
"""
from __future__ import annotations

import argparse
import difflib
import os
import re
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VERSIONS = {"us": "VERSION_US", "pal": "VERSION_PAL", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000"}
CROSS = os.environ.get("CROSS", "mips-linux-gnu-")
CC1 = ["wibo", str(ROOT / "tools/sn/gcc-2.7.2-sn0001/cc1n64.exe")]
CPPFLAGS = ("-nostdinc -undef -P -D__GNUC__=2 -D__OPTIMIZE__ -Dmips -D__mips__ -D__mips "
            "-D_MIPS_SZINT=32 -D_MIPS_SZLONG=32 -D_LANGUAGE_C -D_MIPSEB -D__CHAR_UNSIGNED__ "
            "-DBUILD_VERSION=VERSION_I -DF3DEX_GBI_2").split()


def git(*args: str) -> str:
    return subprocess.run(["git", "-C", str(ROOT), *args], capture_output=True, text=True, check=True).stdout


def base_tree(rev: str) -> Path:
    sha = git("rev-parse", rev).strip()
    out = ROOT / "build/same_code" / sha
    if not (out / ".done").exists():
        out.mkdir(parents=True, exist_ok=True)
        tar = subprocess.run(["git", "-C", str(ROOT), "archive", sha, "src", "include", "lib"],
                             capture_output=True, check=True).stdout
        subprocess.run(["tar", "-x", "-C", str(out)], input=tar, check=True)
        (out / ".done").touch()
    return out


def flags(rel: str, root: Path, ver: str, nm: bool) -> list[str]:
    # build/<ver>/include holds the generated assets/code/*.inc.c the C includes (make writes them)
    f = CPPFLAGS + [f"-D{VERSIONS[ver]}", f"-I{root}/include", f"-I{root}", f"-I{ROOT}/ultralib/include",
                    f"-I{ROOT}/build/{ver}/include",
                    f"-I{ROOT}"]  # lib/libmus/src is untracked, so a base tree lacks it
    if rel.startswith("lib/zlib/"):
        f.append(f"-I{root}/lib/zlib/include")
    if rel.startswith("lib/libmus/"):
        f += [f"-I{ROOT}/ultralib/include/PR", "-D_OLD_AUDIO_LIBRARY"]
    if nm:
        f.append("-DNON_MATCHING")
    return f


def compile_c(rel: str, root: Path, ver: str, nm: bool) -> str:
    """cc1n64 assembly of root/rel, or 'ERROR: ...'."""
    with tempfile.TemporaryDirectory() as td:
        i, s = Path(td) / "x.i", Path(td) / "x.s"
        r = subprocess.run([CROSS + "cpp", *flags(rel, root, ver, nm), "-o", str(i), str(root / rel)],
                           capture_output=True, text=True)
        if r.returncode:
            return "ERROR: cpp: " + r.stderr.strip()
        cflags = ["-quiet", "-G0", "-O2"] + (["-fno-builtin"] if rel.startswith("src/") else [])
        r = subprocess.run([*CC1, *cflags, str(i), "-o", str(s)], capture_output=True, text=True)
        if r.returncode or not s.exists():
            return "ERROR: cc1: " + (r.stderr or r.stdout).strip()
        return re.sub(r'^\s*\.file\s.*\n', "", s.read_text(errors="replace"), flags=re.M)


def functions(asm: str) -> dict[str, list[str]]:
    """Assembly lines grouped by the function (or top-level label) they follow."""
    out: dict[str, list[str]] = {}
    cur = "(file start)"
    for line in asm.splitlines():
        m = re.match(r"^([A-Za-z_.$][\w.$]*):", line)
        if m and not m.group(1).startswith("$"):
            cur = m.group(1)
        out.setdefault(cur, []).append(line)
    return out


def check(rel: str, base: Path, ver: str, nm: bool) -> list[str]:
    exists_base = (base / rel).exists()
    if not exists_base:
        return []
    a, b = compile_c(rel, base, ver, nm), compile_c(rel, ROOT, ver, nm)
    tag = f"{rel} [{ver}{' NON_MATCHING' if nm else ''}]"
    if a.startswith("ERROR") and b.startswith("ERROR"):
        if re.match(r"lib/libmus/src/player_\w+\.c$", rel):
            return []  # not a TU on its own: libmus includes its player_*.c into player.c
        return [f"{tag}: fails at base and now (build {ver} first?): {b[:600]}"]
    if a == b:
        return []
    if b.startswith("ERROR"):
        return [f"{tag}: {b[:600]}"]
    if a.startswith("ERROR"):
        return [f"{tag}: compiles now, failed at base"]
    fa, fb = functions(a), functions(b)
    diff = sorted(k for k in set(fa) | set(fb) if fa.get(k) != fb.get(k))
    first = ""
    for k in diff[:1]:
        d = list(difflib.unified_diff(fa.get(k, []), fb.get(k, []), lineterm="", n=1))
        first = "\n    " + "\n    ".join(d[2:12])
    return [f"{tag}: differs in {', '.join(diff[:8])}{' ...' if len(diff) > 8 else ''}{first}"]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*")
    ap.add_argument("--base", default="HEAD")
    ap.add_argument("-j", type=int, default=os.cpu_count() or 4)
    args = ap.parse_args()

    if args.files:
        files = [str(Path(f).resolve().relative_to(ROOT)) for f in args.files]
    else:
        changed = git("diff", "--name-only", args.base, "--", "src", "include", "lib").split()
        changed += git("ls-files", "--others", "--exclude-standard", "--", "src", "include", "lib").split()
        allc = git("ls-files", "--", "src/*.c", "lib/*.c").split()
        if any(f.endswith(".h") for f in changed):
            files = allc
        else:
            files = [f for f in changed if f.endswith(".c")]
    files = [f for f in files if f.endswith(".c")]
    if not files:
        print("nothing to check")
        return 0
    base = base_tree(args.base)
    jobs = [(f, v, nm) for f in files for v in VERSIONS for nm in (False, True)]
    with ThreadPoolExecutor(args.j) as ex:
        results = list(ex.map(lambda j: check(j[0], base, j[1], j[2]), jobs))
    problems = [p for r in results for p in r]
    for p in problems:
        print(p)
    print(f"{len(files)} file(s), {len(jobs)} compiles each side: "
          f"{'identical' if not problems else f'{len(problems)} difference(s)'}")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
