"""libmus wave banks (a "N64 PtrTablesV2" pointer bank + its "N64 WaveTables") as a directory of
AIFC samples plus `bank.json`, and back.

    PYTHONPATH=tools python3 -m libherc.banks pack DIR PTR.bin WAVE.bin [--override DIR]

Every bank of every version has the layout the packer writes (vadpcm.py has the structures):

    pointer bank  0x30-byte header; per sample its ALWaveTable (0x14 bytes + 4 zero), its
                  ALADPCMBook and, if it loops, its ALADPCMloop (0x2C bytes + 4 zero); then the
                  wave list (u32 per sample), the base notes (u8 per sample), the detunes (4
                  bytes per sample, from a 4-aligned offset); zeros up to 32 bytes
    wave bank     "N64 WaveTables" header, then each sample's VADPCM from a 16-aligned offset,
                  zeros between them and after the last up to 32 bytes

`bank.json`: header `flags` and `wbk_name`, and per sample in order its `file`
(samples/NNN.aifc: VADPCM, codebook and loop), `type` (ALWaveTable +08), `basenote`, `detune`
(the 4 detune bytes, hex). `split` checks that the directory packs back to the same bytes.
"""
from __future__ import annotations

import argparse
import json
import shutil
import struct
from pathlib import Path

from . import vadpcm
from .audio import RATE

HEADER = 0x30


def wave_size(ptr: bytes) -> int:
    """Length of the wave bank `ptr` points into: past its last sample, 32-aligned."""
    count, _, _, wl = struct.unpack_from(">4I", ptr, 0x20)
    end = 16
    for i in range(count):
        base, length = struct.unpack_from(">2I", ptr, struct.unpack_from(">I", ptr, wl + 4 * i)[0])
        end = max(end, base + length)
    return (end + 31) & ~31


def _pad(b: bytes | bytearray, n: int) -> bytes:
    return bytes(b) + bytes(-len(b) % n)


def pack(meta: dict, samples: list[tuple[bytes, vadpcm.Codebook, vadpcm.Loop | None]]) -> tuple[bytes, bytes]:
    count = len(samples)
    wave = bytearray(vadpcm.WAVE_MAGIC)
    recs = bytearray()
    offs = []
    for (adpcm, book, loop), row in zip(samples, meta["samples"]):
        wave += bytes(-len(wave) % 16)
        rec = HEADER + len(recs)
        offs.append(rec)
        book_off = rec + 0x18
        book_b = struct.pack(">ii", book.order, book.npredictors) + struct.pack(f">{len(book.coefs)}h", *book.coefs)
        loop_off = book_off + len(book_b) if loop else 0
        recs += struct.pack(">5I", len(wave), len(adpcm), row["type"], loop_off, book_off) + bytes(4) + book_b
        if loop:
            recs += struct.pack(">3I16h", loop.start, loop.end, loop.count, *loop.state) + bytes(4)
        wave += adpcm
    wl = HEADER + len(recs)
    bn = wl + 4 * count
    dt = (bn + count + 3) & ~3
    head = (vadpcm.PTR_MAGIC + struct.pack(">I", meta["flags"]) + bytes.fromhex(meta["wbk_name"])
            + struct.pack(">4I", count, bn, dt, wl))
    ptr = bytearray(head + recs)
    ptr += b"".join(struct.pack(">I", o) for o in offs)
    ptr += bytes(row["basenote"] for row in meta["samples"])
    ptr += bytes(dt - len(ptr))
    ptr += b"".join(bytes.fromhex(row["detune"]) for row in meta["samples"])
    return _pad(ptr, 32), _pad(wave, 32)


def split(ptr: bytes, wave: bytes, out: Path) -> bool:
    """Writes `out`; False (and nothing written) if the bank would not pack back to `ptr`, `wave`."""
    samples = vadpcm.parse_bank(ptr, wave)
    count = struct.unpack_from(">I", ptr, 0x20)[0]
    if len(samples) != count:
        return False
    meta = {"flags": struct.unpack_from(">I", ptr, 0x10)[0], "wbk_name": ptr[0x14:0x20].hex(), "samples": []}
    dt = struct.unpack_from(">I", ptr, 0x28)[0]
    files = {}
    for s in samples:
        name = f"samples/{s.index:03d}.aifc"
        files[name] = vadpcm.aifc_bytes(s, RATE)
        meta["samples"].append({"file": name, "type": s.flags, "basenote": s.basenote,
                                "detune": ptr[dt + 4 * s.index:dt + 4 * s.index + 4].hex()})
    if pack(meta, [vadpcm.read_aifc(files[r["file"]]) for r in meta["samples"]]) != (ptr, wave):
        return False
    if out.exists():
        shutil.rmtree(out)
    (out / "samples").mkdir(parents=True)
    for name, b in files.items():
        (out / name).write_bytes(b)
    (out / "bank.json").write_text(json.dumps(meta, indent=1) + "\n")
    return True


def pack_dir(src: Path, override: Path | None = None) -> tuple[bytes, bytes]:
    """Packs `src`; a file (or bank.json) present in `override` is read instead."""
    def read(name: str) -> bytes:
        return (override / name if override and (override / name).exists() else src / name).read_bytes()

    meta = json.loads(read("bank.json"))
    return pack(meta, [vadpcm.read_aifc(read(r["file"])) for r in meta["samples"]])


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("pack")
    p.add_argument("src", type=Path)
    p.add_argument("ptr", type=Path)
    p.add_argument("wave", type=Path)
    p.add_argument("--override", type=Path)
    a = ap.parse_args()
    ptr, wave = pack_dir(a.src, a.override)
    for path, b in ((a.ptr, ptr), (a.wave, wave)):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
