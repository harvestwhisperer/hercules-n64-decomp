#!/usr/bin/env python3
"""libultra objects from ultralib's libgultra 2.0I archive: link layout, ROM check, atlas, build.

    tools/ultralib.py check [-v VER|all]   layout vs the ROM (relocations), per object and symbol
    tools/ultralib.py apply [--dry-run]     name the atlas rows of every object symbol (all versions)
    tools/ultralib.py objs VER              the objects the build links, build/VER/<tu>.o, and
                                            build/VER/lib/libultra/labels.ld (Makefile)
    tools/ultralib.py modern VER OUT        the same objects from the archive modern GCC built
                                            (make MODERN_GCC=1), as they are, into OUT/<tu>.o

The archive is ultralib/build/I/libgultra/libgultra.a (tools/setup/setup_ultralib.sh). The configs
list the objects as `ultralib` segments in link order (data-only objects as zero-length ones).

Layout: each section class (.rodata, .data, .bss) holds the objects' sections in link order, each
at its section alignment, from the address of the first libultra piece of that class in the
config. In .bss an object's statics are followed by the commons it owns: the SN linker put a
common in the first object that declares it, in its own order and alignment (at most 8), and
even overlapping (__osProfileListEnd lies inside __osBaseTimer). GNU ld cannot reproduce that,
so `objs` links each archive member with a .bss block, right after the statics, that defines each
common the atlas gives that TU (kind bss, scope global) at its atlas address. splat counts every
label inside a libultra piece as defined (as the INCLUDE_ASM files of a C TU would define it);
labels.ld gives the address of each atlas label in libultra that no object exports, so asm
elsewhere that splat writes with one of them (a constant that equals its address) still links.

The ROM is the check: every relocation of an object's code, data or rodata resolves to an address
in the ROM (the objects match the ROM outside the relocated fields), which gives the address of
each referenced symbol and section. `check` compares them with the layout; `apply` writes every
object symbol with an address (statics, globals, commons) into the atlas: the row at its address is
renamed to the source name (journaled, status lib) or a row is added, and size, tu and scope are
set. Function-local statics (`retrace.4`) and statics whose name another object also uses get the
object prefix (`vimgr_retrace`), as tools/bss_lib.py names them.
"""
from __future__ import annotations

import argparse
import collections
import re
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from functools import cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

ARCHIVE = ROOT / "ultralib/build/I/libgultra/libgultra.a"
MODERN_ARCHIVE = ROOT / "ultralib/build/modern/I/libgultra/libgultra.a"
VRAM_OFF = 0x7FFFF400
ROMS = {"us": "baserom.z64", "p1999": "prototype-1999.z64", "p2000": "prototype-2000.z64", "pal": "baserom-pal.z64"}
CLASSES = (".rodata", ".data", ".bss")
SEG = re.compile(r"^\s*- \[0x([0-9A-Fa-f]+), ultralib, (lib/libultra/[\w/]+)\]")
PIECE = re.compile(r"^\s*- \[0x([0-9A-Fa-f]+), (\.?rodata|\.?data), (lib/libultra/[\w/]+)\]")
BSS_PIECE = re.compile(r"^\s*- \{ start: 0x[0-9A-Fa-f]+, type: \.?bss, vram: 0x([0-9A-Fa-f]+), name: (lib/libultra/[\w/]+) \}")
R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16 = 2, 4, 5, 6
SHN_COMMON, SHN_MIPS_SCOMMON, SHN_ABS = 0xFFF2, 0xFF03, 0xFFF1


# ------------------------------------------------------------------------------ objects
@dataclass
class Sym:
    name: str
    sect: str  # section name, "COM" or "ABS"
    value: int  # offset in sect (COM: alignment)
    size: int
    glob: bool  # global or weak
    kind: str  # FUNC, OBJECT, NOTYPE, SECTION
    weak: bool = False


