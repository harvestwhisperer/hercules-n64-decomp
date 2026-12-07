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

from . import dialogfile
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


def dump_json(obj) -> bytes:
    """JSON with one line per object or list of at most 100 characters that holds no object."""
    def flat(v):
        return not isinstance(v, (dict, list)) or (
            isinstance(v, list) and all(not isinstance(x, (dict, list)) for x in v))

    def small(v):
        if not isinstance(v, (dict, list)):
            return True
        items = v.values() if isinstance(v, dict) else v
        return len(json.dumps(v, ensure_ascii=False)) <= 100 and all(flat(x) for x in items)

    def fmt(v, ind):
        if small(v):
            return json.dumps(v, ensure_ascii=False)
        pad = " " * (ind + 1)
        if isinstance(v, dict):
            items = [f"{pad}{json.dumps(k)}: {fmt(x, ind + 1)}" for k, x in v.items()]
            return "{\n" + ",\n".join(items) + "\n" + " " * ind + "}"
        return "[\n" + ",\n".join(pad + fmt(x, ind + 1) for x in v) + "\n" + " " * ind + "]"

    return (fmt(obj, 0) + "\n").encode()


# --- directory codecs: ext "/", decode -> ({name: bytes}, params), encode(read(name), params) ---

TEXBANK_FMT = {1: ("ci4", 4), 3: ("ci8", 8), 4: ("rgba16", 16), 5: ("rgba32", 32)}
TEXBANK_CODE = {name: (f, bits) for f, (name, bits) in TEXBANK_FMT.items()}


def unpack4(data: bytes) -> bytes:
    return bytes(v for b in data for v in (b >> 4, b & 15))


def pack4(idx: bytes) -> bytes:
    return bytes(idx[i] << 4 | idx[i + 1] for i in range(0, len(idx), 2))


class TexBank:
    """Level texture bank: index.json (per entry its PNG, format, flags, TLUT size, padding) and
    one PNG per entry; CI4/CI8 entries are indexed PNGs whose palette is the entry's own TLUT.

    Bank: u32 count, u32 offset[count], zeros to 8 bytes, the entries. Entry: u8 format (1 CI4,
    3 CI8, 4 RGBA16, 5 RGBA32), u8 flags, u8 log2 width, u8 log2 height, u8 TLUT colors - 1 (CI
    only), 3 zero bytes; CI: the TLUT (RGBA16) padded with zeros to 4 colors; the texels; `pad`
    zero bytes."""
    ext = "/"

    def decode(self, data, ctx):
        n = struct.unpack_from(">I", data, 0)[0]
        offs = [struct.unpack_from(">I", data, 4 + 4 * k)[0] for k in range(n)] + [len(data)]
        files, index = {}, []
        for k in range(n):
            ent = data[offs[k]:offs[k + 1]]
            f, flags, lw, lh, tc = ent[:5]
            name, bits = TEXBANK_FMT[f]
            w, h = 1 << lw, 1 << lh
            row = {"file": f"{k:03d}_{name}.png", "format": name, "flags": flags}
            if f in (1, 3):
                colors = tc + 1
                tex = 8 + 2 * ((colors + 3) & ~3)
                texels = ent[tex:tex + w * h * bits // 8]
                idx = unpack4(texels) if bits == 4 else texels
                pal = [rgba16_to_rgba8(p) for p in struct.unpack_from(f">{colors}H", ent, 8)]
                pal += [(0, 0, 0, 255)] * (max(idx) + 1 - len(pal))
                files[row["file"]] = write_png(w, h, idx, palette=pal)
                row["tlut_colors"] = colors
                end = tex + len(texels)
            else:
                texels = ent[8:8 + w * h * bits // 8]
                files[row["file"]] = write_png(w, h, rgba16_pixels(texels) if bits == 16 else texels, alpha=True)
                end = 8 + len(texels)
            row["pad"] = len(ent) - end
            index.append(row)
        files["index.json"] = (json.dumps({"entries": index}, indent=1) + "\n").encode()
        return files, {}

    def encode(self, read, params):
        index = json.loads(read("index.json"))["entries"]
        ents = []
        for row in index:
            f, bits = TEXBANK_CODE[row["format"]]
            blob = read(row["file"])
            if f in (1, 3):
                r = png.Reader(bytes=blob)
                w, h, rows, info = r.read()
                idx = b"".join(bytes(x) for x in rows)
                colors = row["tlut_colors"]
                pal = info["palette"][:colors]
                tlut = b"".join(struct.pack(">H", rgba8_to_rgba16(*(c if len(c) == 4 else (*c, 255)))) for c in pal)
                body = tlut + bytes(-len(tlut) % 8) + (pack4(idx) if bits == 4 else idx)
                tc = colors - 1
            else:
                w, h, px = read_png(blob, "rgba")
                body = rgba16_data(px) if bits == 16 else px
                tc = 0
            lw, lh = w.bit_length() - 1, h.bit_length() - 1
            if 1 << lw != w or 1 << lh != h:
                raise ValueError(f"{row['file']}: {w}x{h} is not a power of two")
            ents.append(bytes([f, row["flags"], lw, lh, tc, 0, 0, 0]) + body + bytes(row["pad"]))
        n = len(ents)
        head = struct.pack(">I", n)
        first = (4 + 4 * n + 7) & ~7 if n else 4
        offs, pos = [], first
        for e in ents:
            offs.append(pos)
            pos += len(e)
        head += b"".join(struct.pack(">I", o) for o in offs)
        return head + bytes(first - len(head)) + b"".join(ents)


CODECS = {"tlut": Tlut(), "ci8": Ci8(), "i8": I8(), "image": Image(), "strings": Strings(), "texbank": TexBank(), "dialog": Dialog(), "mojo": Mojo()}
RAW = Raw()


def codec(rtype: str):
    return CODECS.get(rtype, RAW)
