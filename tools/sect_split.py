#!/usr/bin/env python3
"""Cut the merged .rodata, .data and .bss of the main segment into per-TU subsegments, in every config.

    tools/sect_split.py [--check]

A label's TU is its atlas `tu` (set by tools/tu_owner.py); labels without one (unreferenced, or
present only in some versions) take the TU of the label before them. In each version, labels in
address order must form one contiguous run per TU. A run starts at its first label, moved down to
the 16-byte boundary when that label is not aligned (objects start 16-aligned; the bytes before
the first referenced label are the object's unreferenced data).

Subsegment types: `.rodata` for a TU that is a C file (splat migrates each function's .rodata
into its INCLUDE_ASM file, so the C object carries it); `.rodata`/`.data`/`.bss` for a `hasm` TU
(its committed .s holds every section); `databin` for a `textbin` TU (RSP microcode); otherwise
`rodata` (generated asm), and `data`/`bss`
until a TU's .data/.bss is written in C: a `.data`/`.bss` line already in the config for a C TU is
kept. An `ultralib` TU (libultra object from the ultralib archive) gets a `.rodata`/`.data`/`.bss`
piece for each section its object has, at the address of the link layout (tools/ultralib.py), not
from labels. Every existing rodata/data/bss line of the main segment is replaced, so the tool can be
re-run after owners change.

.bss owners come from tools/bss_lib.py (libraries) and tools/tu_owner.py (game code, libsn,
tu_8DA70); labels before the first owned one, if any, form a leading piece named `main`.

A run start moved down to a boundary has no label of its own; splat would name it per version.
The tool adds an atlas row for it (`D_<us vram>`, addresses of every version, the run's TU) and
regenerates symbol_addrs.txt.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
sys.path.insert(0, str(ROOT / "tools"))
import atlas  # noqa: E402
import ultralib  # noqa: E402

VRAM_OFF = 0x7FFFF400
LINE = re.compile(r"^(\s*)- \[0x([0-9A-Fa-f]+), (\.?rodata|\.?data|databin), ([^\]]+)\]\s*$")
BSS_LINE = re.compile(r"^(\s*)- \{ start: 0x([0-9A-Fa-f]+), type: (\.?bss), vram: 0x([0-9A-Fa-f]+), name: ([^ }]+) \}\s*$")
CODE = re.compile(r"^\s*- \[0x[0-9A-Fa-f]+, (c|hasm|asm|textbin|ultralib), ([^\]]+)\]")


BSS_LEAD = "main"  # .bss before the first owned label, if any


def runs(rows: list[dict], kind: str, ver: str) -> list[tuple[int, str, bool]]:
    labs = sorted((int(r[ver], 16), r["tu"]) for r in rows if r["kind"] == kind and r[ver])
    out: list[tuple[int, str]] = []
    seen: set[str] = set()
    cur = None
    if kind == "bss" and not labs[0][1]:
        cur = BSS_LEAD
        out.append((labs[0][0], BSS_LEAD, False))
        seen.add(BSS_LEAD)
    for a, tu in labs:
        tu = tu or cur
        if tu is None:
            sys.exit(f"{ver} {kind}: first label 0x{a:08X} has no TU")
        if tu != cur:
            if tu in seen:
                sys.exit(f"{ver} {kind}: {tu} not contiguous (again at 0x{a:08X})")
            seen.add(tu)
            start = a & ~15
            if out and start <= out[-1][0]:
                sys.exit(f"{ver} {kind}: {tu} at 0x{a:08X} cannot start 16-aligned after {out[-1][1]}")
            out.append((start, tu, start != a))
            cur = tu
    return out


def ultralib_pieces(ver: str) -> dict[str, list[tuple[int, str]]]:
    """Per kind, (vram, TU) of every libultra object section with content, from the link layout."""
    lay, objs = ultralib.layout(ver), ultralib.archive()
    owners = {tu for tu, _ in lay.commons.values()}
    out = {}
    for kind in ("rodata", "data", "bss"):
        out[kind] = [(lay.start[(tu, "." + kind)], tu) for tu in lay.order
                     if (tu, "." + kind) in lay.start and (objs[ultralib.member(tu)].size("." + kind)
                                                          or kind == "bss" and tu in owners)]
    return out


def with_ultralib(rs: list[tuple[int, str, bool]], ul: list[tuple[int, str]], tus: set[str]):
    """Label runs with the libultra objects' pieces in place of their label runs."""
    return sorted([x for x in rs if x[1] not in tus] + [(s, tu, False) for s, tu in ul])


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="report differences, write nothing")
    a = ap.parse_args()

    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    status = 0
    # labels for run starts that fall before the run's first label
    added = 0
    for kind in ("rodata", "data", "bss"):
        starts = {v: {tu: (s, moved) for s, tu, moved in runs(rows, kind, v)} for v in atlas.VERSIONS}
        for tu, (s, moved) in starts["us"].items():
            if not moved or tu.startswith("lib/libultra/"):  # libultra pieces come from the layout
                continue
            addr = {v: starts[v][tu][0] for v in atlas.VERSIONS if tu in starts[v]}
            taken = any(r[v] and int(r[v], 16) == x for r in rows for v, x in addr.items())
            if taken:
                continue
            row = {k: "" for k in atlas.SYM_FIELDS}
            row.update(name=f"D_{s:08X}", kind=kind, tu=tu, status="auto",
                       notes="object start before the first referenced label",
                       **{v: f"{x:08X}" for v, x in addr.items()})
            if a.check:
                print(f"missing atlas row {row['name']} ({kind} start of {tu})")
                status = 1
            else:
                rows.append(row)
                added += 1
    if added:
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, sorted(rows, key=atlas.sort_key))
        atlas.cmd_gen()
        print(f"atlas: {added} object-start label(s) added")
    for ver in atlas.VERSIONS:
        cfg = ROOT / "config" / ver / f"splat.{ver}.yaml"
        lines = cfg.read_text().splitlines()
        c_tus = {m[2] for l in lines if (m := CODE.match(l)) and m[1] == "c"}
        hasm_tus = {m[2] for l in lines if (m := CODE.match(l)) and m[1] == "hasm"}
        bin_tus = {m[2] for l in lines if (m := CODE.match(l)) and m[1] == "textbin"}
        ul_tus = {m[2] for l in lines if (m := CODE.match(l)) and m[1] == "ultralib"}
        ul = ultralib_pieces(ver)
        new_text: list[str] = []
        pending = {}
        for kind in ("rodata", "data"):
            idx = [i for i, l in enumerate(lines) if (m := LINE.match(l)) and m[3].lstrip(".").replace("databin", "data") == kind]
            if not idx:
                sys.exit(f"{cfg}: no {kind} subsegment")
            indent = LINE.match(lines[idx[0]])[1]
            first = int(LINE.match(lines[idx[0]])[2], 16)
            rs = with_ultralib(runs(rows, kind, ver), ul[kind], ul_tus)
            if rs[0][0] - VRAM_OFF != first:
                sys.exit(f"{ver} {kind}: first run at 0x{rs[0][0] - VRAM_OFF:X}, config at 0x{first:X}")
            dotted = {m[4] for i in idx if (m := LINE.match(lines[i])) and m[3] == "." + kind}
            out = []
            for start, tu, _ in rs:
                if tu in bin_tus:
                    typ = kind + "bin"  # RSP microcode data, kept as a binary like its text
                elif tu in hasm_tus or tu in ul_tus:
                    typ = "." + kind  # the committed .s holds all its sections
                elif tu in c_tus and (kind == "rodata" or tu in dotted):
                    typ = "." + kind  # .data once written in C
                else:
                    typ = kind
                out.append(f"{indent}- [0x{start - VRAM_OFF:X}, {typ}, {tu}]")
            pending[kind] = (idx, out)
        idx = [i for i, l in enumerate(lines) if BSS_LINE.match(l)]
        if not idx:
            sys.exit(f"{cfg}: no bss subsegment")
        m0 = BSS_LINE.match(lines[idx[0]])
        indent, rom = m0[1], m0[2]
        dotted = {m[5] for i in idx if (m := BSS_LINE.match(lines[i])) and m[3] == ".bss"}
        out = []
        for start, tu, _ in with_ultralib(runs(rows, "bss", ver), ul["bss"], ul_tus):
            typ = ".bss" if tu in hasm_tus or tu in ul_tus or (tu in c_tus and tu in dotted) else "bss"
            out.append(f"{indent}- {{ start: 0x{rom}, type: {typ}, vram: 0x{start:08X}, name: {tu} }}")
        pending["bss"] = (idx, out)
        # replace from the bottom so indices stay valid
        for kind in sorted(pending, key=lambda k: -pending[k][0][0]):
            idx, out = pending[kind]
            if idx != list(range(idx[0], idx[-1] + 1)):
                sys.exit(f"{cfg}: {kind} lines are not consecutive")
            lines[idx[0]:idx[-1] + 1] = out
        new_text = "\n".join(lines) + "\n"
        if new_text != cfg.read_text():
            if a.check:
                print(f"{cfg.relative_to(ROOT)}: out of date")
                status = 1
            else:
                cfg.write_text(new_text)
                print(f"{cfg.relative_to(ROOT)}: rodata {len(pending['rodata'][1])}, data {len(pending['data'][1])}, "
                      f"bss {len(pending['bss'][1])} pieces")
    return status


if __name__ == "__main__":
    sys.exit(main())
