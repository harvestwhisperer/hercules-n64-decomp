#!/usr/bin/env python3
"""Convert an ultra64 JSON report into splat subsegment lines for the libultra range.

Usage: ultra64_to_splat.py <ultra64.json> <start_rom> <end_rom> [--dir lib/ultra]

Only objects tagged libgultra 2.0I (or the 2.0I mtxcatf tail that the database
labels mtxxfmf) are emitted; unmatched gaps become `unk_<rom>` asm subsegments so
the whole range stays covered. Re-run with `ultra64 identify <rom> --align 4
--min-size 8 -f json` output.
"""
import argparse
import json

# Objects the 2.0I build folds into a neighbour (database matched a later SDK's split).
MERGE_INTO_PREVIOUS = {"mtxxfmf.o"}
# Matches on zero runs / non-library bytes.
FALSE_POSITIVES = {"parameters.o"}


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("json")
    ap.add_argument("start", type=lambda s: int(s, 0))
    ap.add_argument("end", type=lambda s: int(s, 0))
    ap.add_argument("--dir", default="lib/ultra")
    args = ap.parse_args()

    segs = json.load(open(args.json))["segments"]
    objs = []
    for s in segs:
        rom = int(s["rom_address"], 16)
        name = s.get("object")
        if not name or name in FALSE_POSITIVES or not (args.start <= rom < args.end):
            continue
        if name in MERGE_INTO_PREVIOUS:
            continue
        objs.append((rom, int(s["size"]), name[:-2] if name.endswith(".o") else name))

    lines = []
    cur = args.start
    for rom, size, name in sorted(objs):
        if rom > cur:
            lines.append((cur, f"{args.dir}/unk_{cur:X}"))
        lines.append((rom, f"{args.dir}/{name}"))
        cur = max(cur, rom + size)
    for rom, name in lines:
        print(f"      - [0x{rom:X}, asm, {name}]")


if __name__ == "__main__":
    main()
