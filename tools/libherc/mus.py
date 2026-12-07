"""libmus songs and sound effect banks as text (`.mus`), and back.

    PYTHONPATH=tools python3 -m libherc.mus pack IN.mus OUT.bin
    PYTHONPATH=tools python3 -m libherc.mus unpack song|fxbank IN.bin OUT.mus

The splat segment types `song` (audio/seq_NN) and `fxbank` (audio/bankN_tbl) write these files
(tools/splat_ext/); the build assembles them back. Commands and their arguments are libmus 3.14's
(lib/libmus/src/player_commands.c, without the leading F); a channel or effect is one command or
note per line, indented. `;` starts a comment.

Song (`song_t`, header 0x38 bytes):

    song
    version 0x215               header fields (`flags`)
    waves 31 36 37 ...          wave table: sample per wave number (- = none, 0xFFFF)
    envelope 1 123 36 ...       envelope table, 7 bytes each (Fenvelope's index; Fdefa's fields)
    drum 12 3 64 48             drum table: wave, envelope, pan, pitch
    master                      the master track (tempo, markers)
        for 255
        ...
    channel 0
    volume_data 110x768 113 ... the channel's volume stream: per tick a value, `VxN` = V for N ticks
    pitchbend_data ...          its pitch-bend stream, the same way
        wave 31
        c4 v100 l48             a note: name and octave (c4 = 48; `r` = rest), velocity, length

A note has a velocity while velocity mode is on (`velon`; on at the start of a song channel, off
in an effect): `vN`, or `vdN` which also makes N the default and turns velocity mode off. It has
a length (`lN`, in ticks) unless a fixed length is set (`length N`; `length0` clears it), or once
after `ignore`. The assembler tracks these as the player does and rejects a note that does not
fit. Layout (the one every song has): header, data/volume/pitch-bend pointer lists, wave table
(padded to 4), drum table, envelope table, volume streams, pitch-bend streams, master track,
channels, zeros to 16 bytes. A channel or the master track ends with `stop` or with the `next`
of an endless (`for 255`) outer loop.

Sound effect bank (`fx_header_t`, header 0x18 bytes):

    fxbank
    flags 0
    waves 0 1 2 ...
    effect 0 100                effect number (in order) and priority
        wave 0
        ...
        stop

Layout: header, the effect table (stream offset and priority per effect), the streams, the wave
table (2-aligned), zeros to 16 bytes. `pad` (last line) keeps padding bytes that are not zero.
"""
from __future__ import annotations

import argparse
import re
import struct
import sys
from pathlib import Path

from . import romdata

NOTES = ("c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b")
REST = 96
# command -> (name, arguments): b u8, s s8, h u16, v one byte below 0x80, else two (0x80 | hi, lo)
CMDS = {
    0x80: ("stop", ""), 0x81: ("wave", "v"), 0x82: ("port", "b"), 0x83: ("portoff", ""),
    0x84: ("defa", "bbbbbbb"), 0x85: ("tempo", "b"), 0x86: ("cutoff", "h"), 0x87: ("endit", "b"),
    0x88: ("vibup", "bbb"), 0x89: ("vibdown", "bbb"), 0x8A: ("viboff", ""), 0x8B: ("length", "v"),
    0x8C: ("ignore", ""), 0x8D: ("trans", "s"), 0x8E: ("ignore_trans", ""), 0x8F: ("distort", "s"),
    0x90: ("envelope", "v"), 0x91: ("envoff", ""), 0x92: ("envon", ""), 0x93: ("troff", ""),
    0x94: ("tron", ""), 0x95: ("for", "b"), 0x96: ("next", ""), 0x97: ("wobble", "bbb"),
    0x98: ("wobbleoff", ""), 0x99: ("velon", ""), 0x9A: ("veloff", ""), 0x9B: ("velocity", "b"),
    0x9C: ("pan", "b"), 0x9D: ("stereo", "bb"), 0x9E: ("drums", "v"), 0x9F: ("drumsoff", ""),
    0xA0: ("print", "b"), 0xA1: ("goto", "hhh"), 0xA2: ("reverb", "b"), 0xA3: ("randnote", "bs"),
    0xA4: ("randvolume", "bb"), 0xA5: ("randpan", "bb"), 0xA6: ("volume", "b"), 0xA7: ("startfx", "v"),
    0xA8: ("bendrange", "b"), 0xA9: ("sweep", "b"), 0xAA: ("changefx", "b"), 0xAB: ("marker", "bv"),
    0xAC: ("length0", ""),
}
BY_NAME = {name: (code, kinds) for code, (name, kinds) in CMDS.items()}
STOP, LENGTH, IGNORE, FOR, NEXT, VELON, VELOFF, VELOCITY, LENGTH0 = (
    0x80, 0x8B, 0x8C, 0x95, 0x96, 0x99, 0x9A, 0x9B, 0xAC)
