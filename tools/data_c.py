#!/usr/bin/env python3
"""Write a TU's .data and .bss in C: definitions from the ROM, typed by the C's own declarations.

    tools/data_c.py TU [--data] [--bss] [--write] [--keep-going]

TU is a `c` TU whose `.data`/`.bss` is still a generated `data`/`bss` piece in the configs. The
labels of each piece come from the atlas (per version); the type of each label from its `extern`
declaration in the TU's .c or a header (parsed with pycparser from the preprocessed file); the
values from every version's ROM. Pointers become the atlas names of their targets; a pointer
into the TU's own .rodata at a string held by an INCLUDE_RODATA stub becomes the string literal
(cc1n64 emits an initializer's strings after the variable, in reverse order of first use, so the
variable goes where the stub was). A label without a declaration (unreferenced) gets a word or
byte array; a trailing all-zero label inside the object's 16-byte end padding is dropped. Gfx
arrays are written as gbi macros (pygfxd, F3DEX2).

.bss: one tentative definition per label in address order. cc1n64 emits `.lcomm`/`.comm` at the
end of the file in order of first declaration; modern-asn64 places the statics first, then the
commons. So labels before the first one another TU uses (or a header declares) are `static`, the
rest are commons, and a header that declares commons must list them in address order.

Without --write the definitions are printed. With --write the .c is rewritten (extern lines of
the labels removed, definitions inserted before the first function or at the stub they replace),
the object is compiled for every version and its .data/.rodata/.bss compared with the ROM
(relocations resolved through the atlas), and the config lines become `.data`/`.bss`.
Then: `make split` and `make` for every version (`make all-versions`).
"""
from __future__ import annotations

import argparse
import re
import struct
import subprocess
import sys
import tempfile
from decimal import Decimal
from pathlib import Path

import pycparser
from pycparser import c_ast

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
sys.path.insert(0, str(ROOT / "tools"))
import atlas  # noqa: E402
import compare_func as cf  # noqa: E402

