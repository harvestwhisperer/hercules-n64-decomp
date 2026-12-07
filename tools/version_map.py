#!/usr/bin/env python3
"""Map functions between two versions from splat's asm, and optionally write the mapping to the atlas.

    tools/version_map.py [--ref us] <other>              report (research/version_map/<ref>_<other>.tsv)
    tools/version_map.py [--ref us] <other> --apply      also fill <other>'s column in atlas/symbols.csv

Run `make split` for both versions first. Functions are read from `glabel`/`endlabel` blocks in
asm/<ver>/**/*.s; relocated fields (%hi/%lo operands, j/jal targets) are masked.

Matching, in order:
  1. functions whose masked bytes are identical and unique in both versions, kept only if they
     form an increasing sequence in both (LIS over the reference order) -> anchors;
  2. between consecutive anchors, remaining functions are paired in order when their mnemonic
     sequences are similar (difflib ratio >= --min-ratio);
  3. each pair is classified:
       same      masked bytes identical
       imm       same instructions, only immediates differ (e.g. resource IDs)
       changed   instruction sequence differs (similarity given)
       moved     identical masked bytes but out of order relative to neighbours (link-order change)
     unpaired functions are reported as only-in-<ref> / only-in-<other>.

--apply adds a row (status auto, placeholder name per atlas/README.md) for every function not yet
in the atlas, and fills addresses for paired functions. Existing names and other columns are kept;
an existing, different address in <other>'s column is reported and left alone.
--paired-only (with --apply) records only pairs classified same/imm and adds no rows for unpaired
functions. Use it for a first pass on a newly added version: regenerate symbols, re-split, re-run,
so both versions are split at the same function starts before unpaired functions are believed.
"""
from __future__ import annotations

import argparse
import bisect
import csv
import difflib
import hashlib
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools/atlas"))
import atlas  # noqa: E402

INSN = re.compile(r"/\* ([0-9A-F]+) ([0-9A-F]{8}) ([0-9A-F]{8}) \*/\s+(\S+)\s*(.*)$")
GLABEL = re.compile(r"^glabel (\w+)")
ENDLABEL = re.compile(r"^endlabel (\w+)")


class Func:
    __slots__ = ("name", "ver", "vram", "rom", "words", "masked", "mnems", "imm_masked", "file")

    def __init__(self, name, ver, file):
        self.name, self.ver, self.file = name, ver, file
        self.vram = self.rom = None
        self.words, self.masked, self.mnems, self.imm_masked = [], [], [], []

    def key(self) -> str:
        return hashlib.sha1(b"".join(w.to_bytes(4, "big") for w in self.masked)).hexdigest()

    def imm_key(self) -> str:
        return hashlib.sha1(b"".join(w.to_bytes(4, "big") for w in self.imm_masked)).hexdigest()


def parse_asm(ver: str) -> list[Func]:
    funcs: list[Func] = []
    base = ROOT / "asm" / ver
    if not base.exists():
        sys.exit(f"{base} missing; run `make split VERSION={ver}`")
    for s in sorted(base.rglob("*.s")):
        cur = None
        for ln in s.read_text(errors="replace").splitlines():
            m = GLABEL.match(ln)
            if m:
                cur = Func(m.group(1), ver, s.relative_to(ROOT))
                continue
            if cur is None:
                continue
            if ENDLABEL.match(ln):
                if cur.words:
                    funcs.append(cur)
                cur = None
                continue
            m = INSN.search(ln)
            if not m:
                continue
            rom, vram, word, mnem, ops = int(m[1], 16), int(m[2], 16), int(m[3], 16), m[4], m[5]
            if cur.vram is None:
                cur.vram, cur.rom = vram, rom
            mask = 0xFFFFFFFF
            if mnem in ("jal", "j"):
                mask = 0xFC000000
            elif "%hi(" in ops or "%lo(" in ops:
                mask = 0xFFFF0000
            op = word >> 26
            # immediate-insensitive form: drop imm16 of I-type ALU/load/store ops too
            imm_mask = mask
            if op not in (0, 0x10, 0x11, 0x12, 0x13) and op not in (2, 3) and not (4 <= op <= 7 or 0x14 <= op <= 0x17):
                imm_mask = mask & 0xFFFF0000
            cur.words.append(word)
            cur.masked.append(word & mask)
            cur.imm_masked.append(word & imm_mask)
            cur.mnems.append(mnem)
    funcs.sort(key=lambda f: f.vram)
    return funcs


