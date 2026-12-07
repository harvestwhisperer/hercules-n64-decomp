"""Dialog resources (`DialogFile`, include/types/dialog.h) as data, and back to bytes.

`parse` reads every field into plain lists and dicts (strings as bytes); `build` lays them out
again. The layout is the one every dialog file of every version has: the header, the `Dialog`
array, then per dialog in order its name, var ops, item ops, conditions, animations, cameras,
page pointers, page texts, question and choices (the `DialogChoice` array, then per choice its
text, var ops, item ops, conditions); every block padded to 4 bytes, and an empty array pointing
at the position where it would start. The padding is written as zeros (the ROM's files hold
leftover bytes of the tool that wrote them in some of it, which the game never reads).
"""
from __future__ import annotations

import struct

DIALOG = 0x4C
CHOICE = 0x20
# (count offset, pointer offset, element format) of the Dialog arrays and of the DialogChoice ones
ARRAYS = (("varOps", 0x10, 0x14, ">3h"), ("itemOps", 0x18, 0x1C, ">3h"), ("conds", 0x20, 0x24, ">6h"),
          ("anims", 0x28, 0x2C, ">5h"), ("cams", 0x30, 0x34, ">3h"))
CHOICE_ARRAYS = (("varOps", 0x04, 0x08, ">3h"), ("itemOps", 0x0C, 0x10, ">3h"), ("conds", 0x14, 0x18, ">6h"))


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
            choices.append(ch)
        dlg["choices"] = choices
        dialogs.append(dlg)
    return {"unk2": unk2, "dialogs": dialogs}


def build(f: dict) -> bytes:
    dialogs = f["dialogs"]
    base = 8
    out = bytearray(struct.pack(">hHI", len(dialogs), f["unk2"], base) + bytes(DIALOG * len(dialogs)))

    def put(b: bytes) -> int:
        pos = len(out)
        out.extend(b + bytes(-len(b) % 4))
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
            out[choices + c * CHOICE:choices + (c + 1) * CHOICE] = crec
        struct.pack_into(">hhII", rec, 0x40, len(dlg["choices"]), dlg["choice"], q, choices)
        out[o:o + DIALOG] = rec
    return bytes(out)