VRAM_TO_ROM = 0x7FFFF400
MACRO = {"us": "VERSION_US", "pal": "VERSION_PAL", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000"}
CROSS = cf.CROSS


class Fail(Exception):
    pass


# ---------------------------------------------------------------- config pieces

def pieces(ver: str) -> dict[tuple[str, str], tuple[int, int]]:
    """(kind, tu) -> (vram start, vram end) of every .rodata/.data/.bss piece of the main segment."""
    text = (ROOT / "config" / ver / f"splat.{ver}.yaml").read_text().splitlines()
    flat: list[tuple[int, str, str]] = []  # (rom, type, name) for the [..] lines
    bss: list[tuple[int, str]] = []
    main_vram = bss_size = None
    for ln in text:
        m = re.match(r"\s*- \[(0x[0-9A-Fa-f]+),\s*([\w.]+)(?:,\s*([^\]]+))?\]", ln)
        if m:
            flat.append((int(m[1], 16), m[2], (m[3] or "").strip()))
            continue
        m = re.match(r"\s*- \{.*type: ([\w.]+),\s*vram: (0x[0-9A-Fa-f]+),\s*name: ([^ }]+)", ln)
        if m:
            bss.append((int(m[2], 16), m[3]))
        m = re.match(r"\s*bss_size: (0x[0-9A-Fa-f]+)", ln)
        if m:
            bss_size = int(m[1], 16)
    out = {}
    for i, (rom, typ, name) in enumerate(flat):
        kind = typ.lstrip(".")
        if kind in ("rodata", "data") and i + 1 < len(flat):
            out[(kind, name)] = (rom + VRAM_TO_ROM, flat[i + 1][0] + VRAM_TO_ROM)
    if bss:
        end = bss[0][0]
        # the bss ends where the main segment's .bss ends: start of the first piece + its total size
        total_end = None
        for ln in text:
            m = re.match(r"\s*vram: (0x[0-9A-Fa-f]+)", ln)
            if m and main_vram is None and int(m[1], 16) == 0x80000440:
                main_vram = int(m[1], 16)
        for i, (v, name) in enumerate(bss):
            nxt = bss[i + 1][0] if i + 1 < len(bss) else None
            out[("bss", name)] = (v, nxt)
        del end, total_end
    return out


def config_kind(ver: str, kind: str, tu: str) -> str | None:
    """The subsegment type of TU's `kind` piece in a config (`data`, `.data`, ...)."""
    for ln in (ROOT / "config" / ver / f"splat.{ver}.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[0x[0-9A-Fa-f]+,\s*(\.?%s),\s*%s\]" % (kind, re.escape(tu)), ln) or \
            re.match(r"\s*- \{.*type: (\.?%s),.*name: %s\s*\}" % (kind, re.escape(tu)), ln)
        if m:
            return m[1]
    return None


def set_config_kind(tu: str, kind: str) -> None:
    for ver in atlas.VERSIONS:
        p = ROOT / "config" / ver / f"splat.{ver}.yaml"
        t = p.read_text()
        t2 = re.sub(r"(- \[0x[0-9A-Fa-f]+,\s*)%s(,\s*%s\])" % (kind, re.escape(tu)), rf"\1.{kind}\2", t)
        t2 = re.sub(r"(- \{.*type: )%s(,.*name: %s\s*\})" % (kind, re.escape(tu)), rf"\1.{kind}\2", t2)
        p.write_text(t2)


# ---------------------------------------------------------------- C types

PRIMS = {  # canonical name -> (size, struct fmt)
    "char": (1, "B"), "signed char": (1, "b"), "unsigned char": (1, "B"),
    "short": (2, "h"), "unsigned short": (2, "H"),
    "int": (4, "i"), "unsigned int": (4, "I"),
    "long": (4, "i"), "unsigned long": (4, "I"),
    "long long": (8, "q"), "unsigned long long": (8, "Q"),
    "float": (4, "f"), "double": (8, "d"), "long double": (8, "d"),
}


def prim_name(names: list[str]) -> str:
    n = [x for x in names if x not in ("const", "volatile")]
    signed = "signed" in n
    unsigned = "unsigned" in n
    n = [x for x in n if x not in ("signed", "unsigned")]
    if n.count("long") == 2:
        base = "long long"
    elif "long" in n and "double" in n:
        base = "long double"
    elif "long" in n:
        base = "long"
    elif "short" in n:
        base = "short"
    elif "char" in n:
        base = "char"
    elif "float" in n:
        base = "float"
    elif "double" in n:
        base = "double"
    else:
        base = "int"
    if base == "char":
        return "signed char" if signed else ("unsigned char" if unsigned else "char")
    if unsigned:
        return "unsigned " + base
    return base


class Types:
    """Types of a preprocessed TU: typedefs, struct/union bodies, file-scope declarations."""

    def __init__(self, ast: c_ast.FileAST):
        self.typedefs: dict[str, c_ast.Node] = {}
        self.tags: dict[tuple[str, str], c_ast.Node] = {}
        self.decls: dict[str, c_ast.Decl] = {}
        self.funcs: set[str] = set()
        self.enums: dict[str, int] = {}
        for ext in ast.ext:
            self._collect_tags(ext)
            if isinstance(ext, c_ast.Typedef):
                self.typedefs[ext.name] = ext.type
            elif isinstance(ext, c_ast.Decl) and ext.name:
                if isinstance(ext.type, c_ast.FuncDecl):
                    self.funcs.add(ext.name)
                else:
                    self.decls.setdefault(ext.name, ext)
            elif isinstance(ext, c_ast.FuncDef):
                self.funcs.add(ext.decl.name)

    def _collect_tags(self, node: c_ast.Node) -> None:
        for n in walk(node):
            if isinstance(n, (c_ast.Struct, c_ast.Union)) and n.name and n.decls is not None:
                self.tags[(type(n).__name__, n.name)] = n
            if isinstance(n, c_ast.Enum) and n.values is not None:
                v = -1
                for e in n.values.enumerators:
                    v = self.const(e.value) if e.value is not None else v + 1
                    self.enums[e.name] = v

    # canonical type: ("prim", name) | ("ptr", t) | ("fn",) | ("array", t, n|None)
    #                 | ("struct"|"union", name, [(field, t)])  | ("enum",)
    def canon(self, node: c_ast.Node):
        if isinstance(node, c_ast.TypeDecl):
            return self.canon(node.type)
        if isinstance(node, c_ast.IdentifierType):
            if len(node.names) == 1 and node.names[0] in self.typedefs:
                return self.canon(self.typedefs[node.names[0]])
            return ("prim", prim_name(node.names))
        if isinstance(node, c_ast.PtrDecl):
            inner = node.type
            if isinstance(inner, c_ast.FuncDecl):
                return ("ptr", ("fn",))
            return ("ptr", self.shallow(inner))
        if isinstance(node, c_ast.FuncDecl):
            return ("fn",)
        if isinstance(node, c_ast.ArrayDecl):
            n = self.const(node.dim) if node.dim is not None else None
            return ("array", self.canon(node.type), n)
        if isinstance(node, (c_ast.Struct, c_ast.Union)):
            kind = type(node).__name__
            body = node if node.decls is not None else self.tags.get((kind, node.name))
            if body is None:
                raise Fail(f"{kind.lower()} {node.name} has no body")
            fields = []
            for i, d in enumerate(body.decls):
                try:
                    if d.bitsize is not None:
                        raise Fail(f"bitfield {d.name} in {kind.lower()} {node.name}")
                    fields.append((d.name, self.canon(d.type)))
                except Fail:
                    # a union's other views (Gfx's bitfield structs) are not needed: it is
                    # initialized through its first member
                    if kind != "Union" or i == 0:
                        raise
            return (kind.lower(), node.name or "", fields)
        if isinstance(node, c_ast.Enum):
            return ("enum",)
        if isinstance(node, c_ast.Typename):
            return self.canon(node.type)
        raise Fail(f"unsupported type node {type(node).__name__}")

    def shallow(self, node: c_ast.Node):
        """A pointer's target: like canon, but a struct/union without its fields (they may recurse)."""
        n = node
        while True:
            if isinstance(n, c_ast.TypeDecl):
                n = n.type
            elif isinstance(n, c_ast.IdentifierType) and len(n.names) == 1 and n.names[0] in self.typedefs:
                n = self.typedefs[n.names[0]]
            else:
                break
        if isinstance(n, (c_ast.Struct, c_ast.Union)):
            return (type(n).__name__.lower(), n.name or "", None)
        if isinstance(n, c_ast.PtrDecl):
            return ("ptr", ("opaque",))
        return self.canon(n)

    def const(self, e: c_ast.Node) -> int:
        if isinstance(e, c_ast.Constant):
            s = e.value.rstrip("uUlL")
            if e.type == "char":
                return ord(eval(e.value))
            return int(s, 0) if not re.fullmatch(r"0\d+", s) else int(s, 8)
        if isinstance(e, c_ast.ID) and e.name in self.enums:
            return self.enums[e.name]
        if isinstance(e, c_ast.BinaryOp):
            a, b = self.const(e.left), self.const(e.right)
            return {"+": a + b, "-": a - b, "*": a * b, "/": a // b, "<<": a << b, ">>": a >> b,
                    "|": a | b, "&": a & b, "%": a % b}[e.op]
        if isinstance(e, c_ast.UnaryOp):
            if e.op == "-":
                return -self.const(e.expr)
            if e.op == "sizeof":
                t = e.expr if isinstance(e.expr, c_ast.Typename) else None
                if t is None:
                    raise Fail("sizeof of an expression")
                return size_align(self.canon(t))[0]
        if isinstance(e, c_ast.Cast):
            return self.const(e.expr)
        raise Fail(f"not a constant: {type(e).__name__}")


def walk(node: c_ast.Node):
    yield node
    for _, ch in node.children():
        yield from walk(ch)


def size_align(t) -> tuple[int, int]:
    k = t[0]
    if k == "prim":
        s = PRIMS[t[1]][0]
        return s, s
    if k in ("ptr", "enum"):
        return 4, 4
    if k == "array":
        s, a = size_align(t[1])
        if t[2] is None:
            raise Fail("size of an array without a dimension")
        return s * t[2], a
    if k in ("struct", "union"):
        off, al, mx = 0, 1, 0
        for _, ft in t[2]:
            s, a = size_align(ft)
            al = max(al, a)
            if k == "struct":
                off = (off + a - 1) // a * a + s
            else:
                mx = max(mx, s)
        size = off if k == "struct" else mx
        return (size + al - 1) // al * al, al
    raise Fail(f"no size for {t}")


def is_gfx(t) -> bool:
    return t[0] == "union" and t[2][0][0] == "words"


# ---------------------------------------------------------------- symbols

class Syms:
    """Atlas symbols of one version, and the C declarations' types (to write `&x[i]` etc.)."""

    def __init__(self, rows: list[dict], ver: str, types: Types):
        self.ver = ver
        self.types = types
        self.by_addr: dict[int, list[dict]] = {}
        for r in rows:
            if r[ver] and r["kind"] != "alias":
                self.by_addr.setdefault(int(r[ver], 16), []).append(r)
        self.addrs = sorted(self.by_addr)

    def label_at(self, a: int) -> dict | None:
        rs = self.by_addr.get(a)
        if not rs:
            return None
        rs = sorted(rs, key=lambda r: r["kind"] == "const")
        return rs[0]

    def containing(self, a: int) -> dict | None:
        import bisect
        i = bisect.bisect_right(self.addrs, a) - 1
        return self.label_at(self.addrs[i]) if i >= 0 else None


# ---------------------------------------------------------------- values

class Renderer:
    def __init__(self, ver: str, rom: bytes, syms: Syms, types: Types, tu: str, strings: dict[int, str],
                 notes: list[str]):
        self.ver, self.rom, self.syms, self.types, self.tu = ver, rom, syms, types, tu
        self.strings = strings  # rodata address -> string literal it may become
        self.notes = notes
        self.used_strings: list[int] = []

    def at(self, vram: int, n: int) -> bytes:
        o = vram - VRAM_TO_ROM
        return self.rom[o:o + n]

    def word(self, vram: int) -> int:
        return int.from_bytes(self.at(vram, 4), "big")

    def pointer(self, w: int, where: int, target_t) -> str:
        if w == 0:
            return "NULL"
        if w in self.strings:
            self.used_strings.append(w)
            return self.strings[w]
        r = self.syms.label_at(w)
        if r is not None and r["kind"] != "const":
            name = r["name"]
            REFS.add(name)
            if r["kind"] in ("func", "text"):
                return name
            t = self.canon_of(name)
            if t is not None:
                if t[0] == "array" or t == ("fn",):
                    return name
            elif target_t is not None and target_t[0] == "prim" and target_t[1].endswith("char"):
                return name  # undeclared label as a char buffer
            return f"&{name}"
        r = self.syms.containing(w)
        if r is None or r["kind"] in ("func", "text", "const"):
            raise Fail(f"{self.ver}: pointer 0x{w:08X} at 0x{where:08X} is not inside an atlas symbol")
        base = int(r[self.ver], 16)
        off = w - base
        name = r["name"]
        REFS.add(name)
        t = self.canon_of(name)
        if t is not None and t[0] == "array":
            es = size_align(t[1])[0]
            if off % es == 0:
                return f"&{name}[{off // es}]"
        self.notes.append(f"pointer 0x{w:08X} = {name} + 0x{off:X} written as a byte offset")
        return f"(void *)((u8 *){name} + 0x{off:X})" if t is not None and t[0] == "array" \
            else f"(void *)((u8 *)&{name} + 0x{off:X})"

    def canon_of(self, name: str):
        if self.types.decls.get(name) is not None:
            return self.types.canon(self.types.decls[name].type)
        found = DECLS.lookup(name, self.ver)
        return found[0] if found else None

    def value(self, t, vram: int) -> str:
        k = t[0]
        if k == "prim":
            size, fmt = PRIMS[t[1]]
            raw = self.at(vram, size)
            v = struct.unpack(">" + fmt, raw)[0]
            if fmt in "fd":
                return c_float(raw, fmt)
            if size == 4 and 0x80000400 <= v < 0x80400000 and self.syms.label_at(v) is not None:
                self.notes.append(f"0x{vram:08X}: integer 0x{v:08X} is the address of "
                                  f"{self.syms.label_at(v)['name']}")
            if fmt.islower() or v < 10:
                return str(v)
            return f"0x{v:X}"
        if k == "enum":
            return str(struct.unpack(">i", self.at(vram, 4))[0])
        if k == "ptr":
            return self.pointer(self.word(vram), vram, t[1])
        if k == "array":
            n = t[2]
            el = t[1]
            es = size_align(el)[0]
            if el[0] == "prim" and el[1] == "char" and n is not None:
                raw = self.at(vram, n).rstrip(b"\0")
                if len(raw) < n:
                    raw += b"\0"
                return c_string(raw)
            if is_gfx(el):
                return gfx_macros(self, vram, n)
            if not any(self.at(vram, n * es)):
                return "{ 0 }"
            k = n
            while k > 1 and not any(self.at(vram + (k - 1) * es, es)):
                k -= 1  # trailing zero elements are implied
            return brace([self.value(el, vram + i * es) for i in range(k)])
        if k == "struct":
            items, off = [], 0
            for _, ft in t[2]:
                s, a = size_align(ft)
                off = (off + a - 1) // a * a
                items.append(self.value(ft, vram + off))
                off += s
            return brace(items)
        if k == "union":
            s_all = size_align(t)[0]
            first = t[2][0][1]
            s_first = size_align(first)[0]
            if s_first != s_all and any(self.at(vram + s_first, s_all - s_first)):
                raise Fail(f"union at 0x{vram:08X}: bytes past its first member are not zero")
            return "{ " + self.value(first, vram) + " }" if first[0] != "struct" and first[0] != "array" \
                else brace([self.value(first, vram)])
        if k == "fn":
            raise Fail("function type as data")
        raise Fail(f"cannot render {t}")


def c_float(raw: bytes, fmt: str) -> str:
    v = struct.unpack(">" + fmt, raw)[0]
    if v != v or v in (float("inf"), float("-inf")):
        raise Fail(f"float {raw.hex()} is not finite")
    for p in range(1, 18):
        s = f"{v:.{p}g}"
        if struct.pack(">" + fmt, float(s)) == raw:
            break
    if "e" in s and 1e-4 <= abs(v) < 1e7:
        s = f"{Decimal(s):f}"
    if "e" not in s and "." not in s:
        s += ".0"
    return s + ("f" if fmt == "f" else "")


def c_string(b: bytes) -> str:
    """Literal for a char array of exactly len(b) bytes (a final NUL is implicit)."""
    if b and b[-1] == 0:
        b = b[:-1]
    out = []
    for c in b:
        ch = chr(c)
        if ch in '"\\':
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
            if cur and len(cur) + len(i) + 2 > 96:
                lines.append(cur.rstrip())
                cur = ""
            cur += i + ", "
        lines.append(cur.rstrip())
        return "{\n" + "\n".join("    " + ln for ln in lines) + "\n}"
    return "{\n" + "\n".join("    " + i.replace("\n", "\n    ") + "," for i in items) + "\n}"


def gfx_macros(r: Renderer, vram: int, n: int) -> str:
    """A Gfx array as gbi macros (pygfxd, F3DEX2); addresses as atlas symbols."""
    import pygfxd as g
    data = r.at(vram, n * 8)
    out: list[str] = []
    problems: list[str] = []

    def sym(addr: int) -> str:
        try:
            return r.pointer(addr, vram, None)
        except Fail as e:
            problems.append(str(e))
            return f"0x{addr:08X}"

    def addr_cb(addr, *rest):
        g.gfxd_puts(sym(addr))
        return 1

    def lights_cb(addr, *rest):
        g.gfxd_puts(sym(addr).lstrip("&"))
        return 1

    def macro_fn():
        g.gfxd_puts("    ")
        g.gfxd_macro_dflt()
        g.gfxd_puts(",\n")
        return 0

    g.gfxd_input_buffer(data)
    outb = bytes(max(len(data) * 100, 4096))
    outbuf = g.gfxd_output_buffer(outb, len(outb))
    g.gfxd_target(g.gfxd_f3dex2)
    g.gfxd_disable(g.GfxdCap.stop_on_end)  # an array can hold several display lists
    g.gfxd_enable(g.GfxdCap.emit_dec_color)
    g.gfxd_endian(g.GfxdEndian.big, 4)
    for cb in (g.gfxd_timg_callback, g.gfxd_cimg_callback, g.gfxd_zimg_callback, g.gfxd_tlut_callback,
               g.gfxd_dl_callback, g.gfxd_mtx_callback, g.gfxd_vtx_callback, g.gfxd_vp_callback,
               g.gfxd_light_callback, g.gfxd_lookat_callback):
        cb(addr_cb)
    g.gfxd_lightsn_callback(lights_cb)
    g.gfxd_macro_fn(macro_fn)
    g.gfxd_execute()
    text = g.gfxd_buffer_to_string(outbuf)
    if problems:
        raise Fail("; ".join(problems))
    out.append("{\n" + text.rstrip(",\n").rstrip() + ",\n}")
    return out[0]


# ---------------------------------------------------------------- the TU's C

def cpp_lines(src: Path, ver: str, extra: list[str]) -> str:
    cmd = ["cpp", "-undef", "-nostdinc", "-D__GNUC__=2", "-D__OPTIMIZE__", "-Dmips", "-D__mips__", "-D__mips",
           "-D_MIPS_SZINT=32", "-D_MIPS_SZLONG=32", "-D_LANGUAGE_C", "-D_MIPSEB", "-D__CHAR_UNSIGNED__",
           f"-D{MACRO[ver]}", "-DBUILD_VERSION=VERSION_I", "-DF3DEX_GBI_2", f"-I{ROOT/'include'}", f"-I{ROOT}",
           f"-I{ROOT/'ultralib/include'}", *extra, str(src)]
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=ROOT)
    if r.returncode:
        raise Fail(f"cpp failed: {r.stderr}")
    return r.stdout