def lis_pairs(pairs: list[tuple[int, int]]) -> list[tuple[int, int]]:
    """Longest subsequence of (i, j) pairs (sorted by i) with strictly increasing j."""
    pairs.sort()
    tails, tails_idx, prev = [], [], [-1] * len(pairs)
    for k, (_, j) in enumerate(pairs):
        p = bisect.bisect_left(tails, j)
        if p == len(tails):
            tails.append(j)
            tails_idx.append(k)
        else:
            tails[p] = j
            tails_idx[p] = k
        prev[k] = tails_idx[p - 1] if p > 0 else -1
    out, k = [], tails_idx[-1] if tails_idx else -1
    while k >= 0:
        out.append(pairs[k])
        k = prev[k]
    return out[::-1]


def ratio(a: Func, b: Func) -> float:
    return difflib.SequenceMatcher(None, a.mnems, b.mnems, autojunk=False).ratio()


def match(ref: list[Func], oth: list[Func], min_ratio: float) -> list[tuple[Func | None, Func | None, str, float]]:
    rk, ok = Counter(f.key() for f in ref), Counter(f.key() for f in oth)
    oidx = {f.key(): j for j, f in enumerate(oth) if ok[f.key()] == 1}
    cand = [(i, oidx[f.key()]) for i, f in enumerate(ref) if rk[f.key()] == 1 and f.key() in oidx]
    anchors = lis_pairs(cand)

    result = []
    bounds = [(-1, -1), *anchors, (len(ref), len(oth))]
    for (i0, j0), (i1, j1) in zip(bounds, bounds[1:]):
        ra, ob = ref[i0 + 1:i1], oth[j0 + 1:j1]
        # in-order greedy pairing inside the gap (DP alignment on similarity)
        n, m = len(ra), len(ob)
        if n and m:
            sim = [[ratio(a, b) for b in ob] for a in ra]
            dp = [[0.0] * (m + 1) for _ in range(n + 1)]
            for x in range(n - 1, -1, -1):
                for y in range(m - 1, -1, -1):
                    take = sim[x][y] + dp[x + 1][y + 1] if sim[x][y] >= min_ratio else -1
                    dp[x][y] = max(dp[x + 1][y], dp[x][y + 1], take)
            x = y = 0
            while x < n and y < m:
                s = sim[x][y]
                if s >= min_ratio and dp[x][y] == s + dp[x + 1][y + 1]:
                    result.append((ra[x], ob[y], classify(ra[x], ob[y]), s))
                    x += 1
                    y += 1
                elif dp[x][y] == dp[x + 1][y]:
                    result.append((ra[x], None, "only-ref", 0.0))
                    x += 1
                else:
                    result.append((None, ob[y], "only-other", 0.0))
                    y += 1
            result += [(a, None, "only-ref", 0.0) for a in ra[x:]]
            result += [(None, b, "only-other", 0.0) for b in ob[y:]]
        else:
            result += [(a, None, "only-ref", 0.0) for a in ra]
            result += [(None, b, "only-other", 0.0) for b in ob]
        if i1 < len(ref):
            result.append((ref[i1], oth[j1], "same", 1.0))
    # out-of-order pass: leftovers with identical masked bytes moved relative to their neighbours
    lo_ref = {i: r for i, r in enumerate(result) if r[2] == "only-ref"}
    lo_oth = {r[1].key(): i for i, r in enumerate(result) if r[2] == "only-other"}
    drop = set()
    for i, (a, _, _, _) in lo_ref.items():
        j = lo_oth.pop(a.key(), None)
        if j is not None:
            result[i] = (a, result[j][1], "moved", 1.0)
            drop.add(j)
    return [r for k, r in enumerate(result) if k not in drop]


