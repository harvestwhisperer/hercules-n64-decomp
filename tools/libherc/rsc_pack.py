"""Build the resource archive from assets/<ver>/rsc/ (the files and manifest `rsc_split` wrote).

    PYTHONPATH=tools python3 -m libherc.rsc_pack SRC_DIR OUT.bin [--override DIR] [--cache DIR]

Each entry is encoded from its file (codecs.py) and compressed with zlib 1.0.8 (deflate.py).
A dialog with a `logic` file is built from it and its text file (dlgscript.py).
A file (or `rsc.json`) present in the override directory is read instead of the one in SRC_DIR:
a mod commits only the files it changes (overrides/<ver>/rsc/, docs/assets.md).
The cache directory keeps every entry's stream with a hash of what it was encoded from (its
manifest row and files, and the libherc modules), so an unchanged entry is neither encoded
nor compressed again.
Then every model directory gets the listing of the model packed (`model.gfx.c`, gfx.py), when it
changed; the listing is not an input.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

from . import archive, codecs, deflate, dlgscript, gfx


def pack(src: Path, out: Path, cache: Path, override: Path | None = None) -> int:
    def path(name: str) -> Path:
        return override / name if override and (override / name).exists() else src / name

    # the encoders, and the headers dialog scripts take names from: a change invalidates the cache
    tools = hashlib.sha1(b"".join(p.read_bytes() for p in sorted(Path(__file__).parent.glob("*.py")))
                         + b"".join((dlgscript.ROOT / h).read_bytes() for h in dlgscript.HEADERS)).digest()

    def inputs(row: dict) -> bytes:
        """Everything the entry is encoded from: the encoders, its manifest row and its file(s)."""
        h = hashlib.sha1(tools + json.dumps(row, sort_keys=True).encode())
        f = row["file"]
        names = [""]
        if f.endswith("/"):
            names = sorted({p.name for d in (src, override) if d and (d / f).is_dir() for p in (d / f).iterdir()}
                           - {gfx.VIEW})
        for n in names:
            h.update(n.encode() + b"\0" + path(f + n).read_bytes())
        if "logic" in row:
            h.update(path(row["logic"]).read_bytes())
        return h.digest()

    manifest = json.loads(path("rsc.json").read_text())["entries"]
    cache.mkdir(parents=True, exist_ok=True)
    sizes, todo, streams, encoded = [], [], {}, 0
    for k, row in enumerate(manifest):
        if row["id"] != k:
            sys.exit(f"{path('rsc.json')}: entry {k} has id {row['id']}")
        key = inputs(row)
        ckey, cbin, cz = (cache / f"{k:04d}{x}" for x in (".key", ".bin", ".z"))
        if ckey.exists() and cz.exists() and cbin.exists() and ckey.read_bytes() == key:
            sizes.append(int.from_bytes(cbin.read_bytes()[-4:], "big"))
            streams[k] = cz.read_bytes()
            continue
        rtype = codecs.RAW if row["file"].endswith(".bin") else codecs.codec(row["type"])
        try:
            if "logic" in row:
                data = dlgscript.build(path(row["logic"]).read_text(), path(row["file"]).read_text(),
                                       (row["logic"], row["file"]))
            elif row["file"].endswith("/"):
                data = rtype.encode(lambda name: path(row["file"] + name).read_bytes(), row)
            else:
                data = rtype.encode(path(row["file"]).read_bytes(), row)
        except (ValueError, KeyError) as exc:
            sys.exit(f"{path(row['file'])}: {exc!r}")
        encoded += 1
        sizes.append(len(data))
        todo.append((k, key, archive.padded(data), len(data)))
    for (k, key, raw, size), z in zip(todo, deflate.compress_many([t[2] for t in todo])):
        (cache / f"{k:04d}.bin").write_bytes(raw + size.to_bytes(4, "big"))
        (cache / f"{k:04d}.z").write_bytes(z)
        (cache / f"{k:04d}.key").write_bytes(key)
        streams[k] = z

    def data(k: int) -> bytes:
        raw = (cache / f"{k:04d}.bin").read_bytes()
        return raw[:int.from_bytes(raw[-4:], "big")]

    views, problems = gfx.sync(src, manifest, data)
    for problem in problems:
        print(f"warning: {problem}")
    blob = archive.pack(sizes, [streams[k] for k in range(len(manifest))])
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(blob)
    print(f"{out}: {len(manifest)} resources, {encoded} encoded and compressed, {views} {gfx.VIEW} written")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--override", type=Path, help="files here replace those in SRC_DIR")
    ap.add_argument("--cache", type=Path, help="default: OUT's directory / rsc_cache")
    a = ap.parse_args()
    return pack(a.src, a.out, a.cache or a.out.parent / "rsc_cache", a.override)


if __name__ == "__main__":
    raise SystemExit(main())
