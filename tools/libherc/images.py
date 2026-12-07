"""Images from the resource archive: `image`, `ci8` (+ its `tlut`), `tlut`, `i8` and `texbank`.

Every entry is written raw (`.bin`, the inflated resource) and converted to PNG with n64img.
Formats and evidence: docs/resources.md; how to run and what is written: docs/assets.md.
"""
from __future__ import annotations

import csv
import difflib
import re
import struct
from pathlib import Path

import png
from n64img import image as n64

from . import romdata
from .romdata import rsc


# --- which TLUT goes with which CI8 -----------------------------------------------------------

# CI8 (us resource ID) -> TLUT (us ID) where the TLUT is not the nearest `tlut` entry before the
# CI8. Mapped to the other versions by aligning their archives with us by content.
TLUT_US = {
    1672: 874, 2116: 874,  # save.c: dev and legal pictures share RES_MENU_TLUT (0x36A) of the menu
    1993: 1994,            # dialog.c Dialog_Update: dialog box 0x7C9 drawn with TLUT 0x7CA
    414: 412,              # pause.c: arrows 0x19D/0x19E with TLUT 0x19C
    # gIconTable indices 15-21 (us 367-374 without 372) share TLUT 372 (func_8000AA30)
    367: 372, 368: 372, 369: 372, 370: 372, 371: 372, 373: 372, 374: 372,
}
STORY_TLUT_US = 874  # StoryPicture_Draw draws every gStoryPictureIds picture with TLUT 874


def us_map(ver: str, ents: list[dict]) -> dict[int, int]:
    """us resource ID -> ID in `ver` (identical content, or same position in a same-sized changed run)."""
    if ver == "us":
        return {e["index"]: e["index"] for e in ents}
    us = romdata.rsc_entries("us")
    sm = difflib.SequenceMatcher(None, [e["sha1"] for e in us], [e["sha1"] for e in ents], autojunk=False)
    out = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal" or (tag == "replace" and i2 - i1 == j2 - j1):
            out.update(zip(range(i1, i2), range(j1, j2)))
    return out


def table(ver: str, sym: str, n: int) -> list[int]:
    o = romdata.sym_rom(sym, ver)
    return [] if o is None else list(struct.unpack_from(f">{n}i", romdata.rom(ver), o))


def tlut_pairs(ver: str, ents: list[dict], types: list[str]) -> dict[int, tuple[int, str]]:
    """CI8 ID -> (TLUT ID, evidence)."""
    m = us_map(ver, ents)
    pairs: dict[int, tuple[int, str]] = {}
    for ci, tl in TLUT_US.items():
        if ci in m and tl in m:
            pairs[m[ci]] = (m[tl], f"code (us {ci} -> {tl})")
    if STORY_TLUT_US in m:
        for rid in table(ver, "gStoryPictureIds", 41):
            pairs[rid] = (m[STORY_TLUT_US], "StoryPicture_Draw")
    for rid, tid in zip(table(ver, "gDialogFaceIds", 30), table(ver, "gDialogFaceTlutIds", 30)):
        pairs[rid] = (tid, "gDialogFaceTlutIds")
    for i, t in enumerate(types):
        if t != "ci8":
            continue
        if i in pairs and types[pairs[i][0]] == "tlut":
            continue
        j = i - 1
        while j >= 0 and types[j] == "ci8":
            j -= 1
        if j >= 0 and types[j] == "tlut":
            pairs[i] = (j, "nearest tlut before")
        else:
            pairs.pop(i, None)
    return pairs


def names(ver: str, ents: list[dict]) -> dict[int, str]:
    out = rsc.names(ver, ents)
    for k, rid in enumerate(table(ver, "gStoryPictureIds", 41)):
        out.setdefault(rid, f"story picture {k:02d}")
    for k, (rid, tid) in enumerate(zip(table(ver, "gDialogFaceIds", 30), table(ver, "gDialogFaceTlutIds", 30))):
        out.setdefault(rid, f"face {k:02d}")
        out.setdefault(tid, f"face {k:02d} tlut")
    return out


