"""`ska` resources (skeletal animation, version 1.00): per-frame node poses (JSON) and, where the
model it animates is known, a glTF animation on that model (.glb).

The decoder follows the game's player (src/game/gfx/ska.c): ska_load (header, a 6-bit channel
code per node), ska_decode_key (LSB-first bit stream; per key the value widths, then per node
the scale, rotation and translation changes, integrated twice: keys 0 and 1 set the per-node
delta, later keys add to it, the delta adds to the value), ska_rewind (values start at the
model's bind pose) and ska_anim_set_time (linear interpolation between keys). Formats and
evidence: docs/resources.md; what is written: docs/assets.md.
"""
from __future__ import annotations

import csv
import json
import struct
from pathlib import Path

from . import models
from . import romdata
from .romdata import rsc

TWO_PI = 6.283185307179586


class Bits:
    """LSB-first bit reader (ska_decode_key's SKA_BITS/SKA_READ)."""

    def __init__(self, d: bytes, byte: int):
        self.d, self.pos = d, byte * 8

    def u(self, n: int) -> int:
        v = 0
        for k in range(n):
            o = self.pos >> 3
            if o >= len(self.d):
                raise ValueError("bit stream past the end of the resource")
            v |= ((self.d[o] >> (self.pos & 7)) & 1) << k
            self.pos += 1
        return v

    def s(self, n: int) -> int:
        v = self.u(n)
        return v - (1 << n) if (v >> (n - 1)) & 1 else v


def _width(b: Bits) -> int:
    w = b.u(4)
    return 17 if w == 15 else w


def decode(d: bytes) -> dict:
    """Header, channels and the raw key changes (stream units) of a `ska` resource."""
    version, nkeys, nnodes, shifts, flags = struct.unpack_from(">HHHBB", d, 0)
    if version != 0x100:
        raise ValueError(f"version {version >> 8}.{version & 0xFF:02d}")
    scale_range = list(struct.unpack_from(">2f", d, 8)) if flags & 1 else None
    b = Bits(d, 0x10 if flags & 1 else 8)
    chans = []
    for _ in range(nnodes):
        c = b.u(6)
        chans.append({"scale": bool(c >> 5), "translation": bool((c >> 4) & 1),
                      "rotation_bits": 17 if c & 0xF == 15 else c & 0xF})
    keys = []
    for _ in range(nkeys):
        sb = _width(b) if flags & 1 else 0
        rb = _width(b)
        tb = _width(b)
        key = []
        for ch in chans:
            sc, rot, tr = [0, 0, 0], [0, 0, 0], [0, 0, 0]
            if flags & 1 and ch["scale"] and sb and b.u(1):
                sc = [b.s(sb) for _ in range(3)]
            if rb > 0:
                n = min(rb, ch["rotation_bits"])
                mask = b.u(3)
                for a in range(3):
                    if mask >> a & 1:
                        v = b.s(n)
                        rot[a] = v + 1 if v >= 0 else v  # a present axis is never 0
            if ch["translation"] and tb and b.u(1):
                tr = [b.s(tb) for _ in range(3)]
            key.append((sc, rot, tr))
        keys.append(key)
    used = (b.pos + 7) // 8
    if used != len(d):
        raise ValueError(f"stream ends at 0x{used:X}, resource is 0x{len(d):X} bytes")
    return {"keys": nkeys, "nodes": nnodes, "key_step": (shifts & 0xF) + 1, "rot_shift": (shifts >> 4) + 1,
            "flags": flags, "scale_range": scale_range, "channels": chans, "changes": keys}


