#!/usr/bin/env python3
"""Measure every function whose C sits under NON_MATCHING against the ROM, per version.

    tools/nm_inventory.py [-v VER ...] [--json OUT] [--tiers CSV] [paths ...]

Each TU is compiled once with -DNON_MATCHING (SN cc1n64 2.7.2 + modern-asn64, as
tools/compare_func.py) and every NON_MATCHING function is diffed against the ROM:

  class          match | regalloc (only register names differ) | imm-diff (an unrelocated
                 immediate or branch offset differs) | reorder (same instructions, other order) |
                 reorder+regalloc | other-samesize | size (instruction count differs)
  edits          aligned edit distance of the register-stripped instruction sequences
  symrefs        %lo data references (as absolute addresses, so `gDialogVars+152` == `D_80150788`)
                 and jal targets found on one side only. compare_func masks relocated fields, so
                 this is the check for a wrong global, field offset on a global, or call.

With `--tiers` (default research/nonmatching/tiers.csv) the review tier of each function is shown
and stale rows are reported: functions that now match, have no tier, or are no longer NON_MATCHING.
Requires `make VERSION=<ver>` for each version (reads build/<ver>/hercules.<ver>.elf).
"""
from __future__ import annotations

import argparse
import csv
import difflib
import json
import re
import shutil
import sys
import tempfile
from collections import Counter
from pathlib import Path

import compare_func as cf

ROOT = cf.ROOT
VERSIONS = ["us", "pal", "p2000", "p1999"]
REG = re.compile(r"\$\w+")
INCLUDE_ASM = re.compile(r'INCLUDE_ASM\("([^"]+)",\s*(\w+)\)')


def nonmatching_funcs(paths: list[Path]) -> dict[str, list[str]]:
    """file -> functions whose C is compiled only with NON_MATCHING."""
    out: dict[str, list[str]] = {}
    files = [f for p in paths for f in (sorted(p.rglob("*.c")) if p.is_dir() else [p])]
    for f in files:
        stack: list[str] = []  # per #if: "nm" (C in #if branch), "neg" (asm in #if branch), ""
        for ln in f.read_text(errors="replace").splitlines():
            s = ln.strip()
            if s.startswith("#if"):
                stack.append("neg" if "!defined(NON_MATCHING)" in s else "nm" if "NON_MATCHING" in s else "")
            elif s.startswith("#endif") and stack:
                stack.pop()
            m = INCLUDE_ASM.match(s)
            if m and ("nm" in stack or (stack and stack[-1] == "neg")):
                out.setdefault(str(f.relative_to(ROOT)), []).append(m.group(2))
    return out


def text_start(ver: str) -> int:
    """vram of the first code subsegment after .rodata (refs below it are literal pools)."""
    cfg = (ROOT / f"config/{ver}/splat.{ver}.yaml").read_text()
    m = re.search(r"\.rodata,.*?\n\s*- \[(0x[0-9A-Fa-f]+), (?:c|asm|hasm),", cfg, re.S)
    return int(m.group(1), 16) + cf.VRAM_TO_ROM


def obj_symrefs(obj: Path, text: bytes) -> dict[int, tuple[str, str, int]]:
    """offset -> (kind, sym, addend) for named LO16 / 26 relocations in .text."""
    out, sec = {}, None
    for ln in cf.must([f"{cf.CROSS}readelf", "-rW", str(obj)], "readelf").stdout.splitlines():
        m = re.match(r"Relocation section '\.rela?\.(\S+)'", ln)
        if m:
            sec = m.group(1)
            continue
        m = re.match(r"\s*([0-9a-f]{8})\s+[0-9a-f]+\s+(R_MIPS_\w+)\s+[0-9a-f]+\s+(\S+)", ln)
        if not m or sec != "text" or m.group(3).startswith("."):
            continue  # section-relative: local .rodata / statics
        o, typ, sym = int(m.group(1), 16), m.group(2), m.group(3)
        if typ == "R_MIPS_LO16":
            imm = int.from_bytes(text[o + 2:o + 4], "big")
            out[o] = ("lo", sym, imm - ((imm & 0x8000) << 1))
        elif typ == "R_MIPS_26":
            out[o] = ("jal", sym, 0)
    return out


def asm_relocated(asm: Path, vram: int) -> set[int]:
    """Function-relative offsets of the ROM instructions splat wrote with %hi/%lo/jal."""
    out = set()
    for ln in asm.read_text().splitlines():
        m = re.match(r"\s*/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/\s+(\S+)(.*)", ln)
        if m and ("%" in m.group(3) or m.group(2) in ("jal", "j")):
            out.add(int(m.group(1), 16) - vram)
    return out


