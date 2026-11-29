#!/usr/bin/env python3
"""Matched-code progress, from the linker map and the compiled sources.

    tools/progress.py [VERSION ...]      default: every version

Builds and verifies each version first (`make verify`; needs `make split`), so the numbers
describe a matching ROM. mapfile_parser gives every object's .text size, and each byte of CPU
code falls in one class (RSP microcode is not counted):

    matched  compiled from C
    draft    built from asm, with C under NON_MATCHING
    asm      built from asm, no C
    hand     hand-written asm source (a committed .s)
    ultralib linked from the ultralib submodule's libgultra archive (libultra, built from its source)

"done" is matched + hand + ultralib: code built from source rather than from disassembly (a
hand-written .s is the final source of code that was written in asm).
Function totals come from the atlas; each TU is reported under its atlas/tus.csv category
(game, boot, lib/<library>).
"""
from __future__ import annotations

import argparse
import os
import re
import shlex
import subprocess
import sys
from collections import Counter
from pathlib import Path

from mapfile_parser import mapfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

CLASSES = ["matched", "draft", "asm", "hand", "ultralib"]
DONE = ["matched", "hand", "ultralib"]
ASM_INCLUDE = re.compile(r'\.include "(asm/\w+/nonmatchings/[^"]+\.s)"')
C_STUB = re.compile(r'INCLUDE_ASM\(\s*"[^"]+"\s*,\s*(\w+)\s*\)')
ASM_WORD = re.compile(r"\s*/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/")

Tus = dict[str, tuple[Counter, Counter]]  # TU -> (bytes per class, functions per class)


def run(cmd: list[str]) -> str:
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"{r.stdout}{r.stderr}\nfailed: {shlex.join(cmd)}")
    return r.stdout


def make(ver: str, *args: str) -> str:
    return run(["make", "--no-print-directory", f"VERSION={ver}", *args])


def text_bytes(path: Path) -> int:
    """Bytes of .text in a splat asm file."""
    size, section = 0, ".text"
    for line in path.read_text().splitlines():
        if line.startswith(".section"):
            section = line.split()[1].rstrip(",")
        elif section == ".text" and ASM_WORD.match(line):
            size += 4
    return size


def included_functions(ver: str, tu: str) -> dict[str, int]:
    """{function: bytes} of the asm that the compiled C file includes."""
    compiled = (ROOT / "build" / ver / f"{tu}.cc.s").read_text()
    sizes = {Path(p).stem: text_bytes(ROOT / p) for p in ASM_INCLUDE.findall(compiled)}
    return {name: n for name, n in sizes.items() if n}  # .rodata includes have no .text


def stubs_when_non_matching(cpp: list[str], source: str) -> set[str]:
    """Functions still INCLUDE_ASM'd when NON_MATCHING is defined."""
    extra = ["-Ilib/zlib/include"] if source.startswith("lib/zlib/") else []
    # defining include_asm.h's guard leaves the INCLUDE_ASM calls unexpanded
    out = run([*cpp, *extra, "-DINCLUDE_ASM_H", "-DNON_MATCHING", source])
    return set(C_STUB.findall(out))


def measure(ver: str) -> Tus:
    make(ver, f"-j{os.cpu_count()}", "verify")
    cpp = shlex.split(make(ver, "-s", "print-cpp"))
    funcs = Counter(r["tu"] for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
                    if r["kind"] == "func" and r[ver])
    linked = mapfile.MapFile.newFromMapFile(ROOT / f"build/{ver}/hercules.{ver}.map")
    tus: Tus = {}
    for segment in linked.filterBySectionType(".text"):
        for obj in segment:
            path = Path(*obj.filepath.parts[2:])  # drop build/<ver>/
            if not obj.size or "rsp" in path.parts:
                continue
            tu = path.with_suffix("").as_posix()
            size, count = Counter(), Counter()
            source = ROOT / f"{tu}.c"
            if source.exists():
                stubs = included_functions(ver, tu)
                drafts = set()
                if stubs and "NON_MATCHING" in source.read_text():
                    drafts = stubs.keys() - stubs_when_non_matching(cpp, f"{tu}.c")
                for name, n in stubs.items():
                    kind = "draft" if name in drafts else "asm"
                    size[kind] += n
                    count[kind] += 1
                size["matched"] = obj.size - sum(stubs.values())
                count["matched"] = funcs[tu] - len(stubs)
                if size["matched"] < 0 or count["matched"] < 0:
                    sys.exit(f"{ver}: {tu} includes more asm than its object or the atlas holds")
            elif (ROOT / f"{tu}.s").exists():
                size["hand"], count["hand"] = obj.size, funcs[tu]
            elif tu.startswith("lib/libultra/"):
                size["ultralib"], count["ultralib"] = obj.size, funcs[tu]
            else:
                sys.exit(f"{ver}: {tu} has .text but no .c or .s source")
            tus[tu] = (size, count)
    return tus


