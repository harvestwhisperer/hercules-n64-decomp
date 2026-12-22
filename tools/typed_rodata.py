"""Turn an INCLUDE_RODATA stub into a typed C definition (used by `tools/gen_c.py --typed`).

The type comes from the symbol's `extern` declaration in a header, or from `--type` for
file-local data (e.g. `f32[3]`, `char[]`, `SongEntry[18]`). Struct layouts are read from the
atlas's own typedefs (one field per line, `/* 0xOFF */` comments checked). The values are decoded
from every version's ROM at the symbol's address; pointers become the atlas names of their targets.
The definition is compiled with cc1n64 for every version and its .rodata compared with the ROM
(pointer words masked) before it replaces the stub. `make all-versions` then checks placement.
"""
from __future__ import annotations

import re
import struct
import subprocess
import sys
import tempfile
from decimal import Decimal
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
sys.path.insert(0, str(ROOT / "tools"))
import atlas  # noqa: E402
import compare_func as cf  # noqa: E402

VRAM_TO_ROM = 0x7FFFF400
# name -> (size, struct format char); `char` is unsigned in this toolchain (-D__CHAR_UNSIGNED__)
PRIM = {
    "s8": (1, "b"), "u8": (1, "B"), "char": (1, "B"), "unsigned char": (1, "B"), "signed char": (1, "b"),
    "s16": (2, "h"), "u16": (2, "H"), "short": (2, "h"), "unsigned short": (2, "H"),
    "s32": (4, "i"), "u32": (4, "I"), "int": (4, "i"), "unsigned int": (4, "I"), "long": (4, "i"),
    "unsigned long": (4, "I"), "unsigned": (4, "I"), "f32": (4, "f"), "float": (4, "f"),
    "s64": (8, "q"), "u64": (8, "Q"), "f64": (8, "d"), "double": (8, "d"),
}
SIGNED = set("bhiq")


class TypeError_(Exception):
    pass


# ---------------------------------------------------------------- types

def parse_decl(text: str) -> tuple[str, list[int | None]]:
    """'f32[3][2]' / 'char *[]' -> ('f32', [3, 2]) / ('char *', [None])."""
    m = re.fullmatch(r"\s*(?:const\s+)?([\w\s\*]+?)\s*((?:\[[^\]]*\])*)\s*", text)
    if not m:
        raise TypeError_(f"cannot parse type {text!r}")
    dims = [int(d, 0) if d.strip() else None for d in re.findall(r"\[([^\]]*)\]", m[2])]
    return norm(m[1]), dims


def norm(base: str) -> str:
    """'const char * *' -> 'char **'; 'u32' -> 'u32'."""
    base = re.sub(r"\s+", " ", re.sub(r"\bconst\b", "", base)).strip()
    m = re.fullmatch(r"(.*?)\s*((?:\*\s*)*)", base)
    stars = m[2].replace(" ", "")
    return f"{m[1]} {stars}" if stars else m[1]


def header_files() -> list[Path]:
    """The project's headers: shared types in include/, TU headers next to their sources."""
    return [h for d in ("include", "src", "lib") for h in sorted((ROOT / d).rglob("*.h"))]


def include_name(h: Path) -> str:
    """The `#include` string for header h (include/ and the repo root are on the path)."""
    inc = ROOT / "include"
    return (h.relative_to(inc) if h.is_relative_to(inc) else h.relative_to(ROOT)).as_posix()


def header_decl(name: str) -> tuple[Path, str, bool] | None:
    """(header, 'type[dims]', has const) from an `extern` declaration in a header."""
    pat = re.compile(rf"^\s*extern\s+(const\s+)?([\w\s\*]+?)\s*\b{re.escape(name)}\s*((?:\[[^\]]*\])*)\s*;", re.M)
    for h in header_files():
        m = pat.search(h.read_text())
        if m:
            return h, f"{m[2]}{m[3]}", bool(m[1])
    return None