@dataclass
class Obj:
    member: str
    sects: dict[str, tuple[int, int]]  # name -> (size, alignment): .text, .rodata, .data, .bss
    data: dict[str, bytes]
    syms: list[Sym]
    rels: dict[str, list[tuple[int, int, Sym]]]  # section -> (offset, type, symbol)

    def size(self, sect: str) -> int:
        return self.sects.get(sect, (0, 1))[0]

    def align(self, sect: str) -> int:
        return max(self.sects.get(sect, (0, 1))[1], 1)

    def commons(self) -> list[Sym]:
        return [s for s in self.syms if s.sect == "COM"]


def parse_elf(blob: bytes, member: str) -> Obj:
    shoff, = struct.unpack_from(">I", blob, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", blob, 0x2E)
    sh = [struct.unpack_from(">IIIIIIIIII", blob, shoff + i * shentsize) for i in range(shnum)]
    names = sh[shstrndx]

    def cstr(off):
        return blob[off:blob.index(b"\0", off)].decode()

    sname = [cstr(names[4] + s[0]) for s in sh]
    sects, data = {}, {}
    for i, s in enumerate(sh):
        if sname[i] in (".text", *CLASSES):  # by name: old GCC emits .rodata without SHF_ALLOC
            sects[sname[i]] = (s[5], s[8])
            if s[1] != 8:  # not NOBITS
                data[sname[i]] = blob[s[4]:s[4] + s[5]]
    symtab = next(i for i, s in enumerate(sh) if s[1] == 2)
    strtab = sh[sh[symtab][6]][4]
    syms = []
    for k in range(sh[symtab][5] // 16):
        nm, val, size, info, _, shndx = struct.unpack_from(">IIIBBH", blob, sh[symtab][4] + 16 * k)
        typ = ("NOTYPE", "OBJECT", "FUNC", "SECTION", "FILE").__getitem__(info & 0xF) if info & 0xF < 5 else "OTHER"
        if shndx in (SHN_COMMON, SHN_MIPS_SCOMMON):
            sect = "COM"
        elif shndx == SHN_ABS:
            sect = "ABS"
        elif shndx == 0:
            sect = "UND"
        else:
            sect = sname[shndx] if shndx < len(sname) else "?"
        name = cstr(strtab + nm) if typ != "SECTION" else sect
        syms.append(Sym(name, sect, val, size, info >> 4 != 0, typ, info >> 4 == 2))
    rels = {}
    for i, s in enumerate(sh):
        if s[1] == 9:  # SHT_REL
            target = sname[s[7]]
            rels[target] = [(o, r & 0xFF, syms[r >> 8]) for o, r in
                            (struct.unpack_from(">II", blob, s[4] + 8 * k) for k in range(s[5] // 8))]
    return Obj(member, sects, data, syms, rels)


@cache
def members(path: Path = ARCHIVE) -> dict[str, bytes]:
    """Archive member name -> its bytes."""
    blob = path.read_bytes()
    pos, longnames, out = 8, b"", {}
    while pos < len(blob):
        name, size = blob[pos:pos + 16].decode().strip(), int(blob[pos + 48:pos + 58])
        body = blob[pos + 60:pos + 60 + size]
        if name == "//":
            longnames = body
        elif name not in ("/", "/SYM64/"):
            if name.startswith("/"):
                off = int(name[1:])
                name = longnames[off:longnames.index(b"/\n", off)].decode()
            out.setdefault(name.rstrip("/"), body)
        pos += 60 + size + (size & 1)
    return out


@cache
def archive() -> dict[str, Obj]:
    if not ARCHIVE.exists():
        sys.exit(f"{ARCHIVE.relative_to(ROOT)} missing: run tools/setup/setup_ultralib.sh")
    if ARCHIVE.read_bytes()[:8] != b"!<arch>\n":
        sys.exit(f"{ARCHIVE.relative_to(ROOT)}: not an archive")
    return {name: parse_elf(body, name) for name, body in members().items()}


def member(tu: str) -> str:
    return tu.rsplit("/", 1)[1] + ".o"


# ------------------------------------------------------------------------------ layout
@dataclass
class Layout:
    ver: str
    order: list[str]  # TUs in link order
    start: dict[tuple[str, str], int] = field(default_factory=dict)  # (tu, section) -> vram
    commons: dict[str, tuple[str, int]] = field(default_factory=dict)  # common -> (owner tu, vram)


def config_order(ver: str) -> tuple[list[tuple[str, int]], dict[str, int]]:
    """`ultralib` segments in link order (tu, rom) and the first piece address of each class."""
    segs, first = [], {}
    for ln in (ROOT / f"config/{ver}/splat.{ver}.yaml").read_text().splitlines():
        if m := SEG.match(ln):
            segs.append((m[2], int(m[1], 16)))
        elif m := PIECE.match(ln):
            first.setdefault("." + m[2].lstrip("."), int(m[1], 16) + VRAM_OFF)
        elif m := BSS_PIECE.match(ln):
            first.setdefault(".bss", int(m[1], 16))
    return segs, first


def atlas_commons(ver: str) -> dict[str, list[tuple[int, str]]]:
    """Owner TU -> its commons (vram, name) from the atlas, in address order."""
    objs = archive()
    com = {s.name for tu, _ in config_order(ver)[0] for s in objs[member(tu)].commons()}
    out = collections.defaultdict(list)
    for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS):
        if r["kind"] == "bss" and r["scope"] == "global" and r["name"] in com and r[ver] and r["tu"].startswith("lib/libultra/"):
            out[r["tu"]].append((int(r[ver], 16), r["name"]))
    return {tu: sorted(v) for tu, v in out.items()}


@cache
def layout(ver: str, rom: bool = False) -> Layout:
    """The link layout; commons placed as the atlas has them, or (rom) as the ROM references them."""
    segs, first = config_order(ver)
    objs = archive()
    lay = Layout(ver, [tu for tu, _ in segs])
    for tu, rom_start in segs:
        lay.start[(tu, ".text")] = rom_start + VRAM_OFF
    if rom:
        owned = collections.defaultdict(list)
        for name, (tu, addr) in rom_commons().items():
            if ver in addr:
                owned[tu].append((addr[ver], name))
        owned = {tu: sorted(v) for tu, v in owned.items()}
    else:
        owned = atlas_commons(ver)
    sizes = {s.name: s.size for o in objs.values() for s in o.commons()}
    for sect in CLASSES:
        pos = None
        for tu in lay.order:
            o = objs[member(tu)]
            if pos is None:  # the class starts at the first object that has the section
                if not o.size(sect) and not (sect == ".bss" and tu in owned):
                    continue
                pos = first[sect]
            pos = -(-pos // o.align(sect)) * o.align(sect)
            lay.start[(tu, sect)] = pos
            pos += o.size(sect)
            if sect == ".bss":
                statics_end = pos
                for addr, name in owned.get(tu, []):
                    if addr < statics_end:
                        sys.exit(f"{ver}: common {name} at {addr:08X} lies in the statics of {tu} (end {pos:08X})")
                    lay.commons[name] = (tu, addr)
                    pos = max(pos, addr + sizes[name])
    return lay


def sym_addr(lay: Layout, tu: str, s: Sym) -> int | None:
    if s.sect == "COM":
        return lay.commons.get(s.name, (None, None))[1]
    if s.sect in (".text", *CLASSES):
        base = lay.start.get((tu, s.sect))
        return None if base is None else base + s.value
    return None


# ------------------------------------------------------------------------------ ROM truth
def sext16(x: int) -> int:
    return x - 0x10000 if x & 0x8000 else x


def rom_refs(ver: str) -> dict[tuple[str, str], set[int]]:
    """(defining TU or '', symbol name) -> addresses the ROM gives it, from every relocation of every
    object (a section symbol of the object itself is keyed by its TU and section name)."""
    lay = layout(ver)
    rom = (ROOT / ROMS[ver]).read_bytes()
    objs = archive()
    out = collections.defaultdict(set)

    def word(blob, off):
        return struct.unpack_from(">I", blob, off)[0]

    for tu in lay.order:
        o = objs[member(tu)]
        for sect, rels in o.rels.items():
            base = lay.start.get((tu, sect))
            if base is None or sect not in o.data:
                continue
            obj, at = o.data[sect], base - VRAM_OFF
            hi = collections.defaultdict(list)  # symbol -> HI16 offsets waiting for its LO16
            last = {}  # symbol -> (ROM, object) high half of its last pair, for further LO16s
            for off, typ, s in rels:
                key = (tu, s.name) if s.kind == "SECTION" or not s.glob else ("", s.name)
                if typ == R_MIPS_HI16:
                    hi[key].append(off)
                    continue
                if typ == R_MIPS_LO16:
                    lo_o, lo_r = sext16(word(obj, off) & 0xFFFF), sext16(word(rom, at + off) & 0xFFFF)
                    for h in hi[key]:
                        last[key] = (word(rom, at + h) & 0xFFFF, word(obj, h) & 0xFFFF)
                        out[key].add(((last[key][0] << 16) + lo_r - ((last[key][1] << 16) + lo_o)) & 0xFFFFFFFF)
                    if not hi[key] and key in last:  # a further LO16 of the last pair
                        out[key].add(((last[key][0] << 16) + lo_r - ((last[key][1] << 16) + lo_o)) & 0xFFFFFFFF)
                    hi[key] = []
                elif typ == R_MIPS_26:
                    pc = base + off
                    tgt = ((pc + 4) & 0xF0000000) | ((word(rom, at + off) & 0x3FFFFFF) << 2)
                    out[key].add((tgt - ((word(obj, off) & 0x3FFFFFF) << 2)) & 0xFFFFFFFF)
                elif typ == R_MIPS_32:
                    out[key].add((word(rom, at + off) - word(obj, off)) & 0xFFFFFFFF)
    return out


def check(ver: str) -> int:
    lay = layout(ver)
    objs = archive()
    refs = rom_refs(ver)
    rom = (ROOT / ROMS[ver]).read_bytes()
    defined = {}  # global name -> (tu, address by layout)
    problems = 0
    for tu in lay.order:
        o = objs[member(tu)]
        for s in o.syms:
            if s.glob and s.sect not in ("UND", "ABS"):
                defined.setdefault(s.name, (tu, sym_addr(lay, tu, s)))
        for sect in (".text", ".rodata", ".data"):  # bytes outside relocated fields
            if sect not in o.data or (tu, sect) not in lay.start:
                continue
            at = lay.start[(tu, sect)] - VRAM_OFF
            relo = {off: typ for off, typ, _ in o.rels.get(sect, [])}
            mask = {R_MIPS_HI16: 0xFFFF0000, R_MIPS_LO16: 0xFFFF0000, R_MIPS_26: 0xFC000000, R_MIPS_32: 0}
            bad = [k for k in range(0, len(o.data[sect]), 4)
                   if (struct.unpack_from(">I", o.data[sect], k)[0] ^ struct.unpack_from(">I", rom, at + k)[0])
                   & mask.get(relo.get(k), 0xFFFFFFFF)]
            if bad:
                problems += 1
                print(f"{ver}: {tu} {sect} at {lay.start[(tu, sect)]:08X}: {len(bad)} differing word(s)")
    for (tu, name), addrs in sorted(refs.items()):
        if len(addrs) > 1:
            problems += 1
            print(f"{ver}: {name} resolves to several addresses: {' '.join(f'{a:08X}' for a in sorted(addrs))}")
            continue
        got = next(iter(addrs))
        if tu:  # the object's own section or static
            o = objs[member(tu)]
            s = next((s for s in o.syms if s.name == name and (s.kind == "SECTION" or not s.glob)), None)
            want = lay.start.get((tu, name)) if s is None or s.kind == "SECTION" else sym_addr(lay, tu, s)
        elif name in defined:
            want = defined[name][1]
        else:
            continue  # defined outside libultra (libgcc, fixed addresses)
        if want != got:
            problems += 1
            print(f"{ver}: {tu or defined[name][0]} {name}: layout {want and f'{want:08X}'} ROM {got:08X}")
    print(f"{ver}: {len(lay.order)} objects, {sum(len(a) == 1 for a in refs.values())} referenced symbols; "
          f"{problems} problem(s)")
    return problems


# ------------------------------------------------------------------------------ atlas
@cache
def rom_commons() -> dict[str, tuple[str, dict[str, int]]]:
    """Common -> (owner TU: the first object in link order that declares it, {version: ROM address})."""
    objs = archive()
    owner = {}
    for tu in layout("us").order:
        for s in objs[member(tu)].commons():
            owner.setdefault(s.name, tu)
    out = {name: (tu, {}) for name, tu in owner.items()}
    for v in atlas.VERSIONS:
        refs = rom_refs(v)
        for name in owner:
            if len(a := refs.get(("", name), ())) == 1:
                out[name][1][v] = next(iter(a))
    rows = {r["name"]: r for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)}
    for name, (tu, addr) in out.items():
        if not addr and name in rows:  # unreferenced: the atlas row (placed by the gap it fills)
            addr.update({v: int(rows[name][v], 16) for v in atlas.VERSIONS if rows[name][v]})
        if not addr:
            print(f"common {name} ({tu}): no reference in any version and no atlas row, not placed")
    return out


def plan() -> list[dict]:
    """Every object symbol with an address in some version: name, kind, size, tu, scope, addresses."""
    objs = archive()
    commons = rom_commons()
    mentions = collections.defaultdict(set)
    for tu in layout("us").order:
        for s in objs[member(tu)].syms:
            if s.kind not in ("SECTION", "FILE"):
                mentions[s.name.split(".")[0]].add(tu)
    out, seen, at = [], set(), {}
    for tu in layout("us").order:
        o = objs[member(tu)]
        def rank(s):  # the name a new row gets among aliases: global, then weak, then local
            return (not s.glob, s.weak, s.kind not in ("FUNC", "OBJECT"))
        for s in sorted(o.syms, key=rank):
            if s.kind in ("SECTION", "FILE") or s.sect in ("UND", "ABS") or s.name.startswith(("$", ".")) \
                    or s.name in ("gcc2_compiled.", "__gnu_compiled_c"):
                continue
            if s.sect == "COM" and commons[s.name][0] != tu:
                continue  # placed by its owner
            if s.glob and s.name in seen:
                continue
            seen.add(s.name)
            if s.sect == "COM":
                addr = {v: commons[s.name][1].get(v) for v in atlas.VERSIONS}
            else:
                addr = {v: sym_addr(layout(v, rom=True), tu, s) for v in atlas.VERSIONS}
            if all(a is None for a in addr.values()):
                continue
            base = s.name.split(".")[0]
            local = not s.glob and ("." in s.name or len(mentions[base]) > 1)
            kind = {".text": "func", ".rodata": "rodata", ".data": "data", ".bss": "bss", "COM": "bss"}[s.sect]
            if kind == "func" and s.kind != "FUNC" and s.value:
                kind = "func" if s.glob else None  # local text labels (asm branch targets) are not symbols
            if kind is None:
                continue
            name = f"{tu.rsplit('/', 1)[1]}_{base}" if local else base
            key = (kind, addr["us"])
            if key in at:  # an alias of a symbol already planned
                at[key]["names"].append(name)
                continue
            at[key] = dict(name=name, names=[name], source=s.name, kind=kind, size=s.size, tu=tu,
                           scope="global" if s.glob or s.sect == "COM" else "static", addr=addr)
            out.append(at[key])
    return out


def apply(dry_run: bool) -> int:
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    by_addr = collections.defaultdict(list)
    for r in rows:
        if r["us"]:
            by_addr[int(r["us"], 16)].append(r)
    taken = {r["name"] for r in rows}
    renames, new, info, claimed = [], [], {}, set()
    for p in plan():
        us = p["addr"]["us"]
        here = [r for r in by_addr.get(us, []) if r["kind"] == p["kind"]] if us is not None else []
        lab = here[0] if here else None
        name = lab["name"] if lab and lab["name"] in p["names"] else p["name"]
        if lab and lab["name"] != name:
            if lab["status"] == "lib" and p["scope"] == "static":
                name = lab["name"]  # an existing library name for a static stays
            elif name in taken:
                print(f"{name} already in the atlas (row at {us:08X} is {lab['name']}); skipped")
                continue
            else:
                renames.append(f"{lab['name']}\t{name}\tlib\tlibultra 2.0I {p['tu'].split('src/')[1]}.o: {p['source']}")
        elif not lab:
            if name in taken:
                print(f"{name} already in the atlas; not added at {us}")
                continue
            new.append({"name": name, "kind": p["kind"], "status": "lib",
                        **{v: f"{a:08X}" if a is not None else "" for v, a in p["addr"].items()}})
        taken.add(name)
        info[name] = p
        if lab:
            claimed.add(lab["name"])
    # placeholder labels inside a planned symbol (member accesses): deleted, the asm says sym + offset
    used = source_names()
    drop, kept = set(), set()
    for p in info.values():
        us = p["addr"]["us"]
        if p["kind"] == "func" or not p["size"] or us is None:
            continue
        for a in range(us + 1, us + p["size"]):
            for r in by_addr.get(a, []):
                if r["kind"] == p["kind"] and r["status"] == "auto" and r["name"] not in claimed:
                    (kept if r["name"] in used else drop).add(r["name"])
    for n in sorted(kept):
        print(f"{n}: inside a library symbol but used by name in src/ or lib/; kept")
    if dry_run:
        print("\n".join(renames))
        for r in new:
            print(f"new {r['kind']:6} {r['name']:32} {r['us']}")
        print("delete " + " ".join(sorted(drop)))
        print(f"{len(renames)} rename(s), {len(new)} new row(s), {len(drop)} inner label(s) to delete")
        return 0
    rows = [r for r in rows if r["name"] not in drop]
    rows += [dict({k: "" for k in atlas.SYM_FIELDS}, **r) for r in new]
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, sorted(rows, key=atlas.sort_key))
    if renames:
        m = Path(tempfile.mkstemp(suffix=".tsv")[1])
        m.write_text("\n".join(renames) + "\n")
        subprocess.run([sys.executable, str(ROOT / "tools/atlas/atlas.py"), "rename", "--map", str(m)], check=True)
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    moved = 0
    for r in rows:
        if r["name"] in info:
            p = info[r["name"]]
            for v, a in p["addr"].items():
                want = f"{a:08X}" if a is not None else ""
                if r[v] != want:
                    print(f"{r['name']}: {v} {r[v] or '-'} -> {want or '-'}")
                    r[v] = want
                    moved += 1
            r["tu"], r["scope"], r["status"] = p["tu"], p["scope"], "lib"
            if p["size"]:
                r["size"] = f"0x{p['size']:X}"
    # every other label in a libultra object's .rodata/.data/.bss belongs to that object
    spans = []
    lay, objs = layout("us", rom=True), archive()
    for tu in lay.order:
        o = objs[member(tu)]
        for sect, kind in ((".rodata", "rodata"), (".data", "data"), (".bss", "bss")):
            if (tu, sect) in lay.start:
                end = lay.start[(tu, sect)] + o.size(sect)
                if sect == ".bss":
                    end = max([end] + [a + s.size for s in o.commons() if lay.commons.get(s.name, ("",))[0] == tu
                                       for a in [lay.commons[s.name][1]]])
                spans.append((kind, lay.start[(tu, sect)], end, tu))
    owned = 0
    for r in rows:
        if r["name"] in info or not r["us"] or r["kind"] not in ("rodata", "data", "bss"):
            continue
        a = int(r["us"], 16)
        tu = next((tu for kind, s, e, tu in spans if kind == r["kind"] and s <= a < e), None)
        if tu and r["tu"] != tu:
            r["tu"] = tu
            owned += 1
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, sorted(rows, key=atlas.sort_key))
    print(f"atlas: {len(renames)} renamed, {len(new)} added, {len(drop)} inner label(s) deleted, "
          f"{moved} address(es) changed, {len(info)} rows set, {owned} other label(s) given their object")
    return 0


def source_names() -> set[str]:
    """Identifiers used in the C sources and committed asm (src/, lib/)."""
    out = set()
    for d in ("src", "lib", "include"):
        for f in (ROOT / d).rglob("*"):
            if f.suffix in (".c", ".h", ".s"):
                out |= set(re.findall(r"\b[A-Za-z_]\w*\b", f.read_text(errors="replace")))
    return out


# ------------------------------------------------------------------------------ build
def build_objs(ver: str) -> int:
    """build/<ver>/<tu>.o for every `ultralib` TU; only changed objects are rewritten."""
    written = 0
    for tu in layout(ver).order:
        out = ROOT / "build" / ver / f"{tu}.o"
        blob = build_obj(ver, tu)
        if not out.exists() or out.read_bytes() != blob:
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_bytes(blob)
            written += 1
    exported = {s.name for tu in layout(ver).order for s in archive()[member(tu)].syms
                if s.glob and s.sect not in ("UND",)}
    labels = [f"{r['name']} = 0x{r[ver]};" for r in atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
              if r["tu"].startswith("lib/libultra/") and r[ver] and r["name"] not in exported]
    ld = ROOT / "build" / ver / "lib/libultra/labels.ld"
    text = "".join(f"{x}\n" for x in labels)
    if not ld.exists() or ld.read_text() != text:
        ld.write_text(text)
    print(f"{ver}: {len(layout(ver).order)} libultra objects, {written} written; {len(labels)} labels")
    return 0


def build_modern(ver: str, out: Path) -> int:
    """out/<tu>.o for every `ultralib` TU. These objects have no commons (-fno-common), so nothing
    needs placing."""
    written = 0
    tus = [tu for tu, _ in config_order(ver)[0]]
    for tu in tus:
        o = out / f"{tu}.o"
        blob = members(MODERN_ARCHIVE)[member(tu)]
        if not o.exists() or o.read_bytes() != blob:
            o.parent.mkdir(parents=True, exist_ok=True)
            o.write_bytes(blob)
            written += 1
    print(f"{ver}: {len(tus)} libultra objects (modern GCC), {written} written")
    return 0


def build_obj(ver: str, tu: str) -> bytes:
    """The archive member, plus a .bss defining the commons this TU owns at their atlas addresses."""
    o = archive()[member(tu)]
    blob = members()[member(tu)]
    owned = atlas_commons(ver).get(tu, [])
    if not owned:
        return blob
    lay = layout(ver)
    sizes = {s.name: s.size for s in o.commons()}
    base = lay.start[(tu, ".bss")] + o.size(".bss")
    asm = [".section .bss", "commons:"]
    end = base
    for addr, name in owned:
        if name not in sizes:
            sys.exit(f"{tu}: atlas gives it common {name}, which {member(tu)} does not declare")
        asm += [f".globl {name}", f".type {name}, @object", f".size {name}, {sizes[name]}",
                f".set {name}, commons + {addr - base:#x}"]
        end = max(end, addr + sizes[name])
    asm.append(f".space {end - base:#x}")
    with tempfile.TemporaryDirectory() as tmp:
        t = Path(tmp)
        (t / "member.o").write_bytes(blob)
        (t / "commons.s").write_text("\n".join(asm) + "\n")
        # the statics end where the commons start: no alignment padding in between
        subprocess.run(["mips-linux-gnu-as", "-EB", "-march=vr4300", "-mabi=32", "-G0", "-mno-pdr",
                        str(t / "commons.s"), "-o", str(t / "commons.o")], check=True)
        subprocess.run(["mips-linux-gnu-objcopy", "--set-section-alignment", ".bss=1", str(t / "commons.o")],
                       check=True)
        # ld warns that the commons' alignment (1) is below the declared one: SN placed them so
        r = subprocess.run(["mips-linux-gnu-ld", "-r", str(t / "member.o"), str(t / "commons.o"), "-o",
                            str(t / "out.o")], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"{tu}: ld -r failed\n{r.stderr}")
        return (t / "out.o").read_bytes()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check")
    c.add_argument("-v", "--version", default="all")
    ap_ = sub.add_parser("apply")
    ap_.add_argument("--dry-run", action="store_true")
    b = sub.add_parser("objs")
    b.add_argument("ver")
    m = sub.add_parser("modern")
    m.add_argument("ver")
    m.add_argument("out", type=Path)
    a = ap.parse_args()
    if a.cmd == "check":
        vers = atlas.VERSIONS if a.version == "all" else [a.version]
        return 1 if sum(check(v) for v in vers) else 0
    if a.cmd == "apply":
        return apply(a.dry_run)
    if a.cmd == "modern":
        return build_modern(a.ver, a.out)
    return build_objs(a.ver)


if __name__ == "__main__":
    sys.exit(main())