def key_poses(dec: dict, model: dict | None, default_range: list[float]) -> list[list[tuple]]:
    """Per key, per node (scale[3], rot[3] radians, trans[3]) as ska_decode_key outputs them.
    Without a model the values start at 0 (relative to the bind pose, model scale 1)."""
    shift = dec["rot_shift"]
    mscale = model["scale"] if model else 1.0
    rng = dec["scale_range"] or default_range
    value = []
    for k in range(dec["nodes"]):
        if model:
            nd = model["nodes"][k]
            value.append([[0, 0, 0], [int(r * (1 << shift) / TWO_PI) for r in nd["rot"]],
                          [int(t * mscale) for t in nd["trans"]]])
        else:
            value.append([[0, 0, 0], [0, 0, 0], [0, 0, 0]])
    delta = [[[0, 0, 0], [0, 0, 0], [0, 0, 0]] for _ in range(dec["nodes"])]
    out = []
    for ki, key in enumerate(dec["changes"]):
        pose = []
        for k, ch in enumerate(key):
            for j in range(3):
                for a in range(3):
                    delta[k][j][a] = ch[j][a] if ki < 2 else delta[k][j][a] + ch[j][a]
                    value[k][j][a] += delta[k][j][a]
            sc, rot, tr = value[k]
            pose.append(([rng[0] + v * rng[1] for v in sc],
                         [v * TWO_PI / (1 << shift) for v in rot],
                         [v / mscale for v in tr]))
        out.append(pose)
    return out


def frame_poses(dec: dict, keys: list) -> list[tuple[float, int | None, list]]:
    """(frame, key or None, per-node pose) for frames 0 .. (keys - 1) * frames per key, as
    ska_anim_set_time interpolates them."""
    step, n = dec["key_step"], len(keys)
    if n < 2:
        return [(0, 0, keys[0])] if keys else []
    out = []
    for f in range((n - 1) * step + 1):
        k, r = divmod(f, step)
        if r == 0:
            out.append((f, k, keys[k]))
            continue
        t = r / step
        a, b = keys[k], keys[k + 1]
        out.append((f, None, [tuple([x * (1 - t) + y * t for x, y in zip(pa[j], pb[j])] for j in range(3))
                              for pa, pb in zip(a, b)]))
    return out


# --- which model an animation drives ------------------------------------------------------

def _skeleton(d: bytes) -> tuple | None:
    if len(d) < 0x2C or struct.unpack_from(">H", d, 0)[0] != models.MODEL_VERSION:
        return None
    try:
        m = models.parse(d)
    except (ValueError, struct.error):
        return None
    return tuple((n["name"], n["parent"]) for n in m["nodes"]) if len(m["nodes"]) > 1 else None


def associate(ver: str, ents: list[dict], types: list[str]) -> dict[int, tuple[int, str, list[int]]]:
    """SKA ID -> (model ID, evidence, all models seen with it). A SKA only plays on a model with
    its node count (ska_load: `SKA has %d nodes - parser has %d nodes`). Per loader call
    (models.code_loads), the model is the nearest model load with that node count in the same
    function (before it, else after it), else in a caller around the call, else in the same TU;
    without a code reference, the model whose skeleton is the only one with that node count."""
    skel = {e["index"]: _skeleton(e["data"]) for e, t in zip(ents, types) if t == "model"}
    skel = {k: v for k, v in skel.items() if v}
    count = {k: len(v) for k, v in skel.items()}
    loads = models.code_loads(ver)
    found: dict[int, list[tuple[int, str]]] = {}
    for va, fn, tu, kind, sid in loads:
        if kind != "ska" or sid >= len(ents) or types[sid] != "ska":
            continue
        n = struct.unpack_from(">H", ents[sid]["data"], 4)[0]
        best = None
        start = next(f[0] for f in reversed(romdata.functions(ver)) if f[0] <= va)
        sites = [(va, fn, f"code: {fn} loads it and model {{}}")]
        sites += [(cva, cfn, f"code: {fn} loads it, called by {cfn} next to its load of model {{}}")
                  for cva, cfn, _ctu in models.jal_sites(ver).get(start, [])]
        for at, where, text in sites:
            cands = [(abs(x[0] - at) + (0 if x[0] < at else 1 << 30), x) for x in loads
                     if x[3] == "model" and x[1] == where and count.get(x[4]) == n]
            if cands:
                x = min(cands)[1]
                best = (x[4], text.format(x[4]))
                break
        if best is None:
            cands = [(abs(x[0] - va), x) for x in loads if x[3] == "model" and x[2] == tu and count.get(x[4]) == n]
            if cands:
                x = min(cands)[1]
                best = (x[4], f"code: {fn} loads it, {x[1]} (same TU) loads model {x[4]}")
        if best:
            found.setdefault(sid, []).append(best)
    by_count: dict[int, set] = {}
    for k, v in skel.items():
        by_count.setdefault(len(v), set()).add(v)
    out = {}
    for e, t in zip(ents, types):
        if t != "ska":
            continue
        sid = e["index"]
        if sid in found:
            mids = sorted({m for m, _ in found[sid]}, key=[m for m, _ in found[sid]].index)
            out[sid] = (mids[0], found[sid][0][1], mids)
            continue
        n = struct.unpack_from(">H", e["data"], 4)[0]
        shapes = by_count.get(n, set())
        if len(shapes) == 1:
            mids = sorted(k for k, v in skel.items() if len(v) == n)
            ev = f"node count: the only skeleton with {n} nodes (models {', '.join(map(str, mids))})"
            out[sid] = (mids[0], ev, mids)
    return out