class Layout:
    """Struct layouts from the atlas typedefs."""

    def __init__(self) -> None:
        self.structs: dict[str, list[tuple[int | None, str, str, list[int | None]]]] = {}
        self.where: dict[str, str] = {}  # struct -> its header's #include string
        self.asserts: dict[str, int] = {}
        hdrs = header_files()
        texts = [h.read_text() for h in hdrs]
        self.defines = {m[1]: m[2] for t in texts
                        for m in re.finditer(r"^#define\s+(\w+)\s+(0x[0-9A-Fa-f]+|\d+)\s*$", t, re.M)}
        for h, text in zip(hdrs, texts):
            for m in re.finditer(r"typedef\s+struct\s+(\w+)?\s*\{(.*?)\n\}\s*(\w+)\s*;", text, re.S):
                self.structs[m[3]] = self._fields(m[2])
                self.where[m[3]] = include_name(h)
            for m in re.finditer(r"SIZE_ASSERT\(\s*(\w+)\s*,\s*(0x[0-9A-Fa-f]+|\d+)\s*\)", text):
                self.asserts[m[1]] = int(m[2], 0)

    def _dim(self, d: str) -> int | None:
        d = self.defines.get(d.strip(), d.strip())
        return int(d, 0) if re.fullmatch(r"0x[0-9A-Fa-f]+|\d+", d) else None

    def _fields(self, body: str):
        out = []
        for raw in body.split(";"):
            off = re.search(r"/\*\s*(0x[0-9A-Fa-f]+)\s*\*/", raw)
            line = re.sub(r"/\*.*?\*/", "", raw, flags=re.S).strip()
            if not line:
                continue
            if re.match(r"(union|struct)\s*\{", line) or "{" in line or "}" in line:
                out.append((None, "?", line, []))  # unsupported member: reported if this struct is used
                continue
            fp = re.fullmatch(r"[\w\s\*]+\(\s*\*\s*(\w+)\s*\)\s*\(.*\)", line, re.S)
            if fp:
                out.append((int(off[1], 16) if off else None, "void *", fp[1], []))
                continue
            m = re.fullmatch(r"(?:struct\s+)?([\w\s\*]+?)\s*\b(\w+)\s*((?:\[[^\]]*\])*)", line, re.S)
            if not m:
                out.append((None, "?", line, []))
                continue
            dims = [self._dim(d) for d in re.findall(r"\[([^\]]*)\]", m[3])]
            if None in dims:
                out.append((None, "?", line, []))
                continue
            out.append((int(off[1], 16) if off else None, norm(m[1]), m[2], dims))
        return out

    def size_align(self, base: str) -> tuple[int, int]:
        if base.endswith("*"):
            return 4, 4
        if base in PRIM:
            return PRIM[base][0], PRIM[base][0]
        if base in self.structs:
            off, align = 0, 1
            for want, t, fname, dims in self.structs[base]:
                if t == "?":
                    raise TypeError_(f"{base}: unsupported member `{fname}` (unions/nested bodies)")
                s, a = self.size_align(t)
                n = 1
                for d in dims:
                    n *= d
                off = (off + a - 1) // a * a
                if want is not None and want != off:
                    raise TypeError_(f"{base}.{fname}: computed offset 0x{off:X}, comment says 0x{want:X}")
                off += s * n
                align = max(align, a)
            size = (off + align - 1) // align * align
            if base in self.asserts and self.asserts[base] != size:
                raise TypeError_(f"{base}: computed size 0x{size:X}, SIZE_ASSERT says 0x{self.asserts[base]:X}")
            return size, align
        raise TypeError_(f"type {base!r} is neither a basic type nor an atlas struct")


# ---------------------------------------------------------------- values

class Decoder:
    def __init__(self, layout: Layout, rom: bytes, ver: str, names: dict[int, tuple[str, str]]):
        self.layout, self.rom, self.ver, self.names = layout, rom, ver, names

    def at(self, vram: int, n: int) -> bytes:
        return self.rom[vram - VRAM_TO_ROM: vram - VRAM_TO_ROM + n]

    def value(self, base: str, dims: list[int], vram: int) -> str:
        if dims:
            esz = self.layout.size_align(base)[0]
            for d in dims[1:]:
                esz *= d
            if base == "char" and len(dims) == 1:
                return c_string(self.at(vram, dims[0]))
            items = [self.value(base, dims[1:], vram + i * esz) for i in range(dims[0])]
            return brace(items)
        if base.endswith("*"):
            w = int.from_bytes(self.at(vram, 4), "big")
            if w == 0:
                return "NULL"
            if w not in self.names:
                raise TypeError_(f"{self.ver}: pointer 0x{w:08X} at 0x{vram:08X} is no atlas symbol")
            name, kind = self.names[w]
            return name if kind in ("func", "text") else f"&{name}"
        if base in PRIM:
            size, fmt = PRIM[base]
            raw = self.at(vram, size)
            v = struct.unpack(">" + fmt, raw)[0]
            if fmt in "fd":
                return c_float(raw, fmt)
            if fmt in SIGNED or v < 10:
                return str(v)
            return f"0x{v:X}"
        items = []
        off = 0
        for _, t, fname, fdims in self.layout.structs[base]:
            a = self.layout.size_align(t)[1]
            off = (off + a - 1) // a * a
            items.append(self.value(t, fdims, vram + off))
            n = 1
            for d in fdims:
                n *= d
            off += self.layout.size_align(t)[0] * n
        return brace(items)


