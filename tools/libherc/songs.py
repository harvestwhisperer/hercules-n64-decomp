"""libmus songs (`audio/seq_NN`) as Standard MIDI Files.

Each song is written raw (`.bin`, cut to gSongTable's end address) and as a format-1 `.mid`:
one pass of the song (every song loops forever), the libmus player's channel commands
interpreted as libmus 3.14 `player.c`/`player_commands.c` do (the source Hercules' libmus was
built from; docs/compiler.md). Format: docs/resources.md "Songs"; output: docs/assets.md.

Song header (`song_t`, offsets from the song start; all big-endian):
    u32 version (0x215), s32 num_channels, s32 num_waves,
    u32 data_list, volume_list, pbend_list (u32[num_channels] each, 0 = none),
    u32 env_table (7 bytes per envelope), drum_table, wave_table (u16[num_waves]), master_track,
    u32 flags, reserved[3]
Channel data: bytes >= 0x80 are commands (`jumptable[c & 0x7F]`, 0x80..0xAC), anything else a
note: note (96 = rest), velocity (while velocity is on; >= 0x80 sets the default and turns it
off), length in ticks (unless a fixed length is set; >= 0x80: 15 bits in two bytes).
Volume and pitch-bend streams: one value per tick, run-length coded (value | 0x80, count - 2).
"""
from __future__ import annotations

import csv
import re
import struct
from dataclasses import dataclass, field
from pathlib import Path

from . import romdata
from . import vadpcm
from .audio import RATE

PPQ = 48         # 120 bpm = 96 ticks per second (Ftempo: tempo * 256 * 96 / 120 per second / 256)
REST = 96        # "c8 = rest"
NOTE_SHIFT = 12  # libmus note 48 (c4, BASEOFFSET) plays a sample at its own rate -> MIDI 60
MAX_TICKS = 1 << 20

# Command argument bytes (player_commands.c): 'v' = 1 byte, or 2 if the first has bit 7 set.
ARGS = {0x80: 0, 0x81: "v", 0x82: 1, 0x83: 0, 0x84: 7, 0x85: 1, 0x86: 2, 0x87: 1, 0x88: 3, 0x89: 3,
        0x8A: 0, 0x8B: "v", 0x8C: 0, 0x8D: 1, 0x8E: 0, 0x8F: 1, 0x90: "v", 0x91: 0, 0x92: 0, 0x93: 0,
        0x94: 0, 0x95: 1, 0x96: 0, 0x97: 3, 0x98: 0, 0x99: 0, 0x9A: 0, 0x9B: 1, 0x9C: 1, 0x9D: 2,
        0x9E: "v", 0x9F: 0, 0xA0: 1, 0xA1: 6, 0xA2: 1, 0xA3: 2, 0xA4: 2, 0xA5: 2, 0xA6: 1, 0xA7: "v",
        0xA8: 1, 0xA9: 1, 0xAA: 1, 0xAB: "m", 0xAC: 0}
NAMES = {0x80: "Fstop", 0x82: "Fport", 0x88: "Fvibup", 0x89: "Fvibdown", 0x8F: "Fdistort", 0x91: "Fenvoff",
         0x93: "Ftroff", 0x97: "Fwobble", 0x9E: "Fdrums", 0xA3: "FrandNote", 0xA4: "FrandVolume",
         0xA5: "FrandPan", 0xA7: "Fstartfx", 0xA9: "Fsweep"}
# MIDI channel per libmus channel: 9 (General MIDI percussion) last.
MIDI_CHANNEL = [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 9]


class SongError(Exception):
    pass


@dataclass
class Song:
    channels: int
    waves: list[int]
    data: list[int]
    volume: list[int]
    pbend: list[int]
    env_table: int
    drum_table: int
    master: int


def header(d: bytes) -> Song:
    ver, nch, nw, dl, vl, pl, et, dt, wt, mt = struct.unpack_from(">3I7I", d, 0)
    if not 0 < nch <= 16 or wt + 2 * nw > len(d):
        raise SongError(f"bad header: {nch} channels, {nw} waves")
    lst = [list(struct.unpack_from(f">{nch}I", d, o)) for o in (dl, vl, pl)]
    return Song(nch, list(struct.unpack_from(f">{nw}H", d, wt)), *lst, et, dt, mt)


