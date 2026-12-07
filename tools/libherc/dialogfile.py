"""Dialog resources (`DialogFile`, include/types/dialog.h) as data, and back to bytes.

`parse` reads every field into plain lists and dicts (strings as bytes); `build` lays them out
again. The layout is the one every dialog file of every version has: the header, the `Dialog`
array, then per dialog in order its name, var ops, item ops, conditions, animations, cameras,
page pointers, page texts, question and choices (the `DialogChoice` array, then per choice its
text, var ops, item ops, conditions); every block padded to 4 bytes, and an empty array pointing
at the position where it would start. The padding is zero except in some files, where it holds
leftover bytes of the tool that wrote them: `pads` keeps those (block number -> hex bytes), and
`recpad` the struct padding of a `Dialog` or `DialogChoice` record that is not zero.
"""
from __future__ import annotations

import struct

DIALOG = 0x4C
CHOICE = 0x20
# (count offset, pointer offset, element format) of the Dialog arrays and of the DialogChoice ones
ARRAYS = (("varOps", 0x10, 0x14, ">3h"), ("itemOps", 0x18, 0x1C, ">3h"), ("conds", 0x20, 0x24, ">6h"),
          ("anims", 0x28, 0x2C, ">5h"), ("cams", 0x30, 0x34, ">3h"))
CHOICE_ARRAYS = (("varOps", 0x04, 0x08, ">3h"), ("itemOps", 0x0C, 0x10, ">3h"), ("conds", 0x14, 0x18, ">6h"))
# struct padding (2 bytes after each s16 count), kept as `recpad` where it is not zero
DIALOG_PADS = (0x12, 0x1A, 0x22, 0x2A, 0x32)
CHOICE_PADS = (0x06, 0x0E, 0x16, 0x1E)


def _get_pad(d: bytes, o: int, offs: tuple[int, ...], rec: dict) -> None:
    pad = b"".join(d[o + p:o + p + 2] for p in offs)
    if any(pad):
        rec["recpad"] = pad.hex()


def _set_pad(buf: bytearray, offs: tuple[int, ...], rec: dict) -> None:
    if "recpad" in rec:
        pad = bytes.fromhex(rec["recpad"])
        for k, p in enumerate(offs):
            buf[p:p + 2] = pad[2 * k:2 * k + 2]


def _cstr(d: bytes, o: int) -> bytes:
    return d[o:d.index(0, o)]


def _array(d: bytes, n: int, o: int, fmt: str) -> list[list[int]]:
    size = struct.calcsize(fmt)
    return [list(struct.unpack_from(fmt, d, o + k * size)) for k in range(n)]


def parse(d: bytes) -> dict:
    count, unk2, base = struct.unpack_from(">hHI", d, 0)
    dialogs = []
    for i in range(count):
        o = base + i * DIALOG
        g = lambda off, fmt=">h": struct.unpack_from(fmt, d, o + off)[0]  # noqa: E731
        dlg = {"name": _cstr(d, g(0, ">I")), "box": g(4), "face": g(6), "faceRight": g(8), "next": g(0xA),
               "sfx": g(0xC), "sfxBank": g(0xE)}
        for key, nc, pc, fmt in ARRAYS:
            dlg[key] = _array(d, g(nc), g(pc, ">I"), fmt)
        pages = g(0x3C, ">I")
        dlg["page"] = g(0x3A)
        dlg["pages"] = [_cstr(d, p) for p in struct.unpack_from(f">{g(0x38)}I", d, pages)]
        dlg["choice"] = g(0x42)
        q = g(0x44, ">I")
        dlg["question"] = _cstr(d, q) if q else None
        choices = []
        for c in range(g(0x40)):
            co = g(0x48, ">I") + c * CHOICE
            gc = lambda off, fmt=">h": struct.unpack_from(fmt, d, co + off)[0]  # noqa: E731
            ch = {"text": _cstr(d, gc(0, ">I")), "next": gc(0x1C)}
            for key, nc, pc, fmt in CHOICE_ARRAYS:
                ch[key] = _array(d, gc(nc), gc(pc, ">I"), fmt)
            _get_pad(d, co, CHOICE_PADS, ch)
            choices.append(ch)
        dlg["choices"] = choices
        _get_pad(d, o, DIALOG_PADS, dlg)
        dialogs.append(dlg)
    f = {"unk2": unk2, "dialogs": dialogs, "pads": {}}
    build(f, pads_from=d)
    return f


def build(f: dict, pads_from: bytes | None = None) -> bytes:
    """The file's bytes; with `pads_from` (the original file) also records its padding in f["pads"]."""
    dialogs = f["dialogs"]
    base = 8
    out = bytearray(struct.pack(">hHI", len(dialogs), f["unk2"], base) + bytes(DIALOG * len(dialogs)))
    pads = f.get("pads", {})
    blocks = [0]

    def put(b: bytes) -> int:
        pos = len(out)
        out.extend(b)
        n = -len(out) % 4
        key = str(blocks[0])
        blocks[0] += 1
        if pads_from is not None:
            pad = pads_from[len(out):len(out) + n]
            if any(pad):
                pads[key] = pad.hex()
        out.extend(bytes.fromhex(pads[key]) if key in pads else bytes(n))
        return pos

    def put_array(rows: list[list[int]], fmt: str) -> int:
        return put(b"".join(struct.pack(fmt, *r) for r in rows))

    for i, dlg in enumerate(dialogs):
        o = base + i * DIALOG
        rec = bytearray(DIALOG)
        struct.pack_into(">I6h", rec, 0, put(dlg["name"] + b"\0"), dlg["box"], dlg["face"], dlg["faceRight"],
                         dlg["next"], dlg["sfx"], dlg["sfxBank"])
        for key, nc, pc, fmt in ARRAYS:
            struct.pack_into(">h", rec, nc, len(dlg[key]))
            struct.pack_into(">I", rec, pc, put_array(dlg[key], fmt))
        table = put(bytes(4 * len(dlg["pages"])))
        for k, text in enumerate(dlg["pages"]):
            struct.pack_into(">I", out, table + 4 * k, put(text + b"\0"))
        struct.pack_into(">hhI", rec, 0x38, len(dlg["pages"]), dlg["page"], table)
        q = put(dlg["question"] + b"\0") if dlg["question"] is not None else 0
        choices = put(bytes(CHOICE * len(dlg["choices"])))
        for c, ch in enumerate(dlg["choices"]):
            crec = bytearray(CHOICE)
            struct.pack_into(">I", crec, 0, put(ch["text"] + b"\0"))
            for key, nc, pc, fmt in CHOICE_ARRAYS:
                struct.pack_into(">h", crec, nc, len(ch[key]))
                struct.pack_into(">I", crec, pc, put_array(ch[key], fmt))
            struct.pack_into(">h", crec, 0x1C, ch["next"])
            _set_pad(crec, CHOICE_PADS, ch)
            out[choices + c * CHOICE:choices + (c + 1) * CHOICE] = crec
        struct.pack_into(">hhII", rec, 0x40, len(dlg["choices"]), dlg["choice"], q, choices)
        _set_pad(rec, DIALOG_PADS, dlg)
        out[o:o + DIALOG] = rec
    return bytes(out)