def c_float(raw: bytes, fmt: str) -> str:
    v = struct.unpack(">" + fmt, raw)[0]
    if v != v or v in (float("inf"), float("-inf")):
        raise TypeError_(f"float {raw.hex()} is not finite")
    for p in range(1, 18):
        s = f"{v:.{p}g}"
        if struct.pack(">" + fmt, float(s)) == raw:
            break
    if "e" in s and 1e-4 <= abs(v) < 1e7:
        s = f"{Decimal(s):f}"
    if not re.search(r"[.e]", s):
        s += ".0"
    return s + ("f" if fmt == "f" else "")


def c_string(b: bytes) -> str:
    """Literal for a char array of exactly len(b) bytes (the final NUL is implicit when present)."""
    if b and b[-1] == 0:
        b = b[:-1]
    out = []
    for c in b:
        ch = chr(c)
        if ch == '"' or ch == "\\":
            out.append("\\" + ch)
        elif ch == "\n":
            out.append("\\n")
        elif ch == "\t":
            out.append("\\t")
        elif 0x20 <= c < 0x7F:
            out.append(ch)
        else:
            out.append(f"\\{c:03o}")
    return '"' + "".join(out) + '"'


def brace(items: list[str]) -> str:
    one = "{ " + ", ".join(items) + " }"
    if len(one) <= 88 and "\n" not in one:
        return one
    if all("\n" not in i and not i.startswith("{") for i in items):
        lines, cur = [], ""
        for i in items:
            if cur and len(cur) + len(i) + 2 > 92:
                lines.append(cur.rstrip())
                cur = ""
            cur += i + ", "
        lines.append(cur.rstrip())
        return "{\n" + "\n".join("    " + ln for ln in lines) + "\n}"
    return "{\n" + "\n".join("    " + i.replace("\n", "\n    ") + "," for i in items) + "\n}"


# ---------------------------------------------------------------- extents, references

def piece_end(ver: str, vram: int) -> int:
    """VRAM where the subsegment after the one holding `vram` starts."""
    starts = []
    for ln in (ROOT / "config" / ver / f"splat.{ver}.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[(0x[0-9A-Fa-f]+),", ln)
        if m:
            starts.append(int(m[1], 16) + VRAM_TO_ROM)
    later = [s for s in starts if s > vram]
    return min(later) if later else vram + 0x10000


def extent(ver: str, vram: int, rows: list[dict]) -> int:
    nxt = [int(r[ver], 16) for r in rows if r[ver] and int(r[ver], 16) > vram]
    return min([*nxt, piece_end(ver, vram)]) - vram


def outside_refs(name: str, tu: str) -> tuple[list[str], list[str]]:
    """(other TUs' files, this TU's generated data pieces) in us asm that reference `name`.

    Either needs a global symbol: a generated .data/.bss piece is an object of its own."""
    # generated data pieces the build links (`data`/`bss`/`rodata` without a dot); splat also
    # writes data/<tu>.rodata.s for C TUs, which is not linked
    linked = set()
    for ln in (ROOT / "config/us/splat.us.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, (data|bss|rodata), ([^\]]+)\]", ln) or \
            re.match(r"\s*- \{.*type: (data|bss|rodata),.*name: ([^ }]+)", ln)
        if m:
            linked.add(f"data/{m[2]}.{m[1]}.s")
    other, own_data = [], []
    for p in (ROOT / "asm/us").rglob("*.s"):
        rel = p.relative_to(ROOT / "asm/us").as_posix()
        if rel.startswith(f"nonmatchings/{tu}/") or rel.startswith(f"matchings/{tu}/"):
            continue
        if rel.startswith("data/") and rel not in linked:
            continue
        if re.search(rf"\b{re.escape(name)}\b", p.read_text(errors="replace")):
            (own_data if rel.startswith(f"data/{tu}.") else other).append(rel)
    return other, own_data