def parse_tu(src: Path, ver: str) -> Types:
    text = cpp_lines(src, ver, ["-DM2CTX", "-D__attribute__(x)="])
    text = re.sub(r"case\s+([^:]+?)\s*\.\.\.\s*([^:]+?):", r"case \1:", text)
    text = re.sub(r"__asm__\s*(__volatile__)?\s*\([^;]*\)\s*;", "", text)
    try:
        ast = pycparser.CParser().parse(text, str(src))
    except pycparser.plyparser.ParseError as e:
        raise Fail(f"pycparser: {e}")
    return Types(ast)


def decl_line(name: str, files: list[Path]) -> tuple[Path, int, str] | None:
    """(file, line index, line) of the single-line `extern ... name ...;` declaration."""
    pat = re.compile(rf"^[ \t]*extern\b[^;()]*?(\(\s*\*\s*)?\b{re.escape(name)}\b[^;]*;.*$")
    for f in files:
        for i, ln in enumerate(f.read_text().splitlines()):
            if pat.match(ln):
                return f, i, ln
    return None


def header_files() -> list[Path]:
    return [h for d in ("include", "src", "lib") for h in sorted((ROOT / d).rglob("*.h"))]


def users_elsewhere(name: str, tu: str) -> list[str]:
    pat = re.compile(rf"(?<![\w]){re.escape(name)}(?![\w])")
    out = []
    for d in ("src", "lib", "boot"):
        for p in (ROOT / d).rglob("*"):
            if p.suffix not in (".c", ".s") or p.with_suffix("").relative_to(ROOT).as_posix() == tu:
                continue
            if pat.search(p.read_text(errors="replace")):
                out.append(p.relative_to(ROOT).as_posix())
    linked = set()
    for ln in (ROOT / "config/us/splat.us.yaml").read_text().splitlines():
        m = re.match(r"\s*- \[0x[0-9A-Fa-f]+, (data|bss), ([^\]]+)\]", ln) or \
            re.match(r"\s*- \{.*type: (data|bss),.*name: ([^ }]+)", ln)
        if m and m[2] != tu:
            linked.add(ROOT / "asm/us/data" / f"{m[2]}.{m[1]}.s")
    for p in sorted(linked):
        if p.exists() and pat.search(p.read_text(errors="replace")):
            out.append(p.relative_to(ROOT).as_posix())
    for p in (ROOT / "config").rglob("*.txt"):
        if p.name in ("symbol_addrs.txt",) or "undefined" in p.name:
            continue
        if pat.search(p.read_text()):
            out.append(p.relative_to(ROOT).as_posix())
    return out