def classify(a: Func, b: Func) -> str:
    if a.key() == b.key():
        return "same"
    if len(a.words) == len(b.words) and a.imm_key() == b.imm_key():
        return "imm"
    return "changed"


def placeholder(f: Func, ref: str) -> str:
    return f"func_{f.vram:08X}" if f.ver == ref or ref == "us" and f.ver == "us" else f"func_{f.ver}_{f.vram:08X}"


def apply(rows_map, ref: str, other: str, paired_only: bool = False) -> None:
    rows = atlas.read_csv(atlas.SYMBOLS, atlas.SYM_FIELDS)
    by_addr = {(v, int(r[v], 16)): r for r in rows for v in atlas.VERSIONS if r[v] and r["kind"] != "alias"}
    added = filled = conflicts = 0
    for a, b, kind, _ in rows_map:
        if paired_only and kind not in ("same", "imm", "moved"):
            continue
        ra = by_addr.get((ref, a.vram)) if a else None
        rb = by_addr.get((other, b.vram)) if b else None
        if a and b:
            if ra and rb and ra is not rb:
                print(f"conflict: {ra['name']} ({ref}) and {rb['name']} ({other}) are separate rows but matched")
                conflicts += 1
                continue
            row = ra or rb
            if row is None:
                row = {k: "" for k in atlas.SYM_FIELDS}
                row.update(name=placeholder(a, ref), kind="func", status="auto")
                rows.append(row)
                added += 1
            for v, f in ((ref, a), (other, b)):
                if row[v] and int(row[v], 16) != f.vram:
                    print(f"conflict: {row['name']} has {v}={row[v]}, matcher says {f.vram:08X}")
                    conflicts += 1
                elif not row[v]:
                    row[v] = f"{f.vram:08X}"
                    filled += 1
            by_addr[(ref, a.vram)] = by_addr[(other, b.vram)] = row
        else:
            f = a or b
            v = ref if a else other
            if by_addr.get((v, f.vram)):
                continue
            row = {k: "" for k in atlas.SYM_FIELDS}
            row.update(name=f"func_{f.vram:08X}" if v == "us" else f"func_{v}_{f.vram:08X}",
                       kind="func", status="auto")
            row[v] = f"{f.vram:08X}"
            rows.append(row)
            by_addr[(v, f.vram)] = row
            added += 1
    atlas.write_csv(atlas.SYMBOLS, atlas.SYM_FIELDS, sorted(rows, key=atlas.sort_key))
    print(f"atlas: {added} row(s) added, {filled} address(es) filled, {conflicts} conflict(s)")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("other", choices=atlas.VERSIONS)
    ap.add_argument("--ref", default="us", choices=atlas.VERSIONS)
    ap.add_argument("--min-ratio", type=float, default=0.6)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--paired-only", action="store_true")
    a = ap.parse_args()

    ref, oth = parse_asm(a.ref), parse_asm(a.other)
    res = match(ref, oth, a.min_ratio)

    out = ROOT / "research/version_map" / f"{a.ref}_{a.other}.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow([f"{a.ref}_vram", f"{a.ref}_name", f"{a.other}_vram", f"{a.other}_name", "kind",
                    "similarity", f"{a.ref}_insns", f"{a.other}_insns", f"{a.ref}_file"])
        for x, y, kind, s in res:
            w.writerow([f"{x.vram:08X}" if x else "", x.name if x else "", f"{y.vram:08X}" if y else "",
                        y.name if y else "", kind, f"{s:.3f}" if x and y else "",
                        len(x.words) if x else "", len(y.words) if y else "", x.file if x else y.file])

    c = Counter(k for _, _, k, _ in res)
    print(f"{a.ref}: {len(ref)} funcs, {a.other}: {len(oth)} funcs -> {dict(c)}")
    deltas = defaultdict(int)
    for x, y, k, _ in res:
        if x and y:
            deltas[y.vram - x.vram] += 1
    print("address deltas (count):", ", ".join(f"{d:+#x}:{n}" for d, n in sorted(deltas.items())))
    print(f"wrote {out.relative_to(ROOT)}")
    if a.apply:
        apply(res, a.ref, a.other, a.paired_only)
    return 0


if __name__ == "__main__":
    sys.exit(main())