SONG_HEADER, FX_HEADER = 0x38, 0x18
PER_LINE = 16


class MusError(ValueError):
    pass


def _get_v(d: bytes, p: int) -> tuple[int, int]:
    v = d[p]
    if not v & 0x80:
        return v, p + 1
    w = (v & 0x7F) << 8 | d[p + 1]
    if w < 0x80:
        raise MusError(f"0x{p:X}: {w} in two bytes")
    return w, p + 2


def _put_v(v: int) -> bytes:
    if not 0 <= v < 0x8000:
        raise MusError(f"{v} does not fit 15 bits")
    return bytes([v]) if v < 0x80 else bytes([0x80 | v >> 8, v & 0xFF])


def _note_name(n: int) -> str:
    return "r" if n == REST else f"{NOTES[n % 12]}{n // 12}"


def _note_value(tok: str) -> int | None:
    if tok == "r":
        return REST
    m = re.fullmatch(r"([a-g]#?)(\d+)", tok)
    if not m or m[1] not in NOTES:
        return None
    n = NOTES.index(m[1]) + 12 * int(m[2])
    if n == REST or n > 0x7F:
        raise MusError(f"note {tok} is {'the rest (r)' if n == REST else 'out of range'}")
    return n


class _Mode:
    """Player state that decides a note's bytes: velocity mode, fixed length, ignore once."""

    def __init__(self, vel_on: bool):
        self.vel_on, self.fixed, self.ignore, self.fors = vel_on, 0, False, []

    def command(self, code: int, args: list[int]) -> bool:
        """Applies a command; True when it ends the stream."""
        if code == VELON:
            self.vel_on = True
        elif code in (VELOFF, VELOCITY):
            self.vel_on = False
        elif code == LENGTH:
            self.fixed = args[0]
        elif code == LENGTH0:
            self.fixed = 0
        elif code == IGNORE:
            self.ignore = True
        elif code == FOR:
            self.fors.append(args[0])
        elif code == NEXT:
            if not self.fors:
                raise MusError("next without for")
            return self.fors.pop() == 0xFF and not self.fors
        return code == STOP

    def has_length(self) -> bool:
        if not self.fixed:
            return True
        if self.ignore:
            self.ignore = False
            return True
        return False


def disasm(d: bytes, p: int, vel_on: bool) -> tuple[list[str], int]:
    """One channel or effect from offset p to its end: its lines, and the offset after it."""
    mode, lines = _Mode(vel_on), []
    while True:
        if p >= len(d):
            raise MusError("a stream runs past the end")
        c = d[p]
        if c & 0x80:
            if c not in CMDS:
                raise MusError(f"0x{p:X}: unknown command 0x{c:02X}")
            name, kinds = CMDS[c]
            p += 1
            args = []
            for k in kinds:
                if k == "v":
                    v, p = _get_v(d, p)
                elif k == "h":
                    v, p = d[p] << 8 | d[p + 1], p + 2
                else:
                    v, p = (d[p] - 0x100 if k == "s" and d[p] & 0x80 else d[p]), p + 1
                args.append(v)
            lines.append(" ".join([name, *map(str, args)]))
            if mode.command(c, args):
                return lines, p
        else:
            toks = [_note_name(c)]
            p += 1
            if mode.vel_on:
                v = d[p]
                p += 1
                toks.append(f"vd{v & 0x7F}" if v & 0x80 else f"v{v}")
                mode.vel_on = not v & 0x80
            if mode.has_length():
                n, p = _get_v(d, p)
                toks.append(f"l{n}")
            lines.append(" ".join(toks))


def _int(tok: str, lo: int, hi: int) -> int:
    v = int(tok, 0)
    if not lo <= v <= hi:
        raise MusError(f"{tok} is out of range {lo}..{hi}")
    return v