def split_top(s: str) -> list[str]:
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            cur += ch
    return out + [cur]


def definition_text(decl: str, name: str, value: str | None, storage: str, dim: int | None) -> str:
    """`extern T name[..]; /* c */` -> `[static ]T name[..] = value; /* c */`."""
    m = re.match(r"^\s*extern\s+(.*?;)(.*)$", decl)
    body, comment = m[1], m[2].strip()
    body = body[:-1].rstrip()
    parts = split_top(body)
    if len(parts) > 1:  # `T a, b, *c`: keep the declarator of `name`
        first = re.match(r"^(.*?)(\(?\s*\**\s*\b\w+\b.*)$", parts[0])
        base = re.match(r"^((?:\w+\s+)*?\w+)\s*(\**\s*\(?\s*\**\s*\w+.*)$", parts[0].strip())
        if base is None:
            raise Fail(f"cannot split declaration {decl!r}")
        decls_ = [base[2]] + [x.strip() for x in parts[1:]]
        mine = next(x for x in decls_ if re.search(rf"\b{re.escape(name)}\b", x))
        body = f"{base[1]} {mine}".replace("* ", "*")
        comment = comment if len(parts) == 1 else ""
        del first
    if dim is not None:
        bytes_ = re.match(r"^(?:static\s+)?(?:const\s+)?(u8|s8|char|unsigned char)\b", body)
        d = f"0x{dim:X}" if bytes_ and dim >= 16 else str(dim)
        body = re.sub(rf"\b{re.escape(name)}\s*\[\s*\]", f"{name}[{d}]", body, count=1)
    if value is not None:
        body = f"{body} = {value}"
    out = f"{storage}{body};"
    if comment and "\n" in out:
        return f"{comment}\n{out}"
    if comment:
        out += " " + comment
    return out


