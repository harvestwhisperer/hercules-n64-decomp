"""libmus audio outside the resource archive: the four wave banks, the sound-effect tables, the
songs, and (p1999 only) the unreferenced banks in `audio/p1999_extra`.

Every bank is written raw (`ptr.bin`, `wave.bin`, `fx.bin`), every sample as an SDK-style
VADPCM `.aifc` (original bytes + codebook + loop) and decoded to `.wav`. Songs stay raw.
Formats: docs/resources.md ("Audio banks"); output: docs/assets.md.
"""
from __future__ import annotations

import csv
import re
import struct
from pathlib import Path

import romdata
import vadpcm

# libmus has no per-sample rate: a sample plays at the synthesizer's output rate at its base
# note. Audio_InitMusic sets musConfig.syn_output_rate = 22050, and the effect banks play through
# the same synthesizer.
RATE = 22050


def write_samples(samples: list[vadpcm.Sample], outdir: Path, rate: int) -> tuple[int, list[str]]:
    sdir = outdir / "samples"
    sdir.mkdir(parents=True, exist_ok=True)
    rows, problems, ok = [], [], 0
    for s in samples:
        stem = f"{s.index:03d}"
        vadpcm.write_aifc(sdir / f"{stem}.aifc", s, rate)
        note = ""
        try:
            pcm = vadpcm.decode(s.adpcm, s.book)
            if len(pcm) != len(s.adpcm) // 9 * 16:
                raise vadpcm.BankError(f"decoded {len(pcm)} samples, expected {len(s.adpcm) // 9 * 16}")
            vadpcm.write_wav(sdir / f"{stem}.wav", pcm, rate, s.loop)
            ok += 1
        except vadpcm.BankError as ex:
            note = str(ex)
            problems.append(f"{outdir.name}/{stem}: {ex}")
        if s.length % 9:
            note = (note + "; " if note else "") + f"{s.length % 9} trailing bytes"
        lp = s.loop
        rows.append([s.index, f"{s.base:X}", f"{s.length:X}", s.length // 9 * 16,
                     f"{s.length // 9 * 16 / rate:.3f}", s.book.order, s.book.npredictors,
                     lp.start if lp else "", lp.end if lp else "",
                     ("forever" if lp.count == 0xFFFFFFFF else lp.count) if lp else "",
                     s.basenote, s.detune, f"{s.flags:X}", note])
    with (outdir / "samples.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["sample", "wave_offset", "bytes", "samples", "seconds", "order", "predictors",
                    "loop_start", "loop_end", "loop_count", "basenote", "detune", "flags", "note"])
        w.writerows(rows)
    return ok, problems


