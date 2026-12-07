"""`strings` resources (NUL-separated text tables, one entry per language) as UTF-8 text.

Each entry is written raw (`.bin`) and as `.txt`, one line per string: `<index>\\t<text>`, the
index being the `n` of `Strings_Get(table, n)`. Text is decoded with the game font's glyph table
(`FONT0`), which the dialog extractor shares. Formats: docs/resources.md; output: docs/assets.md.
"""
from __future__ import annotations

import csv
import functools
from pathlib import Path

from . import romdata
from .romdata import rsc

# Font 0 (gFont0Glyphs, 16x12 I8 cells from ' ') draws byte c with glyph c - 0x20 (Text_PutChar).
# The cells are ASCII except for the accented letters below, read from the glyph images; 0x8C is
# the last cell (Text_SetFont measures 108 glyphs in us/p1999/p2000, 109 in PAL).
FONT0 = {c: chr(c) for c in range(0x20, 0x7F)}
FONT0.update({
    0x24: "ê", 0x26: "é", 0x3C: "è", 0x3E: "à", 0x5B: "ç", 0x5D: "ô", 0x5E: "û", 0x5F: "î", 0x60: "ñ",
    0x7B: "È", 0x7C: "ò", 0x7D: "ù", 0x7E: "ì", 0x7F: "¿", 0x80: "¡", 0x81: "â", 0x82: "ö", 0x83: "ü",
    0x84: "ä", 0x85: "ß", 0x86: "ó", 0x87: "í", 0x88: "á", 0x89: "ú", 0x8A: "Ï", 0x8B: "ï", 0x8C: "œ",
})


def decode(b: bytes) -> tuple[str, list[int]]:
    """Text as the font draws it; bytes with no glyph are decoded as Windows-1252 (their likely
    source encoding) and returned in the second item."""
    out, bad = [], []
    for c in b:
        if c in FONT0:
            out.append(FONT0[c])
        else:
            bad.append(c)
            out.append(bytes([c]).decode("cp1252", errors="replace") if c >= 0x80 else f"\\x{c:02X}")
    return "".join(out), bad


def split(d: bytes) -> list[bytes]:
    """The NUL-terminated strings of an entry, in order (Strings_Get counts NULs)."""
    parts = d.split(b"\0")
    return parts[:-1] if parts and parts[-1] == b"" else parts


# Use of each set (us resource ID of its first language), from its loader: Story_Command(5)
# credits, Items_LoadNames item names, NoController_State/PakCheck_State/FrontEnd_MenuUpdate
# system messages. docs/resources.md "strings".
SETS_US = {529: "credits", 1322: "items", 1954: "system"}


def runs(ents: list[dict]) -> list[list[int]]:
    """Runs of consecutive `strings` entries: one set each, one entry per language."""
    out: list[list[int]] = []
    for e in ents:
        if rsc.classify(e["data"])[0] != "strings":
            continue
        if out and out[-1][-1] == e["index"] - 1:
            out[-1].append(e["index"])
        else:
            out.append([e["index"]])
    return out


@functools.cache
def _us_runs() -> tuple[tuple[int, ...], ...]:
    return tuple(tuple(r) for r in runs(romdata.rsc_entries("us")))


def sets(ver: str, ents: list[dict]) -> dict[str, list[int]]:
    """Set name -> resource IDs by language index. The sets are in the same order in every
    archive, so each version's runs are named after the us runs."""
    mine = runs(ents)
    us = mine if ver == "us" else _us_runs()
    if len(us) != len(mine):
        raise ValueError(f"{ver}: {len(mine)} strings sets, us has {len(us)}")
    return {SETS_US.get(u[0], f"set{u[0]}"): m for u, m in zip(us, mine)}


def table(ver: str, ents: list[dict], name: str, lang: int) -> list[str]:
    """Decoded strings of set `name` in language `lang` (empty if the set or language is missing)."""
    ids = sets(ver, ents).get(name, [])
    return [decode(s)[0] for s in split(ents[ids[lang]]["data"])] if lang < len(ids) else []


def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    sdir = out / "strings"
    sdir.mkdir(parents=True, exist_ok=True)
    stats = {"raw": 0, "txt": 0, "strings": 0, "problems": []}
    rows = []
    for name, ids in sets(ver, ents).items():
        for lang, rid in enumerate(ids):
            e = ents[rid]
            stem = f"{rid:04d}_strings_{name}_{rsc.LANGS[lang]}"
            (sdir / f"{stem}.bin").write_bytes(e["data"])
            stats["raw"] += 1
            lines, bad = [], []
            parts = split(e["data"])
            for k, s in enumerate(parts):
                text, b = decode(s)
                bad += b
                lines.append(f"{k}\t{text}")
            (sdir / f"{stem}.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
            stats["txt"] += 1
            stats["strings"] += len(parts)
            nofont = " ".join(f"{c:02X}" for c in sorted(set(bad)))
            rows.append([rid, f"{e['rom']:X}", f"{len(e['data']):X}", name, rsc.LANGS[lang], len(parts),
                         nofont, f"{stem}.bin", f"{stem}.txt"])
    with (sdir / "index.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["id", "rom", "size", "set", "language", "strings", "bytes_outside_font", "raw", "txt"])
        w.writerows(rows)
    return stats