# --- driver -------------------------------------------------------------------------------

def _num(x: float) -> str:
    return f"{x:.6g}"


def to_json(doc: dict, frames: list, scale_keys: bool) -> str:
    """The header fields, then one line per node per frame:
    [rx, ry, rz, tx, ty, tz] or, with scale keys, [rx, ry, rz, tx, ty, tz, sx, sy, sz]."""
    lines = []
    for k, v in doc.items():
        if isinstance(v, list) and v and isinstance(v[0], dict):
            body = ",\n".join("  " + json.dumps(x, separators=(", ", ": ")) for x in v)
            lines.append(f' "{k}": [\n{body}]')
        else:
            lines.append(f' "{k}": ' + json.dumps(v, separators=(", ", ": ")))
    out = ["{\n" + ",\n".join(lines) + ',\n "poses": [']
    for fi, (f, k, pose) in enumerate(frames):
        rows = []
        for p in pose:
            vals = list(p[1]) + list(p[2]) + (list(p[0]) if scale_keys else [])
            rows.append("   [" + ", ".join(_num(v) for v in vals) + "]")
        out.append(f'  {{"frame": {f}, "key": {"null" if k is None else k}, "nodes": [\n' + ",\n".join(rows)
                   + "]}" + ("," if fi + 1 < len(frames) else ""))
    out.append(" ]\n}\n")
    return "\n".join(out)


