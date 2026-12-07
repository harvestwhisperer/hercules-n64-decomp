#!/usr/bin/env python3
"""Write the GNU ld script of the ROM from the preprocessed spec file.

    tools/mkldscript.py SPEC OUT.ld [--objects]

The spec (`spec` at the repo root, run through cpp by the Makefile with the version macro and
$(BUILD_DIR)/$(VERSION) substituted) lists the ROM's segments in order, in the syntax of makerom
specs as zeldaret's `mkldscript` reads them:

    beginseg
        name "main"
        after "entry"                 VMA: the end of that segment, 16-aligned (or `address 0x...`)
        order .rodata .text .data     section classes, each merged over every object in this order
        romalign 16                   align the ROM position (and VMA) after the segment
        include "$(BUILD_DIR)/x.o"    every section of x.o, at its place in each class
        includesection .rodata "y.o"  only y.o's .rodata here; a later `include "y.o"` skips it
        pad 0x10                      that many zero bytes here, in every class (shift tests)
    endseg

A segment without `order` takes `.text .data .rodata`. A code segment's .bss (with COMMON) follows
it as a NOLOAD section. Every input section starts 16-aligned (the SN linker aligned each object's
pieces so), and each class ends 16-aligned. The symbols are the splat-style names the C and asm
use: <seg>_ROM_START/_ROM_END, <seg>_VRAM/_VRAM_END, <seg>_<CLASS>_START/_END/_SIZE, and
<seg>_BSS_START/_END/_SIZE.

With --objects the tool prints the objects the spec includes, one per line, for the Makefile.
"""
from __future__ import annotations

import argparse
import re
import shlex
import sys
from dataclasses import dataclass, field
from pathlib import Path

LOADED = (".text", ".data", ".rodata")
CLASS_NAME = {".text": "TEXT", ".data": "DATA", ".rodata": "RODATA"}


@dataclass
class Segment:
    name: str = ""
    address: int | None = None
    after: str | None = None
    romalign: int = 0
    order: list[str] = field(default_factory=lambda: list(LOADED))
    items: list[tuple] = field(default_factory=list)  # ("include", path) | ("section", cls, path) | ("pad", n)

    def objects(self) -> list[str]:
        out = []
        for it in self.items:
            p = it[-1] if it[0] != "pad" else None
            if p and p not in out:
                out.append(p)
        return out


def parse(text: str) -> list[Segment]:
    segs: list[Segment] = []
    cur: Segment | None = None
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split("//")[0].strip()
        if not line or line.startswith("#"):
            continue
        tok = shlex.split(line)
        kw, args = tok[0], tok[1:]
        if kw == "beginseg":
            if cur is not None:
                sys.exit(f"spec:{n}: beginseg inside a segment")
            cur = Segment()
            continue
        if cur is None:
            sys.exit(f"spec:{n}: `{kw}` outside a segment")
        if kw == "endseg":
            if not cur.name:
                sys.exit(f"spec:{n}: segment without a name")
            segs.append(cur)
            cur = None
        elif kw == "name":
            cur.name = args[0]
        elif kw == "address":
            cur.address = int(args[0], 0)
        elif kw == "after":
            cur.after = args[0]
        elif kw == "romalign":
            cur.romalign = int(args[0], 0)
        elif kw == "order":
            if any(a not in LOADED for a in args):
                sys.exit(f"spec:{n}: order takes {' '.join(LOADED)}")
            cur.order = args
        elif kw == "include":
            cur.items.append(("include", args[0]))
        elif kw == "includesection":
            if args[0] not in LOADED + (".bss",):
                sys.exit(f"spec:{n}: includesection takes a class of {LOADED + ('.bss',)}")
            cur.items.append(("section", args[0], args[1]))
        elif kw == "pad":
            cur.items.append(("pad", int(args[0], 0)))
        else:
            sys.exit(f"spec:{n}: unknown statement `{kw}`")
    if cur is not None:
        sys.exit("spec: missing endseg")
    names = [s.name for s in segs]
    for s in segs:
        if s.after and s.after not in names[:names.index(s.name)]:
            sys.exit(f"spec: segment {s.name} is after {s.after}, which does not precede it")
    return segs


def class_inputs(seg: Segment, cls: str) -> list[str]:
    """The input-section lines of one class, in spec order."""
    pinned = {it[2] for it in seg.items if it[0] == "section" and it[1] == cls}
    out = []
    for it in seg.items:
        if it[0] == "pad":
            out.append(f"        . += 0x{it[1]:X};")
        elif it[0] == "section" and it[1] == cls:
            out.append(f"        {it[2]}({sections(cls)});")
        elif it[0] == "include" and it[1] not in pinned:
            out.append(f"        {it[1]}({sections(cls)});")
    return out


def sections(cls: str) -> str:
    return ".bss COMMON .scommon" if cls == ".bss" else cls


def write(segs: list[Segment]) -> str:
    o = ["SECTIONS", "{", "    __romPos = 0;"]
    for s in segs:
        n = s.name
        if s.address is not None:
            vma = f"0x{s.address:08X}"
        elif s.after:
            vma = f"ALIGN({s.after}_VRAM_END, 16)"
        else:
            vma = ""
        o += [f"    {n}_ROM_START = __romPos;",
              f"    {n}_VRAM = ADDR(.{n});",
              f"    .{n} {vma} : AT({n}_ROM_START) SUBALIGN(16)".replace("  :", " :"),
              "    {",
              "        FILL(0x00000000);"]
        for cls in s.order:
            c = CLASS_NAME[cls]
            o.append(f"        {n}_{c}_START = .;")
            o += class_inputs(s, cls)
            o += ["        . = ALIGN(., 16);",
                  f"        {n}_{c}_END = .;",
                  f"        {n}_{c}_SIZE = ABSOLUTE({n}_{c}_END - {n}_{c}_START);"]
        o.append("    }")
        o += [f"    {n}_bss_VRAM = ADDR(.{n}_bss);",
              f"    .{n}_bss (NOLOAD) : SUBALIGN(16)",
              "    {",
              f"        {n}_BSS_START = .;"]
        o += class_inputs(s, ".bss")
        o += ["        . = ALIGN(., 16);",
              f"        {n}_BSS_END = .;",
              f"        {n}_BSS_SIZE = ABSOLUTE({n}_BSS_END - {n}_BSS_START);",
              "    }",
              f"    __romPos += SIZEOF(.{n});"]
        if s.romalign:
            o += [f"    __romPos = ALIGN(__romPos, {s.romalign});", f"    . = ALIGN(., {s.romalign});"]
        o += [f"    {n}_ROM_END = __romPos;", f"    {n}_VRAM_END = .;", ""]
    o += ["    /DISCARD/ :", "    {", "        *(*);", "    }", "}", ""]
    return "\n".join(o)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("spec", type=Path)
    ap.add_argument("out", type=Path, nargs="?")
    ap.add_argument("--objects", action="store_true", help="print the included objects instead")
    a = ap.parse_args()
    segs = parse(a.spec.read_text())
    if a.objects:
        seen = []
        for s in segs:
            seen += [x for x in s.objects() if x not in seen]
        print("\n".join(seen))
        return 0
    if a.out is None:
        ap.error("OUT.ld is required")
    text = write(segs)
    if not a.out.exists() or a.out.read_text() != text:
        a.out.parent.mkdir(parents=True, exist_ok=True)
        a.out.write_text(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
