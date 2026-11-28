#!/usr/bin/env python3
"""Compile a library's original source (plus our patch) like the game and compare it with the ROM.

    tools/src_check.py libmus [--src DIR] [--include DIR]... [--no-patch]
    tools/src_check.py zlib   [--src DIR] [--no-patch]

Same pipeline as the game's C: cpp -> wibo cc1n64 -O2 -G0 -> tools/modern-asn64 + GNU as. Each
object's .text is compared word for word with its TU in the us ROM; words covered by a relocation
are compared outside the relocated field only. The object's .rodata (.rdata) and .data sizes,
rounded up to 16, are compared with its pieces in config/us (tools/sect_split.py). Exit status 1
if anything differs.

Sources (not in this repo):
  libmus  libmus 3.14 lib-src, default external/libmus-3.14/lib-src, with ultralib
          headers from external/ultralib/include (the patched copy is lib/libmus/src)
  zlib    zlib 1.0.8 (https://zlib.net/fossils/zlib-1.0.8.tar.gz, sha256
          a2a6982e7564f7caccd5584fc36d58ea1f1225087fde4940506883ee648e4d9e), unpacked; default
          ~/src/zlib-1.0.8 (the patched copy is lib/zlib/src). lib/zlib/include has the libc headers it needs.
Patch: research/zlib/hercules-vs-1.0.8.patch (what Hercules changed in the source).
"""
from __future__ import annotations

import argparse
import csv
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOME = Path.home()
LIBS = {
    "libmus": dict(
        objects=["player", "player_fx", "aud_dma", "aud_sched", "aud_thread", "aud_samples", "lib_memory"],
        src=ROOT / "external/libmus-3.14/lib-src",
        include=[ROOT / "external/ultralib/include", ROOT / "external/ultralib/include/PR"],
        patch=None,  # tools/setup/setup_libmus.py has made our changes
        tu="lib/libmus/src/"),
    "zlib": dict(
        objects=["uncompr", "inflate", "adler32", "infblock", "infcodes", "inftrees", "infutil", "inffast", "zutil"],
        src=HOME / "src/zlib-1.0.8",
        include=[ROOT / "lib/zlib/include"],
        patch=ROOT / "research/zlib/hercules-vs-1.0.8.patch",
        tu="lib/zlib/src/"),
}
CPP = ["mips-linux-gnu-cpp", "-nostdinc", "-undef", "-P", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips",
       "-D__mips__", "-D__mips", "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB"]
RELOC_MASK = {"R_MIPS_26": 0xFC000000, "R_MIPS_HI16": 0xFFFF0000, "R_MIPS_LO16": 0xFFFF0000}


def text_relocs(obj: Path) -> dict[int, str]:
    rel, section = {}, ""
    for ln in subprocess.run(["mips-linux-gnu-readelf", "-rW", str(obj)], capture_output=True,
                             text=True).stdout.splitlines():
        if ln.startswith("Relocation section"):
            section = ln
        f = ln.split()
        if len(f) >= 3 and f[2].startswith("R_MIPS") and "rel.text" in section:
            rel[int(f[0], 16)] = f[2]
    return rel


def section_sizes(obj: Path) -> dict[str, int]:
    out = {}
    for ln in subprocess.run(["mips-linux-gnu-readelf", "-SW", str(obj)], capture_output=True,
                             text=True).stdout.splitlines():
        f = ln.replace("[ ", "[").split()
        if len(f) > 6 and f[0].startswith("[") and f[1] in (".rdata", ".rodata", ".data"):
            out["rodata" if f[1] != ".data" else "data"] = int(f[5], 16)
    return out


def config_pieces(tu: str) -> dict[str, int]:
    """Length of the TU's rodata/data pieces in config/us (up to the next subsegment)."""
    subs = re.findall(r"- \[0x([0-9A-Fa-f]+), (\.?\w+)", (ROOT / "config/us/splat.us.yaml").read_text())
    names = re.findall(r"- \[0x[0-9A-Fa-f]+, \.?\w+(?:, ([^\]]+))?\]", (ROOT / "config/us/splat.us.yaml").read_text())
    out = {}
    for k, ((start, typ), name) in enumerate(zip(subs, names)):
        if name == tu and typ.lstrip(".") in ("rodata", "data") and k + 1 < len(subs):
            out[typ.lstrip(".")] = int(subs[k + 1][0], 16) - int(start, 16)
    return out