def asm_symrefs(asm: Path) -> list[tuple[str, str, int]]:
    out = []
    for ln in asm.read_text().splitlines():
        for m in re.finditer(r"%lo\(([\w.]+)\s*(?:([+-])\s*(0x[0-9A-Fa-f]+|\d+))?\)", ln):
            a = int(m.group(3), 0) if m.group(3) else 0
            out.append(("lo", m.group(1), -a if m.group(2) == "-" else a))
        m = re.search(r"\bjal\s+(\w+)", ln)
        if m:
            out.append(("jal", m.group(1), 0))
    return out


def classify(ours: bytes, rom: bytes, relocs: dict[int, str], vram: int, rom_relocs: set[int] | None) -> dict:
    a_ins, b_ins, ndiff = [], [], 0
    for k in range(max(len(ours), len(rom)) // 4):
        a = int.from_bytes(ours[k * 4:k * 4 + 4], "big") if k * 4 < len(ours) else None
        b = int.from_bytes(rom[k * 4:k * 4 + 4], "big") if k * 4 < len(rom) else None
        mask = cf.MASKS.get(relocs.get(k * 4, ""), 0xFFFFFFFF)
        if a is not None:
            a_ins.append(cf.dis(a & mask, vram + k * 4))
        if b is not None:
            b_ins.append(cf.dis(b & mask, vram + k * 4))
        ndiff += a is None or b is None or (a & mask) != (b & mask)
    a_regless = [REG.sub("R", x) for x in a_ins]
    b_regless = [REG.sub("R", x) for x in b_ins]
    loose = lambda xs: [re.sub(r"0x[0-9A-Fa-f]+\s*$", "T", x) for x in xs]  # drop branch targets
    a_shape, b_shape = loose(a_regless), loose(b_regless)
    if not ndiff:
        cls = "match"
    elif len(ours) != len(rom):
        cls = "size"
    elif a_regless == b_regless:
        cls = "regalloc"
    elif a_shape == b_shape:
        cls = "imm-diff"
    elif Counter(a_ins) == Counter(b_ins):
        cls = "reorder"
    elif Counter(a_regless) == Counter(b_regless):
        cls = "reorder+regalloc"
    else:
        cls = "other-samesize"
    sm = difflib.SequenceMatcher(None, a_shape, b_shape, autojunk=False)
    edits = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != "equal")
    ca = consts(a_ins, set(relocs))
    cb = consts(b_ins, rom_relocs if rom_relocs is not None else set(relocs) if len(ours) == len(rom) else set())
    return {"class": cls, "insns_rom": len(rom) // 4, "insns_ours": len(ours) // 4, "diff_rows": ndiff,
            "edits": edits, "ratio": round(sm.ratio(), 3),
            "consts_ours_only": sorted(ca - cb), "consts_rom_only": sorted(cb - ca)}


def consts(ins: list[str], relocs: set[int]) -> set[str]:
    """Unrelocated immediates and non-stack field offsets (a value on one side only is a lead for a
    wrong constant or field; counts are left out since reloads and CSE change them)."""
    out = set()
    for k, x in enumerate(ins):
        op = x.split()[0]
        if k * 4 in relocs or op[0] in "bj" or op in ("break", "syscall") or "$sp" in x:
            continue
        m = re.search(r"(-?0x[0-9A-Fa-f]+|-?\d+)\((\$\w+)\)$", x)
        if m:
            if m.group(2) not in ("$sp", "$fp"):
                out.add(f"{m.group(1)}(field)")
            continue
        m = re.search(r",\s*(-?0x[0-9A-Fa-f]+|-?\d+)$", x)
        if m and int(m.group(1), 0) == 0:
            continue
        if m and op not in ("sll", "srl", "sra", "dsll32", "dsra32"):
            out.add(m.group(1))
        elif m:
            out.add(f"{op} {m.group(1)}")
    return out