# ---------------------------------------------------------------- verification

def verify(defn: str, includes: list[str], name: str, size: int, vers: list[str], addrs: dict[str, int],
           opt: list[str]) -> list[str]:
    """Compile the definition alone for each version; return problems (empty = matches)."""
    problems = []
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
        tmp = Path(td)
        src = tmp / "probe.c"
        # non-static so the probe keeps a symbol for every version's check
        src.write_text("\n".join(includes) + "\n\n" + re.sub(r"^static ", "", defn) + "\n")
        for v in vers:
            i_file = tmp / f"{v}.i"
            cf.preprocess(src, v, i_file)
            o = cf.compile_obj("sn272", "modern", opt, i_file, tmp)
            raw = tmp / "ro.bin"
            cf.must([f"{cf.CROSS}objcopy", "-O", "binary", "-j", ".rodata", str(o), str(raw)], "objcopy")
            ours = raw.read_bytes()
            sym = cf.nm_sizes(o).get(name)
            start = sym[0] if sym else 0
            ours = ours[start:start + size]
            relocs = set()
            section = None
            for ln in cf.must([f"{cf.CROSS}readelf", "-rW", str(o)], "readelf").stdout.splitlines():
                m = re.match(r"Relocation section '\.rela?\.(\S+)'", ln)
                if m:
                    section = m[1]
                m = re.match(r"\s*([0-9a-f]{8})\s+[0-9a-f]+\s+R_MIPS_32", ln)
                if m and section == "rodata":
                    relocs.add(int(m[1], 16) - start)
            rom = (ROOT / cf.BASEROMS[v]).read_bytes()
            want = rom[addrs[v] - VRAM_TO_ROM: addrs[v] - VRAM_TO_ROM + size]
            bad = [k for k in range(0, size, 4) if k not in relocs and ours[k:k + 4] != want[k:k + 4]]
            if len(ours) != size or bad:
                problems.append(f"{v}: {len(bad)} word(s) differ, first at +0x{bad[0]:X}: "
                                f"{ours[bad[0]:bad[0]+4].hex()} vs ROM {want[bad[0]:bad[0]+4].hex()}"
                                if bad else f"{v}: compiled size 0x{len(ours):X}, want 0x{size:X}")
    return problems


# ---------------------------------------------------------------- driver