def fallback_type(size: int, vram: int) -> tuple[str, tuple]:
    if size % 4 == 0 and vram % 4 == 0:
        return (f"u32 %s[{size // 4}]", ("array", ("prim", "unsigned int"), size // 4)) if size > 4 else \
            ("u32 %s", ("prim", "unsigned int"))
    if size % 2 == 0 and vram % 2 == 0:
        return (f"s16 %s[{size // 2}]", ("array", ("prim", "short"), size // 2)) if size > 2 else \
            ("s16 %s", ("prim", "short"))
    return (f"u8 %s[{size}]", ("array", ("prim", "unsigned char"), size)) if size > 1 else \
        ("u8 %s", ("prim", "unsigned char"))


# ---------------------------------------------------------------- planning

def data_align(t) -> int:
    """cc1n64's alignment of a variable: arrays, structs and unions at least word-aligned."""
    a = size_align(t)[1]
    return max(a, 4) if t[0] in ("array", "struct", "union") else a


def bss_align(size: int) -> int:
    """modern-asn64's alignment of a .lcomm/.comm (it sees only the size)."""
    return 8 if size > 4 else 1


def up(x: int, a: int) -> int:
    return (x + a - 1) // a * a


def pad_pieces(kind: str, off: int, gap: int) -> list[int]:
    """Sizes of the filler variables that cover [off, off + gap) under the section's alignment rule."""
    out = []
    while gap > 0:
        if kind == "data":
            if off % 2 or gap == 1:
                n = 1
            elif off % 4 or gap < 4:
                n = 2
            else:
                n = gap // 4 * 4
        else:
            r = (-off) % 8
            if gap <= 4 or r == 0:
                n = gap
            else:
                n = r if r <= 4 else r - 4
        out.append(n)
        off += n
        gap -= n
    return out


def pad_text(n: int, off: int) -> tuple[str, tuple]:
    if n % 4 == 0 and off % 4 == 0:
        return (f"u32 %s[{n // 4}]", ("array", ("prim", "unsigned int"), n // 4)) if n > 4 else \
            ("u32 %s", ("prim", "unsigned int"))
    if n == 2 and off % 2 == 0:
        return "s16 %s", ("prim", "short")
    return (f"u8 %s[{n}]", ("array", ("prim", "unsigned char"), n)) if n > 1 else ("u8 %s", ("prim", "unsigned char"))


BLOBS: dict[str, str] = {}  # name -> element type, from --blob
BLOB_SIZES: dict[str, int] = {}
INNER: dict[str, dict[str, tuple[str, int]]] = {}
STR_LEN: dict[tuple[str, int], int] = {}
REFS: set[str] = set()  # symbols the definitions point to
BSS_COMMENT = "/* .bss in link order, ahead of the headers: cc1n64 emits commons in order of first declaration. */"  # (version, string address) -> bytes with its NUL  # label inside a variable -> {ver: (variable, offset)}


class Entry:
    """One variable to define in one version."""

    def __init__(self, name: str, addr: int, t, text: str, value: str | None, pad: bool):
        self.name, self.addr, self.t, self.text, self.value, self.pad = name, addr, t, text, value, pad
        self.strings: set[int] = set()
        self.key = name
        self.extendable = False
        self.dim = None
        self.blob = None


_PARSED: dict = {}


def parsed(path: Path, ver: str) -> Types:
    """parse_tu, cached in build/data_c/ by the preprocessed text."""
    if (path, ver) not in _PARSED:
        import hashlib
        import pickle
        text = cpp_lines(path, ver, ["-DM2CTX", "-D__attribute__(x)="])
        h = hashlib.sha1(text.encode()).hexdigest()
        cache = ROOT / "build/data_c" / f"{h}.pickle"
        if cache.exists():
            _PARSED[(path, ver)] = pickle.loads(cache.read_bytes())
        else:
            ty = parse_tu(path, ver)
            cache.parent.mkdir(parents=True, exist_ok=True)
            sys.setrecursionlimit(100000)
            cache.write_bytes(pickle.dumps(ty))
            _PARSED[(path, ver)] = ty
    return _PARSED[(path, ver)]


class DeclIndex:
    """Where a global is declared (`extern`): the TU's own C, a header, or another C file."""

    def __init__(self):
        self.files: list[Path] | None = None
        self.texts: dict[Path, str] = {}

    def _load(self):
        if self.files is None:
            self.files = [p for d in ("src", "lib", "include") for p in sorted((ROOT / d).rglob("*"))
                          if p.suffix in (".c", ".h")]
            self.texts = {p: p.read_text(errors="replace") for p in self.files}

    def lookup(self, name: str, ver: str, own: Types | None = None, own_path: Path | None = None):
        """(canonical type, (file, line index, line)) of name's extern declaration, or None."""
        self._load()
        pat = re.compile(rf"^[ \t]*extern\b[^;()]*?(\(\s*\*\s*)?\b{re.escape(name)}\b[^;]*;.*$", re.M)
        cands = []
        if own_path is not None:
            cands.append(own_path)
        hs = [p for p in self.files if p.suffix == ".h" and pat.search(self.texts[p])]
        cs = [p for p in self.files if p.suffix == ".c" and p != own_path and pat.search(self.texts[p])]
        for f in cands + hs + cs:
            m = pat.search(self.texts[f])
            if not m:
                continue
            line_i = self.texts[f].count("\n", 0, m.start() + (1 if self.texts[f][m.start()] == "\n" else 0))
            line = self.texts[f].splitlines()[line_i]
            if f.suffix == ".c":
                src = f
            elif own_path is not None and own is not None and name in own.decls:
                src = own_path
            else:
                inc = f.relative_to(ROOT / "include").as_posix() if f.is_relative_to(ROOT / "include") \
                    else f.relative_to(ROOT).as_posix()
                src = next((p for p in self.files if p.suffix == ".c" and f'#include "{inc}"' in self.texts[p]), None)
                if src is None:
                    continue
            ty = own if (src == own_path and own is not None) else parsed(src, ver)
            d = ty.decls.get(name)
            if d is None:
                continue
            return ty.canon(d.type), (f, line_i, line)
        return None


DECLS = DeclIndex()


def plan_version(tu: str, kind: str, v: str, rows: list[dict], notes: list[str], pad_names: dict,
                 decls: dict) -> list[Entry]:
    cpath = ROOT / f"{tu}.c"
    files = [cpath, *header_files()]
    lo, hi = pieces(v)[(kind, tu)]
    rom = (ROOT / cf.BASEROMS[v]).read_bytes()
    types = parsed(cpath, v)
    syms = Syms(rows, v, types)
    strings = rodata_strings(tu, v, rows, rom) if kind == "data" else {}
    if hi is None:
        raise Fail(f"{v}: {tu}'s .bss piece has no end")
    labs = sorted((int(r[v], 16), r["name"], r) for r in rows
                  if r["kind"] == kind and r[v] and lo <= int(r[v], 16) < hi)
    out: list[Entry] = []
    off = 0          # end of what is placed so far, relative to lo
    gap_label: dict[int, str] = {}  # offset -> undeclared label there
    pending_pads: list[tuple[int, int]] = []

    last: list[Entry] = []
    sizes = {r["name"]: int(r["size"], 16) for _, _, r in labs if r["size"]}

    def fill(to: int, anchor: str) -> None:
        nonlocal off
        if to <= off:
            return
        if last and last[0].extendable and kind == "data":
            e = last[0]
            es = size_align(e.t[1])[0]
            if (to - off) % es == 0 and not any(rom[lo + off - VRAM_TO_ROM:lo + to - VRAM_TO_ROM]):
                n = e.t[2] + (to - off) // es
                e.t = ("array", e.t[1], n)
                e.dim = n
                rd = Renderer(v, rom, syms, types, tu, strings, notes)
                e.value = rd.value(e.t, e.addr)
                off = to
                return
        if last and last[0].extendable and kind == "bss":
            e = last[0]
            es = size_align(e.t[1])[0]
            if (to - off) % es == 0:
                n = e.t[2] + (to - off) // es
                e.t = ("array", e.t[1], n)
                e.dim = n
                off = to
                return
        if kind == "data" and any(rom[lo + off - VRAM_TO_ROM:lo + to - VRAM_TO_ROM]):
            notes.append(f"{v}: unlabelled data at 0x{lo + off:08X}-0x{lo + to:08X} before {anchor}: "
                         f"defined as unreferenced variables")
        idx = 0
        # one filler per undeclared label (and its atlas size), then alignment pieces
        cuts = {to}
        for o2, nm in gap_label.items():
            if off < o2 < to:
                cuts.add(o2)
            sz = sizes.get(nm)
            if sz and off <= o2 < o2 + sz < to:
                cuts.add(o2 + sz)
        sizes_list = []
        cur = off
        for c in sorted(cuts):
            sizes_list += pad_pieces(kind, cur, c - cur)
            cur = c
        for n in sizes_list:
            key = (anchor, to - off)
            name = gap_label.get(off) or pad_names.get(key) or (f"D_{lo + off:08X}" if v == "us" else f"D_{v}_{lo + off:08X}")
            if v == "us":
                pad_names[key] = name
            txt, t = pad_text(n, lo + off)
            val = None
            if kind == "data":
                raw = rom[lo + off - VRAM_TO_ROM:lo + off + n - VRAM_TO_ROM]
                val = (("0" if t[0] == "prim" else "{ 0 }") if not any(raw)
                       else Renderer(v, rom, syms, types, tu, strings, notes).value(t, lo + off))
            e = Entry(name, lo + off, t, txt, val, True)
            e.key = name
            out.append(e)
            last[:] = []
            off += n
            idx += 1

    for i, (a, name, row) in enumerate(labs):
        e_off = a - lo
        end = labs[i + 1][0] - lo if i + 1 < len(labs) else hi - lo
        if e_off < off:
            base = next(e for e in reversed(out) if e.addr <= a)
            INNER.setdefault(name, {})[v] = (base.name, a - base.addr)
            continue
        t = None
        found = DECLS.lookup(name, v, types, cpath)
        if found is not None:
            t, line = found
            decls.setdefault(name, line)
        if t is None:
            raw = rom[a - VRAM_TO_ROM:lo + end - VRAM_TO_ROM]
            if kind == "bss" or not any(raw):
                gap_label[e_off] = name
                continue
            # undeclared data with content: a variable of its own up to the next label
            txt, t = fallback_type(end - e_off, a)
            if name in BLOBS:
                n = int(row["size"], 16) if row["size"] else end - e_off
                txt, t = f"u8 %s[0x{n:X}]", ("array", ("prim", "unsigned char"), n)
                value = "{\n#include \"assets/code/%s.inc.c\"\n}" % name
                BLOB_SIZES[name] = n
                end = e_off + n
            else:
                value = Renderer(v, rom, syms, types, tu, strings, notes).value(t, a)
            fill(e_off, name)
            if up(off, data_align(t)) != e_off:
                raise Fail(f"{v}: {name} at 0x{a:08X} not reachable with its alignment")
            out.append(Entry(name, a, t, txt, value, False))
            last[:] = []
            off = end
            continue
        dim = None
        if t[0] == "array" and t[2] is None:
            es = size_align(t[1])[0]
            if kind == "bss" or t[1] != ("prim", "char"):
                span = int(row["size"], 16) if row["size"] else end - e_off
                if kind == "data" and not row["size"] and name not in BLOBS:
                    raw = rom[a - VRAM_TO_ROM:lo + end - VRAM_TO_ROM]
                    while span > es and not any(raw[span - es:span]):
                        span -= es  # trailing zero elements: padding or an undeclared filler
                    span = up(span, es)
                if span % es:
                    raise Fail(f"{v}: {name}[] spans 0x{span:X} bytes, not a multiple of 0x{es:X}")
                dim = span // es
            else:
                raw = rom[a - VRAM_TO_ROM:lo + end - VRAM_TO_ROM]
                dim = raw.index(0) + 1 if 0 in raw else end - e_off
            t = ("array", t[1], dim)
        size = size_align(t)[0]
        al = data_align(t) if kind == "data" else bss_align(size)
        if up(off, al) < e_off:
            fill(e_off, name)
        if up(off, al) != e_off:
            raise Fail(f"{v}: {name} would be at 0x{lo + up(off, al):08X}, the ROM has it at 0x{a:08X}")
        ent = Entry(name, a, t, decls[name][2], None, False)
        if kind == "data" and name in BLOBS:
            ent.value = "{\n#include \"assets/code/%s.inc.c\"\n}" % name
            ent.blob = size
            BLOB_SIZES[name] = size
        elif kind == "data":
            rd = Renderer(v, rom, syms, types, tu, strings, notes)
            ent.value = rd.value(t, a)
            ent.strings.update(rd.used_strings)
        ent.dim = dim
        ent.extendable = dim is not None and name not in BLOBS and not row["size"]
        out.append(ent)
        last[:] = [ent]
        off = e_off + size
    # the object's end: the next piece starts at the next 16-byte boundary
    total = hi - lo
    if kind == "data":
        raw = rom[lo + off - VRAM_TO_ROM:hi - VRAM_TO_ROM]
        nz = len(raw.rstrip(b"\0"))
        if nz:
            fill(off + up(nz, 4), "<end>")
    if up(off, 16) < total:
        g = total - off
        fill(off + up(g - 15, 4), "<end>")
    if up(off, 16) != total:
        raise Fail(f"{v}: {tu} .{kind} ends at +0x{off:X}, the piece is 0x{total:X}")
    return out


def plan(tu: str, kind: str, rows: list[dict], vers: list[str], notes: list[str]) -> list[dict]:
    """Merged entries over the versions: [{ver: Entry}] in order."""
    pad_names: dict = {}
    decls: dict = {}
    per = {v: plan_version(tu, kind, v, rows, notes, pad_names, decls) for v in ["us"] + [x for x in vers if x != "us"]}
    import difflib
    merged: list[dict] = [{"us": e} for e in per["us"]]
    for v in vers:
        if v == "us":
            continue
        keys_m = [next(iter(m.values())).key for m in merged]
        keys_v = [e.key for e in per[v]]
        sm = difflib.SequenceMatcher(a=keys_m, b=keys_v, autojunk=False)
        new: list[dict] = []
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == "equal":
                for k in range(i2 - i1):
                    merged[i1 + k][v] = per[v][j1 + k]
                    new.append(merged[i1 + k])
            else:
                new += merged[i1:i2]
                new += [{v: e} for e in per[v][j1:j2]]
        merged = new
    for m in merged:
        for e in m.values():
            e.decl = None if e.pad else decls.get(e.name)
    return merged


def rodata_strings(tu: str, ver: str, rows: list[dict], rom: bytes) -> dict[int, str]:
    """Addresses in TU's .rodata held by INCLUDE_RODATA stubs, mapped to string literals."""
    text = (ROOT / f"{tu}.c").read_text()
    stubs = re.findall(r'INCLUDE_RODATA\("[^"]+",\s*(\w+)\)', text)
    # also the TU's .rodata labels the C no longer names (strings written as literals)
    if ("rodata", tu) in pieces(ver):
        lo0, hi0 = pieces(ver)[("rodata", tu)]
        stubs += [r["name"] for r in rows if r["kind"] == "rodata" and r[ver] and lo0 <= int(r[ver], 16) < hi0
                  and r["name"] not in stubs and not re.search(rf"(?<!\w){r['name']}(?!\w)", text)
                  and not r["name"].startswith("jtbl_")]
    if ("rodata", tu) not in pieces(ver):
        return {}
    lo, hi = pieces(ver)[("rodata", tu)]
    labs = sorted(int(r[ver], 16) for r in rows if r["kind"] == "rodata" and r[ver] and lo <= int(r[ver], 16) < hi)
    out = {}
    for s in stubs:
        r = next((r for r in rows if r["name"] == s), None)
        if r is None or not r[ver]:
            continue
        a = int(r[ver], 16)
        # up to the next label that is not a stub (the labels sect_split adds at 16-byte
        # boundaries can fall inside a string)
        stub_addrs = {int(x[ver], 16) for x in rows if x["name"] in stubs and x[ver]}
        end = next((x for x in labs if x > a and x not in stub_addrs), hi)
        p = a
        while p < end:
            raw = rom[p - VRAM_TO_ROM:end - VRAM_TO_ROM]
            if 0 not in raw:
                break
            n = raw.index(0)
            if not all(0x20 <= c < 0x7F or c in (9, 10) for c in raw[:n]):
                break
            out[p] = c_string(raw[:n + 1])
            STR_LEN[(ver, p)] = n + 1
            p += n + 1
            p = (p + 3) & ~3
    return out


def stub_of(tu: str, ver: str, rows: list[dict], addr: int) -> str | None:
    text = (ROOT / f"{tu}.c").read_text()
    best = None
    for s in re.findall(r'INCLUDE_RODATA\("[^"]+",\s*(\w+)\)', text):
        r = next((r for r in rows if r["name"] == s), None)
        if r and r[ver] and int(r[ver], 16) <= addr and (best is None or int(r[ver], 16) > best[1]):
            best = (s, int(r[ver], 16))
    return best[0] if best else None


def render_items(items: list[dict], all_vers: list[str], kind: str) -> list[tuple[dict, str]]:
    out = []
    for m in items:
        texts: dict[str, str] = {}
        for v, e in m.items():
            if v.startswith("_"):
                continue
            storage = "static " if m["_static"] else ""
            if e.decl is not None:
                texts[v] = definition_text(e.decl[2], e.name, e.value, storage, getattr(e, "dim", None))
            else:
                body = e.text % e.name
                texts[v] = f"{storage}{body}" + (f" = {e.value};" if kind == "data" else ";")
        have = [v for v in all_vers if v in m]
        groups: dict[str, list[str]] = {}
        for v in have:
            groups.setdefault(texts[v], []).append(v)
        if len(groups) == 1 and len(have) == len(all_vers):
            out.append((m, texts[have[0]]))
            continue
        parts = []
        for n, (txt, vs) in enumerate(groups.items()):
            cond = " || ".join(f"defined({MACRO[v]})" for v in vs)
            parts.append(f"#{'if' if n == 0 else 'elif'} {cond}\n{txt}")
        out.append((m, "\n".join(parts) + "\n#endif"))
    return out


# ---------------------------------------------------------------- checking

def build_obj(cpath: Path, ver: str, tmp: Path, tu: str) -> Path:
    i_file = tmp / f"{ver}.i"
    subprocess.run([sys.executable, str(ROOT / "tools/libherc/code_inc.py"), ver, "--rom"], check=True)
    i_file.write_text(cpp_lines(cpath, ver, ["-P", f"-I{ROOT / 'build' / ver / 'include'}"]))
    opt = ["-O2", "-fno-builtin"] if tu.startswith("src/") else ["-O2"]
    sub = tmp / ver
    sub.mkdir(exist_ok=True)
    return cf.compile_obj("sn272", "modern", opt, i_file, sub)


def obj_symbols(o: Path) -> dict[str, tuple[int, str, str]]:
    """name -> (value, section, binding) from readelf."""
    out = {}
    secs = {}
    r = cf.must([f"{CROSS}readelf", "-SW", str(o)], "readelf").stdout
    for m in re.finditer(r"\[\s*(\d+)\]\s+(\S+)", r):
        secs[m[1]] = m[2]
    r = cf.must([f"{CROSS}readelf", "-sW", str(o)], "readelf").stdout
    for ln in r.splitlines():
        p = ln.split()
        if len(p) >= 8 and p[0].endswith(":") and p[0][:-1].isdigit():
            name = p[7]
            out[name] = (int(p[1], 16), secs.get(p[6], p[6]), p[4])
    return out


def section_relocs(o: Path, sec: str) -> list[tuple[int, str, int]]:
    """(offset, symbol, addend in place) of the R_MIPS_32 relocations of a section."""
    r = cf.must([f"{CROSS}readelf", "-rW", str(o)], "readelf").stdout
    out, cur = [], None
    for ln in r.splitlines():
        m = re.match(r"Relocation section '\.rela?(\S+)'", ln)
        if m:
            cur = m[1]
            continue
        m = re.match(r"\s*([0-9a-f]{8})\s+[0-9a-f]+\s+(R_MIPS_\w+)\s+[0-9a-f]+\s+(\S+)", ln)
        if m and cur == sec:
            out.append((int(m[1], 16), m[3], m[2]))
    return out


def check(tu: str, cpath: Path, vers: list[str], rows: list[dict], kinds: list[str]) -> list[str]:
    problems = []
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as td:
        tmp = Path(td)
        for v in vers:
            try:
                o = build_obj(cpath, v, tmp, tu)
            except SystemExit as e:
                return [f"{v}: {e}"]
            rom = (ROOT / cf.BASEROMS[v]).read_bytes()
            pc = pieces(v)
            syms = obj_symbols(o)
            addr_of = {r["name"]: int(r[v], 16) for r in rows if r[v] and r["kind"] != "alias"}
            base = {}
            for sec, k in ((".rodata", "rodata"), (".data", "data"), (".bss", "bss")):
                if (k, tu) in pc:
                    base[sec] = pc[(k, tu)][0]
            text = tus[tu][v].split("-")[0]
            base[".text"] = int(text, 16) + VRAM_TO_ROM
            for sec in (".rodata", ".data"):
                if sec.lstrip(".") not in kinds and not (sec == ".rodata" and "data" in kinds):
                    continue
                if (sec[1:], tu) not in pc:
                    continue
                raw = tmp / "sec.bin"
                cf.must([f"{CROSS}objcopy", "-O", "binary", "-j", sec, str(o), str(raw)], "objcopy")
                ours = bytearray(raw.read_bytes()) if raw.exists() else bytearray()
                lo, hi = pc[(sec[1:], tu)]
                want = rom[lo - VRAM_TO_ROM:hi - VRAM_TO_ROM]
                ours += bytes((-len(ours)) % 16)
                for off, sym, typ in section_relocs(o, sec):
                    if typ != "R_MIPS_32":
                        continue
                    add = int.from_bytes(ours[off:off + 4], "big")
                    if sym in base:
                        val = base[sym] + add
                    elif sym in syms and syms[sym][1] in base:
                        val = base[syms[sym][1]] + syms[sym][0] + add
                    elif sym in addr_of:
                        val = addr_of[sym] + add
                    else:
                        problems.append(f"{v} {sec}+0x{off:X}: relocation to {sym}, not in the atlas")
                        continue
                    ours[off:off + 4] = (val & 0xFFFFFFFF).to_bytes(4, "big")
                if bytes(ours) != want:
                    if len(ours) != len(want):
                        problems.append(f"{v} {sec}: 0x{len(ours):X} bytes, the ROM piece is 0x{len(want):X}")
                    bad = next((i for i in range(0, min(len(ours), len(want)), 4)
                                if ours[i:i + 4] != want[i:i + 4]), None)
                    if bad is not None:
                        problems.append(f"{v} {sec}: first difference at 0x{lo + bad:08X}: "
                                        f"{bytes(ours[bad:bad+4]).hex()} vs ROM {want[bad:bad+4].hex()}")
            if "bss" in kinds:
                lo, hi = pc[("bss", tu)]
                for name, (val, sec, bind) in syms.items():
                    if sec != ".bss" or name not in addr_of:
                        continue
                    if lo + val != addr_of[name]:
                        problems.append(f"{v} .bss: {name} at 0x{lo + val:08X}, atlas 0x{addr_of[name]:08X}")
                sz = cf.must([f"{CROSS}size", "-A", str(o)], "size").stdout
                m = re.search(r"^\.bss\s+(\d+)", sz, re.M)
                n = int(m[1]) if m else 0
                if hi is not None and (n + 15) // 16 * 16 != hi - lo:
                    problems.append(f"{v} .bss: 0x{n:X} bytes, the ROM piece is 0x{hi - lo:X}")
    return problems


# ---------------------------------------------------------------- writing

def first_function_line(lines: list[str]) -> int:
    """Index of the comment block or line that starts the first function definition."""
    for i, ln in enumerate(lines):
        if re.match(r"^[A-Za-z_][\w\s\*]*\b\w+\s*\([^;]*\)\s*\{\s*$", ln) and not ln.startswith(("typedef", "extern")):
            j = i
            while j > 0 and (lines[j - 1].startswith(("/*", " *", " */")) or lines[j - 1].strip().startswith("*")):
                j -= 1
            return j
        if ln.startswith("INCLUDE_"):
            return i
    return len(lines)


def entry_decl(m: dict):
    return next((e.decl for k, e in m.items() if not k.startswith("_") and e.decl is not None), None)


def type_includes(block: list[str]) -> list[str]:
    """Headers that define the types named in the definitions: include/types/*.h, else ultra64.h."""
    where: dict[str, str] = {}
    hs = [(h, f"types/{h.name}") for h in sorted((ROOT / "include/types").glob("*.h"))]
    hs += [(h, h.relative_to(ROOT).as_posix()) for h in sorted((ROOT / "lib").rglob("*.h"))]
    for h, inc in hs:
        for m in re.finditer(r"^\}\s*(\w+)\s*;|^typedef\s[^;{]*?\b(\w+)\s*;", h.read_text(errors="replace"), re.M):
            where.setdefault(m[1] or m[2], inc)
    out = ["ultra64.h"]
    for txt in block:
        m = re.match(r"^(?:static\s+)?(?:struct\s+)?(\w+)", txt)
        if m and m[1] in where and where[m[1]] not in out:
            out.append(where[m[1]])
    return out


def apply(tu: str, data_items: list[tuple[dict, str]], bss_items: list[tuple[dict, str]],
          rows: list[dict], vers: list[str]) -> None:
    cpath = ROOT / f"{tu}.c"
    lines = cpath.read_text().splitlines()
    hdr_edits: dict[Path, set[int]] = {}
    remove: set[int] = set()
    for m, _ in data_items + bss_items:
        d = entry_decl(m)
        if d is None:
            continue
        f, i, _ = d
        if f == cpath:
            remove.add(i)
        elif m["_static"]:
            hdr_edits.setdefault(f, set()).add(i)
    # where each data item goes: at the stub that holds its strings, or in the top block
    stub_pos: dict[str, int] = {}
    for i, ln in enumerate(lines):
        mm = re.match(r'INCLUDE_RODATA\("[^"]+",\s*(\w+)\);', ln)
        if mm:
            stub_pos[mm[1]] = i
    at_stub: dict[int, list[str]] = {}
    top: list[str] = []
    cur: list[str] = top
    used_stubs: set[str] = set()
    for m, txt in data_items:
        stubs = set()
        for v, e in m.items():
            if not v.startswith("_"):
                stubs |= {stub_of(tu, v, rows, s) for s in e.strings}
                stubs |= {stub_of(tu, v, rows, s + STR_LEN.get((v, s), 1) - 1) for s in e.strings}
        stubs.discard(None)
        if stubs:
            first = min(stubs, key=lambda s: stub_pos.get(s, 10 ** 9))
            used_stubs |= stubs
            cur = at_stub.setdefault(stub_pos[first], [])
        cur.append(txt)
    bss_block = [txt for _, txt in bss_items]
    ins = first_function_line(lines)
    # .bss goes before the TU headers: cc1n64 emits commons in order of first declaration
    bss_at = ins
    hdr_inc = [i for i, ln in enumerate(lines[:ins]) if re.match(r'#include "(src|lib)/', ln)]
    if bss_block and hdr_inc:
        bss_at = hdr_inc[0]
        need = type_includes(bss_block)
        have = set(lines[:bss_at])
        # the file's own macros that the definitions use move up with them
        hoist = []
        used = set(re.findall(r"\b[A-Z_][A-Z0-9_]+\b", "\n".join(bss_block)))
        for i, ln in enumerate(lines[bss_at:ins], start=bss_at):
            mm = re.match(r"#define\s+(\w+)\b", ln)
            if mm and mm[1] in used:
                hoist.append(ln)
                remove.add(i)
        bss_block = [f'#include "{h}"' for h in need if f'#include "{h}"' not in have] + [""] + \
            (hoist + [""] if hoist else []) + [BSS_COMMENT] + bss_block
    out = []
    for i, ln in enumerate(lines):
        if i == bss_at and bss_block:
            out += bss_block + [""]
        if i == ins and top:
            out += top + [""]
        if i in remove:
            continue
        mm = re.match(r'INCLUDE_RODATA\("[^"]+",\s*(\w+)\);', ln)
        if mm and mm[1] in used_stubs:
            if i in at_stub:
                out += at_stub[i]
            continue
        if i in at_stub:
            out += at_stub[i]
        out.append(ln)
    if ins >= len(lines):
        out += top + (bss_block if bss_at >= len(lines) else [])
    # headers that declare what the definitions point to
    own = parsed(cpath, vers[0])
    need_inc = []
    for name in sorted(REFS):
        if name in own.decls or name in own.funcs or any(re.search(rf"\b{name}\b", x) for x in top + bss_block
                                                           if re.match(rf"^(static\s+)?[\w\s\*]*\b{name}\b", x)):
            continue
        DECLS._load()
        pat = re.compile(rf"^[ \t]*(extern\b[^;]*|[\w\s\*]+\()\b{re.escape(name)}\b", re.M)
        h = next((f for f in DECLS.files if f.suffix == ".h" and pat.search(DECLS.texts[f])), None)
        if h is None:
            continue
        inc = h.relative_to(ROOT / "include").as_posix() if h.is_relative_to(ROOT / "include") \
            else h.relative_to(ROOT).as_posix()
        if f'#include "{inc}"' not in out and inc not in need_inc:
            need_inc.append(inc)
    if need_inc:
        last = max(i for i, ln in enumerate(out) if ln.startswith("#include"))
        out[last + 1:last + 1] = [f'#include "{h}"' for h in need_inc]
    seen_inc: set[str] = set()
    dedup = []
    for ln in out:
        if ln.startswith("#include "):
            if ln in seen_inc:
                continue
            seen_inc.add(ln)
        dedup.append(ln)
    text = "\n".join(dedup) + "\n"
    text = re.sub(r"\n{3,}", "\n\n", text)
    cpath.write_text(text)
    for f, idx in hdr_edits.items():
        hl = f.read_text().splitlines()
        f.write_text("\n".join(ln for i, ln in enumerate(hl) if i not in idx) + "\n")


def new_rows(tu: str, kind: str, items: list[dict], rows: list[dict]) -> list[dict]:
    """Atlas rows for the filler variables that have none."""
    have = {r["name"] for r in rows}
    out = []
    for m in items:
        es = {v: e for v, e in m.items() if not v.startswith("_")}
        e0 = next(iter(es.values()))
        if e0.name in have or not e0.pad:
            continue
        row = {k: "" for k in atlas.SYM_FIELDS}
        row.update(name=e0.name, kind=kind, tu=tu, status="auto", scope="static" if m["_static"] else "",
                   size=f"0x{size_align(e0.t)[0]:X}", notes="unreferenced",
                   **{v: f"{e.addr:08X}" for v, e in es.items()})
        out.append(row)
    return out


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("tu")
    ap.add_argument("--data", action="store_true")
    ap.add_argument("--bss", action="store_true")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--keep", action="store_true", help="with --write: keep the C even when it does not match")
    ap.add_argument("--blob", action="append", default=[], metavar="NAME",
                    help="image data: initialize NAME from assets/code/NAME.inc.c (tools/libherc/code_inc.py)")
    a = ap.parse_args()
    for b in a.blob:
        BLOBS[b] = "u8"
    tu = a.tu.removesuffix(".c")
    kinds = [k for k in ("data", "bss") if getattr(a, k)] or ["data", "bss"]
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    tus = {r["tu"]: r for r in atlas.read_csv(atlas.TUS, atlas.TU_FIELDS)}
    vers = [v for v in atlas.VERSIONS if tus[tu][v]]
    kinds = [k for k in kinds if config_kind("us", k, tu) == k]
    if not kinds:
        print(f"{tu}: nothing to do (no generated data/bss piece)")
        return 0
    notes: list[str] = []
    cpath = ROOT / f"{tu}.c"
    added: list[dict] = []
    try:
        data_items: list[tuple[dict, str]] = []
        bss_items: list[tuple[dict, str]] = []
        if "data" in kinds:
            items = plan(tu, "data", rows, vers, notes)
            for m in items:
                d = entry_decl(m)
                name = next(e.name for k, e in m.items() if not k.startswith("_"))
                m["_static"] = (d is None or d[0] == cpath) and not users_elsewhere(name, tu)
            data_items = render_items(items, vers, "data")
            added += new_rows(tu, "data", items, rows)
        if "bss" in kinds:
            items = plan(tu, "bss", rows, vers, notes)
            k = len(items)
            for i, m in enumerate(items):
                d = entry_decl(m)
                name = next(e.name for kk, e in m.items() if not kk.startswith("_"))
                if (d is not None and d[0] != cpath) or users_elsewhere(name, tu):
                    k = i
                    break
            for i, m in enumerate(items):
                m["_static"] = i < k
            bss_items = render_items(items, vers, "bss")
            added += new_rows(tu, "bss", items, rows)
    except Fail as e:
        print(f"{tu}: {e}")
        return 1
    for name, per in INNER.items():
        used = users_elsewhere(name, tu) or re.search(rf"(?<!\w){name}(?!\w)", cpath.read_text())
        if not used:
            notes.append(f"{name} lies inside {next(iter(per.values()))[0]} and nothing uses it: not defined")
            continue
        groups: dict[tuple, list[str]] = {}
        for v, bo in per.items():
            groups.setdefault(bo, []).append(v)
        k = "bss" if any(name == r["name"] and r["kind"] == "bss" for r in rows) else "data"
        lines = []
        for n, ((base, off), vs) in enumerate(groups.items()):
            line = f"FIELD_SYMBOL({name}, {base}, 0x{off:X});"
            if len(groups) > 1 or len(vs) != len(vers):
                cond = " || ".join(f"defined({MACRO[x]})" for x in vs)
                line = f"#{'if' if n == 0 else 'elif'} {cond}\n{line}"
            lines.append(line)
        if len(groups) > 1 or any(len(vs) != len(vers) for vs in groups.values()):
            lines.append("#endif")
        fake = {"_static": False}
        (bss_items if k == "bss" else data_items).append((fake, "\n".join(lines)))
    for _, txt in data_items + bss_items:
        print(txt)
    for n in notes:
        print(f"note: {n}")
    if not a.write:
        return 0
    backup = {p: p.read_text() for p in [cpath, atlas.SYMBOLS, *header_files()]}
    if BLOB_SIZES:
        for r in rows:
            if r["name"] in BLOB_SIZES:
                r["size"] = f"0x{BLOB_SIZES[r['name']]:X}"
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows)
    try:
        apply(tu, data_items, bss_items, rows, vers)
        problems = check(tu, cpath, vers, rows + added, kinds)
    except BaseException as e:
        problems = [f"{type(e).__name__}: {e}"]
    if problems and a.keep:
        print("error (C kept for inspection):\n  " + "\n  ".join(problems))
        return 1
    if problems:
        print("error: the C does not reproduce the ROM:\n  " + "\n  ".join(problems))
        for p, t in backup.items():
            if p.read_text() != t:
                p.write_text(t)
        return 1
    if added or BLOB_SIZES:
        atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, rows + added)
    for k in kinds:
        set_config_kind(tu, k)
    print(f"wrote {tu}.c ({', '.join(kinds)}), {len(added)} new atlas row(s); configs now "
          f"`.{'`/`.'.join(kinds)}`")
    return 0


if __name__ == "__main__":
    sys.exit(main())