def slug(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")


# --- conversion -------------------------------------------------------------------------------

def palette(tlut: bytes) -> list[tuple[int, int, int, int]]:
    img = n64.CI8(b"", 0, 0)
    img.set_palette(tlut)
    return img.palette


def write_png(path: Path, img: n64.Image) -> None:
    img.write(path)


def ci_png(path: Path, texels: bytes, w: int, h: int, tlut: bytes, bits: int) -> int:
    """Indexed PNG; returns the number of texels whose index is past the TLUT (drawn as black)."""
    img = (n64.CI8 if bits == 8 else n64.CI4)(texels, w, h)
    img.set_palette(tlut)
    idx = img.parse()
    over = sum(1 for b in idx if b >= len(img.palette))
    if over:
        img.palette += [(0, 0, 0, 255)] * (max(idx) + 1 - len(img.palette))
    with path.open("wb") as fh:
        png.Writer(w, h, palette=img.palette, bitdepth=8).write_array(fh, idx)
    return over


def tlut_png(path: Path, tlut: bytes, scale: int = 8) -> None:
    """Swatch: the 16x16 colors (row-major), `scale` pixels each."""
    pal = palette(tlut)
    n = len(pal)
    cols = 16
    rows = (n + cols - 1) // cols
    px = bytearray()
    for r in range(rows * scale):
        for c in range(cols * scale):
            k = (r // scale) * cols + c // scale
            px += bytes(pal[k] if k < n else (0, 0, 0, 0))
    with path.open("wb") as fh:
        png.Writer(cols * scale, rows * scale, alpha=True, greyscale=False).write_array(fh, px)


# texbank entry formats (model.c, F3DEX command 6 / TexBank_Get): 1 CI4 and 3 CI8 with a TLUT of
# byte 4 + 1 colors (padded to a multiple of 4) before the texels; 4 RGBA16; 5 RGBA32.
TEXBANK_FMT = {1: ("ci4", 4), 3: ("ci8", 8), 4: ("rgba16", 16), 5: ("rgba32", 32)}


def texbank(d: bytes, outdir: Path, stem: str) -> tuple[int, int, list[str]]:
    """Writes each entry as <stem>/<k>_<fmt>.{bin,png}; returns (entries, converted, problems)."""
    n = struct.unpack_from(">I", d, 0)[0]
    offs = [struct.unpack_from(">I", d, 4 + 4 * k)[0] for k in range(n)] + [len(d)]
    sub = outdir / stem
    sub.mkdir(parents=True, exist_ok=True)
    rows, problems, conv = [], [], 0
    for k in range(n):
        o, end = offs[k], offs[k + 1]
        ent = d[o:end]
        f, flags, lw, lh, tc = ent[:5]
        w, h = 1 << lw, 1 << lh
        name, bits = TEXBANK_FMT.get(f, (f"fmt{f}", 0))
        (sub / f"{k:03d}_{name}.bin").write_bytes(ent)
        tl_n = (tc + 1 + 3) & ~3 if f in (1, 3) else 0
        tex = 8 + 2 * tl_n
        need = tex + w * h * bits // 8
        note = ""
        if not bits:
            note = "unknown format"
        elif need > len(ent):
            note = f"needs 0x{need:X} bytes, has 0x{len(ent):X}"
        else:
            p = sub / f"{k:03d}_{name}.png"
            texels = ent[tex:need]
            if f in (1, 3):
                over = ci_png(p, texels, w, h, ent[8:8 + 2 * (tc + 1)], bits)
                if over:
                    note = f"{over} texels past the {tc + 1}-color TLUT"
            else:
                write_png(p, (n64.RGBA16 if f == 4 else n64.RGBA32)(texels, w, h))
            conv += 1
        if note:
            problems.append(f"{stem}/{k}: {note}")
        rows.append([k, f"{o:X}", name, f"{w}x{h}", flags, tc + 1 if f in (1, 3) else "", note])
    with (sub / "index.tsv").open("w", newline="") as fh:
        wr = csv.writer(fh, delimiter="\t", lineterminator="\n")
        wr.writerow(["entry", "offset", "format", "size", "flags", "tlut_colors", "note"])
        wr.writerows(rows)
    return n, conv, problems


# --- driver -----------------------------------------------------------------------------------

def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    cls = [rsc.classify(e["data"]) for e in ents]
    types = [t for t, _ in cls]
    nm = names(ver, ents)
    pairs = tlut_pairs(ver, ents, types)
    imgdir = out / "images"
    imgdir.mkdir(parents=True, exist_ok=True)
    stats = {"raw": 0, "png": 0, "texbank_entries": 0, "texbank_png": 0, "problems": []}
    rows = []
    for e, (t, det) in zip(ents, cls):
        if t not in ("image", "ci8", "tlut", "i8", "texbank"):
            continue
        i, d = e["index"], e["data"]
        stem = f"{i:04d}_{t}" + (f"_{slug(nm[i])}" if i in nm else "")
        (imgdir / f"{stem}.bin").write_bytes(d)
        stats["raw"] += 1
        size, tlut, ev, note = "", "", "", ""
        p = imgdir / f"{stem}.png"
        if t == "image":
            w, h, bpp, _ = struct.unpack_from(">4I", d, 0)
            assert len(d) == 0x10 + w * h * bpp // 8, (i, w, h, bpp)
            write_png(p, (n64.RGBA16 if bpp == 16 else n64.RGBA32)(d[0x10:], w, h))
            size, fmt = f"{w}x{h}", f"rgba{bpp}"
        elif t == "ci8":
            w, h, use = rsc.CI8_SIZES[len(d)]
            assert len(d) == w * h, (i, w, h)
            size, fmt, note = f"{w}x{h}", "ci8", use
            if i in pairs:
                tlut, ev = pairs[i]
                ci_png(p, d, w, h, ents[tlut]["data"], 8)
            else:
                stats["problems"].append(f"{i}: ci8 without a TLUT")
                p = None
        elif t == "i8":
            w = h = int(len(d) ** 0.5)
            assert w * h == len(d), i
            write_png(p, n64.I8(d, w, h))
            size, fmt = f"{w}x{h}", "i8"
        elif t == "tlut":
            tlut_png(p, d)
            size, fmt = "256", "rgba16"
        else:  # texbank
            n, conv, probs = texbank(d, imgdir / "texbank", stem)
            stats["texbank_entries"] += n
            stats["texbank_png"] += conv
            stats["problems"] += probs
            size, fmt, p = f"{n} entries", "texbank", None
            note = f"entries in texbank/{stem}/"
        if p is not None:
            stats["png"] += 1
        rows.append([i, f"{e['rom']:X}", f"{len(d):X}", t, nm.get(i, ""), fmt, size, tlut, ev, note,
                     f"{stem}.bin", f"{stem}.png" if p else ""])
    with (imgdir / "index.tsv").open("w", newline="") as fh:
        wr = csv.writer(fh, delimiter="\t", lineterminator="\n")
        wr.writerow(["id", "rom", "size", "type", "name", "format", "dims", "tlut", "tlut_evidence", "note",
                     "raw", "png"])
        wr.writerows(rows)
    return stats