def asm(lines: list[tuple[int, str]], vel_on: bool) -> bytes:
    """The bytes of one channel or effect ((line number, text) pairs)."""
    mode, out = _Mode(vel_on), bytearray()
    for n, line in lines:
        toks = line.split()
        try:
            note = _note_value(toks[0])
            if note is not None:
                out.append(note)
                rest = toks[1:]
                if mode.vel_on:
                    m = re.fullmatch(r"v(d?)(\d+)", rest[0] if rest else "")
                    if not m:
                        raise MusError("the note needs a velocity (velocity mode is on)")
                    out.append(_int(m[2], 0, 0x7F) | (0x80 if m[1] else 0))
                    mode.vel_on = not m[1]
                    rest = rest[1:]
                elif rest and re.fullmatch(r"vd?\d+", rest[0]):
                    raise MusError("a velocity, but velocity mode is off (velon turns it on)")
                if mode.has_length():
                    if not rest or not re.fullmatch(r"l\d+", rest[0]):
                        raise MusError("the note needs a length (no fixed length, or after ignore)")
                    out += _put_v(int(rest[0][1:]))
                    rest = rest[1:]
                if rest:
                    raise MusError(f"unexpected {' '.join(rest)} (velocity mode or fixed length)")
                continue
            if toks[0] not in BY_NAME:
                raise MusError(f"unknown command or note {toks[0]}")
            code, kinds = BY_NAME[toks[0]]
            if len(toks) - 1 != len(kinds):
                raise MusError(f"{toks[0]} takes {len(kinds)} argument(s)")
            out.append(code)
            args = []
            for k, tok in zip(kinds, toks[1:]):
                if k == "v":
                    v = int(tok, 0)
                    out += _put_v(v)
                elif k == "h":
                    v = _int(tok, 0, 0xFFFF)
                    out += struct.pack(">H", v)
                elif k == "s":
                    v = _int(tok, -0x80, 0x7F)
                    out.append(v & 0xFF)
                else:
                    v = _int(tok, 0, 0xFF)
                    out.append(v)
                args.append(v)
            mode.command(code, args)
        except (MusError, ValueError) as exc:
            raise MusError(f"line {n}: {exc}") from None
    return bytes(out)


def _stream_text(d: bytes) -> list[str]:
    """A volume or pitch-bend stream: `V` one tick, `VxN` N ticks (value | 0x80, N - 2)."""
    toks, p = [], 0
    while p < len(d):
        v = d[p]
        if v & 0x80:
            n, p = _get_v(d, p + 1)
            toks.append(f"{v & 0x7F}x{n + 2}")
        else:
            toks.append(str(v))
            p += 1
    return toks


def _stream_bytes(toks: list[str]) -> bytes:
    out = bytearray()
    for tok in toks:
        v, _, n = tok.partition("x")
        if n:
            if int(n) < 2:
                raise MusError(f"{tok}: a run is at least 2 ticks")
            out.append(0x80 | _int(v, 0, 0x7F))
            out += _put_v(int(n) - 2)
        else:
            out.append(_int(v, 0, 0x7F))
    return bytes(out)


def _wrapped(key: str, toks: list[str]) -> list[str]:
    return [f"{key} " + " ".join(toks[i:i + PER_LINE]) for i in range(0, len(toks), PER_LINE)] or [key]


def _indent(lines: list[str]) -> list[str]:
    return ["\t" + ln for ln in lines]


def _wave_toks(waves) -> list[str]:
    return ["-" if w == 0xFFFF else str(w) for w in waves]


def _pad_line(pad: bytes) -> list[str]:
    return [f"pad {pad.hex()}"] if any(pad) else []


# ---------------------------------------------------------------- songs

def song_text(d: bytes, name: str | None = None) -> str:
    ver, nch, nw, dl, vl, pl, et, dt, wt, mt, flags, *reserved = struct.unpack_from(">3I7I4I", d, 0)
    if any(reserved):
        raise MusError("reserved header words are not zero")
    data, vol, pb = (list(struct.unpack_from(f">{nch}I", d, o)) for o in (dl, vl, pl))
    starts = sorted({x for x in vol + pb + data if x} | {mt})
    after = lambda o: min(x for x in starts + [len(d)] if x > o)  # noqa: E731
    if dt > et or (et - dt) % 6 or (after(et) - et) % 7:
        raise MusError("drum and envelope tables do not fit")
    out = ["; libmus song (tools/libherc/mus.py)" + (f": {name}" if name else ""), "song", f"version 0x{ver:X}",
           f"flags {flags}"]
    out += _wrapped("waves", _wave_toks(struct.unpack_from(f">{nw}H", d, wt)))
    out += [f"envelope {' '.join(map(str, d[o:o + 7]))}" for o in range(et, after(et), 7)]
    out += ["drum {} {} {} {}".format(*struct.unpack_from(">HHBB", d, o)) for o in range(dt, et, 6)]
    lines, end = disasm(d, mt, True)
    out += ["", "master", *_indent(lines)]
    for ch in range(nch):
        lines, e = disasm(d, data[ch], True)
        end = max(end, e)
        out += ["", f"channel {ch}"]
        for key, ptrs in (("volume_data", vol), ("pitchbend_data", pb)):
            if ptrs[ch]:
                out += _wrapped(key, _stream_text(d[ptrs[ch]:after(ptrs[ch])]))
        out += _indent(lines)
    out += _pad_line(d[end:])
    return "\n".join(out) + "\n"


