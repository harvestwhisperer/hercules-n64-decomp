"""libmus wave banks ("N64 PtrTablesV2" + "N64 WaveTables"), VADPCM decoding and AIFC/WAV writers.

Ported from github.com/harvestwhisperer/hm64-decomp (`tools/libhm64/audio/wavetable/`: `container.py`
bank parser, `adpcm.py` decoder, `aifc.py` writer). Changes: no trailer checks, the decoder
works on a precomputed per-predictor matrix (same arithmetic, faster), and the WAV writer adds a
`smpl` loop chunk.

Pointer bank (`ptr_bank_t`, all big-endian, offsets relative to the bank start):
    +00 char header_name[16]  "N64 PtrTablesV2"
    +10 u32  flags            0 in ROM
    +14 char wbk_name[12]     empty in Hercules
    +20 s32  count
    +24 u32  basenote offset  u8[count]
    +28 u32  detune offset    4 bytes per sample (byte 0 = u8 detune; libmus makes it a float)
    +2C u32  wave_list offset u32[count], each the offset of an ALWaveTable:
             +00 base (offset in the wave bank) +04 len +08 type/flags +0C ALADPCMloop offset (0 = none)
             +10 ALADPCMBook offset
    ALADPCMBook: s32 order; s32 npredictors; s16 book[npredictors][order][8]
    ALADPCMloop: u32 start; u32 end; u32 count; s16 state[16]
Wave bank: "N64 WaveTables" header (16 bytes), then the VADPCM samples (9-byte frames).
"""
from __future__ import annotations

import math
import struct
import wave
from dataclasses import dataclass
from operator import mul
from pathlib import Path

PTR_MAGIC = b"N64 PtrTablesV2\x00"
WAVE_MAGIC = b"N64 WaveTables \x00"


@dataclass
class Codebook:
    order: int
    npredictors: int
    coefs: list[int]  # order * npredictors * 8, [predictor][order][8]


@dataclass
class Loop:
    start: int
    end: int
    count: int  # 0xFFFFFFFF = forever
    state: list[int]


@dataclass
class Sample:
    index: int
    base: int  # offset in the wave bank
    length: int  # bytes of VADPCM
    flags: int
    book: Codebook
    loop: Loop | None
    basenote: int
    detune: int
    adpcm: bytes


class BankError(Exception):
    pass


def _u32(b: bytes, o: int) -> int:
    return struct.unpack_from(">I", b, o)[0]


def parse_bank(ptr: bytes, wave_bank: bytes) -> list[Sample]:
    """All samples of a PtrTablesV2 bank whose wave data is `wave_bank` (starting at its magic)."""
    if ptr[:16] != PTR_MAGIC:
        raise BankError(f"bad pointer bank magic {ptr[:16]!r}")
    if wave_bank[:16] != WAVE_MAGIC:
        raise BankError(f"bad wave bank magic {wave_bank[:16]!r}")
    count, bn_off, dt_off, wl_off = struct.unpack_from(">4I", ptr, 0x20)
    out = []
    for i in range(count):
        rec = _u32(ptr, wl_off + 4 * i)
        if rec == 0:
            continue
        base, length, flags, loop_off, book_off = struct.unpack_from(">5I", ptr, rec)
        if base + length > len(wave_bank):
            raise BankError(f"sample {i}: 0x{base:X}+0x{length:X} past the wave bank (0x{len(wave_bank):X})")
        order, npred = struct.unpack_from(">ii", ptr, book_off)
        if not (0 < order <= 8 and 0 < npred <= 16):
            raise BankError(f"sample {i}: bad codebook order={order} npredictors={npred}")
        coefs = list(struct.unpack_from(f">{order * npred * 8}h", ptr, book_off + 8))
        loop = None
        if loop_off:
            ls, le, lc = struct.unpack_from(">3I", ptr, loop_off)
            loop = Loop(ls, le, lc, list(struct.unpack_from(">16h", ptr, loop_off + 12)))
        out.append(Sample(i, base, length, flags, Codebook(order, npred, coefs), loop,
                          ptr[bn_off + i], ptr[dt_off + 4 * i], wave_bank[base:base + length]))
    return out


def book_from_predictors(preds: list[tuple[float, float]]) -> Codebook:
    """Order-2 codebook from each predictor's coefficients (c1, c2) of x[n] = c1*x[n-1] + c2*x[n-2]:
    rows k = 0 (state x[-2]) and k = 1 (state x[-1]) are the filter's responses over the next 8
    samples, times 2048. SDK books built by tabledesign agree within a few units."""
    coefs: list[int] = []
    for c1, c2 in preds:
        for xm2, xm1 in ((1.0, 0.0), (0.0, 1.0)):
            for _ in range(8):
                xm2, xm1 = xm1, c1 * xm1 + c2 * xm2
                coefs.append(max(-32768, min(32767, round(xm1 * 2048))))
    return Codebook(2, len(preds), coefs)


def _matrices(book: Codebook) -> list[list[list[int]]]:
    """Per predictor, 8 rows over [last `order` samples..., 8 scaled residuals]; output i =
    clip(row_i . inputs >> 11). Row i: book[p][k][i] for the state, 2048 for residual i and
    book[p][order-1][i-1-j] for each earlier residual j (the SDK decoder's arithmetic)."""
    o = book.order
    mats = []
    for p in range(book.npredictors):
        rows_k = [book.coefs[(p * o + k) * 8:(p * o + k) * 8 + 8] for k in range(o)]
        last = rows_k[o - 1]
        mat = []
        for i in range(8):
            row = [rows_k[k][i] for k in range(o)]
            row += [2048 if j == i else (last[i - 1 - j] if j < i else 0) for j in range(8)]
            mat.append(row)
        mats.append(mat)
    return mats


