"""Resource types as editable files, and back: each codec turns an entry's data into one file plus
manifest parameters (`decode`) and that file back into the data (`encode`).

| type | file | encode reads |
|---|---|---|
| `tlut` | 16x16 RGBA PNG, one pixel per color | the pixels (RGBA16: 5 bits per channel, alpha bit = alpha >= 128) |
| `ci8` | indexed PNG, palette = the TLUT it is drawn with (or grey) | the indices; the palette is only for viewing |
| `i8` | greyscale PNG | the pixels |
| `image` | RGBA PNG; `bpp` (16/32) and header word `w3` in the manifest | the pixels |
| `strings` | text, one `<n>\\t<string>` line per string (`Strings_Get(table, n)`) | the strings in order |
| other | `.bin`, the data unchanged | the bytes |

Text uses the game font's characters (`strings.FONT0`); a byte with no glyph is `\\xNN`, and a
backslash is `\\\\`. `rsc_split` keeps the `.bin` of any entry whose file does not encode back to
the same bytes, so a split always rebuilds the ROM.
"""
from __future__ import annotations

import io
import re
import struct

import png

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


CODECS = {"tlut": Tlut(), "ci8": Ci8(), "i8": I8(), "image": Image(), "strings": Strings()}
RAW = Raw()


def codec(rtype: str):
    return CODECS.get(rtype, RAW)
