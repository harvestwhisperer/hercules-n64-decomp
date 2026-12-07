"""Resource types as editable files, and back: each codec turns an entry's data into one file plus
manifest parameters (`decode`) and that file back into the data (`encode`).

| type | file | encode reads |
|---|---|---|
| `tlut` | 16x16 RGBA PNG, one pixel per color | the pixels (RGBA16: 5 bits per channel, alpha bit = alpha >= 128) |
| `ci8` | indexed PNG, palette = the TLUT it is drawn with (or grey) | the indices; the palette is only for viewing |
| `i8` | greyscale PNG | the pixels |
| `image` | RGBA PNG; `bpp` (16/32) and header word `w3` in the manifest | the pixels |
| `strings` | text, one `<n>\\t<string>` line per string (`Strings_Get(table, n)`) | the strings in order |
| `dialog` | JSON: dialogs with their fields, texts, ops, conditions (operator by name), animations, cameras, choices (`Dialog`) | the JSON |
| `mojo` | JSON: the level's chunks in order, fields by chunk type (`Mojo`) | the JSON |
| `texbank` | directory: `index.json` + a PNG per entry (`TexBank`) | index and PNGs; a CI palette is the entry's TLUT |
| other | `.bin`, the data unchanged | the bytes |

Text uses the game font's characters (`strings.FONT0`); a byte with no glyph is `\\xNN`, and a
backslash is `\\\\`. `rsc_split` keeps the `.bin` of any entry whose file does not encode back to
the same bytes, so a split always rebuilds the ROM.
"""
from __future__ import annotations

import io
import json
import re
import struct

import png

from . import dialogfile, modelcmd, modelfile
from .strings import FONT0

FONT0_BYTE = {ch: b for b, ch in FONT0.items()}


# --- RGBA16 -------------------------------------------------------------------------------------

def rgba16_to_rgba8(px: int) -> tuple[int, int, int, int]:
    r, g, b = (px >> 11) & 0x1F, (px >> 6) & 0x1F, (px >> 1) & 0x1F
    return (r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, 255 if px & 1 else 0)


def rgba8_to_rgba16(r: int, g: int, b: int, a: int) -> int:
    return (r >> 3) << 11 | (g >> 3) << 6 | (b >> 3) << 1 | (1 if a >= 128 else 0)


def rgba16_pixels(data: bytes) -> bytes:
    return b"".join(bytes(rgba16_to_rgba8(p)) for p in struct.unpack(f">{len(data) // 2}H", data))


def rgba16_data(rgba: bytes) -> bytes:
    return b"".join(struct.pack(">H", rgba8_to_rgba16(*rgba[i:i + 4])) for i in range(0, len(rgba), 4))


# --- PNG ----------------------------------------------------------------------------------------

def write_png(w: int, h: int, pixels: bytes, *, alpha: bool = False, greyscale: bool = False,
              palette: list | None = None) -> bytes:
    fh = io.BytesIO()
    planes = 1 if palette or greyscale else 4 if alpha else 3
    rows = [pixels[y * w * planes:(y + 1) * w * planes] for y in range(h)]
    png.Writer(w, h, alpha=alpha, greyscale=greyscale, palette=palette, bitdepth=8).write(fh, rows)
    return fh.getvalue()


def read_png(blob: bytes, mode: str) -> tuple[int, int, bytes]:
    """(width, height, pixels): mode `index` (palette indices), `grey` or `rgba` (8 bits each)."""
    r = png.Reader(bytes=blob)
    if mode == "index":
        w, h, rows, info = r.read()
        if "palette" not in info:
            raise ValueError("not an indexed PNG")
    elif mode == "grey":
        w, h, rows, info = r.asDirect()
        if not info["greyscale"] or info["alpha"]:
            raise ValueError("not a greyscale PNG without alpha")
    else:
        w, h, rows, info = r.asRGBA8()
    if info["bitdepth"] != 8:
        raise ValueError(f"bit depth {info['bitdepth']}, expected 8")
    return w, h, b"".join(bytes(row) for row in rows)


