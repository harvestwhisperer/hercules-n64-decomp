#!/usr/bin/env python3
"""Finish a shiftable ROM: pad it and write the header checksums.

    tools/romfix.py ROM [--size BYTES]

The ROM is padded with 0xFF up to `--size` (default: the next multiple of 4 MiB, at least the
retail 16 MiB) and CRC1/CRC2 at 0x10 are recomputed for its IPL3 (ipl3checksum detects the CIC).
The default build links the original header and `rom_pad`; its assets are rebuilt, so its
checksums are recomputed too.
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

import ipl3checksum


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rom", type=Path)
    ap.add_argument("--size", type=lambda x: int(x, 0))
    a = ap.parse_args()
    rom = bytearray(a.rom.read_bytes())
    size = a.size or max(0x1000000, (len(rom) + 0x3FFFFF) // 0x400000 * 0x400000)
    if len(rom) > size:
        sys.exit(f"{a.rom}: 0x{len(rom):X} bytes, more than the requested 0x{size:X}")
    rom += b"\xFF" * (size - len(rom))
    cic = ipl3checksum.detectCIC(rom)
    if cic is None:
        sys.exit(f"{a.rom}: IPL3 not recognised")
    crc1, crc2 = ipl3checksum.calculateChecksum(rom, cic)
    struct.pack_into(">II", rom, 0x10, crc1, crc2)
    a.rom.write_bytes(rom)
    print(f"{a.rom}: 0x{size:X} bytes, {cic.name}, CRC 0x{crc1:08X} 0x{crc2:08X}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