_NIB = [n - 16 if n >= 8 else n for n in range(16)]


def decode(adpcm: bytes, book: Codebook) -> list[int]:
    """VADPCM -> signed 16-bit PCM, 16 samples per 9-byte frame (a partial last frame is ignored)."""
    mats = _matrices(book)
    o = book.order
    state = [0] * 8
    out: list[int] = []
    nib = _NIB
    for f in range(0, len(adpcm) - 8, 9):
        hdr = adpcm[f]
        scale = 1 << (hdr >> 4)
        p = hdr & 0xF
        if p >= book.npredictors:
            raise BankError(f"frame {f // 9}: predictor {p} >= {book.npredictors}")
        mat = mats[p]
        for v in (f + 1, f + 5):
            res = []
            for b in adpcm[v:v + 4]:
                res.append(nib[b >> 4] * scale)
                res.append(nib[b & 0xF] * scale)
            vec = state[8 - o:] + res
            samples = []
            for row in mat:
                s = sum(map(mul, row, vec)) >> 11
                samples.append(32767 if s > 32767 else -32768 if s < -32768 else s)
            out.extend(samples)
            state = samples
    return out


def write_wav(path: Path, pcm: list[int], rate: int, loop: Loop | None = None) -> None:
    """Mono 16-bit WAV; a loop becomes a `smpl` chunk (end inclusive, play count 0 = forever)."""
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(struct.pack(f"<{len(pcm)}h", *pcm))
    if loop is not None and loop.end > loop.start:
        plays = 0 if loop.count == 0xFFFFFFFF else loop.count
        body = struct.pack("<9I", 0, 0, round(1e9 / rate), 60, 0, 0, 0, 1, 0)
        body += struct.pack("<6I", 0, 0, loop.start, loop.end - 1, 0, plays)
        data = bytearray(path.read_bytes())
        data += b"smpl" + struct.pack("<I", len(body)) + body
        struct.pack_into("<I", data, 4, len(data) - 8)
        path.write_bytes(bytes(data))


# --- AIFC (Nintendo VADPCM: COMM "VAPC", APPL "stoc" VADPCMCODES / VADPCMLOOPS, SSND) ---------

def _ext80(value: float) -> bytes:
    if value == 0:
        return bytes(10)
    m, e = math.frexp(value)
    return struct.pack(">HQ", e + 0x3FFE, int(m * (1 << 64)))


def _pstr(s: str) -> bytes:
    out = bytes([len(s)]) + s.encode("ascii")
    return out + b"\0" if len(out) % 2 else out


def _chunk(tag: bytes, payload: bytes) -> bytes:
    return tag + struct.pack(">I", len(payload)) + payload + (b"\0" if len(payload) % 2 else b"")


def write_aifc(path: Path, s: Sample, rate: int) -> None:
    path.write_bytes(aifc_bytes(s, rate))


def aifc_bytes(s: Sample, rate: int) -> bytes:
    """The sample's VADPCM bytes unchanged, with its codebook and loop, as an SDK-style AIFC."""
    frames = len(s.adpcm) // 9
    comm = struct.pack(">hIh", 1, frames * 16, 16) + _ext80(float(rate)) + b"VAPC" + _pstr("VADPCM ~4-1")
    codes = struct.pack(">hhh", 1, s.book.order, s.book.npredictors)
    codes += struct.pack(f">{len(s.book.coefs)}h", *s.book.coefs)
    chunks = [_chunk(b"COMM", comm), _chunk(b"APPL", b"stoc" + _pstr("VADPCMCODES") + codes)]
    if s.loop is not None:
        lp = struct.pack(">hh3I16h", 1, 1, s.loop.start, s.loop.end, s.loop.count, *s.loop.state)
        chunks.append(_chunk(b"APPL", b"stoc" + _pstr("VADPCMLOOPS") + lp))
    chunks.append(_chunk(b"SSND", struct.pack(">II", 0, 0) + s.adpcm))
    return _chunk(b"FORM", b"AIFC" + b"".join(chunks))


def read_aifc(blob: bytes) -> tuple[bytes, Codebook, Loop | None]:
    """VADPCM bytes, codebook and loop of an AIFC as `write_aifc` writes it."""
    if blob[:4] != b"FORM" or blob[8:12] != b"AIFC":
        raise ValueError("not an AIFC file")
    o, adpcm, book, loop = 12, None, None, None
    while o + 8 <= len(blob):
        tag, n = blob[o:o + 4], struct.unpack_from(">I", blob, o + 4)[0]
        body = blob[o + 8:o + 8 + n]
        if tag == b"SSND":
            off = struct.unpack_from(">I", body, 0)[0]
            adpcm = body[8 + off:]
        elif tag == b"APPL" and body[:4] == b"stoc":
            name = body[5:5 + body[4]].decode()
            rest = body[5 + body[4] + (1 - body[4] % 2):]  # Pascal string padded to even
            if name == "VADPCMCODES":
                _, order, npred = struct.unpack_from(">hhh", rest, 0)
                book = Codebook(order, npred, list(struct.unpack_from(f">{order * npred * 8}h", rest, 6)))
            elif name == "VADPCMLOOPS":
                start, end, count = struct.unpack_from(">3I", rest, 4)
                loop = Loop(start, end, count, list(struct.unpack_from(">16h", rest, 16)))
        o += 8 + n + (n & 1)
    if adpcm is None or book is None:
        raise ValueError("AIFC without SSND or VADPCMCODES")
    return adpcm, book, loop