def measure(ver: str, files: dict[str, list[str]]) -> list[dict]:
    elf = ROOT / f"build/{ver}/hercules.{ver}.elf"
    if not elf.exists():
        sys.exit(f"{elf} missing; run `make VERSION={ver}` first")
    rom_syms = cf.nm_sizes(elf)
    rom = (ROOT / cf.BASEROMS[ver]).read_bytes()
    text0 = text_start(ver)

    def addr(sym: str) -> int | None:
        if sym in rom_syms:
            return rom_syms[sym][0]
        m = re.fullmatch(r"(?:D|jtbl)_([0-9A-F]{8})", sym)
        return int(m.group(1), 16) if m else None

    def norm(ref):  # -> (kind, absolute address) so alias names compare equal; None for .rodata
        a = addr(ref[1])
        if a is not None and a < text0:
            return None
        return (ref[0], f"0x{a + ref[2]:08X}" if a is not None else f"{ref[1]}+{ref[2]}")

    results = []
    (ROOT / "build/compare").mkdir(parents=True, exist_ok=True)
    for f, fns in files.items():
        tmp = Path(tempfile.mkdtemp(prefix="nminv_", dir=ROOT / "build/compare"))
        try:
            i_file = tmp / "in.i"
            cf.preprocess(ROOT / f, ver, i_file, ["NON_MATCHING"])
            opt = ["-O2"] + (["-fno-builtin"] if f.startswith("src/") else [])
            obj = cf.compile_obj("sn272", "modern", opt, i_file, tmp)
            text, relocs = cf.text_bytes_and_relocs(obj, tmp)
            ours = cf.nm_sizes(obj)
            refs = obj_symrefs(obj, text)
        except SystemExit as e:
            results += [{"ver": ver, "file": f, "func": fn, "class": "compile-error", "error": str(e)[:300]}
                        for fn in fns]
            continue
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        for fn in fns:
            if fn not in rom_syms or fn not in ours:
                continue  # not in this version, or not C in this version
            vram, size, _ = rom_syms[fn]
            off, osize, _ = ours[fn]
            frel = {k - off: v for k, v in relocs.items() if off <= k < off + osize}
            r0 = vram - cf.VRAM_TO_ROM
            asm = ROOT / f"asm/{ver}/nonmatchings" / f[:-2] / f"{fn}.s"
            rom_rel = asm_relocated(asm, vram) if asm.exists() else None
            row = {"ver": ver, "file": f, "func": fn,
                   **classify(text[off:off + osize], rom[r0:r0 + size], frel, vram, rom_rel)}
            if asm.exists():
                ours_refs = [r for o, r in refs.items() if off <= o < off + osize]
                rom_refs = asm_symrefs(asm)
                names: dict = {}
                for r in ours_refs + rom_refs:
                    if norm(r):
                        names.setdefault(norm(r), set()).add(r[1] + (f"+{r[2]}" if r[2] else ""))
                a = Counter(filter(None, map(norm, ours_refs)))
                b = Counter(filter(None, map(norm, rom_refs)))
                label = lambda k: f"{k[0]} {'/'.join(sorted(names[k]))}"
                row["symrefs_ours_only"] = [label(k) for k in (a - b).elements()]
                row["symrefs_rom_only"] = [label(k) for k in (b - a).elements()]
            results.append(row)
    return results


def load_tiers(path: Path) -> dict[tuple[str, str], dict]:
    if not path.exists():
        return {}
    with path.open() as fh:
        return {(r["file"], r["func"]): r for r in csv.DictReader(fh)}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", "--version", action="append", choices=VERSIONS, help="default: all four")
    ap.add_argument("--json", type=Path, help="write all rows here")
    ap.add_argument("--tiers", type=Path, default=ROOT / "research/nonmatching/tiers.csv")
    ap.add_argument("paths", nargs="*", type=Path, help="C files or folders (default src lib)")
    a = ap.parse_args()

    paths = [p.resolve() for p in a.paths] or [ROOT / "src", ROOT / "lib"]
    files = nonmatching_funcs(paths)
    vers = a.version or VERSIONS
    rows = [r for v in vers for r in measure(v, files)]
    if a.json:
        a.json.write_text(json.dumps(rows, indent=1) + "\n")

    tiers = load_tiers(a.tiers)
    by_func: dict[tuple[str, str], dict[str, dict]] = {}
    for r in rows:
        by_func.setdefault((r["file"], r["func"]), {})[r["ver"]] = r
    print(f"{'function':34} {'tier':4} {'class':17} {'rom':>5} {'ours':>5} {'edits':>5}  symrefs / other versions")
    for (f, fn), per in sorted(by_func.items()):
        r = per.get("us") or next(iter(per.values()))
        t = tiers.get((f, fn), {}).get("tier", "-")
        other = {v: x["class"] for v, x in per.items() if x["class"] != r["class"]}
        refs = len(r.get("symrefs_ours_only", [])) + len(r.get("symrefs_rom_only", []))
        print(f"{fn:34} {t:4} {r['class']:17} {r.get('insns_rom', 0):5} {r.get('insns_ours', 0):5} "
              f"{r.get('edits', 0):5}  {refs or ''}{'  ' + str(other) if other else ''}")
    print("\nclass counts:", dict(Counter(per.get("us", next(iter(per.values())))["class"] for per in by_func.values())))
    if tiers:
        print("tier counts:", dict(sorted(Counter(tiers[k]["tier"] for k in by_func if k in tiers).items())))
        for k in sorted(set(by_func) - set(tiers)):
            print(f"no tier: {k[0]} {k[1]}")
        for k in sorted(set(tiers) - set(by_func)):
            if not a.paths:
                print(f"tier row but no longer NON_MATCHING: {k[0]} {k[1]}")
        for k, per in sorted(by_func.items()):  # needs every version: some C is NON_MATCHING in one only
            if set(per) == set(VERSIONS) and all(x["class"] == "match" for x in per.values()) \
                    and tiers.get(k, {}).get("tier") != "T0":
                print(f"now matches .text in {'/'.join(per)}: {k[0]} {k[1]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
