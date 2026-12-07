"""Model command streams (docs/resources.md "model") as text, and back.

One command per line; `;` starts a comment. Each stream ends with `end` (the 0xFF byte). Every
model of every version holds its stream twice (only the first is read: the header points at
it); `copies 2` before the first command writes each stream that many times.

    mtx N                      0: load node matrix N (segment 1)
    vtx N                      1: load the next N vertices of the table into the buffer (1-32)
    rgba I RRGGBBAA            2: set the color of buffer entry I
    st I S T                   3: set the texture coordinates of buffer entry I (s16 each)
    tri A B C                  4: one triangle of buffer entries (0-31)
    tri2 A B C D E F           5: two triangles
    tex N S T [b1=X] [b3=X] [b4=X] [b5=HHHHHH]
                               6: texture N, S and T modes wrap, mirror, clamp or mirror|clamp;
                               the optional keys are bytes the converter does not read (byte 1,
                               default 0; byte 3, default 0xFF; bits 4-7 of byte 4, default 0;
                               bytes 5-7, default 7fff00)
    hex HH..                   any command as raw bytes
"""
from __future__ import annotations

import re
import struct

CMD_LEN = {0: 3, 1: 2, 2: 6, 3: 6, 4: 3, 5: 5, 6: 8}
END = 0xFF
BUFFER = 32
MODES = ["wrap", "mirror", "clamp", "mirror|clamp"]
TEX_DEFAULTS = {"b1": 0, "b3": 0xFF, "b4": 0, "b5": "7fff00"}


def _tri(v: int) -> str:
    return f"{v & 0x1F} {(v >> 5) & 0x1F} {(v >> 10) & 0x1F}"


def disasm(c: bytes) -> str:
    """Text of one command (`hex` when the text form would not give back the same bytes)."""
    op = c[0]
    if op == 0:
        s = f"mtx {c[1] | c[2] << 8}"
    elif op == 1:
        s = f"vtx {c[1]}"
    elif op == 2:
        s = f"rgba {c[1]} {c[2:6].hex()}"
    elif op == 3:
        s, t = struct.unpack_from(">hh", c, 2)
        s = f"st {c[1]} {s} {t}"
    elif op == 4:
        s = "tri " + _tri(c[1] << 8 | c[2])
    elif op == 5:
        s = "tri2 " + _tri(c[1] << 8 | c[2]) + "  " + _tri(c[3] << 8 | c[4])
    elif op == 6:
        s = f"tex {c[2]} {MODES[c[4] & 3]} {MODES[(c[4] >> 2) & 3]}"
        extra = {"b1": c[1], "b3": c[3], "b4": c[4] & 0xF0, "b5": c[5:8].hex()}
        for k, v in extra.items():
            if v != TEX_DEFAULTS[k]:
                s += f" {k}={v}" if k == "b5" else f" {k}=0x{v:X}"
    else:
        raise ValueError(f"command 0x{op:02X}")
    try:
        if asm(s) == c:
            return s
    except ValueError:
        pass
    return "hex " + c.hex()


def _num(s: str, lo: int, hi: int, what: str) -> int:
    try:
        v = int(s, 0)
    except ValueError:
        raise ValueError(f"{what} {s!r} is not a number")
    if not lo <= v <= hi:
        raise ValueError(f"{what} {v} is outside {lo}..{hi}")
    return v


def _idx(args: list[str]) -> list[int]:
    return [_num(a, 0, BUFFER - 1, "vertex buffer index") for a in args]


def _args(args: list[str], n: int, op: str) -> None:
    if len(args) != n:
        raise ValueError(f"{op} takes {n} arguments, not {len(args)}")


