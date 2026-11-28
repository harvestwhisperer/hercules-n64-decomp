#!/usr/bin/env python3
"""Extract assets from a ROM: the original bytes, plus a converted file where a standard format exists.

    python3 tools/assets/extract.py [-v us|pal|p1999|p2000|all] [images|audio|models|ska|all] [-o DIR]

Output (default assets/extract/<ver>/, gitignored; not assets/<ver>/, which `make split` empties):
    images/  resource archive images: <id>_<type>[_<name>].bin + .png, texbank/<bank>/<k>_<fmt>.bin + .png,
             index.tsv (dimensions, TLUT used and the evidence for it)
    sound/   bank1..4/{ptr,wave[,fx]}.bin + samples/<n>.aifc + .wav, seq/seq_NN.bin, p1999_extra/ (p1999),
             banks.tsv, <bank>/samples.tsv, <bank>/fx.tsv
    models/  model resources: <id>_model[_<name>].bin + .glb (glTF 2.0 with textures, node hierarchy, skin), index.tsv
    ska/     animations: <id>_ska.bin + .json (per-frame node poses), <model>_model_anims.glb (the model with
             its animations), index.tsv (model each animation plays on, and the evidence)
ROM offsets come from config/<ver>/splat.<ver>.yaml and atlas/symbols.csv. Details: docs/assets.md.
"""
from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import audio  # noqa: E402
import images  # noqa: E402
import models  # noqa: E402
import romdata  # noqa: E402
import ska  # noqa: E402


def run(ver: str, what: str, out: Path) -> int:
    problems = []
    if what in ("images", "all"):
        t = time.time()
        s = images.extract(ver, out)
        print(f"{ver} images: {s['raw']} entries raw, {s['png']} PNG; texbank entries {s['texbank_entries']}, "
              f"{s['texbank_png']} PNG ({time.time() - t:.0f}s)")
        problems += s["problems"]
    if what in ("audio", "all"):
        t = time.time()
        s = audio.extract(ver, out)
        extra = f", {s['extra_banks']} extra banks" if s["extra_banks"] else ""
        print(f"{ver} audio: {s['banks']} banks{extra}, {s['samples']} samples, {s['wav']} WAV, "
              f"{s['effects']} effects, {s['songs']} songs ({time.time() - t:.0f}s)")
        problems += s["problems"]
    if what in ("models", "all"):
        t = time.time()
        s = models.extract(ver, out)
        print(f"{ver} models: {s['models']} raw, {s['glb']} glTF, {s['textured']} with all textures "
              f"({time.time() - t:.0f}s)")
        problems += s["problems"]
    if what in ("ska", "all"):
        t = time.time()
        s = ska.extract(ver, out)
        print(f"{ver} ska: {s['ska']} raw, {s['json']} JSON, {s['with_model']} on a known model, "
              f"{s['glb']} model glTF with animations ({time.time() - t:.0f}s)")
        problems += s["problems"]
    for p in problems:
        print(f"  {ver}: {p}")
    return len(problems)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", "--version", default="us", choices=list(romdata.VERSIONS) + ["all"])
    ap.add_argument("what", nargs="?", default="all", choices=["images", "audio", "models", "ska", "all"])
    ap.add_argument("-o", "--out", type=Path, help="output directory (default assets/extract/<ver>)")
    args = ap.parse_args()
    vers = romdata.VERSIONS if args.version == "all" else (args.version,)
    bad = 0
    for v in vers:
        out = args.out / v if args.out and len(vers) > 1 else args.out or romdata.ROOT / "assets" / "extract" / v
        bad += run(v, args.what, out)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