def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    types = [rsc.classify(e["data"])[0] for e in ents]
    nm = rsc.names(ver, ents)
    o = romdata.sym_rom("sSkaDefaultScaleRange", ver)
    default_range = list(struct.unpack_from(">2f", romdata.rom(ver), o))
    assoc = associate(ver, ents, types)
    loads = models.model_loaders(ver)
    sdir = out / "ska"
    sdir.mkdir(parents=True, exist_ok=True)
    stats = {"ska": 0, "json": 0, "with_model": 0, "glb": 0, "problems": []}
    rows = []
    parsed: dict[int, dict] = {}
    anims: dict[int, list] = {}  # model -> [(name, times, per-frame local TRS)]
    parsed_counts = {e["index"]: struct.unpack_from(">h", e["data"], 0xC)[0] for e, t in zip(ents, types)
                     if t == "model"}
    for e, t in zip(ents, types):
        if t != "ska":
            continue
        i, d = e["index"], e["data"]
        mid, ev, mids = assoc.get(i, (None, "", []))
        stem = f"{i:04d}_ska"
        (sdir / f"{stem}.bin").write_bytes(d)
        stats["ska"] += 1
        js, glb, note, nframes = "", "", "", ""
        try:
            dec = decode(d)
            m = None
            if mid is not None:
                if mid not in parsed:
                    parsed[mid] = models.parse(ents[mid]["data"])
                m = parsed[mid]
                if len(m["nodes"]) != dec["nodes"]:
                    raise ValueError(f"model {mid} has {len(m['nodes'])} nodes")
                stats["with_model"] += 1
            keys = key_poses(dec, m, default_range)
            frames = frame_poses(dec, keys)
            nframes = len(frames)
            scale_keys = bool(dec["flags"] & 1)
            names = [n["name"] for n in m["nodes"]] if m else [None] * dec["nodes"]
            doc = {
                "id": i, "version": "1.00", "keys": dec["keys"], "frames_per_key": dec["key_step"],
                "frames": nframes, "frame_seconds": models.FRAME_SECONDS,
                "rotation_unit": f"2pi/{1 << dec['rot_shift']}",
                "scale_range": dec["scale_range"] or default_range,
                "model": mid, "model_evidence": ev, "models_seen": mids,
                "values": "absolute (model bind pose + animation)" if m else
                          "relative to the bind pose (model unknown; model scale 1)",
                "node_pose": ["rx", "ry", "rz", "tx", "ty", "tz"] + (["sx", "sy", "sz"] if scale_keys else []),
                "node_pose_notes": "rotation in radians, added to the parent's angles and applied x, y, z "
                                   "(Model_BuildNodeMatrices); translation in model units in the parent's frame; "
                                   + ("scale per node" if scale_keys else
                                      f"no scale keys: scale {_num(default_range[0])}"),
                "channels": [dict(node=k, name=names[k], **c) for k, c in enumerate(dec["channels"])],
            }
            (sdir / f"{stem}.json").write_text(to_json(doc, frames, scale_keys))
            js = f"{stem}.json"
            stats["json"] += 1
            if m is not None:
                trs = [models.local_trs(m, models.world_matrices(m, pose)) for _f, _k, pose in frames]
                times = [f * models.FRAME_SECONDS for f, _k, _p in frames]
                anims.setdefault(mid, []).append((f"ska {i:04d}", times, trs))
                glb = f"{mid:04d}_model_anims.glb"
            else:
                same = [k for k in sorted(parsed_counts) if parsed_counts[k] == dec["nodes"]]
                note = ("no model known: values relative to the bind pose, no glTF"
                        + (f" (models with {dec['nodes']} nodes: {', '.join(map(str, same))})" if same else ""))
        except (ValueError, IndexError, struct.error) as ex:
            note = f"not converted: {ex}"
            stats["problems"].append(f"ska {i}: {ex}")
            dec = None
        rows.append([i, f"{e['rom']:X}", f"{len(d):X}", dec["nodes"] if dec else "", dec["keys"] if dec else "",
                     dec["key_step"] if dec else "", nframes, "yes" if dec and dec["flags"] & 1 else "",
                     "" if mid is None else mid, "" if mid is None else models.model_name(mid, nm, loads), ev,
                     " ".join(map(str, mids)), note, f"{stem}.bin", js, glb])
    banks = models.model_banks(ver, ents)
    for mid, al in sorted(anims.items()):
        tex, _bank, _ev = models.model_textures(ver, ents, types, banks, mid, parsed[mid])
        g, _st = models.build(parsed[mid], f"{mid:04d}", tex, al)
        (sdir / f"{mid:04d}_model_anims.glb").write_bytes(g.glb())
        stats["glb"] += 1
    with (sdir / "index.tsv").open("w", newline="") as fh:
        wr = csv.writer(fh, delimiter="\t", lineterminator="\n")
        wr.writerow(["id", "rom", "size", "nodes", "keys", "frames_per_key", "frames", "scale_keys", "model",
                     "model_name", "model_evidence", "models_seen", "note", "raw", "json", "glb"])
        wr.writerows(rows)
    return stats