def typed(name: str, type_arg: str | None, dry_run: bool) -> int:
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    row = next((r for r in rows if r["name"] == name), None)
    if row is None or row["kind"] != "rodata":
        print(f"error: {name} is not a .rodata symbol in the atlas")
        return 1
    tu = row["tu"]
    cpath = ROOT / f"{tu}.c"
    stub = f'INCLUDE_RODATA("{tu}", {name});'
    text = cpath.read_text() if cpath.exists() else ""
    if stub not in text:
        print(f"error: no `{stub}` in {tu}.c")
        return 1

    hdr = header_decl(name)
    out_refs, own_data = outside_refs(name, tu)
    shared = bool(out_refs) or row["scope"] == "global"  # needs an atlas extern
    exported = bool(hdr) or shared or bool(own_data)     # needs a global symbol
    if type_arg:
        decl = type_arg
        if hdr and parse_decl(hdr[1]) != parse_decl(type_arg):
            print(f"error: --type {type_arg!r} disagrees with {hdr[0].relative_to(ROOT)}: {hdr[1]!r}")
            return 1
    elif hdr:
        decl = hdr[1]
    else:
        print(f"error: no `extern` for {name} in a header; pass --type (file-local data) or declare it")
        return 1
    if shared and not hdr:
        where = ", ".join(out_refs[:3]) or "atlas scope global"
        print(f"error: {name} is used outside {tu} ({where}): declare `extern const ...` for it in "
              f"{tu}.h first")
        return 1
    if hdr and not hdr[2]:
        print(f"error: the extern in {hdr[0].relative_to(ROOT)} lacks `const` (.rodata data must be const)")
        return 1

    layout = Layout()
    base, dims = parse_decl(decl)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    vers = [v for v in atlas.VERSIONS if tus[tu][v] and row[v]]
    addrs = {v: int(row[v], 16) for v in vers}
    try:
        esize, _ = layout.size_align(base)
        rendered = {}
        sizes = {}
        for v in vers:
            ext = extent(v, addrs[v], rows)
            rom = (ROOT / cf.BASEROMS[v]).read_bytes()
            d = list(dims)
            if d and d[0] is None:
                inner = esize
                for x in d[1:]:
                    inner *= x
                if base == "char" and len(d) == 1:
                    blob = rom[addrs[v] - VRAM_TO_ROM: addrs[v] - VRAM_TO_ROM + ext]
                    if 0 not in blob:
                        raise TypeError_(f"{v}: no NUL within the label's 0x{ext:X} bytes")
                    d[0] = blob.index(0) + 1
                else:
                    d[0] = ext // inner
            size = esize
            for x in d:
                size *= x
            if size > ext:
                raise TypeError_(f"{v}: type is 0x{size:X} bytes, the label spans only 0x{ext:X}")
            tail = rom[addrs[v] - VRAM_TO_ROM + size: addrs[v] - VRAM_TO_ROM + ext]
            if any(tail):
                raise TypeError_(f"{v}: 0x{ext - size:X} bytes after the type's 0x{size:X} are not all zero "
                                 f"(more data under this label: give it a larger type, or atlas rows)")
            names = {int(r[v], 16): (r["name"], r["kind"]) for r in rows if r[v] and r["kind"] != "alias"}
            rendered[v] = (Decoder(layout, rom, v, names).value(base, d, addrs[v]), d)
            sizes[v] = size
    except TypeError_ as e:
        print(f"error: {e}")
        return 1
    if len({r for r, _ in rendered.values()}) != 1 or len(set(sizes.values())) != 1:
        print(f"error: {name} differs between versions ({', '.join(vers)}); keep the stub or write `#if` by hand")
        return 1
    value, d = rendered[vers[0]]
    dim_txt = "".join(f"[{x}]" if (dims[i] is not None) else "[]" for i, x in enumerate(d))
    sep = "" if base.endswith("*") else " "
    linkage = "" if exported else "static "
    defn = f"{linkage}const {base}{sep}{name}{dim_txt} = {value};"

    includes = [ln for ln in text.splitlines() if ln.startswith("#include")]
    # headers the definition needs that the file does not include yet
    need = []
    builtin = {"char", "unsigned char", "signed char", "short", "unsigned short", "int", "unsigned int",
               "unsigned", "long", "unsigned long", "float", "double"}
    if base.rstrip(" *") not in builtin and all(ln == '#include "common.h"' for ln in includes):
        need.append('#include "ultra64.h"')
    if base in layout.where and f'#include "{layout.where[base]}"' not in includes:
        need.append(f'#include "{layout.where[base]}"')
    includes += need
    opt = ["-O2", "-fno-builtin"] if tu.startswith("src/") else ["-O2"]
    problems = verify(defn, includes, name, sizes[vers[0]], vers, addrs, opt)
    print(defn)
    if problems:
        print("error: the definition does not reproduce the ROM:\n  " + "\n  ".join(problems))
        return 1
    why = ("declared in the atlas" if hdr else f"referenced by {own_data[0]}") if exported else "file-local"
    print(f"{name}: matches the ROM in {', '.join(vers)} (0x{sizes[vers[0]]:X} bytes, "
          f"{'global' if exported else 'static'}: {why})")
    if dry_run:
        return 0
    text = text.replace(stub, defn, 1)
    if need:
        last = max(i for i, ln in enumerate(text.splitlines()) if ln.startswith("#include"))
        lines = text.splitlines()
        text = "\n".join(lines[:last + 1] + need + lines[last + 1:]) + "\n"
    cpath.write_text(text)
    if not row["size"]:
        row["size"] = f"0x{sizes[vers[0]]:X}"
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
    print(f"wrote {tu}.c; run `make all-versions` to check its place in .rodata")
    return 0