def build(lib: str, src_dir: Path, includes: list[Path], out: Path, patch: bool = True) -> dict[str, Path]:
    """Compile the library's objects like the game into `out`; returns {object: .o path}."""
    cfg = LIBS[lib]
    src = out / "src"
    shutil.copytree(src_dir, src)
    for p in src.iterdir():  # some SDK files have CRLF line endings
        if p.suffix in (".c", ".h"):
            p.chmod(0o644)
            p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n"))
    if patch and cfg["patch"]:
        subprocess.run(["patch", "-s", "-p1", "-d", str(src), "-i", str(cfg["patch"])], check=True)
    objs = {}
    for o in cfg["objects"]:
        i, s, obj = out / f"{o}.i", out / f"{o}.s", out / f"{o}.o"
        subprocess.run([*CPP, f"-I{src}", f"-I{src.parent}", *[f"-I{d}" for d in includes],
                        str(src / f"{o}.c"), "-o", str(i)], check=True)
        subprocess.run(["wibo", str(ROOT / "tools/sn/gcc-2.7.2-sn0001/cc1n64.exe"), "-quiet", "-G0",
                        "-O2", str(i), "-o", str(s)], check=True, stderr=subprocess.DEVNULL)
        subprocess.run([sys.executable, str(ROOT / "tools/modern-asn64/modern-asn64.py"), "mips-linux-gnu-as",
                        str(s), "-EB", "-march=vr4300", "-mtune=vr4300", "-G0", "-o", str(obj)], check=True)
        objs[o] = obj
    return objs


def source_args(lib: str, src: Path | None, include: list[Path] | None) -> tuple[Path, list[Path]]:
    cfg = LIBS[lib]
    src_dir = src or cfg["src"]
    if not src_dir.is_dir():
        sys.exit(f"{src_dir} missing (see tools/src_check.py --help for where to get the source)")
    return src_dir, include or cfg["include"]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("lib", choices=sorted(LIBS))
    ap.add_argument("--src", type=Path)
    ap.add_argument("--include", type=Path, action="append")
    ap.add_argument("--no-patch", action="store_true")
    a = ap.parse_args()
    cfg = LIBS[a.lib]
    src_dir, includes = source_args(a.lib, a.src, a.include)

    rom = (ROOT / "baserom.z64").read_bytes()
    tus = {r["tu"]: r for r in csv.DictReader((ROOT / "atlas/tus.csv").open())}
    total = 0
    with tempfile.TemporaryDirectory() as tmp:
        t = Path(tmp)
        for o, obj in build(a.lib, src_dir, includes, t, not a.no_patch).items():
            subprocess.run(["mips-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(obj), str(t / "text")],
                           check=True)
            text = (t / "text").read_bytes()
            rel = text_relocs(obj)
            start, end = (int(x, 16) for x in tus[cfg["tu"] + o]["us"].split("-"))
            diff = []
            for k in range(0, max(len(text), end - start), 4):
                if k >= len(text) or start + k >= end:
                    diff.append(start + k + 0x7FFFF400)
                    continue
                mask = RELOC_MASK.get(rel.get(k), 0 if k in rel else 0xFFFFFFFF)
                ours = struct.unpack(">I", text[k:k + 4])[0]
                theirs = struct.unpack(">I", rom[start + k:start + k + 4])[0]
                if ours & mask != theirs & mask:
                    diff.append(start + k + 0x7FFFF400)
            total += len(diff)
            sizes, pieces = section_sizes(obj), config_pieces(cfg["tu"] + o)
            sect = []
            for kind in ("rodata", "data"):
                want = (sizes.get(kind, 0) + 15) & ~15
                have = pieces.get(kind, 0)
                if want != have:
                    total += 1
                    sect.append(f"{kind} 0x{sizes.get(kind, 0):X} but piece 0x{have:X}")
            print(f"{o:12} .text 0x{len(text):X} (ROM 0x{end - start:X})  differing words {len(diff)}"
                  + (f"  first at {', '.join(f'0x{x:08X}' for x in diff[:3])}" if diff else "")
                  + (f"  [{'; '.join(sect)}]" if sect else ""))
    print(f"{a.lib}: {'all objects match' if not total else f'{total} differing word(s)'}")
    return 1 if total else 0


if __name__ == "__main__":
    sys.exit(main())