def _sections(text: str) -> tuple[dict, list[tuple[str, list[str], list[tuple[int, str]]]]]:
    """Header keyword lines, then sections: (heading, keyword lines, stream lines)."""
    head: dict[str, list[str]] = {}
    secs: list = []
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split(";", 1)[0].rstrip()
        if not line.strip():
            continue
        if raw[0] in " \t":
            if not secs:
                raise MusError(f"line {n}: a command outside a channel or effect")
            secs[-1][2].append((n, line.strip()))
            continue
        key, _, rest = line.partition(" ")
        if key in ("master", "channel", "effect"):
            secs.append((line, [], []))
        elif secs and key in ("volume_data", "pitchbend_data"):
            secs[-1][1].append(line)
        else:
            head.setdefault(key, []).append(rest)
    return head, secs


def _waves(head: dict) -> list[int]:
    return [0xFFFF if t == "-" else _int(t, 0, 0xFFFE) for ln in head.get("waves", []) for t in ln.split()]


def _pad(head: dict, need: int) -> bytes:
    pad = bytes.fromhex(head["pad"][0]) if "pad" in head else bytes(need)
    if len(pad) != need:
        raise MusError(f"pad: {len(pad)} bytes where the layout pads {need}")
    return pad


def song_build(text: str) -> bytes:
    head, secs = _sections(text)
    if "song" not in head:
        raise MusError("not a song")
    if not secs or secs[0][0] != "master":
        raise MusError("the master track comes first")
    chans = secs[1:]
    for k, (heading, _, _) in enumerate(chans):
        if heading != f"channel {k}":
            raise MusError(f"`{heading}`: channels go in order from 0")
    nch, waves = len(chans), _waves(head)
    envs = [bytes(_int(t, 0, 0xFF) for t in ln.split()) for ln in head.get("envelope", [])]
    if any(len(e) != 7 for e in envs):
        raise MusError("an envelope has 7 values")
    drums = [struct.pack(">HHBB", *(int(t, 0) for t in ln.split())) for ln in head.get("drum", [])]
    out = bytearray(SONG_HEADER)
    dl = len(out); out += bytes(4 * nch)
    vl = len(out); out += bytes(4 * nch)
    pl = len(out); out += bytes(4 * nch)
    wt = len(out); out += struct.pack(f">{len(waves)}H", *waves)
    out += bytes(-len(out) % 4)
    dt = len(out); out += b"".join(drums)
    et = len(out); out += b"".join(envs)
    for key, lst in (("volume_data", vl), ("pitchbend_data", pl)):
        for k, (_, kw, _) in enumerate(chans):
            rows = [ln.split()[1:] for ln in kw if ln.split()[0] == key]
            if rows:
                struct.pack_into(">I", out, lst + 4 * k, len(out))
                out += _stream_bytes([t for r in rows for t in r])
    mt = len(out); out += asm(secs[0][2], True)
    for k, (_, _, lines) in enumerate(chans):
        struct.pack_into(">I", out, dl + 4 * k, len(out))
        out += asm(lines, True)
    out += _pad(head, -len(out) % 16)
    flags = int(head.get("flags", ["0"])[0], 0)
    struct.pack_into(">3I7I4I", out, 0, int(head["version"][0], 0), nch, len(waves), dl, vl, pl, et, dt, wt,
                     mt, flags, 0, 0, 0)
    return bytes(out)


# ---------------------------------------------------------------- sound effect banks