def asm(line: str) -> bytes:
    """Bytes of one command line (no comment)."""
    op, *args = line.split()
    if op == "hex":
        return bytes.fromhex("".join(args))
    if op == "mtx":
        _args(args, 1, op)
        n = _num(args[0], 0, 0xFFFF, "node")
        return bytes([0, n & 0xFF, n >> 8])
    if op == "vtx":
        _args(args, 1, op)
        return bytes([1, _num(args[0], 1, BUFFER, "vertex count")])
    if op == "rgba":
        _args(args, 2, op)
        if not re.fullmatch(r"[0-9a-fA-F]{8}", args[1]):
            raise ValueError(f"color {args[1]!r} is not RRGGBBAA")
        return bytes([2, _idx(args[:1])[0]]) + bytes.fromhex(args[1])
    if op == "st":
        _args(args, 3, op)
        return bytes([3, _idx(args[:1])[0]]) + struct.pack(
            ">hh", *(_num(a, -0x8000, 0x7FFF, "coordinate") for a in args[1:]))
    if op in ("tri", "tri2"):
        _args(args, 3 if op == "tri" else 6, op)
        v = _idx(args)
        out = bytearray([4 if op == "tri" else 5])
        for k in range(0, len(v), 3):
            out += struct.pack(">H", v[k] | v[k + 1] << 5 | v[k + 2] << 10)
        return bytes(out)
    if op == "tex":
        if len(args) < 3:
            raise ValueError("tex takes a texture and the S and T modes")
        modes = []
        for a in args[1:3]:
            if a not in MODES:
                raise ValueError(f"mode {a!r}: one of {', '.join(MODES)}")
            modes.append(MODES.index(a))
        ex = dict(TEX_DEFAULTS)
        for kv in args[3:]:
            k, _, v = kv.partition("=")
            if k not in ex:
                raise ValueError(f"tex key {k!r}: one of {', '.join(TEX_DEFAULTS)}")
            ex[k] = v if k == "b5" else _num(v, 0, 0xFF, k)
        if ex["b4"] & 0xF:
            raise ValueError("b4 holds bits 4-7 only (the modes are bits 0-3)")
        if not re.fullmatch(r"[0-9a-fA-F]{6}", str(ex["b5"])):
            raise ValueError("b5 is three bytes in hex")
        return bytes([6, ex["b1"], _num(args[0], 0, 0xFF, "texture"), ex["b3"],
                      ex["b4"] | modes[0] | modes[1] << 2]) + bytes.fromhex(ex["b5"])
    raise ValueError(f"unknown command {op!r}")


def parse_streams(d: bytes, start: int) -> list[list[bytes]]:
    """The streams from `start` to the end of the file, each a list of commands."""
    out, p = [], start
    while p < len(d):
        cmds = []
        while d[p] != END:
            n = CMD_LEN[d[p]]
            cmds.append(d[p:p + n])
            p += n
        p += 1
        out.append(cmds)
    return out


def text(streams: list[list[bytes]], nodes: list[str] | None = None, textures: list[str] | None = None) -> str:
    """Text of the streams; `nodes` and `textures` name matrices and textures in comments."""
    lines = ["; model command stream: tools/libherc/modelcmd.py"]
    copies = len(streams)
    if copies > 1 and all(s == streams[0] for s in streams):
        lines.append(f"copies {copies}")
        streams = streams[:1]
    for s in streams:
        for c in s:
            line = disasm(c)
            note = None
            if c[0] == 0 and nodes and (c[1] | c[2] << 8) < len(nodes):
                note = nodes[c[1] | c[2] << 8]
            elif c[0] == 6 and textures and c[2] < len(textures):
                note = textures[c[2]]
            lines.append(f"{line:<28} ; {note}" if note else line)
        lines.append("end")
    return "\n".join(lines) + "\n"


def build(src: str, nvtx: int | None = None) -> list[list[bytes]]:
    """Streams of a text. With `nvtx`, checks that the first stream loads no more vertices than
    the table holds and that no load overflows the 32-entry buffer."""
    copies, streams, cur = 1, [], []
    for no, raw in enumerate(src.splitlines(), 1):
        line = raw.split(";", 1)[0].strip()
        if not line:
            continue
        try:
            if line.startswith("copies"):
                if streams or cur:
                    raise ValueError("copies goes before the first command")
                copies = _num(line.split()[1], 1, 16, "copies")
            elif line == "end":
                streams.append(cur)
                cur = []
            else:
                cur.append(asm(line))
        except (ValueError, IndexError) as ex:
            raise ValueError(f"line {no}: {ex}") from None
    if cur:
        raise ValueError("the last stream has no end")
    if not streams:
        raise ValueError("no stream")
    if nvtx is not None:
        check(streams[0], nvtx)
    return [s for s in streams for _ in range(copies)] if len(streams) == 1 else streams


def check(cmds: list[bytes], nvtx: int) -> None:
    """Vertex loads as Model_Convert does them: from the next table entry into the buffer after
    the previous load, the buffer position restarting at 0 after a triangle."""
    pos = base = 0
    for c in cmds:
        if c[0] == 1:
            n = c[1] & 0x3F
            if base + n > BUFFER:
                raise ValueError(f"vtx {n} at buffer entry {base} goes past the {BUFFER}-entry buffer")
            pos += n
            base += n
        elif c[0] in (4, 5):
            base = 0
    if pos > nvtx:
        raise ValueError(f"the stream loads {pos} vertices, the table has {nvtx}")
