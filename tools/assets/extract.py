#!/usr/bin/env python3
"""Extract assets from a ROM: the original bytes, plus a converted file where a standard format exists.

    python3 tools/assets/extract.py [-v us|pal|p1999|p2000|all] [KIND ...|all] [-o DIR]

Kinds: images, audio, songs, mojo, dialog, strings, models, ska (default all).

Output (default assets/extract/<ver>/, gitignored; not assets/<ver>/, which `make split` empties):
    images/  resource archive images: <id>_<type>[_<name>].bin + .png, texbank/<bank>/<k>_<fmt>.bin + .png,
             index.tsv (dimensions, TLUT used and the evidence for it)
    sound/   bank1..4/{ptr,wave[,fx]}.bin + samples/<n>.aifc + .wav, p1999_extra/ (p1999),
             banks.tsv, <bank>/samples.tsv, <bank>/fx.tsv
    songs/   seq_NN.bin + .mid (libmus song -> Standard MIDI File), bank1.sf2 (the songs' instruments),
             index.tsv, waves.tsv
    mojo/    <id>_mojo_<level>.bin + .json (level layout: objects, actors, positions, parameters), index.tsv
    dialog/  <id>_dialog_<prefix>_<lang>.bin + .txt (dialog script), index.tsv
    strings/ <id>_strings_<set>_<lang>.bin + .txt (UTF-8, one string per line with its index), index.tsv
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
import dialog  # noqa: E402
import images  # noqa: E402
import mojo  # noqa: E402
import models  # noqa: E402
import romdata  # noqa: E402
import ska  # noqa: E402
import songs  # noqa: E402
import strings  # noqa: E402

KINDS = ("images", "audio", "songs", "mojo", "dialog", "strings", "models", "ska")


def run(ver: str, kinds: list[str], out: Path) -> int:
    problems = []
    if "images" in kinds:
        t = time.time()
        s = images.extract(ver, out)
        print(f"{ver} images: {s['raw']} entries raw, {s['png']} PNG; texbank entries {s['texbank_entries']}, "
              f"{s['texbank_png']} PNG ({time.time() - t:.0f}s)")
        problems += s["problems"]
    if "audio" in kinds:
        t = time.time()
        s = audio.extract(ver, out)
        extra = f", {s['extra_banks']} extra banks" if s["extra_banks"] else ""
        print(f"{ver} audio: {s['banks']} banks{extra}, {s['samples']} samples, {s['wav']} WAV, "
              f"{s['effects']} effects ({time.time() - t:.0f}s)")
        problems += s["problems"]
    if "songs" in kinds:
        t = time.time()
        s = songs.extract(ver, out)
        print(f"{ver} songs: {s['raw']} raw, {s['midi']} MIDI, {s['sf2']} SoundFont ({time.time() - t:.0f}s)")
        problems += s["problems"]
    if "mojo" in kinds:
        s = mojo.extract(ver, out)
        print(f"{ver} mojo: {s['raw']} raw, {s['json']} JSON, {s['groups']} object groups")
        problems += s["problems"]
    if "dialog" in kinds:
        s = dialog.extract(ver, out)
        print(f"{ver} dialog: {s['raw']} raw, {s['txt']} text, {s['dialogs']} dialogs")
        problems += s["problems"]
    if "strings" in kinds:
        s = strings.extract(ver, out)
        print(f"{ver} strings: {s['raw']} raw, {s['txt']} text, {s['strings']} strings")
        problems += s["problems"]
    if "models" in kinds:
        t = time.time()
        s = models.extract(ver, out)
        print(f"{ver} models: {s['models']} raw, {s['glb']} glTF, {s['textured']} with all textures "
              f"({time.time() - t:.0f}s)")
        problems += s["problems"]
    if "ska" in kinds:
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
    ap.add_argument("what", nargs="*", metavar="KIND", help=f"{', '.join(KINDS)} or all (default)")
    ap.add_argument("-o", "--out", type=Path, help="output directory (default assets/extract/<ver>)")
    args = ap.parse_args()
    if bad := [k for k in args.what if k not in KINDS + ("all",)]:
        ap.error(f"unknown kind {', '.join(bad)} (choose from {', '.join(KINDS)}, all)")
    kinds = list(KINDS) if not args.what or "all" in args.what else args.what
    vers = romdata.VERSIONS if args.version == "all" else (args.version,)
    problems = 0
    for v in vers:
        out = args.out / v if args.out and len(vers) > 1 else args.out or romdata.ROOT / "assets" / "extract" / v
        problems += run(v, kinds, out)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
