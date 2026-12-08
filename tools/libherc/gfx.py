"""The F3DEX2 display list the game builds from a model (Model_Convert, src/game/gfx/model.c),
as gbi macros (pygfxd: libgfxd, the library form of glank's gfxdis).

    PYTHONPATH=tools python3 -m libherc.gfx MODEL [...] [-o DIR]

MODEL is a model resource (`.bin`, as `libherc.extract` writes them) or a split model directory
(`assets/<ver>/rsc/NNNN_model.../`). Without `-o` the listing goes to stdout; with it, to
`DIR/<name>.gfx.c`.

`make split` and the build write the listing of every split model into its directory as
`model.gfx.c` (`sync`), from what the build packs: a view, never read back. The bank textures come
from the texture bank the manifest row names (`texbank`, chosen by the split from the levels).

The game writes real pointers; the listing names what they point at: `&node_mtx[n]` (the node
matrices, the game's segment 1), `&vtx[k]` (the model's vertex table), `tex_NN` and `tex_NN_tlut`
(texels and palette of texture NN of the model's table, in the model or in the level texture
bank). Bank textures not given are left out of the list (a note says which).

It follows Model_Convert for any model slot: the slots that skip texture loads (fire spell to
ice block) or coordinate edits (front-end logo), and Model_ConvertMode2, are not modelled.
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

from . import modelcmd

SEG_MTX, SEG_MODEL, SEG_BANK = 0x01000000, 0x06000000, 0x0E000000  # bank: texture k at k << 16

# G_IM_FMT and G_IM_SIZ values and the per-size constants of gbi.h
FMT_RGBA, FMT_CI = 0, 2
SIZ_4b, SIZ_8b, SIZ_16b, SIZ_32b = 0, 1, 2, 3
SIZ_BYTES = {SIZ_4b: 0, SIZ_8b: 1, SIZ_16b: 2, SIZ_32b: 4}
SIZ_LINE_BYTES = {SIZ_4b: 0, SIZ_8b: 1, SIZ_16b: 2, SIZ_32b: 2}
SIZ_LOAD_BLOCK = {SIZ_4b: SIZ_16b, SIZ_8b: SIZ_16b, SIZ_16b: SIZ_16b, SIZ_32b: SIZ_32b}
SIZ_SHIFT = {SIZ_4b: 2, SIZ_8b: 1, SIZ_16b: 0, SIZ_32b: 0}
SIZ_INCR = {SIZ_4b: 3, SIZ_8b: 1, SIZ_16b: 0, SIZ_32b: 0}
TX_LOADTILE, TX_RENDERTILE = 7, 0
TT_NONE, TT_RGBA16 = 0, 2 << 14


class Dl:
    """F3DEX2 command words (gbi.h with F3DEX_GBI_2)."""

    def __init__(self):
        self.out = bytearray()

    def w(self, w0: int, w1: int = 0) -> None:
        self.out += struct.pack(">II", w0 & 0xFFFFFFFF, w1 & 0xFFFFFFFF)

    def pipe_sync(self): self.w(0xE7000000)
    def load_sync(self): self.w(0xE6000000)
    def tile_sync(self): self.w(0xE8000000)
    def end(self): self.w(0xDF000000)

    def othermode(self, cmd: int, sft: int, n: int, data: int):
        self.w(cmd << 24 | (32 - sft - n) << 8 | (n - 1), data)

    def alpha_compare_threshold(self): self.othermode(0xE2, 0, 2, 1)   # G_AC_THRESHOLD
    def texture_lut(self, tt: int): self.othermode(0xE3, 14, 2, tt)
    def blend_color(self, rgba: int): self.w(0xF9000000, rgba)

    def matrix_load(self, addr: int):  # G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH
        self.w(0xDA000000 | ((64 - 1) // 8) << 19 | (2 ^ 1), addr)

    def vertex(self, addr: int, n: int, v0: int):
        self.w(0x01000000 | n << 12 | (v0 + n) << 1, addr)

    def modify_vertex(self, vtx: int, where: int, val: int):
        self.w(0x02000000 | where << 16 | vtx * 2, val)

    @staticmethod
    def _tri(a, b, c, flag):
        a, b, c = (a, b, c) if flag == 0 else (b, c, a) if flag == 1 else (c, a, b)
        return a * 2 << 16 | b * 2 << 8 | c * 2

    def tri1(self, a, b, c, flag): self.w(0x05000000 | self._tri(a, b, c, flag))
    def tri2(self, a, b, c, f0, d, e, f, f1): self.w(0x06000000 | self._tri(a, b, c, f0), self._tri(d, e, f, f1))

    def texture_image(self, fmt, siz, width, addr):
        self.w(0xFD000000 | fmt << 21 | siz << 19 | (width - 1), addr)

    def tile(self, fmt, siz, line, tmem, tile, pal, cmt, maskt, shiftt, cms, masks, shifts):
        self.w(0xF5000000 | fmt << 21 | siz << 19 | line << 9 | tmem,
               tile << 24 | pal << 20 | cmt << 18 | maskt << 14 | shiftt << 10 | cms << 8 | masks << 4 | shifts)

    def load_block(self, tile, uls, ult, lrs, dxt):
        self.w(0xF3000000 | uls << 12 | ult, tile << 24 | min(lrs, 2047) << 12 | dxt)

    def tile_size(self, tile, uls, ult, lrs, lrt):
        self.w(0xF2000000 | uls << 12 | ult, tile << 24 | lrs << 12 | lrt)

    def load_tlut_cmd(self, tile, count):
        self.w(0xF0000000, tile << 24 | count << 14)

    def load_texture_block(self, addr, fmt, siz, width, height, pal, cms, cmt, masks, maskt, shifts, shiftt):
        words = max(1, width * SIZ_BYTES[siz] // 8)
        dxt = ((1 << 11) + words - 1) // words
        self.texture_image(fmt, SIZ_LOAD_BLOCK[siz], 1, addr)
        self.tile(fmt, SIZ_LOAD_BLOCK[siz], 0, 0, TX_LOADTILE, 0, cmt, maskt, shiftt, cms, masks, shifts)
        self.load_sync()
        self.load_block(TX_LOADTILE, 0, 0, ((width * height + SIZ_INCR[siz]) >> SIZ_SHIFT[siz]) - 1, dxt)
        self.pipe_sync()
        self.tile(fmt, siz, ((width * SIZ_LINE_BYTES[siz]) + 7) >> 3, 0, TX_RENDERTILE, pal,
                  cmt, maskt, shiftt, cms, masks, shifts)
        self.tile_size(TX_RENDERTILE, 0, 0, (width - 1) << 2, (height - 1) << 2)

    def load_tlut(self, addr, tmem, count):  # gDPLoadTLUT_pal16 / _pal256
        self.texture_image(FMT_RGBA, SIZ_16b, 1, addr)
        self.tile_sync()
        self.tile(0, 0, 0, tmem, TX_LOADTILE, 0, 0, 0, 0, 0, 0, 0)
        self.load_sync()
        self.load_tlut_cmd(TX_LOADTILE, count)
        self.pipe_sync()


def convert(d: bytes, bank: dict[int, bytes] | None = None) -> tuple[bytes, dict[int, str], list[str]]:
    """F3DEX2 words Model_Convert builds from model resource `d`, the names of the addresses in
    them, and notes on what it could not resolve. `bank` maps level texture bank indices to their
    entries (texture header + data)."""
    (_ver, _flags, nvtx, _ndl, _nn, _root, nt, _u, _ono, ote, ovt, ocm) = struct.unpack_from(">HHiihhhHIIII", d, 0)
    texs, notes = [], []
    names = {SEG_MODEL + ovt + 16 * k: f"&vtx[{k}]" for k in range(nvtx)}
    for k in range(nt):
        _name, off, idx = struct.unpack_from(">IIh", d, ote + 12 * k)
        if off:
            texs.append((SEG_MODEL + off, d[off:off + 8]))
        else:
            ent = (bank or {}).get(idx)
            texs.append((SEG_BANK + (k << 16), ent[:8] if ent else None))
    g = Dl()
    g.alpha_compare_threshold()
    g.blend_color(0)
    g.pipe_sync()
    vtx_index = vtx_base = 0
    for c in modelcmd.parse_streams(d, ocm)[0]:
        op = c[0]
        if op == 0:
            g.matrix_load(SEG_MTX + ((c[1] + (c[2] << 8)) << 6))
        elif op == 1:
            n = c[1] & 0x3F
            g.vertex(SEG_MODEL + ovt + 16 * vtx_index, n, vtx_base)
            vtx_index += n
            vtx_base += n
        elif op in (2, 3):
            g.modify_vertex(c[1], 0x10 if op == 2 else 0x14, struct.unpack_from(">I", c, 2)[0])
        elif op in (4, 5):
            vtx_base = 0
            tris = []
            for k in range(1, len(c), 2):
                v = c[k] << 8 | c[k + 1]
                a, b, cc = v & 0x1F, (v >> 5) & 0x1F, (v >> 10) & 0x1F
                tris.append((a, b, cc, a))
            if op == 4:
                g.tri1(*tris[0])
            else:
                g.tri2(*tris[0], *tris[1])
        elif op == 6:
            cms, cmt = c[4] & 3, (c[4] >> 2) & 3
            g.pipe_sync()
            addr, hdr = texs[c[2]]
            if hdr is None:
                notes.append(f"texture {c[2]} is in the level texture bank (not given): load left out")
                continue
            fmt, _tflags, masks, maskt, pal = hdr[:5]
            w, h = 1 << masks, 1 << maskt
            texels = addr + 8
            if fmt in (1, 3):
                tlut = texels
                names[tlut] = f"tex_{c[2]:02d}_tlut"
                texels += ((pal + 1 + 3) & ~3) * 2
            names[texels] = f"tex_{c[2]:02d}"
            if fmt in (1, 3):
                if fmt == 1:
                    g.load_texture_block(texels, FMT_CI, SIZ_4b, w, h, 0, cms, cmt, masks, maskt, 0, 0)
                    g.load_tlut(tlut, 256, 15)
                else:
                    g.load_texture_block(texels, FMT_CI, SIZ_8b, w, h, 0, cms, cmt, masks, maskt, 0, 0)
                    g.load_tlut(tlut, 256, 255)
                g.texture_lut(TT_RGBA16)
            elif fmt in (4, 5):
                g.load_texture_block(texels, FMT_RGBA, SIZ_16b if fmt == 4 else SIZ_32b, w, h, 0,
                                     cms, cmt, masks, maskt, 0, 0)
                g.texture_lut(TT_NONE)
    g.pipe_sync()
    g.end()
    return bytes(g.out), names, notes


def disassemble(words: bytes, names: dict[int, str]) -> str:
    """The words as gbi macros, one per line, addresses by `names` (`&node_mtx[n]` for segment 1)."""
    import pygfxd as g

    def name(addr: int) -> str:
        if addr >> 24 == SEG_MTX >> 24:
            return f"&node_mtx[{(addr & 0xFFFFFF) // 0x40}]"
        return names.get(addr, f"0x{addr:08X}")

    def addr_cb(addr, *rest):
        g.gfxd_puts(name(addr))
        return 1

    def macro_fn():
        g.gfxd_puts("    ")
        g.gfxd_macro_dflt()
        g.gfxd_puts(",\n")
        return 0

    g.gfxd_input_buffer(words)
    outb = bytes(max(len(words) * 100, 4096))
    outbuf = g.gfxd_output_buffer(outb, len(outb))
    g.gfxd_target(g.gfxd_f3dex2)
    g.gfxd_endian(g.GfxdEndian.big, 4)
    for cb in (g.gfxd_timg_callback, g.gfxd_tlut_callback, g.gfxd_mtx_callback, g.gfxd_vtx_callback):
        cb(addr_cb)
    g.gfxd_macro_fn(macro_fn)
    g.gfxd_execute()
    return "{\n" + g.gfxd_buffer_to_string(outbuf) + "}\n"


def listing(d: bytes, name: str, bank: dict[int, bytes] | None = None) -> str:
    words, names, notes = convert(d, bank)
    head = [f"/* {name}: the F3DEX2 display list Model_Convert builds (tools/libherc/gfx.py)"]
    head += [f" * {n}" for n in dict.fromkeys(notes)]
    return "\n".join(head) + " */\n" + disassemble(words, names)


VIEW = "model.gfx.c"


def texbank_entries(bank: bytes) -> dict[int, bytes]:
    """Entry index -> entry bytes of a level texture bank (codecs.TexBank)."""
    n = struct.unpack_from(">I", bank, 0)[0]
    offs = [struct.unpack_from(">I", bank, 4 + 4 * k)[0] for k in range(n)] + [len(bank)]
    return {k: bank[offs[k]:offs[k + 1]] for k in range(n)}


def sync(rsc: Path, rows: list[dict], data) -> tuple[int, list[str]]:
    """Writes VIEW into the directory of every model of the manifest `rows` whose listing
    changed; `data(k)` gives the bytes of resource k. Returns the count written and the models
    that do not convert."""
    written, problems, banks = 0, [], {}
    for row in rows:
        if row["type"] != "model" or not row["file"].endswith("/"):
            continue
        name = row["file"].rstrip("/")
        try:
            bank = None
            if "texbank" in row:
                if row["texbank"] not in banks:
                    banks[row["texbank"]] = texbank_entries(data(row["texbank"]))
                bank = banks[row["texbank"]]
            text = listing(data(row["id"]), name, bank)
        except (ValueError, IndexError, KeyError, struct.error) as exc:
            problems.append(f"{name}: no {VIEW}: {exc!r}")
            continue
        p = rsc / row["file"] / VIEW
        if not p.exists() or p.read_text() != text:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)
            written += 1
    return written, problems


def _model_bytes(p: Path) -> bytes:
    if p.is_dir():
        from .codecs import CODECS
        return CODECS["model"].encode(lambda n: (p / n).read_bytes(), {})
    return p.read_bytes()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("models", nargs="+", type=Path)
    ap.add_argument("-o", "--out", type=Path)
    a = ap.parse_args()
    for p in a.models:
        name = p.name.removesuffix(".bin")
        text = listing(_model_bytes(p), name)
        if a.out:
            a.out.mkdir(parents=True, exist_ok=True)
            (a.out / f"{name}.gfx.c").write_text(text)
        else:
            sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
