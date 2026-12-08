"""Write a version's resource archive as one file per resource plus a manifest (`make split`).

    PYTHONPATH=tools python3 -m libherc.rsc_split VERSION [--out DIR]

The splat `rsc` segment (tools/splat_ext/rsc.py) calls `split` with the segment's bytes; the
command line does the same from the ROM. Output, default assets/<ver>/rsc/:

    NNNN_<type>[_<name>].<ext>    resource NNNN as its type's file (codecs.py), or `.bin`
    NNNN_<type>[_<name>]/         or as a directory of files (texture banks)
    <prefix>[_<lang>].dlg         the logic of a dialog prefix's resources, whose files are their
                                  texts (`NNNN_dialog_<prefix>_<lang>.txt`; dlgscript.py)
    NNNN_model_<name>/model.gfx.c the display list the game builds from the model (gfx.py; a
                                  view the build rewrites from what it packs, never read)
    rsc.json                      every entry in archive order: id, type, file, codec parameters
                                  (and `logic`, the logic file of a dialog; `texbank`, the level
                                  texture bank a model's view takes bank textures from)

An entry whose file does not decode back to the same files once encoded is written as `.bin`
instead (the manifest says why). The bytes encoded may differ from the ROM's: the formats write
their padding as zeros where some of the ROM's files hold leftover bytes (`padding_only`).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import re
import shutil
import struct
from pathlib import Path

from . import archive, codecs, dlgscript, gfx, images, models, romdata, strings
from .romdata import rsc


def slug(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")


def contexts(ver: str, datas: list[bytes]) -> tuple[list[str], dict[int, dict], dict[int, str]]:
    """Types, per-entry codec context (dimensions, TLUT) and names of the entries."""
    ents = [dict(index=i, data=d, sha1=hashlib.sha1(d).hexdigest()) for i, d in enumerate(datas)]
    types = [rsc.classify(d)[0] for d in datas]
    ctx: dict[int, dict] = {i: {} for i in range(len(datas))}
    for i, (t, d) in enumerate(zip(types, datas)):
        if t == "ci8":
            ctx[i]["dims"] = rsc.CI8_SIZES[len(d)][:2]
        elif t == "i8":
            side = math.isqrt(len(d))
            ctx[i]["dims"] = (side, side)
    for ci, (tl, _) in images.tlut_pairs(ver, ents, types).items():
        ctx[ci].update(tlut=tl, tlut_data=datas[tl])
    names = images.names(ver, ents)
    for set_name, ids in strings.sets(ver, ents).items():
        for lang, rid in enumerate(ids):
            names[rid] = f"{set_name} {rsc.LANGS[lang]}"
    return types, ctx, names


def texbanks(ver: str, datas: list[bytes], types: list[str]) -> dict[int, int]:
    """Model ID -> the level texture bank its bank textures come from (models.model_textures)."""
    ents = [dict(index=i, data=d) for i, d in enumerate(datas)]
    banks = models.model_banks(ver, ents)
    out = {}
    for i, t in enumerate(types):
        if t != "model":
            continue
        try:
            bank = models.model_textures(ver, ents, types, banks, i, models.parse(datas[i]))[1]
        except (ValueError, IndexError, struct.error):
            continue
        if bank:
            out[i] = int(bank)
    return out


def split(ver: str, blob: bytes, out: Path) -> dict:
    datas = archive.parse(blob)
    types, ctx, names = contexts(ver, datas)
    banks = texbanks(ver, datas, types)
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    manifest, kept_raw, padding_only = [], 0, 0
    for i, (t, d) in enumerate(zip(types, datas)):
        c = codecs.codec(t)
        name = names.get(i, "").removeprefix(f"{t} ")
        stem = f"{i:04d}_{t}" + (f"_{slug(name)}" if name else "")
        row = {"id": i, "type": t}
        try:
            fbytes, params = c.decode(d, ctx[i])
            back = c.encode(fbytes.__getitem__, params) if c.ext == "/" else c.encode(fbytes, params)
            if back != d:
                if c.decode(back, ctx[i])[0] != fbytes:
                    raise ValueError("does not decode back to the same files")
                padding_only += 1
        except (ValueError, KeyError) as exc:
            if c is not codecs.RAW:
                row["raw_because"] = str(exc)
                kept_raw += 1
            c, fbytes, params = codecs.RAW, d, {}
        row["file"] = stem + c.ext
        row.update(params)
        if i in banks and c.ext == "/":
            row["texbank"] = banks[i]
        if c.ext == "/":
            (out / stem).mkdir()
            for name, b in fbytes.items():
                (out / stem / name).write_bytes(b)
        else:
            (out / row["file"]).write_bytes(fbytes)
        manifest.append(row)
    # dialogs: the resources of a prefix as one logic file and a text file per language; a
    # resource the scripts do not rebuild keeps its own file
    prefixes: dict[str, list] = {}
    for row in manifest:
        m = re.fullmatch(r"dialog (\S+) (\S+)", names.get(row["id"], ""))
        if row["type"] == "dialog" and m and not row["file"].endswith(".bin"):
            i = row["id"]
            prefixes.setdefault(m.group(1), []).append((i, m.group(2), row["file"].rsplit(".", 1)[0], datas[i]))
    for prefix, members in prefixes.items():
        files, rows = dlgscript.split_prefix(slug(prefix), members)
        for name, b in files.items():
            (out / name).write_bytes(b)
        for i, fields in rows.items():
            (out / manifest[i]["file"]).unlink()
            manifest[i].update(fields)
    for problem in gfx.sync(out, manifest, datas.__getitem__)[1]:
        print(problem)
    (out / "rsc.json").write_text(json.dumps({"version": ver, "entries": manifest}, indent=1) + "\n")
    return {"entries": len(datas), "converted": sum(1 for r in manifest if not r["file"].endswith(".bin")),
            "kept_raw": kept_raw, "padding_only": padding_only}


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("version", choices=romdata.VERSIONS)
    ap.add_argument("--out", type=Path)
    a = ap.parse_args()
    out = a.out or romdata.ROOT / "assets" / a.version / "rsc"
    s = split(a.version, romdata.segment(a.version, "rsc"), out)
    print(f"{a.version}: {s['entries']} resources, {s['converted']} converted ({s['padding_only']} with zero padding), "
          f"{s['kept_raw']} kept raw")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
