#!/usr/bin/env python3
"""Compile the libmus 3.14 source with hercules-vs-3.14.patch and compare each object with the ROM.

    python3 research/libmus/check.py [--src DIR] [--include DIR] [--no-patch]

--src      libmus 3.14 lib-src (default external/libmus-3.14/lib-src)
--include  ultralib include dir (default external/ultralib/include)

Same pipeline as the game's C (cpp -> cc1n64 -O2 -G0 -> modern-asn64 + GNU as). Words covered by
a relocation are compared outside the relocated field only. Prints differing words per object.
"""
from __future__ import annotations

import argparse
import csv
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OBJECTS = ["player", "player_fx", "aud_dma", "aud_sched", "aud_thread", "aud_samples", "lib_memory"]
CPP = ["mips-linux-gnu-cpp", "-nostdinc", "-undef", "-P", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips",
       "-D__mips__", "-D__mips", "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB"]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", type=Path, default=ROOT / "external/libmus-3.14/lib-src")
    ap.add_argument("--include", type=Path, default=ROOT / "external/ultralib/include")
    ap.add_argument("--no-patch", action="store_true")
    a = ap.parse_args()

    rom = (ROOT / "baserom.z64").read_bytes()
    tus = {r["tu"]: r for r in csv.DictReader((ROOT / "atlas/tus.csv").open())}
    with tempfile.TemporaryDirectory() as tmp:
        t = Path(tmp)
        src = t / "src"
        shutil.copytree(a.src, src)
        for p in src.iterdir():  # the SDK files have CRLF line endings
            if p.suffix in (".c", ".h"):
                p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n"))
        if not a.no_patch:
            subprocess.run(["patch", "-s", "-p1", "-d", str(src), "-i",
                            str(ROOT / "research/libmus/hercules-vs-3.14.patch")], check=True)
        total = 0
        for o in OBJECTS:
            i, s, obj = t / f"{o}.i", t / f"{o}.s", t / f"{o}.o"
            subprocess.run([*CPP, f"-I{src}", f"-I{src.parent}", f"-I{a.include}", f"-I{a.include}/PR",
                            str(src / f"{o}.c"), "-o", str(i)], check=True)
            subprocess.run(["wibo", str(ROOT / "tools/sn/gcc-2.7.2-sn0001/cc1n64.exe"), "-quiet", "-G0",
                            "-O2", str(i), "-o", str(s)], check=True, stderr=subprocess.DEVNULL)
            subprocess.run([sys.executable, str(ROOT / "tools/modern-asn64/modern-asn64.py"), "mips-linux-gnu-as",
                            str(s), "-EB", "-march=vr4300", "-mtune=vr4300", "-G0", "-o", str(obj)], check=True)
            subprocess.run(["mips-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(obj), str(t / "text")],
                           check=True)
            text = (t / "text").read_bytes()
            rel, section = {}, ""
            for ln in subprocess.run(["mips-linux-gnu-readelf", "-rW", str(obj)], capture_output=True,
                                     text=True).stdout.splitlines():
                if ln.startswith("Relocation section"):
                    section = ln
                f = ln.split()
                if len(f) >= 3 and f[2].startswith("R_MIPS") and "rel.text" in section:
                    rel[int(f[0], 16)] = f[2]
            start, end = (int(x, 16) for x in tus[f"lib/libmus/src/{o}"]["us"].split("-"))
            diff = []
            for k in range(0, len(text), 4):
                mask = {"R_MIPS_26": 0xFC000000, "R_MIPS_HI16": 0xFFFF0000,
                        "R_MIPS_LO16": 0xFFFF0000}.get(rel.get(k), 0 if k in rel else 0xFFFFFFFF)
                ours = struct.unpack(">I", text[k:k + 4])[0]
                theirs = struct.unpack(">I", rom[start + k:start + k + 4])[0] if start + k < end else None
                if theirs is None or ours & mask != theirs & mask:
                    diff.append(start + k + 0x7FFFF400)
            total += len(diff)
            print(f"{o:12} .text 0x{len(text):X} (ROM 0x{end - start:X})  differing words {len(diff)}"
                  + (f"  first at {', '.join(f'0x{x:08X}' for x in diff[:3])}" if diff else ""))
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
