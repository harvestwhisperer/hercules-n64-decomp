#!/usr/bin/env python3
"""Estimate the codebook of headerless VADPCM (order 2, one predictor per frame-header nibble).

    PYTHONPATH=tools python3 -m libherc.vadpcm_estimate VER ROM_START ROM_END [--runs 4] [--frames 600] [--iters 45]

The VADPCM encoder gives each 16-sample frame the predictor whose prediction error over the
frame is smallest. With the right codebook, the predictor that best fits the decoded signal of a
frame is therefore almost always the one in its header; with a wrong one, often not. This script
searches the predictors' coefficients (c1, c2) that maximise that agreement, minus a penalty for
clipped samples: it starts from every order-2 codebook of the version's pointer banks, keeps
the best, and refines them by random perturbation over windows spread across the data. Each run
uses other windows; the result is whichever of the runs' codebooks, their mean and their median
scores best over the whole data, printed with the spread per coefficient between runs. Needs numpy. Used for p1999's `0x10E0000` audio
(`tools/libherc/audio.py`, docs/assets.md).
"""
from __future__ import annotations

import argparse
import re
import struct
import sys

import numpy as np

from . import romdata
from . import vadpcm

NIB = np.array([n - 16 if n >= 8 else n for n in range(16)])


def matrices(preds: np.ndarray) -> np.ndarray:
    """(B, P, 2) coefficients -> (B, P, 8, 10) decode matrices."""
    return np.array([vadpcm._matrices(vadpcm.book_from_predictors([tuple(c) for c in cs])) for cs in preds],
                    np.int64)


def decode(mats: np.ndarray, d: bytes, first: int, count: int) -> np.ndarray:
    """Frames first..first+count decoded with each of B codebooks at once, from a zero state."""
    b = mats.shape[0]
    state = np.zeros((b, 2), np.int64)
    out = []
    for f in range(first, first + count):
        o = f * 9
        scale, p = 1 << (d[o] >> 4), d[o] & 15
        for v in (o + 1, o + 5):
            nb = np.frombuffer(d[v:v + 4], np.uint8)
            res = np.empty(8, np.int64)
            res[0::2], res[1::2] = NIB[nb >> 4], NIB[nb & 15]
            vec = np.concatenate([state, np.broadcast_to(res * scale, (b, 8))], axis=1)
            s = np.clip(np.einsum("bij,bj->bi", mats[:, p], vec) >> 11, -32768, 32767)
            out.append(s)
            state = s[:, 6:]
    return np.concatenate(out, axis=1)


def score(preds: np.ndarray, d: bytes, windows: list[int], frames: int) -> np.ndarray:
    """Per codebook: fraction of frames whose best-fitting predictor is the header's, minus
    5 x the fraction of clipped samples, averaged over the windows."""
    mats = matrices(preds)
    c1, c2 = preds[:, None, :, 0, None], preds[:, None, :, 1, None]
    total = np.zeros(len(preds))
    for w in windows:
        hdr = np.frombuffer(d, np.uint8)[w * 9:(w + frames) * 9:9] & 15
        x = decode(mats, d, w, frames).astype(float)
        seg = np.lib.stride_tricks.sliding_window_view(x, 18, axis=1)[:, 14::16][:, :frames - 1]
        err = ((seg[:, :, None, 2:] - c1 * seg[:, :, None, 1:-1] - c2 * seg[:, :, None, :-2]) ** 2).sum(3)
        total += (err.argmin(2) == hdr[None, 1:]).mean(1) - 5 * (np.abs(x) >= 32767).mean(1)
    return total / len(windows)


def rom_books(ver: str, npred: int) -> np.ndarray:
    """(c1, c2) of every order-2 codebook with `npred` predictors in the version's pointer banks."""
    r = romdata.rom(ver)
    seen = set()
    for m in re.finditer(re.escape(vadpcm.PTR_MAGIC), r):
        o = m.start()
        cnt, _, _, wl = struct.unpack_from(">4I", r, o + 0x20)
        for i in range(min(cnt, 4096)):
            rec = struct.unpack_from(">I", r, o + wl + 4 * i)[0]
            if not rec:
                continue
            bo = struct.unpack_from(">I", r, o + rec + 0x10)[0]
            order, n = struct.unpack_from(">ii", r, o + bo)
            if order == 2 and n == npred:
                c = struct.unpack_from(f">{2 * n * 8}h", r, o + bo + 8)
                seen.add(tuple((c[p * 16 + 8] / 2048, c[p * 16] / 2048) for p in range(n)))
    return np.array(sorted(seen))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("ver", choices=romdata.VERSIONS)
    ap.add_argument("start", type=lambda s: int(s, 16))
    ap.add_argument("end", type=lambda s: int(s, 16))
    ap.add_argument("--runs", type=int, default=4)
    ap.add_argument("--frames", type=int, default=600, help="frames per window")
    ap.add_argument("--iters", type=int, default=45)
    args = ap.parse_args()

    d = romdata.rom(args.ver)[args.start:args.end]
    nframes = len(d) // 9
    npred = max(d[o] & 15 for o in range(0, nframes * 9, 9)) + 1
    starts = rom_books(args.ver, npred)
    if not len(starts):
        sys.exit(f"no order-2 codebook with {npred} predictors in {args.ver}")
    results = []
    for run in range(args.runs):
        rng = np.random.default_rng(run + 1)
        step = (nframes - args.frames) // 8
        windows = [run * step // args.runs + k * step for k in range(8)]
        pop = starts[np.argsort(-score(starts, d, windows, args.frames))[:8]]
        for it in range(args.iters):
            sigma = 0.08 * 0.93 ** it
            moved = [pop + rng.normal(0, sigma, pop.shape) * (rng.random(pop.shape[:2] + (1,)) < 0.5)
                     for _ in range(12)]
            cand = np.concatenate([pop, *moved])
            pop = cand[np.argsort(-score(cand, d, windows, args.frames))[:8]]
        results.append(pop[0])
        print(f"run {run}: {np.round(pop[0], 4).tolist()}", file=sys.stderr)
    cands = np.array(results + [np.mean(results, axis=0), np.median(results, axis=0)])
    whole = score(cands, d, [0], nframes)
    print(f"# whole data, runs then mean, median: {np.round(whole, 4).tolist()}", file=sys.stderr)
    best = cands[whole.argmax()]
    print(f"# agreement - 5 x clipping over all {nframes} frames: {whole.max():.4f}")
    print(f"# spread (max - min over runs): {np.round(np.ptp(results, axis=0), 3).tolist()}")
    print([tuple(round(float(v), 4) for v in c) for c in best])
    return 0


if __name__ == "__main__":
    sys.exit(main())
