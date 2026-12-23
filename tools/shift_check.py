#!/usr/bin/env python3
"""Check that a shifted build moved every address: no address in the code or data is hard-coded.

    tools/shift_check.py VERSION [BUILD_DIR]

Compares the default build (build/<ver>/hercules.<ver>.elf, `make`) with a shifted one
(build/<ver>/shift/, `make SHIFT_PAD=0x10`: 0x10 bytes inserted at the start of each
section class of the main segment, so .rodata, .text, .data and .bss each move by a different
amount, and every later ROM segment moves too). The shifted ELF keeps its relocations
(--emit-relocs). For every input section the two builds have:

1. every word that differs between the builds has a relocation in the shifted build (anything
   else changed for a reason other than the move);
2. every relocated word of .data/.rodata now points where its target moved to: the target's
   input section, found in the default build, moved by the same amount in the shifted one;
3. no word of .data/.rodata without a relocation holds the address of a symbol of the main
   segment, and no `lui` without a %hi relocation builds one (with the instruction that
   completes it) or an address inside a data object: such a value would not have moved.
   Numbers that only fall in the range (gsSPTexture scales 0x80008000, cache loop bounds)
   are not addresses of anything and pass.

BUILD_DIR replaces build/<ver> (build/<ver>-modern: `make MODERN_GCC=1`).

ROM segments after the main one (resource archive, audio) must hold the same bytes at their
new ROM offsets. Exit status 1 when any check fails.
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

import rabbitizer

ROOT = Path(__file__).resolve().parents[1]
CROSS = "mips-linux-gnu-"
MAIN_VRAM_TO_ROM = 0x7FFFF400


def sh(*cmd: str) -> str:
    return subprocess.run(cmd, capture_output=True, text=True, check=True).stdout


def input_sections(mapfile: Path) -> dict[tuple[str, str], tuple[int, int]]:
    """(object, section) -> (address, size) of the loaded and .bss input sections in a map file."""
    out = {}
    lines = mapfile.read_text().splitlines()
    for i, ln in enumerate(lines):
        m = re.match(r"^ (\.text|\.data|\.rodata|\.bss|COMMON)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o)$", ln)
        if not m:
            m2 = re.match(r"^ (\.text|\.data|\.rodata|\.bss|COMMON)$", ln)
            if m2 and i + 1 < len(lines):
                m3 = re.match(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o)$", lines[i + 1])
                if m3:
                    out[(m3[3], m2[1])] = (int(m3[1], 16), int(m3[2], 16))
            continue
        out[(m[4], m[1])] = (int(m[2], 16), int(m[3], 16))
    return out


def symbols(elf: Path) -> dict[str, int]:
    out = {}
    for ln in sh(f"{CROSS}nm", str(elf)).splitlines():
        p = ln.split()
        if len(p) == 3:
            out[p[2]] = int(p[0], 16)
    return out


def objects(elf: Path) -> tuple[set[int], list[tuple[int, int]]]:
    """Addresses of every symbol, and the (start, end) of every sized data object."""
    starts, spans = set(), []
    for ln in sh(f"{CROSS}nm", "-S", str(elf)).splitlines():
        p = ln.split()
        if len(p) == 4 and p[2] in "dDbBrR":
            a, n = int(p[0], 16), int(p[1], 16)
            starts.add(a)
            spans.append((a, a + n))
        elif len(p) >= 3 and p[-2] in "tTdDbBrR":
            starts.add(int(p[0], 16))
    return starts, spans


def relocations(elf: Path) -> dict[int, str]:
    """address -> relocation type, of every relocation the final ELF kept."""
    out = {}
    for ln in sh(f"{CROSS}readelf", "-rW", str(elf)).splitlines():
        m = re.match(r"^([0-9a-f]{8})\s+[0-9a-f]+\s+(R_MIPS_\w+)", ln)
        if m:
            out.setdefault(int(m[1], 16), m[2])
    return out


def main() -> int:
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    ver = sys.argv[1]
    build = sys.argv[2] if len(sys.argv) == 3 else f"build/{ver}"
    base = ROOT / build
    m_elf, s_elf = base / f"hercules.{ver}.elf", base / "shift" / f"hercules.{ver}.elf"
    m_rom = (base / f"hercules.{ver}.z64").read_bytes()
    s_rom = (base / "shift" / f"hercules.{ver}.z64").read_bytes()
    m_sec = input_sections(base / f"hercules.{ver}.map")
    s_sec = input_sections(base / "shift" / f"hercules.{ver}.map")
    m_sym, s_sym = symbols(m_elf), symbols(s_elf)
    relocs = relocations(s_elf)
    lo, hi = m_sym["main_VRAM"], m_sym["main_BSS_END"]
    starts, spans = objects(m_elf)
    starts = {a for a in starts if lo <= a < hi}

    def is_address(v: int, inside: bool) -> bool:
        return v in starts or inside and any(a <= v < b for a, b in spans)

    # where each matching-build address went: by input section
    moves = []
    for key, (a, n) in m_sec.items():
        if key in s_sec and n and lo <= a < hi:
            moves.append((a, a + n, s_sec[key][0] - a))
    moves.sort()

    def moved(addr: int) -> int | None:
        for a, b, d in moves:
            if a <= addr < b or addr == b:
                return addr + d
        return None

    problems: list[str] = []
    checked = relocated = 0
    for (obj, sec), (ma, n) in sorted(m_sec.items(), key=lambda kv: kv[1][0]):
        if sec in (".bss", "COMMON") or not n or not lo <= ma < hi or (obj, sec) not in s_sec:
            continue
        sa = s_sec[(obj, sec)][0]
        mo, so = ma - MAIN_VRAM_TO_ROM, sa - MAIN_VRAM_TO_ROM
        rel = obj.replace(f"{build}/", "")
        for k in range(0, n - n % 4, 4):
            mw = int.from_bytes(m_rom[mo + k:mo + k + 4], "big")
            sw = int.from_bytes(s_rom[so + k:so + k + 4], "big")
            r = relocs.get(sa + k)
            checked += 1
            if r:
                relocated += 1
            if mw != sw and not r:
                problems.append(f"{rel}({sec})+0x{k:X}: {mw:08X} -> {sw:08X} without a relocation")
                continue
            if sec in (".data", ".rodata"):
                if r == "R_MIPS_32" and lo <= mw < hi:
                    want = moved(mw)
                    if want is not None and want != sw:
                        problems.append(f"{rel}({sec})+0x{k:X}: pointer {mw:08X} -> {sw:08X}, "
                                        f"its target moved to {want:08X}")
                elif not r and lo <= mw < hi and is_address(mw, False):
                    problems.append(f"{rel}({sec})+0x{k:X}: {mw:08X} is the address of a symbol, "
                                    f"without a relocation")
            elif sec == ".text" and not r:
                ins = rabbitizer.Instruction(mw, vram=ma + k)
                if ins.getOpcodeName() == "lui" and 0x8000 <= ins.getProcessedImmediate() & 0xFFFF < (hi >> 16) + 1:
                    full = complete_lui(m_rom, mo + k, ins, ma + k)
                    if full is not None and lo <= full < hi and is_address(full, True):
                        problems.append(f"{rel}(.text)+0x{k:X}: lui builds {full:08X}, an address in "
                                        f"the main segment, without a relocation")
    # later segments: same bytes at their new ROM offsets
    for name in sorted(s for s in m_sym if s.endswith("_ROM_START") and s != "main_ROM_START"):
        seg = name[:-len("_ROM_START")]
        end = f"{seg}_ROM_END"
        if end not in m_sym or name not in s_sym or seg in ("header", "ipl3", "rom_pad", "entry"):
            continue
        a, b = m_sym[name], m_sym[end]
        c = s_sym[name]
        if m_rom[a:b] != s_rom[c:c + (b - a)]:
            problems.append(f"segment {seg}: bytes differ at its new ROM offset 0x{c:X}")
    for p in problems[:200]:
        print(p)
    if len(problems) > 200:
        print(f"... {len(problems) - 200} more")
    shift = {}
    for (obj, sec), (a, n) in sorted(m_sec.items(), key=lambda kv: kv[1][0]):
        cls = ".bss" if sec == "COMMON" else sec
        if n and lo <= a < hi and (obj, sec) in s_sec and cls not in shift:
            shift[cls] = s_sec[(obj, sec)][0] - a
    if "rsc_ROM_START" in s_sym:
        shift["rsc (ROM)"] = s_sym["rsc_ROM_START"] - m_sym["rsc_ROM_START"]
    print(f"{ver}: {checked} words in {len(moves)} moved sections, {relocated} relocated; moved "
          + ", ".join(f"{k} +0x{v:X}" for k, v in shift.items()) + f"; {len(problems)} problem(s)")
    return 1 if problems else 0


def complete_lui(rom: bytes, off: int, lui, vram: int) -> int | None:
    """The address a lui builds with the next instruction that uses its register (addiu/ori/load/store)."""
    reg = lui.rt
    upper = (lui.getProcessedImmediate() & 0xFFFF) << 16
    for j in range(1, 8):
        w = int.from_bytes(rom[off + 4 * j:off + 4 * j + 4], "big")
        ins = rabbitizer.Instruction(w, vram=vram + 4 * j)
        name = ins.getOpcodeName()
        if name in ("addiu", "ori") and ins.rs == reg:
            imm = ins.getProcessedImmediate()
            return (upper | (imm & 0xFFFF)) if name == "ori" else (upper + imm) & 0xFFFFFFFF
        if ins.doesLoad() or ins.doesStore():
            if ins.rs == reg:
                return (upper + ins.getProcessedImmediate()) & 0xFFFFFFFF
        if ins.modifiesRt() and ins.rt == reg or ins.modifiesRd() and ins.rd == reg:
            return None
    return None


if __name__ == "__main__":
    sys.exit(main())
