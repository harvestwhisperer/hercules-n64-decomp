"""Build the resource archive from assets/<ver>/rsc/ (the files and manifest `rsc_split` wrote).

    PYTHONPATH=tools python3 -m libherc.rsc_pack SRC_DIR OUT.bin [--cache DIR]

Each entry is encoded from its file (codecs.py) and compressed with zlib 1.0.8 (deflate.py).
The cache directory keeps every entry's data and stream, so an unchanged entry is not
compressed again.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from . import archive, codecs, deflate


def pack(src: Path, out: Path, cache: Path) -> int:
    manifest = json.loads((src / "rsc.json").read_text())["entries"]
    cache.mkdir(parents=True, exist_ok=True)
    sizes, todo, streams = [], [], {}
    for k, row in enumerate(manifest):
        if row["id"] != k:
            sys.exit(f"{src}/rsc.json: entry {k} has id {row['id']}")
        rtype = codecs.RAW if row["file"].endswith(".bin") else codecs.codec(row["type"])
        try:
            data = rtype.encode((src / row["file"]).read_bytes(), row)
        except ValueError as exc:
            sys.exit(f"{src / row['file']}: {exc}")
        sizes.append(len(data))
        raw = archive.padded(data)
        cbin, cz = cache / f"{k:04d}.bin", cache / f"{k:04d}.z"
        if cz.exists() and cbin.exists() and cbin.read_bytes() == raw:
            streams[k] = cz.read_bytes()
        else:
            todo.append((k, raw))
    for (k, raw), z in zip(todo, deflate.compress_many([raw for _, raw in todo])):
        (cache / f"{k:04d}.bin").write_bytes(raw)
        (cache / f"{k:04d}.z").write_bytes(z)
        streams[k] = z
    blob = archive.pack(sizes, [streams[k] for k in range(len(manifest))])
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(blob)
    print(f"{out}: {len(manifest)} resources, {len(todo)} compressed")
    return 0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("src", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--cache", type=Path, help="default: OUT's directory / rsc_cache")
    a = ap.parse_args()
    return pack(a.src, a.out, a.cache or a.out.parent / "rsc_cache")


if __name__ == "__main__":
    raise SystemExit(main())