def fx_text(d: bytes, names: dict[int, str] | None = None) -> str:
    comps, n, nw, flags, ptr_addr, wt = struct.unpack_from(">6I", d, 0)
    if n != comps or ptr_addr:
        raise MusError("header counts differ, or a pointer is set")
    effects = [struct.unpack_from(">II", d, FX_HEADER + 8 * k) for k in range(comps)]
    out = ["; libmus sound effect bank (tools/libherc/mus.py)", "fxbank", f"flags {flags}"]
    out += _wrapped("waves", _wave_toks(struct.unpack_from(f">{nw}H", d, wt)))
    end = FX_HEADER + 8 * comps
    for k, (off, pri) in enumerate(effects):
        lines, end = disasm(d, off, False)
        out += ["", f"effect {k} {pri}" + (f"  ; {names[k]}" if names and k in names else ""), *_indent(lines)]
    out += _pad_line(d[end:wt] + d[wt + 2 * nw:])
    return "\n".join(out) + "\n"


def fx_build(text: str) -> bytes:
    head, secs = _sections(text)
    if "fxbank" not in head:
        raise MusError("not a sound effect bank")
    waves = _waves(head)
    out = bytearray(FX_HEADER + 8 * len(secs))
    for k, (heading, kw, lines) in enumerate(secs):
        m = re.fullmatch(r"effect (\d+) (\d+)", heading)
        if not m or int(m[1]) != k or kw:
            raise MusError(f"`{heading}`: effects go in order from 0, `effect N PRIORITY`")
        struct.pack_into(">II", out, FX_HEADER + 8 * k, len(out), int(m[2]))
        out += asm(lines, False)
    gap = len(out) % 2
    wt = len(out) + gap
    tail = -(wt + 2 * len(waves)) % 16
    pad = _pad(head, gap + tail)
    out += pad[:gap] + struct.pack(f">{len(waves)}H", *waves) + pad[gap:]
    struct.pack_into(">6I", out, 0, len(secs), len(secs), len(waves), int(head.get("flags", ["0"])[0], 0), 0, wt)
    return bytes(out)


# ---------------------------------------------------------------- files

KINDS = {"song": (song_text, song_build), "fxbank": (fx_text, fx_build)}


def build(text: str) -> bytes:
    for line in text.splitlines():
        key = line.split(";", 1)[0].strip()
        if key in KINDS:
            return KINDS[key][1](text)
        if key:
            break
    raise MusError("the first line is `song` or `fxbank`")


def id_names() -> dict[str, dict[int, str]]:
    """Song and effect macros of include/ids/audio.h, by file stem (seq_NN, bankN_tbl) and number."""
    out: dict[str, dict[int, str]] = {}
    for m in re.finditer(r"^#define\s+((SONG|SFX(\d))_\w+)\s+(\d+)", (romdata.ROOT / "include/ids/audio.h").read_text(), re.M):
        n = int(m[4])
        if m[3] is None:
            out.setdefault(f"seq_{n:02d}", {})[0] = m[1]
        else:
            out.setdefault(f"bank{int(m[3]) + 2}_tbl", {})[n] = m[1]
    return out


def split(kind: str, data: bytes, stem: Path) -> tuple[Path, str | None]:
    """Writes stem.mus (song and effect names from include/ids/audio.h as comments), or stem.bin
    when the text does not build back to the same bytes."""
    stem.parent.mkdir(parents=True, exist_ok=True)
    for old in (stem.with_suffix(".mus"), stem.with_suffix(".bin")):
        old.unlink(missing_ok=True)
    try:
        names = id_names().get(stem.name, {})
        text = song_text(data, names.get(0)) if kind == "song" else fx_text(data, names)
        if build(text) != data:
            raise MusError("does not build back to the same bytes")
    except (MusError, IndexError, struct.error) as exc:
        stem.with_suffix(".bin").write_bytes(data)
        return stem.with_suffix(".bin"), str(exc)
    stem.with_suffix(".mus").write_text(text)
    return stem.with_suffix(".mus"), None


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("pack")
    p.add_argument("src", type=Path)
    p.add_argument("out", type=Path)
    u = sub.add_parser("unpack")
    u.add_argument("kind", choices=KINDS)
    u.add_argument("src", type=Path)
    u.add_argument("out", type=Path)
    a = ap.parse_args()
    if a.cmd == "pack":
        try:
            data = build(a.src.read_text())
        except MusError as exc:
            sys.exit(f"{a.src}: {exc}")
        a.out.parent.mkdir(parents=True, exist_ok=True)
        a.out.write_bytes(data)
    else:
        a.out.write_text(KINDS[a.kind][0](a.src.read_bytes()))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
