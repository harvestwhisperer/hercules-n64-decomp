#!/usr/bin/env python3
"""Compile a C file with a candidate toolchain and diff functions against the original ROM.

    tools/compare_func.py [-v us] [-t sn272|sn281|kmc|egcs] [--as asn64|modern] [-O FLAGS] [--show]
                          [-D NAME ...] file.c func [func ...]

The C function names must match the ROM symbols (as in asm/<ver>/ and the built ELF).
Relocated fields (hi16/lo16/jal targets) are masked on both sides, so references to
symbols that don't exist yet in C still compare equal. Requires `make VERSION=<ver>`
to have been run once (reads symbol addresses/sizes from build/<ver>/hercules.<ver>.elf).

Toolchains (SN kits installed by tools/setup/setup_sn.sh):
  sn272  SN cc1n64 "2.7.2.SN32.3.7 Build 0001" + Psy-Q ASN64 2.56
  sn281  SN cc1n64 "2.8.1 SN32 BUILD 4.0.0010" + SN ASN64 2.78
  kmc    KMC GCC 2.7.2 cc1 -> KMC as 2.6                    (folder in $KMC_DIR)
  egcs   egcs 1.1.1 cc1 -> GNU as                           (cc1 in $EGCS_CC1)
SN assembler paths (--as):
  modern  tools/modern-asn64/modern-asn64.py emulation -> GNU as (default; what the build uses)
  asn64   the kit's real asn64.exe -> psyq-obj-parser (Psy-Q 2.56 is not the game's exact
          assembler: it splits `s.d` into two swc1 where the ROM has sdc1)

Pass flags with `--opt=...` (argparse rejects `-O -O1`), e.g. `--opt="-O2 -g"`.
`-D NON_MATCHING` compiles the C under `#ifdef NON_MATCHING` instead of its INCLUDE_ASM.
Exit status: 0 if every function matches, 1 otherwise.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import rabbitizer

ROOT = Path(__file__).resolve().parents[1]
VRAM_TO_ROM = 0x7FFFF400  # main segment: rom = vram - 0x7FFFF400 (all versions)
BASEROMS = {"us": "baserom.z64", "p1999": "prototype-1999.z64", "p2000": "prototype-2000.z64", "pal": "baserom-pal.z64"}
VERSION_MACRO = {"us": "VERSION_US", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000", "pal": "VERSION_PAL"}

SN_KITS = {"sn272": ROOT / "tools/sn/gcc-2.7.2-sn0001", "sn281": ROOT / "tools/sn/gcc-2.8.1-sn"}
SN_PARSER = ROOT / "tools/sn/psyq-obj-parser"
MODERN_ASN64 = ROOT / "tools/modern-asn64/modern-asn64.py"
CROSS = os.environ.get("CROSS", "mips-linux-gnu-")

DEFAULT_OPT = "-O2"


def run(cmd: list[str], **kw) -> subprocess.CompletedProcess:
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    return r


def must(cmd: list[str], what: str) -> subprocess.CompletedProcess:
    r = run(cmd)
    if r.returncode != 0:
        sys.exit(f"{what} failed ({' '.join(cmd)}):\n{r.stdout}{r.stderr}")
    return r


def preprocess(src: Path, ver: str, out: Path, defines: list[str] = ()) -> None:
    # same flags as the Makefile's CPPFLAGS
    must(["cpp", "-P", "-undef", "-nostdinc", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips", "-D__mips__",
          "-D__mips", "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB",
          "-D__CHAR_UNSIGNED__", f"-D{VERSION_MACRO[ver]}", "-DBUILD_VERSION=VERSION_I", "-DF3DEX_GBI_2",
          f"-I{ROOT/'include'}", f"-I{ROOT}", f"-I{ROOT/'ultralib/include'}", f"-I{ROOT/'build'/ver/'include'}",
          *(f"-D{d}" for d in defines), str(src), "-o", str(out)], "cpp")


def env_path(name: str, what: str) -> Path:
    if name not in os.environ:
        sys.exit(f"set {name} to {what}")
    return Path(os.environ[name])


def compile_obj(tc: str, asm: str, opt: list[str], i_file: Path, tmp: Path) -> Path:
    s_file, o_file = tmp / "out.s", tmp / "out.o"
    if tc in SN_KITS:
        kit = SN_KITS[tc]
        must(["wibo", str(kit / "cc1n64.exe"), "-quiet", *opt, "-G0", str(i_file), "-o", str(s_file)], "cc1n64")
        if asm == "asn64":
            obj = tmp / "out.obj"
            must(["wibo", str(kit / "asn64.exe"), "-q", "-G0", str(s_file), "-o", str(obj)], "asn64")
            must([str(SN_PARSER), str(obj), "-o", str(o_file), "-b", "-n", "-s"], "psyq-obj-parser")
        else:
            must([sys.executable, str(MODERN_ASN64), f"{CROSS}as", str(s_file), "-EB", "-march=vr4300",
                  "-mtune=vr4300", "-G0", "-o", str(o_file)], "modern-asn64")
    elif tc == "kmc":
        kmc = env_path("KMC_DIR", "a folder with KMC GCC 2.7.2's cc1 and as")
        must([str(kmc / "cc1"), "-quiet", *opt, "-G0", "-mips3", "-mgp32", "-mfp32", str(i_file),
              "-o", str(s_file)], "kmc cc1")
        must([str(kmc / "as"), "-EB", "-G", "0", "-mips3", str(s_file), "-o", str(o_file)], "kmc as")
    elif tc == "egcs":
        egcs = env_path("EGCS_CC1", "an egcs 1.1.1 cc1")
        r = run([str(egcs), "-meb", "-quiet", *opt, "-G0", "-mno-abicalls", "-mhard-float",
                 "-mcpu=vr4300", "-mips3", str(i_file), "-o", str(s_file)])
        if not s_file.exists() or s_file.stat().st_size == 0:  # exits nonzero on a harmless -mcpu note
            sys.exit(f"egcs cc1 failed:\n{r.stderr}")
        must([f"{CROSS}as", "-EB", "-G0", "-march=vr4300", "-mabi=32", str(s_file), "-o", str(o_file)], "gas")
    else:
        sys.exit(f"unknown toolchain {tc}")
    return o_file


def nm_sizes(elf: Path) -> dict[str, tuple[int, int, str]]:
    """name -> (value, size, section-type letter)"""
    out = {}
    for ln in must([f"{CROSS}nm", "-S", str(elf)], "nm").stdout.splitlines():
        p = ln.split()
        if len(p) == 4:
            out[p[3]] = (int(p[0], 16), int(p[1], 16), p[2])
        elif len(p) == 3 and p[1] not in "Uw":  # no st_size (e.g. psyq-obj-parser output)
            out[p[2]] = (int(p[0], 16), 0, p[1])
    return out


def text_bytes_and_relocs(obj: Path, tmp: Path) -> tuple[bytes, dict[int, str]]:
    raw = tmp / "text.bin"
    must([f"{CROSS}objcopy", "-O", "binary", "-j", ".text", str(obj), str(raw)], "objcopy")
    relocs = {}
    rel = must([f"{CROSS}readelf", "-rW", str(obj)], "readelf").stdout
    section = None
    for ln in rel.splitlines():
        m = re.match(r"Relocation section '\.rela?\.(\S+)'", ln)
        if m:
            section = m.group(1)
            continue
        m = re.match(r"\s*([0-9a-f]{8})\s+[0-9a-f]+\s+(R_MIPS_\w+)", ln)
        if m and section == "text":
            relocs[int(m.group(1), 16)] = m.group(2)
    return raw.read_bytes(), relocs


MASKS = {"R_MIPS_HI16": 0xFFFF0000, "R_MIPS_LO16": 0xFFFF0000, "R_MIPS_26": 0xFC000000,
         "R_MIPS_GPREL16": 0xFFFF0000, "R_MIPS_32": 0x00000000}


def dis(word: int, vram: int) -> str:
    return rabbitizer.Instruction(word, vram=vram).disassemble()


def compare(name: str, ours: bytes, our_relocs: dict[int, str], rom: bytes, vram: int, show: bool) -> bool:
    n = max(len(ours), len(rom)) // 4
    diffs, masked = 0, 0
    rows = []
    for k in range(n):
        a = int.from_bytes(ours[k * 4:k * 4 + 4], "big") if k * 4 < len(ours) else None
        b = int.from_bytes(rom[k * 4:k * 4 + 4], "big") if k * 4 < len(rom) else None
        mask = MASKS.get(our_relocs.get(k * 4, ""), 0xFFFFFFFF)
        same = a is not None and b is not None and (a & mask) == (b & mask)
        if same and a != b:
            masked += 1
        if not same:
            diffs += 1
        mark = "  " if same else "!!"
        rows.append(f"  {mark} {vram + k*4:08X}  {dis(a, vram + k*4) if a is not None else '':<40} | "
                    f"{dis(b, vram + k*4) if b is not None else ''}")
    size_note = "" if len(ours) == len(rom) else f" size 0x{len(ours):X} vs ROM 0x{len(rom):X};"
    status = "MATCH" if diffs == 0 and len(ours) == len(rom) else f"DIFF ({diffs} insn){size_note}"
    print(f"{name}: {status}  [{len(rom)//4} insns, {masked} reloc-masked]")
    if show or status != "MATCH":
        print(f"  {'':2} {'':8}  {'ours':<40} | rom")
        print("\n".join(rows))
    return status == "MATCH"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", "--version", default="us", choices=list(BASEROMS))
    ap.add_argument("-t", "--toolchain", default="sn272", choices=[*SN_KITS, "kmc", "egcs"])
    ap.add_argument("--as", dest="asm", default="modern", choices=["asn64", "modern"],
                    help="SN assembler path (ignored for kmc/egcs)")
    ap.add_argument("-O", "--opt", default=None, help="optimization/codegen flags (default -O2; -O2 -fno-builtin for src/)")
    ap.add_argument("-D", dest="defines", action="append", default=[], metavar="NAME",
                    help="extra preprocessor define, e.g. -D NON_MATCHING")
    ap.add_argument("--show", action="store_true", help="print side-by-side even on match")
    ap.add_argument("--keep", action="store_true", help="keep temp dir and print its path")
    ap.add_argument("c_file", type=Path)
    ap.add_argument("funcs", nargs="+")
    a = ap.parse_args()

    elf = ROOT / f"build/{a.version}/hercules.{a.version}.elf"
    if not elf.exists():
        sys.exit(f"{elf} missing; run `make VERSION={a.version}` first")
    rom_syms = nm_sizes(elf)
    rom = (ROOT / BASEROMS[a.version]).read_bytes()
    opt = (a.opt or DEFAULT_OPT).split()
    if a.opt is None and a.c_file.resolve().is_relative_to(ROOT / "src"):
        opt.append("-fno-builtin")  # as the Makefile builds game code

    (ROOT / "build/compare").mkdir(parents=True, exist_ok=True)
    tmp = Path(tempfile.mkdtemp(prefix="cmpfn_", dir=ROOT / "build/compare"))
    i_file = tmp / "in.i"
    preprocess(a.c_file, a.version, i_file, a.defines)
    obj = compile_obj(a.toolchain, a.asm, opt, i_file, tmp)
    text, relocs = text_bytes_and_relocs(obj, tmp)
    our_syms = nm_sizes(obj)

    ok = True
    for f in a.funcs:
        if f not in rom_syms:
            print(f"{f}: not in {elf.name}")
            ok = False
            continue
        if f not in our_syms:
            print(f"{f}: not defined by {a.c_file}")
            ok = False
            continue
        vram, size, _ = rom_syms[f]
        off, osize, _ = our_syms[f]
        if osize == 0:  # some object converters drop st_size; fall back to next symbol / end of text
            later = sorted(v for v, s, t in our_syms.values() if t in "Tt" and v > off)
            osize = (later[0] if later else len(text)) - off
        frel = {k - off: v for k, v in relocs.items() if off <= k < off + osize}
        r0 = vram - VRAM_TO_ROM
        ok &= compare(f, text[off:off + osize], frel, rom[r0:r0 + size], vram, a.show)
    if a.keep:
        print(f"(kept {tmp.relative_to(ROOT)})")
    else:
        shutil.rmtree(tmp)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
