#!/usr/bin/env python3
"""Split a code block into TUs in every version's splat config, tus.csv and the atlas.

    tools/tu_split.py <block> <spec>

<block> is a code subsegment name present in the configs (e.g. `game`). <spec> lists the TUs
in order, one per line:

    <tu id> <first function> <status> [notes...]

The first TU must start at the block's first function. A TU starts, in each version, at that
version's atlas address of its first function; a TU whose first function is absent from a
version is absent there. The block's line in each config is replaced by one line per TU, the
block's tus.csv row by one row per TU (ranges filled from the configs), and the `tu` column of
every function inside a TU is set. Run `make all-versions` afterwards.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

VRAM_OFF = 0x7FFFF400


def main() -> int:
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    block, spec_path = sys.argv[1], Path(sys.argv[2])
    spec = []
    for ln in spec_path.read_text().splitlines():
        ln = ln.split("#", 1)[0].strip()
        if ln:
            tu, func, status, *notes = ln.split()
            spec.append((tu, func, status, " ".join(notes)))
    if status_bad := [s for _, _, s, _ in spec if s not in {"coarse", "candidate", "split", "lib"}]:
        sys.exit(f"bad status {status_bad}")

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    by_name = {r["name"]: r for r in rows}
    for _, f, _, _ in spec:
        if f not in by_name:
            sys.exit(f"{f} not in atlas")

    tus = atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)
    old = next((r for r in tus if r["tu"] == block), None)
    if old is None:
        sys.exit(f"{block} not in tus.csv")

    line_re = re.compile(rf"^(\s*)- \[0x([0-9A-Fa-f]+), (asm|c), {re.escape(block)}\](.*)$")
    for ver in atlas.VERSIONS:
        cfg = ROOT / "config" / ver / f"splat.{ver}.yaml"
        text = cfg.read_text().splitlines()
        idx = next((i for i, l in enumerate(text) if line_re.match(l)), None)
        if idx is None:
            if old[ver]:
                sys.exit(f"{cfg}: no subsegment line for {block}")
            continue
        m = line_re.match(text[idx])
        indent, start, kind = m[1], int(m[2], 16), m[3]
        new = []
        for i, (tu, f, _, _) in enumerate(spec):
            a = by_name[f][ver]
            if not a:
                if i == 0:
                    sys.exit(f"{ver}: first TU's function {f} absent")
                continue
            rom = int(a, 16) - VRAM_OFF
            if i == 0 and rom != start:
                sys.exit(f"{ver}: {f} at 0x{rom:X} but {block} starts at 0x{start:X}")
            new.append(f"{indent}- [0x{rom:X}, {kind}, {tu}]")
        roms = [int(l.split("[0x")[1].split(",")[0], 16) for l in new]
        if roms != sorted(roms) or len(set(roms)) != len(roms):
            sys.exit(f"{ver}: TU starts not increasing")
        text[idx:idx + 1] = new
        cfg.write_text("\n".join(text) + "\n")
        print(f"{cfg.relative_to(ROOT)}: {block} -> {len(new)} TUs")

    pos = tus.index(old)
    new_rows = []
    for tu, _, status, notes in spec:
        r = {k: "" for k in atlas.TU_FIELDS}
        r.update(tu=tu, category=old["category"], status=status, notes=notes)
        new_rows.append(r)
    tus[pos:pos + 1] = new_rows
    atlas.write_csv(atlas.TUS, atlas.TU_FIELDS, tus)
    atlas.cmd_tus(fix=True)

    # tu column for functions inside each TU (any version's range decides)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    n = 0
    for r in rows:
        if r["kind"] != "func":
            continue
        for tu, *_ in spec:
            hit = False
            for ver in atlas.VERSIONS:
                if r[ver] and tus[tu][ver]:
                    s, e = (int(x, 16) for x in tus[tu][ver].split("-"))
                    if s <= int(r[ver], 16) - VRAM_OFF < e:
                        hit = True
                        break
            if hit:
                if r["tu"] != tu:
                    r["tu"] = tu
                    n += 1
                break
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
    print(f"atlas: tu set on {n} function row(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