# --- codecs -------------------------------------------------------------------------------------

class Raw:
    ext = ".bin"

    def decode(self, data: bytes, ctx: dict) -> tuple[bytes, dict]:
        return data, {}

    def encode(self, blob: bytes, params: dict) -> bytes:
        return blob


class Tlut:
    ext = ".png"

    def decode(self, data, ctx):
        return write_png(16, len(data) // 32, rgba16_pixels(data), alpha=True), {}

    def encode(self, blob, params):
        w, h, px = read_png(blob, "rgba")
        if w != 16:
            raise ValueError(f"TLUT PNG is {w} wide, expected 16")
        return rgba16_data(px)


class Ci8:
    ext = ".png"

    def decode(self, data, ctx):
        w, h = ctx["dims"]
        tlut = ctx.get("tlut_data")
        pal = ([rgba16_to_rgba8(p) for p in struct.unpack(">256H", tlut)] if tlut
               else [(k, k, k) for k in range(256)])
        params = {"tlut": ctx["tlut"]} if tlut else {}
        return write_png(w, h, data, palette=pal), params

    def encode(self, blob, params):
        return read_png(blob, "index")[2]


class I8:
    ext = ".png"

    def decode(self, data, ctx):
        w, h = ctx["dims"]
        return write_png(w, h, data, greyscale=True), {}

    def encode(self, blob, params):
        return read_png(blob, "grey")[2]


class Image:
    ext = ".png"

    def decode(self, data, ctx):
        w, h, bpp, w3 = struct.unpack_from(">4I", data, 0)
        texels = data[0x10:]
        px = rgba16_pixels(texels) if bpp == 16 else texels
        return write_png(w, h, px, alpha=True), {"bpp": bpp, "w3": w3}

    def encode(self, blob, params):
        w, h, px = read_png(blob, "rgba")
        bpp = params["bpp"]
        return struct.pack(">4I", w, h, bpp, params["w3"]) + (rgba16_data(px) if bpp == 16 else px)


class Strings:
    ext = ".txt"

    def decode(self, data, ctx):
        if not data.endswith(b"\0"):
            raise ValueError("does not end with NUL")
        lines = [f"{n}\t{text_decode(s)}" for n, s in enumerate(data[:-1].split(b"\0"))]
        return ("\n".join(lines) + "\n").encode(), {}

    def encode(self, blob, params):
        out = []
        for k, line in enumerate(blob.decode().split("\n")[:-1]):
            n, _, text = line.partition("\t")
            if n != str(k):
                raise ValueError(f"line {k + 1}: index {n!r}, expected {k}")
            out.append(text_encode(text) + b"\0")
        return b"".join(out)


def text_decode(b: bytes) -> str:
    return "".join("\\\\" if c == 0x5C else FONT0[c] if c in FONT0 else f"\\x{c:02X}" for c in b)


def ascii_decode(b: bytes) -> str:
    """An identifier the game compares but does not draw (dialog names): ASCII, `\\xNN` otherwise."""
    return "".join("\\\\" if c == 0x5C else chr(c) if 0x20 <= c < 0x7F else f"\\x{c:02X}" for c in b)


def ascii_encode(s: str) -> bytes:
    out = bytearray()
    for tok in re.findall(r"\\x[0-9A-Fa-f]{2}|\\\\|.", s, re.S):
        if tok == "\\\\":
            out.append(0x5C)
        elif tok.startswith("\\x") and len(tok) == 4:
            out.append(int(tok[2:], 16))
        elif 0x20 <= ord(tok) < 0x7F:
            out.append(ord(tok))
        else:
            raise ValueError(f"character {tok!r} is not ASCII")
    return bytes(out)


def text_encode(s: str) -> bytes:
    out = bytearray()
    for tok in re.findall(r"\\x[0-9A-Fa-f]{2}|\\\\|.", s, re.S):
        if tok == "\\\\":
            out.append(0x5C)
        elif tok.startswith("\\x") and len(tok) == 4:
            out.append(int(tok[2:], 16))
        elif tok in FONT0_BYTE:
            out.append(FONT0_BYTE[tok])
        else:
            raise ValueError(f"character {tok!r} has no glyph in the font")
    return bytes(out)


class Dialog:
    """Dialog file (dialogfile.py) as JSON: per dialog its fields, texts in the font's characters,
    ops `{idx, mul, add}` (value = value * mul + add), conditions with the operator by name; dialog
    names, which the game compares but never draws, in ASCII."""
    ext = ".json"
    OPS = ("==", "<", "<=", ">", ">=", "&", "&&", "|", "||", "!=")
    FIELDS = {"varOps": ("idx", "mul", "add"), "itemOps": ("idx", "mul", "add"),
              "conds": ("idx", "kind", "op", "value", "ref", "next"),
              "anims": ("obj", "anim", "speed", "loops", "count"), "cams": ("obj", "obj2", "mode")}

    def _rows(self, key, rows):
        out = []
        for r in rows:
            row = dict(zip(self.FIELDS[key], r))
            if key == "conds" and 0 <= row["op"] < len(self.OPS):
                row["op"] = self.OPS[row["op"]]
            out.append(row)
        return out

    def _unrows(self, key, rows):
        return [[self.OPS.index(r[k]) if key == "conds" and k == "op" and isinstance(r[k], str) else r[k]
                 for k in self.FIELDS[key]] for r in rows]

    def decode(self, data, ctx):
        f = dialogfile.parse(data)
        dialogs = []
        for dlg in f["dialogs"]:
            j = {}
            for k, v in dlg.items():
                if k in self.FIELDS:
                    j[k] = self._rows(k, v)
                elif k == "name":
                    j[k] = ascii_decode(v)
                elif k == "question":
                    j[k] = None if v is None else text_decode(v)
                elif k == "pages":
                    j[k] = [text_decode(t) for t in v]
                elif k == "choices":
                    j[k] = [{ck: (text_decode(cv) if ck == "text" else self._rows(ck, cv) if ck in self.FIELDS else cv)
                             for ck, cv in ch.items()} for ch in v]
                else:
                    j[k] = v
            dialogs.append(j)
        out = {"unk2": f["unk2"], "dialogs": dialogs}
        if f["pads"]:
            out["pads"] = f["pads"]
        return dump_json(out), {}

    def encode(self, blob, params):
        j = json.loads(blob)
        dialogs = []
        for dlg in j["dialogs"]:
            d = {}
            for k, v in dlg.items():
                if k in self.FIELDS:
                    d[k] = self._unrows(k, v)
                elif k == "name":
                    d[k] = ascii_encode(v)
                elif k == "question":
                    d[k] = None if v is None else text_encode(v)
                elif k == "pages":
                    d[k] = [text_encode(t) for t in v]
                elif k == "choices":
                    d[k] = [{ck: (text_encode(cv) if ck == "text" else self._unrows(ck, cv) if ck in self.FIELDS else cv)
                             for ck, cv in ch.items()} for ch in v]
                else:
                    d[k] = v
            dialogs.append(d)
        return dialogfile.build({"unk2": j["unk2"], "dialogs": dialogs, "pads": j.get("pads", {})})


class Mojo:
    """Level layout as JSON: `chunks`, one object per chunk in order, `t` its type (hex) and its
    fields by schema (research/decomp/mojo.md); a chunk that does not fit its schema keeps its
    body as hex (`body`). Names are ASCII, padded with zeros to their field."""
    ext = ".json"
    # type -> fields: (name, struct format | "aN" = N-byte name)
    SCHEMA = {
        0x02: (("rotation", "3i"),), 0x03: (("key", "i"), ("value", "i")), 0x04: (("draw_class", "i"),),
        0x11: (("name", "a10"), ("model", "H"), ("w", "I")), 0x21: (("name", "a10"), ("model", "H"), ("w", "I")),
        0x22: (("name", "a10"), ("model", "H"), ("w", "I")),
        0x12: (("position", "3i"),), 0x24: (("position", "3i"),), 0x33: (("position", "3i"),),
        0x53: (("position", "3i"),), 0x13: (("level", "a16"),), 0x31: (("actor_type", "i"),),
        0x51: (("w", "2I"),),
    }
    ZERO_DEFAULT = ("w",)  # left out when zero

    @staticmethod
    def _size(fmt):
        return int(fmt[1:]) if fmt[0] == "a" else struct.calcsize(">" + fmt)

    def _decode_body(self, t, body):
        fields = self.SCHEMA.get(t, ())
        if sum(self._size(f) for _, f in fields) != len(body):
            return {"body": body.hex()} if body else {}
        out, o = {}, 0
        for name, fmt in fields:
            n = self._size(fmt)
            if fmt[0] == "a":
                out[name] = ascii_decode(body[o:o + n].rstrip(b"\0"))
            else:
                v = list(struct.unpack_from(">" + fmt, body, o))
                v = v[0] if len(v) == 1 else v
                if not (name in self.ZERO_DEFAULT and not any(v if isinstance(v, list) else [v])):
                    out[name] = v
            o += n
        return out

    def _encode_body(self, t, c):
        if "body" in c:
            return bytes.fromhex(c["body"])
        out = bytearray()
        for name, fmt in self.SCHEMA.get(t, ()):
            if fmt[0] == "a":
                b = ascii_encode(c[name])
                n = int(fmt[1:])
                if len(b) > n:
                    raise ValueError(f"{name} {c[name]!r} is longer than {n} bytes")
                out += b + bytes(n - len(b))
            else:
                v = c.get(name, 0 if fmt[0] != "2" else [0, 0])
                out += struct.pack(">" + fmt, *(v if isinstance(v, list) else [v]))
        return bytes(out)

    def decode(self, data, ctx):
        if data[:4] != b"MOJO":
            raise ValueError("no MOJO magic")
        chunks, o = [], 4
        while True:
            t, ln = struct.unpack_from(">HH", data, o)
            if ln & 1 or ln < 4:
                raise ValueError(f"chunk at 0x{o:X}: length {ln}")
            chunks.append({"t": f"0x{t:X}", **self._decode_body(t, data[o + 4:o + ln])})
            o += ln
            if t == 0xFFFF:
                break
        if o != len(data):
            raise ValueError("data after the 0xFFFF chunk")
        return dump_json({"chunks": chunks}), {}

    def encode(self, blob, params):
        out = bytearray(b"MOJO")
        for c in json.loads(blob)["chunks"]:
            t = int(c["t"], 16)
            body = self._encode_body(t, c)
            out += struct.pack(">HH", t, 4 + len(body)) + body
        return bytes(out)


class Ska:
    """Skeletal animation as JSON: the header fields and, per key and node, the offset from the
    model's bind pose in stream units (`r` rotation in 2pi / 2^rot_shift, `t` translation x model
    scale, `s` scale steps when flags bit 0; docs/resources.md "ska"). The encoder writes the
    stream as the original tool did, which every animation of every version follows: values are
    second differences of the offsets (keys 0 and 1 set the delta); each key's widths are the
    least that hold its values (15 and 16 bits use the 17-bit code); a node's rotation width is
    the least that holds its values, at least 1; its scale and translation channels exist iff it
    has a nonzero value; a scale or translation triple is sent iff nonzero, a rotation axis iff
    nonzero (stored as value - 1 when positive, in at least 1 bit)."""
    ext = ".json"

    def decode(self, data, ctx):
        from . import ska
        dec = ska.decode(data)
        offs = [[[0, 0, 0], [0, 0, 0], [0, 0, 0]] for _ in range(dec["nodes"])]
        delta = [[[0, 0, 0], [0, 0, 0], [0, 0, 0]] for _ in range(dec["nodes"])]
        keys = []
        for ki, key in enumerate(dec["changes"]):
            row = []
            for k, ch in enumerate(key):
                for j in range(3):
                    for a in range(3):
                        delta[k][j][a] = ch[j][a] if ki < 2 else delta[k][j][a] + ch[j][a]
                        offs[k][j][a] += delta[k][j][a]
                node = {"r": list(offs[k][1]), "t": list(offs[k][2])}
                if dec["flags"] & 1:
                    node = {"s": list(offs[k][0]), **node}
                row.append(node)
            keys.append(row)
        j = {"nodes": dec["nodes"], "key_step": dec["key_step"], "rot_shift": dec["rot_shift"],
             "flags": dec["flags"], "scale_range": dec["scale_range"], "keys": keys}
        return dump_json(j), {}

    @staticmethod
    def _need(v):
        """Signed bits that hold v (0 for 0)."""
        w = 0 if v == 0 else 1
        while not -(1 << w >> 1) <= v < (1 << w >> 1) and v:
            w += 1
        return w

    @staticmethod
    def _code(w):
        if w > 17:
            raise ValueError(f"value needs {w} bits (at most 17)")
        return 15 if w >= 15 else w

    def encode(self, blob, params):
        j = json.loads(blob)
        n, flags = j["nodes"], j["flags"]
        comps = ("s", "r", "t")
        # changes[key][node][comp] from the offsets
        offs = [[[node.get(c, [0, 0, 0]) for c in comps] for node in key] for key in j["keys"]]
        changes = []
        for ki, key in enumerate(offs):
            row = []
            for k in range(n):
                cur = key[k]
                if ki == 0:
                    ch = [list(v) for v in cur]
                else:
                    prev = offs[ki - 1][k]
                    ch = [[c - p for c, p in zip(cur[x], prev[x])] for x in range(3)]
                    if ki >= 2:
                        pp = offs[ki - 2][k]
                        ch = [[d - (p - q) for d, p, q in zip(ch[x], prev[x], pp[x])] for x in range(3)]
                row.append(ch)
            changes.append(row)
        stored = lambda v: v - 1 if v > 0 else v  # noqa: E731
        chans = []
        for k in range(n):
            sc = any(any(key[k][0]) for key in changes)
            tr = any(any(key[k][2]) for key in changes)
            rbits = max([1] + [self._need(stored(v)) for key in changes for v in key[k][1] if v])
            chans.append((sc, tr, 17 if rbits >= 15 else rbits))
        acc, pos = 0, 0

        def put(v, w):
            nonlocal acc, pos
            acc |= (v & ((1 << w) - 1)) << pos
            pos += w

        for sc, tr, rb in chans:
            put(int(sc) << 5 | int(tr) << 4 | self._code(rb), 6)
        for key in changes:
            sw = max([0] + [self._need(v) for ch in key for v in ch[0]]) if flags & 1 else 0
            rw = max([0] + [max(1, self._need(stored(v))) for ch in key for v in ch[1] if v])
            tw = max([0] + [self._need(v) for ch in key for v in ch[2]])
            sw, rw, tw = (17 if w >= 15 else w for w in (sw, rw, tw))
            if flags & 1:
                put(self._code(sw), 4)
            put(self._code(rw), 4)
            put(self._code(tw), 4)
            for (sc, tr, rb), ch in zip(chans, key):
                if flags & 1 and sc and sw:
                    put(int(any(ch[0])), 1)
                    if any(ch[0]):
                        for v in ch[0]:
                            put(v & ((1 << sw) - 1), sw)
                if rw > 0:
                    w = min(rw, rb)
                    put(sum(1 << a for a in range(3) if ch[1][a]), 3)
                    for v in ch[1]:
                        if v:
                            put(stored(v) & ((1 << w) - 1), w)
                if tr and tw:
                    put(int(any(ch[2])), 1)
                    if any(ch[2]):
                        for v in ch[2]:
                            put(v & ((1 << tw) - 1), tw)
        stream = acc.to_bytes((pos + 7) // 8, "little")
        shifts = (j["rot_shift"] - 1) << 4 | (j["key_step"] - 1)
        head = struct.pack(">HHHBB", 0x100, len(j["keys"]), n, shifts, flags)
        if flags & 1:
            head += struct.pack(">2f", *j["scale_range"])
        return head + bytes(stream)


def dump_json(obj) -> bytes:
    """JSON with one line per object or list of at most 100 characters that holds no object."""
    def flat(v):
        return not isinstance(v, (dict, list)) or (
            isinstance(v, list) and all(not isinstance(x, (dict, list)) for x in v))

    def fmt(v, ind):
        if not isinstance(v, (dict, list)):
            return json.dumps(v, ensure_ascii=False)
        items = v.values() if isinstance(v, dict) else v
        if all(flat(x) for x in items):
            one = json.dumps(v, ensure_ascii=False)
            if len(one) <= 100:
                return one
        pad = " " * (ind + 1)
        if isinstance(v, dict):
            body = ",\n".join(f"{pad}{json.dumps(k)}: {fmt(x, ind + 1)}" for k, x in v.items())
            return "{\n" + body + "\n" + " " * ind + "}"
        return "[\n" + ",\n".join(pad + fmt(x, ind + 1) for x in v) + "\n" + " " * ind + "]"

    return (fmt(obj, 0) + "\n").encode()


# --- directory codecs: ext "/", decode -> ({name: bytes}, params), encode(read(name), params) ---

TEXBANK_FMT = {1: ("ci4", 4), 3: ("ci8", 8), 4: ("rgba16", 16), 5: ("rgba32", 32)}
TEXBANK_CODE = {name: (f, bits) for f, (name, bits) in TEXBANK_FMT.items()}


def unpack4(data: bytes) -> bytes:
    return bytes(v for b in data for v in (b >> 4, b & 15))


def pack4(idx: bytes) -> bytes:
    return bytes(idx[i] << 4 | idx[i + 1] for i in range(0, len(idx), 2))


def texture_size(ent: bytes) -> int:
    """Bytes of a texture (texture bank entry layout, below) without padding."""
    f, _, lw, lh, tc = ent[:5]
    bits = TEXBANK_FMT[f][1]
    tlut = 2 * ((tc + 1 + 3) & ~3) if f in (1, 3) else 0
    return 8 + tlut + (1 << lw) * (1 << lh) * bits // 8


def texture_decode(ent: bytes) -> tuple[bytes, dict]:
    """A texture as (PNG, fields); a CI4/CI8 texture is an indexed PNG whose palette is its TLUT."""
    f, flags, lw, lh, tc = ent[:5]
    if ent[5:8] != bytes(3):
        raise ValueError("texture header bytes 5-7 are not zero")
    name, bits = TEXBANK_FMT[f]
    w, h = 1 << lw, 1 << lh
    row = {"format": name, "flags": flags}
    if f in (1, 3):
        colors = tc + 1
        tex = 8 + 2 * ((colors + 3) & ~3)
        if any(ent[8 + 2 * colors:tex]):
            raise ValueError("TLUT padding is not zero")
        texels = ent[tex:tex + w * h * bits // 8]
        idx = unpack4(texels) if bits == 4 else texels
        pal = [rgba16_to_rgba8(p) for p in struct.unpack_from(f">{colors}H", ent, 8)]
        pal += [(0, 0, 0, 255)] * (max(idx) + 1 - len(pal))
        row["tlut_colors"] = colors
        return write_png(w, h, idx, palette=pal), row
    if tc:
        raise ValueError("TLUT size in an RGBA texture")
    texels = ent[8:8 + w * h * bits // 8]
    return write_png(w, h, rgba16_pixels(texels) if bits == 16 else texels, alpha=True), row


def texture_encode(blob: bytes, row: dict) -> bytes:
    f, bits = TEXBANK_CODE[row["format"]]
    if f in (1, 3):
        w, h, rows, info = png.Reader(bytes=blob).read()
        if "palette" not in info:
            raise ValueError("not an indexed PNG")
        idx = b"".join(bytes(x) for x in rows)
        colors = row["tlut_colors"]
        tlut = b"".join(struct.pack(">H", rgba8_to_rgba16(*(c if len(c) == 4 else (*c, 255))))
                        for c in info["palette"][:colors])
        body = tlut + bytes(-len(tlut) % 8) + (pack4(idx) if bits == 4 else idx)
        tc = colors - 1
    else:
        w, h, px = read_png(blob, "rgba")
        body = rgba16_data(px) if bits == 16 else px
        tc = 0
    lw, lh = w.bit_length() - 1, h.bit_length() - 1
    if 1 << lw != w or 1 << lh != h:
        raise ValueError(f"{w}x{h} is not a power of two")
    return bytes([f, row["flags"], lw, lh, tc, 0, 0, 0]) + body


class TexBank:
    """Level texture bank: index.json (per entry its PNG, format, flags, TLUT size, padding) and
    one PNG per entry; CI4/CI8 entries are indexed PNGs whose palette is the entry's own TLUT.

    Bank: u32 count, u32 offset[count], zeros to 8 bytes, the entries. Entry (also a model's
    texture): u8 format (1 CI4, 3 CI8, 4 RGBA16, 5 RGBA32), u8 flags, u8 log2 width, u8 log2
    height, u8 TLUT colors - 1 (CI only), 3 zero bytes; CI: the TLUT (RGBA16) padded with zeros to
    4 colors; the texels; `pad` zero bytes."""
    ext = "/"

    def decode(self, data, ctx):
        n = struct.unpack_from(">I", data, 0)[0]
        offs = [struct.unpack_from(">I", data, 4 + 4 * k)[0] for k in range(n)] + [len(data)]
        files, index = {}, []
        for k in range(n):
            ent = data[offs[k]:offs[k + 1]]
            pngb, row = texture_decode(ent)
            row = {"file": f"{k:03d}_{row['format']}.png", **row, "pad": len(ent) - texture_size(ent)}
            files[row["file"]] = pngb
            index.append(row)
        files["index.json"] = (json.dumps({"entries": index}, indent=1) + "\n").encode()
        return files, {}

    def encode(self, read, params):
        index = json.loads(read("index.json"))["entries"]
        ents = [texture_encode(read(row["file"]), row) + bytes(row["pad"]) for row in index]
        n = len(ents)
        first = (4 + 4 * n + 7) & ~7 if n else 4
        offs, pos = [], first
        for e in ents:
            offs.append(pos)
            pos += len(e)
        head = struct.pack(">I", n) + b"".join(struct.pack(">I", o) for o in offs)
        return head + bytes(first - len(head)) + b"".join(ents)


class Model:
    """RSP model (modelfile.py) as a directory: `model.json` (header fields, nodes, texture table,
    vertices `[x, y, z, flag, s, t, c0, c1, c2, c3]`, and the gap bytes some models hold),
    `commands.txt` (the command stream as text, modelcmd.py) and a PNG per texture of its own
    (`tex_NN_<format>.png`, as in texture banks; a texture that does not convert stays hex in
    `data`). A `dls` list in `model.json` (one hex string per command) is read instead of
    `commands.txt` when it is there."""
    ext = "/"

    def decode(self, data, ctx):
        m = modelfile.parse(data)
        files = {}
        j = {k: m[k] for k in ("version", "flags", "dl_count", "root", "u12", "scale")}
        j["ext"] = m["ext"].hex()
        j["nodes"] = [{**n, "name": ascii_decode(n["name"])} for n in m["nodes"]]
        texs = []
        for k, t in enumerate(m["textures"]):
            row = {"name": None if t["name"] is None else ascii_decode(t["name"]), "index": t["index"], "w0A": t["w0A"]}
            if t["texture"] is not None:
                try:
                    pngb, fields = texture_decode(t["texture"])
                    if texture_encode(pngb, fields) != t["texture"]:
                        raise ValueError
                    row["file"] = f"tex_{k:02d}_{fields['format']}.png"
                    row.update(fields)
                    files[row["file"]] = pngb
                except (ValueError, KeyError):
                    row["data"] = t["texture"].hex()
            texs.append(row)
        j["textures"] = texs
        j["vertices"] = m["vertices"]
        notes = []
        for t in texs:
            where = t.get("file") or ("data" in t and "hex") or f"bank {t['index']}"
            notes.append(f"{t['name']} ({where})" if t["name"] else where)
        files["commands.txt"] = modelcmd.text(m["dls"], [n["name"] for n in j["nodes"]], notes).encode()
        for k in ("gaps", "offsets"):
            if m.get(k):
                j[k] = m[k]
        files["model.json"] = dump_json(j)
        return files, {}

    def encode(self, read, params):
        j = json.loads(read("model.json"))
        m = {k: j[k] for k in ("version", "flags", "dl_count", "root", "u12", "scale")}
        m["ext"] = bytes.fromhex(j["ext"])
        m["nodes"] = [{**n, "name": ascii_encode(n["name"])} for n in j["nodes"]]
        texs = []
        for row in j["textures"]:
            t = {"name": None if row["name"] is None else ascii_encode(row["name"]), "index": row["index"],
                 "w0A": row["w0A"], "texture": None}
            if "data" in row:
                t["texture"] = bytes.fromhex(row["data"])
            elif "file" in row:
                t["texture"] = texture_encode(read(row["file"]), row)
            texs.append(t)
        m["textures"] = texs
        m["vertices"] = j["vertices"]
        if "dls" in j:
            m["dls"] = [[bytes.fromhex(c) for c in cmds] for cmds in j["dls"]]
        else:
            m["dls"] = modelcmd.build(read("commands.txt").decode(), len(m["vertices"]))
        m["gaps"] = j.get("gaps", {})
        if "offsets" in j:
            m["offsets"] = j["offsets"]
        return modelfile.build(m)


class SkaLE(Ska):
    """`ska` whose header words are little-endian (the stream is the same): as `ska`."""

    @staticmethod
    def _swap(data: bytes, src: str, dst: str) -> bytes:
        return struct.pack(dst + "HHHBB", *struct.unpack_from(src + "HHHBB", data, 0)) + data[8:]

    def decode(self, data, ctx):
        return super().decode(self._swap(data, "<", ">"), ctx)

    def encode(self, blob, params):
        return self._swap(super().encode(blob, params), ">", "<")


class CHeader:
    """A C source file packed as a resource (the dialog label enum): its text as it is (CRLF)."""
    ext = ".h"

    def decode(self, data, ctx):
        data.decode("ascii")
        return data, {}

    def encode(self, blob, params):
        return blob


class TabLE:
    """Little-endian table from the PC tools (docs/resources.md "Leftovers") as JSON: magic,
    version, GUID, three header words, records of four words."""
    ext = ".json"

    def decode(self, data, ctx):
        import uuid
        magic, version = struct.unpack_from("<HH", data, 0)
        words = list(struct.unpack_from("<3I", data, 0x14))
        if (len(data) - 0x20) % 16:
            raise ValueError("records are 16 bytes")
        recs = [list(struct.unpack_from("<4I", data, o)) for o in range(0x20, len(data), 16)]
        guid = "{" + str(uuid.UUID(bytes_le=data[4:0x14])).upper() + "}"
        return dump_json({"magic": magic, "version": version, "guid": guid, "words": words, "records": recs}), {}

    def encode(self, blob, params):
        import uuid
        j = json.loads(blob)
        out = struct.pack("<HH", j["magic"], j["version"]) + uuid.UUID(j["guid"]).bytes_le
        out += struct.pack("<3I", *j["words"])
        return out + b"".join(struct.pack("<4I", *r) for r in j["records"])


CODECS = {"tlut": Tlut(), "ci8": Ci8(), "i8": I8(), "image": Image(), "strings": Strings(), "texbank": TexBank(),
          "dialog": Dialog(), "mojo": Mojo(), "ska": Ska(), "model": Model(), "ska_le": SkaLE(),
          "text_c": CHeader(), "tab_le": TabLE()}
RAW = Raw()


def codec(rtype: str):
    return CODECS.get(rtype, RAW)
