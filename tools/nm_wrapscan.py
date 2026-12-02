#!/usr/bin/env python3
"""Try `do { ... } while (0)` around each statement of a NON_MATCHING function.

    tools/nm_wrapscan.py [-v us] [--span 2] [-j 8] <file.c> <func> [func ...]

For every run of 1..span consecutive single-line statements in the function's C (under
`#ifdef NON_MATCHING`), the run is wrapped in `do { ... } while (0);` and compiled with
tools/compare_func.py -D NON_MATCHING; each variant that lowers the count of differing
instructions is printed, best first, and MATCH variants are flagged. The wrap does not change what
the code does; lines with `break`/`continue` (which the wrap would capture), declarations, labels and
`case`s are skipped. Matches still need checking in the other versions and with `make`, because
compare_func masks relocated fields.
"""
import argparse, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DECL = re.compile(r"^(static\s+|const\s+|volatile\s+|register\s+|unsigned\s+|signed\s+)*"
                  r"(void|char|short|int|long|float|double|[su](8|16|32|64)|f32|f64|[A-Z]\w*)\b[\s\*]*\w+\s*(\[[^\]]*\]\s*)*(=.*)?;$")


def func_lines(lines: list[str], func: str) -> tuple[int, int]:
    pat = re.compile(r"^\w[^;]*\b%s\s*\(" % re.escape(func))
    for i, l in enumerate(lines):
        if not pat.match(l):
            continue
        # The signature may continue over several lines; the body opens where one ends in "{".
        k = i
        while k < len(lines) and not lines[k].rstrip().endswith("{") and ";" not in lines[k]:
            k += 1
        if k < len(lines) and lines[k].rstrip().endswith("{"):
            for j in range(k + 1, len(lines)):
                if lines[j] == "}":
                    return k, j
    sys.exit(f"{func}: definition not found")


def wrappable(l: str) -> bool:
    s = l.strip()
    if not s.endswith(";") or s.count("(") != s.count(")") or s.count("{") or s.count("}"):
        return False
    if re.search(r"\b(break|continue|case|default)\b", s) or DECL.match(s) or s.startswith("#"):
        return False
    return True


def score(src: str, ver: str, func: str, tmpdir: Path, k: int) -> tuple[str, int]:
    f = tmpdir / f"v{k}.c"
    f.write_text(src)
    r = subprocess.run([sys.executable, str(ROOT / "tools/compare_func.py"), "-v", ver, "-D", "NON_MATCHING",
                        "--opt=-O2 -fno-builtin", str(f), func], cwd=ROOT, capture_output=True, text=True)
    first = (r.stdout + r.stderr).splitlines()[:1]
    line = first[0] if first else "?"
    if ": MATCH" in line:
        return line, 0
    m = re.search(r"DIFF \((\d+) insn", line)
    return line, int(m.group(1)) if m else 10**6


def scan(text: str, func: str, a) -> tuple[int, list]:
    """Score every wrap of `func` in `text`; returns (base, [(differ, line, n, new_text)]) best first."""
    lines = text.split("\n")
    start, end = func_lines(lines, func)
    ok = [i for i in range(start + 1, end) if wrappable(lines[i])]
    variants = []
    for i in ok:
        for n in range(1, a.span + 1):
            run = list(range(i, i + n))
            if any(j not in ok for j in run):
                break
            ind = lines[i][:len(lines[i]) - len(lines[i].lstrip())]
            new = lines[:i] + [ind + "do {"] + ["    " + lines[j] for j in run] + [ind + "} while (0);"] + lines[i + n:]
            variants.append((i + 1, n, "\n".join(new)))
    with tempfile.TemporaryDirectory(dir=ROOT / "build/wrapscan") as td:
        _, base = score(text, a.version, func, Path(td), -1)
        with ThreadPoolExecutor(a.j) as ex:
            res = list(ex.map(lambda kv: score(kv[1][2], a.version, func, Path(td), kv[0]), enumerate(variants)))
    return base, sorted(((r[1], v[0], v[1], v[2]) for v, r in zip(variants, res)), key=lambda x: x[:3])


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", "--version", default="us")
    ap.add_argument("--span", type=int, default=2, help="wrap runs of 1..SPAN statements (default 2)")
    ap.add_argument("--greedy", type=int, default=1, metavar="N",
                    help="apply the best wrap and rescan, up to N wraps; the result is written to "
                         "build/wrapscan/<func>.c (default 1: scan only)")
    ap.add_argument("-j", type=int, default=8)
    ap.add_argument("c_file", type=Path)
    ap.add_argument("funcs", nargs="+")
    a = ap.parse_args()
    (ROOT / "build/wrapscan").mkdir(parents=True, exist_ok=True)
    orig = (ROOT / a.c_file).read_text()
    for func in a.funcs:
        text = orig
        for rnd in range(a.greedy):
            lines = text.split("\n")
            base, res = scan(text, func, a)
            better = [r for r in res if r[0] < base]
            if rnd == 0:
                print(f"{func}: base {base} differing ({len(res)} variants)")
            for d, ln, n, _ in (better[:15] if a.greedy == 1 else better[:1]):
                tag = "MATCH" if d == 0 else f"{d} differ"
                print(f"  {tag:10} line {ln}{'-%d' % (ln + n - 1) if n > 1 else ''}: {lines[ln - 1].strip()[:80]}")
            if a.greedy == 1 or not better:
                break
            text = better[0][3]
            if better[0][0] == 0:
                break
        if a.greedy > 1 and text != orig:
            out = ROOT / "build/wrapscan" / f"{func}.c"
            out.write_text(text)
            print(f"  -> {out.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