class Stream:
    """Continuous volume or pitch-bend data (__MusIntProcessContinuousVolume): one value per tick."""

    def __init__(self, d: bytes, pos: int | None, value: int):
        self.d, self.pos, self.count, self.value, self.tick = d, pos, 1, value, 0

    def step(self) -> None:
        self.count -= 1
        if self.count == 0:
            v = self.d[self.pos]
            self.pos += 1
            if v > 127:
                self.value = v & 0x7F
                c = self.d[self.pos]
                self.pos += 1
                if c > 127:
                    c = ((c & 0x7F) << 8) + self.d[self.pos]
                    self.pos += 1
                self.count = c + 2
            else:
                self.value = v
                self.count = 1


@dataclass
class Track:
    events: list = field(default_factory=list)   # (tick, order, bytes)
    end: int = 0
    loop_start: int | None = None
    notes: int = 0
    silent: int = 0          # notes above the synthesizer's pitch limit (silent in the game)
    unsupported: set = field(default_factory=set)
    samples: set = field(default_factory=set)
    tempos: list = field(default_factory=list)   # (tick, bpm)


def run(d: bytes, song: Song, start: int, vol: int, pb: int, ch: int) -> Track:
    """Interprets one channel up to the end of its first pass (Fstop, or the jump back of a loop
    that never ends) and returns its MIDI events on MIDI channel `ch`."""
    tr = Track()
    p = start
    t = 0
    vel_on, default_vel, fixed, ignore = True, 127, 0, False
    wave, transpose, ignore_trans, cutoff, endit = 0, 0, False, 0, 0
    program = None
    fors: list[tuple] = []
    visited: dict[int, int] = {}
    volume = Stream(d, vol or None, 127)
    if pb:
        tr.unsupported.add("pitch-bend stream")

    def ev(tick: int, data: bytes, order: int = 1) -> None:
        tr.events.append((tick, order, data))

    def cc(tick: int, num: int, val: int) -> None:
        ev(tick, bytes([0xB0 | ch, num, max(0, min(127, val))]), 0)

    last_vol = None

    def volume_to(tick: int) -> None:
        nonlocal last_vol
        while volume.pos is not None and volume.tick < tick:
            volume.step()
            if volume.value != last_vol:
                cc(volume.tick, 7, volume.value)
                last_vol = volume.value
            volume.tick += 1

    cc(0, 7, 127)
    cc(0, 10, 64)
    cc(0, 91, 0)
    last_vol = 127
    while True:
        if t > MAX_TICKS or p >= len(d):
            raise SongError(f"channel at 0x{start:X} runs past {'the data' if p >= len(d) else MAX_TICKS} ticks")
        visited.setdefault(p, t)
        c = d[p]
        if c >= 0x80:
            if c not in ARGS:
                raise SongError(f"command 0x{c:02X} at 0x{p:X}")
            volume_to(t)
            p += 1
            a = d[p:p + 8]
            n = ARGS[c]
            ln = (2 if a[0] & 0x80 else 1) if n == "v" else (1 + (2 if a[1] & 0x80 else 1)) if n == "m" else n
            vval = ((a[0] & 0x7F) << 8 | a[1]) if n == "v" and a[0] & 0x80 else a[0] if ln else 0
            p += ln
            if c == 0x80:
                break
            if c == 0x81:
                wave = vval
            elif c == 0x85:
                tr.tempos.append((t, a[0]))
            elif c == 0x86:
                cutoff, endit = a[0] << 8 | a[1], 0
            elif c == 0x87:
                endit, cutoff = a[0], 0
            elif c == 0x8B:
                fixed = vval
            elif c == 0xAC:
                fixed = 0
            elif c == 0x8C:
                ignore = True
            elif c == 0x8D:
                transpose = a[0] - 256 if a[0] & 0x80 else a[0]
            elif c == 0x8E:
                ignore_trans = True
            elif c == 0x99:
                vel_on = True
            elif c == 0x9A:
                vel_on = False
            elif c == 0x9B:
                default_vel, vel_on = a[0], False
            elif c == 0x9C:
                cc(t, 10, a[0] // 2)
            elif c == 0xA2:
                cc(t, 91, a[0])
            elif c == 0xA6:
                volume.value = a[0]
                if a[0] != last_vol:
                    cc(t, 7, a[0])
                    last_vol = a[0]
            elif c == 0x95:
                fors.append([a[0], p, volume.pos, volume.count, volume.value, t])
            elif c == 0x96:
                if not fors:
                    raise SongError(f"Fnext without Ffor at 0x{p - 1:X}")
                f = fors[-1]
                if f[0] == 0xFF:  # loops forever: one pass done
                    tr.loop_start = f[5]
                    break
                f[0] -= 1
                if f[0] == 0:
                    fors.pop()
                else:
                    p, volume.pos, volume.count, volume.value = f[1], f[2], f[3], f[4]
                    if volume.value != last_vol:
                        cc(t, 7, volume.value)
                        last_vol = volume.value
            elif c == 0xA1:
                off1, offv, offp = struct.unpack_from(">3H", a)
                dest = start + off1
                volume.pos, volume.count = (vol + offv) if vol else None, 1
                if dest in visited:  # jumps back: loops forever
                    tr.loop_start = visited[dest]
                    break
                p = dest
            elif c == 0xAB:
                ev(t, b"\xFF\x06" + bytes([len(m := f"marker {a[0]}".encode())]) + m, 0)
            elif c in NAMES and not (c == 0x82 and a[0] == 0):
                tr.unsupported.add(NAMES[c])
            continue
        # note
        note = d[p]
        p += 1
        if vel_on:
            v = d[p]
            p += 1
            if v >= 0x80:
                v &= 0x7F
                vel_on, default_vel = False, v
            velocity = v
        else:
            velocity = default_vel
        if not fixed or ignore:
            ignore = False
            length = d[p]
            p += 1
            if length >= 0x80:
                length = ((length & 0x7F) << 8) + d[p]
                p += 1
        else:
            length = fixed
        end = t + length
        if note != REST and song.waves[wave] != 0xFFFF:
            sample = song.waves[wave]
            pitch = note + (0 if ignore_trans else transpose)
            if pitch - 48 > 12:  # __MusIntSetPitch: frequency above 2.0 sets the velocity to 0
                tr.silent += 1
            elif velocity > 0 and length > 0:  # a 0-tick note is replaced in the same frame
                if sample != program:
                    if program is None or sample >> 7 != program >> 7:
                        cc(t, 0, sample >> 7)
                    ev(t, bytes([0xC0 | ch, sample & 0x7F]), 0)
                    program = sample
                tr.samples.add(sample)
                off = min(end, t + cutoff if cutoff else end - endit)  # __MusIntInitEnvelope release
                key = pitch + NOTE_SHIFT
                ev(t, bytes([0x90 | ch, key, velocity]), 2)
                ev(max(t + 1, off), bytes([0x80 | ch, key, 0]), -1)
                tr.notes += 1
        t = end
    volume_to(t)
    tr.end = t
    return tr


# --- MIDI writing -----------------------------------------------------------------------------

def varlen(n: int) -> bytes:
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.append(0x80 | (n & 0x7F))
        n >>= 7
    return bytes(reversed(out))


def meta(kind: int, data: bytes) -> bytes:
    return bytes([0xFF, kind]) + varlen(len(data)) + data


def chunk(events: list, end: int) -> bytes:
    body, now = bytearray(), 0
    for tick, _, data in sorted(events, key=lambda e: (e[0], e[1])):
        body += varlen(tick - now) + data
        now = tick
    body += varlen(max(0, end - now)) + meta(0x2F, b"")
    return b"MTrk" + struct.pack(">I", len(body)) + bytes(body)


def midi(d: bytes, title: str) -> tuple[bytes, dict]:
    song = header(d)
    master = run(d, song, song.master, 0, 0, 0)
    tracks = [run(d, song, song.data[k], song.volume[k], song.pbend[k], MIDI_CHANNEL[k])
              for k in range(song.channels) if song.data[k]]
    end = max([master.end] + [tr.end for tr in tracks])
    tempos = sorted(set(master.tempos + [x for tr in tracks for x in tr.tempos]))
    conductor = [(0, 0, meta(0x03, title.encode()))]
    if not tempos or tempos[0][0] > 0:
        tempos.insert(0, (0, 120))
    for tick, bpm in tempos:
        conductor.append((tick, 1, meta(0x51, struct.pack(">I", round(60_000_000 / bpm))[1:])))
    loop = master.loop_start
    if loop is not None:
        conductor.append((loop, 2, meta(0x06, b"loopStart")))
        conductor.append((end, 2, meta(0x06, b"loopEnd")))
    conductor += [e for e in master.events if e[2][:2] == b"\xFF\x06"]
    out = [chunk(conductor, end)]
    for k, tr in enumerate(tracks):
        out.append(chunk([(0, -9, meta(0x03, f"channel {k}".encode()))] + tr.events, end))
    data = b"MThd" + struct.pack(">IHHH", 6, 1, len(out), PPQ) + b"".join(out)
    info = dict(channels=song.channels, waves=song.waves, ticks=end, loop_start=loop,
                lengths=sorted({tr.end for tr in tracks}), tempo=[b for _, b in tempos],
                notes=sum(tr.notes for tr in tracks), silent=sum(tr.silent for tr in tracks),
                unsupported=sorted(set().union(*(tr.unsupported for tr in tracks))),
                samples=[sorted(tr.samples) for tr in tracks])
    return data, info


# --- SoundFont of bank1 ----------------------------------------------------------------------

def _riff(tag: bytes, body: bytes) -> bytes:
    return tag + struct.pack("<I", len(body)) + body + (b"\0" if len(body) % 2 else b"")


def _list(kind: bytes, chunks: list[bytes]) -> bytes:
    return _riff(b"LIST", kind + b"".join(chunks))


def _name(s: str) -> bytes:
    return s.encode("ascii")[:19].ljust(20, b"\0")


def soundfont(ptr: bytes, wave_bank: bytes, title: str) -> tuple[bytes, list[str]]:
    """SoundFont 2 of the music bank: preset (bank n >> 7, program n & 0x7F) = sample n, one zone
    over all keys, played at its own rate at MIDI note 60 (libmus: note 48 + basenote - 48 + detune;
    see NOTE_SHIFT), looped as the bank says. The songs' ADSR envelopes are not carried over."""
    samples = vadpcm.parse_bank(ptr, wave_bank)
    pcm, shdr, problems = bytearray(), bytearray(), []
    phdr, pbag, pgen, inst, ibag, igen = (bytearray() for _ in range(6))
    for k, smp in enumerate(samples):
        try:
            data = vadpcm.decode(smp.adpcm, smp.book)
        except vadpcm.BankError as ex:
            problems.append(f"bank1 sample {smp.index}: {ex}")
            data = []
        start = len(pcm) // 2
        pcm += struct.pack(f"<{len(data)}h", *data) + bytes(2 * 46)
        lp = smp.loop
        looped = lp is not None and lp.end > lp.start and lp.end <= len(data)
        ls, le = (start + lp.start, start + lp.end) if looped else (start, start + len(data))
        shift = (smp.basenote - 48 + 128) % 256 - 128      # U8_TO_FLOAT(basenote - BASEOFFSET)
        cents = smp.detune - 256 if smp.detune & 0x80 else smp.detune
        root = NOTE_SHIFT - shift
        shdr += struct.pack("<20s5IBbHH", _name(f"bank1 {smp.index}"), start, start + len(data), ls, le, RATE,
                            max(0, min(127, root)), cents, 0, 1)
        inst += struct.pack("<20sH", _name(f"bank1 {smp.index}"), len(ibag) // 4)
        ibag += struct.pack("<HH", len(igen) // 4, 0)
        igen += struct.pack("<HH", 43, 127 << 8)           # keyRange 0-127
        igen += struct.pack("<Hh", 38, -3986)              # releaseVolEnv 0.1 s
        igen += struct.pack("<HH", 54, 1 if looped else 0)  # sampleModes
        igen += struct.pack("<HH", 53, k)                  # sampleID
        phdr += struct.pack("<20sHHH3I", _name(f"bank1 sample {smp.index}"), smp.index & 0x7F, smp.index >> 7,
                            len(pbag) // 4, 0, 0, 0)
        pbag += struct.pack("<HH", len(pgen) // 4, 0)
        pgen += struct.pack("<HH", 41, k)                  # instrument
    n = len(samples)
    phdr += struct.pack("<20sHHH3I", _name("EOP"), 0, 0, n, 0, 0, 0)
    pbag += struct.pack("<HH", len(pgen) // 4, 0)
    pgen += bytes(4)
    inst += struct.pack("<20sH", _name("EOI"), n)
    ibag += struct.pack("<HH", len(igen) // 4, 0)
    igen += bytes(4)
    shdr += struct.pack("<20s5IBbHH", _name("EOS"), 0, 0, 0, 0, 0, 0, 0, 0, 0)
    info = _list(b"INFO", [_riff(b"ifil", struct.pack("<HH", 2, 1)), _riff(b"isng", b"EMU8000\0"),
                           _riff(b"INAM", title.encode() + b"\0")])
    sdta = _list(b"sdta", [_riff(b"smpl", bytes(pcm))])
    pdta = _list(b"pdta", [_riff(b"phdr", bytes(phdr)), _riff(b"pbag", bytes(pbag)), _riff(b"pmod", bytes(10)),
                           _riff(b"pgen", bytes(pgen)), _riff(b"inst", bytes(inst)), _riff(b"ibag", bytes(ibag)),
                           _riff(b"imod", bytes(10)), _riff(b"igen", bytes(igen)), _riff(b"shdr", bytes(shdr))])
    return _riff(b"RIFF", b"sfbk" + info + sdta + pdta), problems


# --- where the game plays each song -----------------------------------------------------------

def song_uses(ver: str) -> dict[int, list[str]]:
    """Song -> its uses: Audio_PlayAreaSong's switch (area -> song, areas named from gLevelTable)
    and the other `Audio_SendCmd(3, n)` calls, read from the C in src/."""
    src = romdata.ROOT / "src"
    uses: dict[int, list[str]] = {}
    o, rom = romdata.sym_rom("gLevelTable", ver), romdata.rom(ver)
    level = {k: rom[o + k * 0x14 + 8:o + k * 0x14 + 0x14].split(b"\0")[0].decode("latin-1") for k in range(64)}
    for path in sorted(src.rglob("*.c")):
        text = path.read_text(errors="replace")
        func = None
        cases: list[int] = []
        for line in text.splitlines():
            if m := re.match(r"\w[\w\s\*]*?(\w+)\([^;]*\)\s*\{\s*$", line):
                func, cases = m.group(1), []
            if func == "Audio_PlayAreaSong":
                cases += [int(x) for x in re.findall(r"case (\d+):", line)]
            if m := re.search(r"Audio_SendCmd\(3, (\d+)\)", line):
                n = int(m.group(1))
                if func == "Audio_PlayAreaSong":
                    uses.setdefault(n, []).extend(f"area {a} {level.get(a, '')}".strip() for a in cases)
                    cases = []
                elif func:
                    uses.setdefault(n, []).append(func)
    return uses


def extract(ver: str, out: Path) -> dict:
    segs = romdata.segments(ver)
    sdir = out / "songs"
    sdir.mkdir(parents=True, exist_ok=True)
    stats = {"raw": 0, "midi": 0, "sf2": 0, "problems": []}
    names = sorted(s for s in segs if re.fullmatch(r"audio/seq_\d+", s))
    tab = romdata.sym_rom("gSongTable", ver)
    uses = song_uses(ver)
    rows, wrows = [], []
    for k, s in enumerate(names):
        start, end = segs[s]
        data = romdata.rom(ver)[start:end]
        if tab is not None:
            ts, te, _ = struct.unpack_from(">3I", romdata.rom(ver), tab + 12 * k)
            if ts != start + 0xB0000000 or te > end + 0xB0000000:
                stats["problems"].append(f"{s}: gSongTable[{k}] = 0x{ts:X}-0x{te:X}, segment 0x{start:X}")
            else:
                data = data[:te - ts]  # drop the alignment padding after the song
        stem = s.split("/")[1]
        (sdir / f"{stem}.bin").write_bytes(data)
        stats["raw"] += 1
        note, info = "", None
        try:
            mid, info = midi(data, stem)
            (sdir / f"{stem}.mid").write_bytes(mid)
            stats["midi"] += 1
            notes = []
            if len(info["lengths"]) > 1 or info["lengths"][0] != info["ticks"]:
                notes.append(f"channel lengths {info['lengths']} vs {info['ticks']}")
            if info["unsupported"]:
                notes.append("not converted: " + ", ".join(info["unsupported"]))
            if info["silent"]:
                notes.append(f"{info['silent']} notes above the pitch limit (silent in the game) left out")
            note = "; ".join(notes)
            for w, smp in enumerate(info["waves"]):
                chans = [str(c) for c, used in enumerate(info["samples"]) if smp in used]
                wrows.append([stem, w, smp if smp != 0xFFFF else "", " ".join(chans)])
        except (SongError, struct.error, IndexError) as ex:
            note = str(ex)
            stats["problems"].append(f"{stem}: {ex}")
        rows.append([stem, f"{start:X}", f"{len(data):X}", info["channels"] if info else "",
                     len(info["waves"]) if info else "", " ".join(map(str, info["tempo"])) if info else "",
                     info["ticks"] if info else "", f"{info['ticks'] / PPQ / 4:.1f}" if info else "",
                     info["notes"] if info else "", "; ".join(uses.get(k, [])), note,
                     f"{stem}.bin", f"{stem}.mid" if info else ""])
    try:
        sf2, probs = soundfont(romdata.segment(ver, "audio/bank1_ptr"), romdata.segment(ver, "audio/bank1_wave"),
                               f"Hercules {ver} bank1")
        (sdir / "bank1.sf2").write_bytes(sf2)
        stats["sf2"] = 1
        stats["problems"] += probs
    except (vadpcm.BankError, KeyError) as ex:
        stats["problems"].append(f"bank1.sf2: {ex}")
    with (sdir / "index.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["song", "rom", "size", "channels", "waves", "bpm", "ticks", "bars_4_4", "notes", "played_by",
                    "note", "raw", "midi"])
        w.writerows(rows)
    with (sdir / "waves.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["song", "song_wave", "bank1_sample", "channels"])
        w.writerows(wrows)
    return stats