CATEGORY = {r["tu"]: r["category"] for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}


def area(tu: str) -> str:
    """Report row of a TU, from its atlas/tus.csv category: game, boot, or lib/<library>
    (lib/other for a library object kept outside lib/)."""
    category = CATEGORY.get(tu) or sys.exit(f"{tu} is not in atlas/tus.csv")
    if category != "lib":
        return category
    parts = tu.split("/")
    return "/".join(parts[:2]) if parts[0] == "lib" else "lib/other"


def total(tus: Tus, areas: str | None = None) -> tuple[Counter, Counter]:
    """Summed (bytes, functions) of one area, or of everything."""
    size, count = Counter(), Counter()
    for tu, (s, c) in tus.items():
        if areas is None or area(tu) == areas:
            size.update(s)
            count.update(c)
    return size, count


def percent(size: Counter, *kinds: str) -> str:
    """Share of `size` in the given classes (default: matched)."""
    part = sum(size[k] for k in kinds or ["matched"])
    return f"{100 * part / sum(size.values()):.1f}%"


def done(count: Counter) -> int:
    return sum(count[k] for k in DONE)


def report(ver: str, tus: Tus) -> None:
    print(f"\n== {ver}")
    print(f"{'':14}{'code':>8}{'share of code bytes':>40} |{'functions':>39}")
    heads = "".join(f"{k:>9}" if k == "ultralib" else f"{k:>8}" for k in CLASSES)
    print(f"{'area':14}{'bytes':>8}{heads} |{''.join(f'{k:>8}' for k in CLASSES[:3])}{'hand':>6}{'ultralib':>9}"
          f"{'total':>7}")
    names = sorted({area(tu) for tu in tus}, key=lambda a: (a != "game", not a.startswith("lib/"), a))
    for name in [*names, None]:
        size, count = total(tus, name)
        shares = "".join(f"{percent(size, k):>9}" if k == "ultralib" else f"{percent(size, k):>8}" for k in CLASSES)
        numbers = "".join(f"{count[k]:8}" for k in CLASSES[:3])
        print(f"{name or 'total':14}{sum(size.values()):8}{shares} |{numbers}{count['hand']:6}{count['ultralib']:9}"
              f"{sum(count.values()):7}")
    size, count = total(tus)
    print(f"\ndone (matched + hand + ultralib): {percent(size, *DONE)} of code bytes, "
          f"{done(count)} / {sum(count.values())} functions")

    game = {tu: v for tu, v in tus.items() if area(tu) == "game" and not v[1]["hand"]}
    states = Counter()
    for _, count in game.values():
        if not count["asm"]:
            states["with drafts" if count["draft"] else "matched"] += 1
        else:
            states["partly asm" if count["matched"] + count["draft"] else "asm only"] += 1
    print(f"\ngame TUs: {len(game)} = {states['matched']} fully matched, "
          f"{states['with drafts']} all C with drafts, {states['partly asm']} partly asm, "
          f"{states['asm only']} asm only")
    left = sorted((tu for tu in game if game[tu][0]["asm"]), key=lambda tu: -game[tu][0]["asm"])
    if left:
        print("most asm left:")
    for tu in left[:5]:
        size, count = game[tu]
        print(f"  {tu:24}{size['asm']:8} bytes{count['asm']:5} functions")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("versions", nargs="*", metavar="VERSION", help=", ".join(atlas.VERSIONS))
    versions = parser.parse_args().versions or atlas.VERSIONS
    if unknown := [v for v in versions if v not in atlas.VERSIONS]:
        parser.error(f"unknown version: {', '.join(unknown)}")

    results = {}
    for ver in versions:
        results[ver] = measure(ver)
        report(ver, results[ver])

    if len(results) > 1:
        print(f"\n{'version':10}{'matched':>9}{'done':>8}{'game':>8}{'functions matched':>20}"
              f"{'functions done':>17}")
        for ver, tus in results.items():
            size, count = total(tus)
            n = sum(count.values())
            matched, finished = f"{count['matched']} / {n}", f"{done(count)} / {n}"
            print(f"{ver:10}{percent(size):>9}{percent(size, *DONE):>8}"
                  f"{percent(total(tus, 'game')[0]):>8}{matched:>20}{finished:>17}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
