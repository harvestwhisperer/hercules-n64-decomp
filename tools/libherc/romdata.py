"""ROM access for the asset extractors: ROM files, splat segment ranges and atlas symbol addresses.

Nothing here holds a version's offsets: segment ranges come from config/<ver>/splat.<ver>.yaml
(a top-level segment ends where the next one starts) and data addresses from atlas/symbols.csv.
"""
from __future__ import annotations

import csv
import functools
import sys
from pathlib import Path

import yaml  # PyYAML, installed with splat64 (tools/requirements.txt)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import rsc  # noqa: E402  (tools/rsc.py: resource archive)

VERSIONS = ("us", "pal", "p1999", "p2000")
VRAM_TO_ROM = 0x7FFFF400  # vram = rom + 0x80000000 - 0xC00 for the whole main segment


@functools.cache
def rom(ver: str) -> bytes:
    return (ROOT / rsc.ROMS[ver][0]).read_bytes()


@functools.cache
def segments(ver: str) -> dict[str, tuple[int, int]]:
    """Top-level splat segments: name -> (rom start, rom end)."""
    cfg = yaml.safe_load((ROOT / "config" / ver / f"splat.{ver}.yaml").read_text())
    starts: list[tuple[int, str | None]] = []
    for seg in cfg["segments"]:
        if isinstance(seg, dict):
            starts.append((seg["start"], seg.get("name")))
        elif len(seg) >= 3:
            starts.append((seg[0], seg[2]))
        else:  # [end]
            starts.append((seg[0], None))
    out = {}
    for (start, name), (end, _) in zip(starts, starts[1:]):
        if name is not None:
            out[name] = (start, end)
    return out


def segment(ver: str, name: str) -> bytes:
    start, end = segments(ver)[name]
    return rom(ver)[start:end]


def rsc_entries(ver: str) -> list[dict]:
    """The inflated resource archive (tools/rsc.py), checked against the splat `rsc` segment."""
    start = segments(ver)["rsc"][0]
    if rsc.ROMS[ver][1] != start:
        sys.exit(f"{ver}: tools/rsc.py archive offset 0x{rsc.ROMS[ver][1]:X} != splat rsc 0x{start:X}")
    return rsc.load(ver)


@functools.cache
def _symbols() -> tuple[dict[str, dict], dict[str, str]]:
    with (ROOT / "atlas/symbols.csv").open() as fh:
        rows = {r["name"]: r for r in csv.DictReader(fh)}
    with (ROOT / "atlas/renames.csv").open() as fh:
        renames = {r["old"]: r["new"] for r in csv.DictReader(fh)}
    return rows, renames


def sym_addr(name: str, ver: str) -> int | None:
    """vram of an atlas symbol in `ver` (following the rename journal if `name` is an old name)."""
    rows, renames = _symbols()
    seen = set()
    while name not in rows and name in renames and name not in seen:
        seen.add(name)
        name = renames[name]
    row = rows.get(name)
    return int(row[ver], 16) if row and row[ver] else None


def sym_rom(name: str, ver: str) -> int | None:
    va = sym_addr(name, ver)
    return None if va is None else va - VRAM_TO_ROM


@functools.cache
def functions(ver: str) -> list[tuple[int, str, str]]:
    """(vram, name, TU) of every atlas function present in `ver`, by address."""
    rows, _ = _symbols()
    return sorted((int(r[ver], 16), n, r["tu"]) for n, r in rows.items() if r["kind"] == "func" and r[ver])