def fx_table(tbl: bytes, outdir: Path) -> int:
    """libmus `fx_header_t`: number_of_components, number_of_effects, num_waves, flags, ptr_addr,
    wave_table (offset of u16[num_waves]), then fx_t effects[] = {fxdata offset, priority}."""
    comps, n, nwaves, flags, _ptr, wt = struct.unpack_from(">6I", tbl, 0)
    effects = [struct.unpack_from(">II", tbl, 0x18 + 8 * k) for k in range(n)]
    with (outdir / "fx.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["effect", "fxdata_offset", "priority"])
        for k, (off, pri) in enumerate(effects):
            w.writerow([k, f"{off:X}", pri])
    return n


def main_banks(ver: str, out: Path, stats: dict) -> None:
    segs = romdata.segments(ver)
    banks = sorted({m.group(1) for s in segs if (m := re.fullmatch(r"audio/(bank\d+)_ptr", s))})
    for b in banks:
        bdir = out / "sound" / b
        bdir.mkdir(parents=True, exist_ok=True)
        ptr, wave_bank = romdata.segment(ver, f"audio/{b}_ptr"), romdata.segment(ver, f"audio/{b}_wave")
        (bdir / "ptr.bin").write_bytes(ptr)
        (bdir / "wave.bin").write_bytes(wave_bank)
        if f"audio/{b}_tbl" in segs:
            tbl = romdata.segment(ver, f"audio/{b}_tbl")
            (bdir / "fx.bin").write_bytes(tbl)
            stats["effects"] += fx_table(tbl, bdir)
        samples = vadpcm.parse_bank(ptr, wave_bank)
        ok, probs = write_samples(samples, bdir, RATE)
        tbl_at = f"{segs[f'audio/{b}_tbl'][0]:X}" if f"audio/{b}_tbl" in segs else ""
        stats["bank_rows"].append([b, f"{segs[f'audio/{b}_ptr'][0]:X}", f"{len(ptr):X}",
                                   f"{segs[f'audio/{b}_wave'][0]:X}", f"{len(wave_bank):X}", tbl_at, len(samples)])
        stats["banks"] += 1
        stats["samples"] += len(samples)
        stats["wav"] += ok
        stats["problems"] += probs


def songs(ver: str, out: Path, stats: dict) -> None:
    """Raw libmus songs, one per `audio/seq_NN` segment, checked against gSongTable (start, end, 0)."""
    segs = romdata.segments(ver)
    sdir = out / "sound" / "seq"
    sdir.mkdir(parents=True, exist_ok=True)
    names = sorted(s for s in segs if re.fullmatch(r"audio/seq_\d+", s))
    tab = romdata.sym_rom("gSongTable", ver)
    for k, s in enumerate(names):
        start, end = segs[s]
        data = romdata.rom(ver)[start:end]
        if tab is not None:
            ts, te, _ = struct.unpack_from(">3I", romdata.rom(ver), tab + 12 * k)
            if ts != start + 0xB0000000 or te > end + 0xB0000000:
                stats["problems"].append(f"{s}: gSongTable[{k}] = 0x{ts:X}-0x{te:X}, segment 0x{start:X}")
            else:
                data = data[:te - ts]  # drop the alignment padding after the song
        (sdir / f"{s.split('/')[1]}.bin").write_bytes(data)
        stats["songs"] += 1


def extra_banks(ver: str, out: Path, stats: dict) -> None:
    """Banks found by their magics in `audio/p1999_extra`. Each WaveTables block runs to the next
    magic; a block sits before or after its PtrTablesV2, so each PtrTablesV2 is paired with the
    block its samples fill most tightly, each block used once. Data with no bank header (before
    the first magic after the 0xFF fill, and after the last sample of a block) is written raw as
    unbanked_<rom>.bin."""
    if "audio/p1999_extra" not in romdata.segments(ver):
        return
    start, end = romdata.segments(ver)["audio/p1999_extra"]
    d = romdata.rom(ver)[start:end]
    edir = out / "sound" / "p1999_extra"
    edir.mkdir(parents=True, exist_ok=True)
    marks = [m.start() for m in re.finditer(rb"N64 (WaveTables |PtrTablesV2)\x00", d)]
    region = dict(zip(marks, marks[1:] + [len(d)]))  # block start -> end
    ptrs = [o for o in marks if d[o:o + 16] == vadpcm.PTR_MAGIC]
    waves = [o for o in marks if d[o:o + 16] == vadpcm.WAVE_MAGIC]
    lead = len(d[:marks[0]]) - len(d[:marks[0]].lstrip(b"\xFF"))
    if marks[0] > lead:
        (edir / f"unbanked_{start + lead:X}.bin").write_bytes(d[lead:marks[0]])
    cands = []
    for o in ptrs:
        cnt, _, _, wl = struct.unpack_from(">4I", d, o + 0x20)
        need = max(sum(struct.unpack_from(">2I", d, o + struct.unpack_from(">I", d, o + wl + 4 * i)[0]))
                   for i in range(cnt))
        cands += [(region[w] - w - need, o, w, need) for w in waves if region[w] - w >= need]
    pair: dict[int, tuple[int, int]] = {}
    for _, o, w, need in sorted(cands):
        if o not in pair and w not in {pw for pw, _ in pair.values()}:
            pair[o] = (w, need)
    for o in ptrs:
        ptr = d[o:region[o]]
        bdir = edir / f"bank_{start + o:X}"
        bdir.mkdir(parents=True, exist_ok=True)
        (bdir / "ptr.bin").write_bytes(ptr)
        if o not in pair:
            stats["problems"].append(f"p1999_extra bank 0x{start + o:X}: no WaveTables block fits")
            continue
        w, need = pair[o]
        wave_end = region[w]
        if wave_end - w - need > 0x100:  # more data after the last sample: not part of this bank
            wave_end = w + ((need + 15) & ~15)
            (edir / f"unbanked_{start + wave_end:X}.bin").write_bytes(d[wave_end:region[w]])
        wave_bank = d[w:wave_end]
        (bdir / "wave.bin").write_bytes(wave_bank)
        samples = vadpcm.parse_bank(ptr, wave_bank)
        ok, probs = write_samples(samples, bdir, RATE)
        stats["bank_rows"].append([f"p1999_extra/{bdir.name}", f"{start + o:X}", f"{len(ptr):X}",
                                   f"{start + w:X}", f"{len(wave_bank):X}", "", len(samples)])
        stats["extra_banks"] += 1
        stats["samples"] += len(samples)
        stats["wav"] += ok
        stats["problems"] += probs


def extract(ver: str, out: Path) -> dict:
    stats = {"banks": 0, "extra_banks": 0, "samples": 0, "wav": 0, "effects": 0, "songs": 0, "problems": [],
             "bank_rows": []}
    main_banks(ver, out, stats)
    songs(ver, out, stats)
    extra_banks(ver, out, stats)
    with (out / "sound" / "banks.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["bank", "ptr_rom", "ptr_size", "wave_rom", "wave_size", "fx_rom", "samples"])
        w.writerows(stats.pop("bank_rows"))
    return stats
