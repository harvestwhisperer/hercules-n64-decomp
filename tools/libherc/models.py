"""`model` resources (RSP model, version 0x0103) to glTF 2.0 binary (.glb).

The command stream is replayed the way the game's converters build their display lists
(Model_Convert, src/game/gfx/model.c): a 32-entry vertex buffer filled by vertex loads, each
vertex transformed by the node matrix last selected, vertex color and texture coordinate edits
on buffer entries, triangles from buffer indices, and the texture selected last. Node matrices
follow Model_BuildNodeMatrices (src/game/gfx/ska.c). Formats and evidence: docs/resources.md;
what is written: docs/assets.md. Pure Python (struct, json, pypng, n64img).
"""
from __future__ import annotations

import bisect
import csv
import functools
import io
import json
import math
import struct
from pathlib import Path

import png
from n64img import image as n64

from . import gfx
from . import images
from . import romdata
from .romdata import rsc

MODEL_VERSION = 0x0103
CMD_LEN = {0: 3, 1: 2, 2: 6, 3: 6, 4: 3, 5: 5, 6: 8}  # 0xFF ends the stream
FLAG_NORMALS = 2      # header flags bit 1: vertex cn bytes are normals (lit), else colors
MIRROR = (-1.0, 1.0, 1.0, 1.0)  # output space = game space with X negated (see world_matrices)
TEXTURE_SCALE = 0.5   # gSPTexture(0x8000, 0x8000) from TexState_Set(0x57) in Obj_SetDrawState
FRAME_SECONDS = 0.03  # ModelActor_AnimLoop: one SKA frame per 0.03 s at speed 256


# --- model resource -----------------------------------------------------------------------

def _cstr(d: bytes, o: int) -> str:
    return d[o:d.index(0, o)].decode("latin-1")


def parse(d: bytes) -> dict:
    """Header, nodes, textures and vertices of a model resource (offsets relative to its start)."""
    (version, flags, nvtx, ndl, nnodes, root, ntex, _u12, onodes, otex, ovtx, ocmd) = \
        struct.unpack_from(">HHiihhhHIIII", d, 0)
    scale = struct.unpack_from(">f", d, 0x24)[0]
    if version != MODEL_VERSION:
        raise ValueError(f"version 0x{version:X}")
    nodes = []
    for k in range(nnodes):
        name, parent, nchild, ochild = struct.unpack_from(">IhhI", d, onodes + 0x28 * k)
        nodes.append(dict(name=_cstr(d, name), parent=parent,
                          children=list(struct.unpack_from(f">{nchild}h", d, ochild)),
                          trans=struct.unpack_from(">3f", d, onodes + 0x28 * k + 0x10),
                          rot=struct.unpack_from(">3f", d, onodes + 0x28 * k + 0x1C)))
    textures = []
    for k in range(ntex):
        name, data, bank = struct.unpack_from(">IIh", d, otex + 12 * k)
        textures.append(dict(name=_cstr(d, name), offset=data, bank=None if data else bank))
    vtx = [struct.unpack_from(">3hH2h4B", d, ovtx + 16 * k) for k in range(nvtx)]
    return dict(flags=flags, nvtx=nvtx, ndl=ndl, nodes=nodes, root=root, textures=textures, vtx=vtx,
                cmd=ocmd, scale=scale, data=d)


def commands(m: dict):
    """(opcode, bytes) of the command stream, up to 0xFF."""
    d, o = m["data"], m["cmd"]
    while d[o] != 0xFF:
        n = CMD_LEN.get(d[o])
        if n is None:
            raise ValueError(f"bad command 0x{d[o]:X} at 0x{o:X}")  # Model_Convert: BAD RSP COMMAND2
        yield d[o], d[o:o + n]
        o += n


# --- textures -----------------------------------------------------------------------------

TEX_FORMATS = images.TEXBANK_FMT  # 1 CI4, 3 CI8, 4 RGBA16, 5 RGBA32 (Model_Convert command 6)


def texture_rgba(ent: bytes) -> tuple[int, int, bytes, str]:
    """Decodes a texture (texture bank entry layout: u8 format, u8 flags, u8 log2 width,
    u8 log2 height, u8 TLUT colors - 1, pad; TLUT; texels) to (width, height, RGBA8, format)."""
    f, _flags, lw, lh, tc = ent[:5]
    w, h = 1 << lw, 1 << lh
    name, bits = TEX_FORMATS.get(f, (f"fmt{f}", 0))
    if not bits:
        raise ValueError(f"texture format {f} is not loaded by Model_Convert")
    if f in (1, 3):
        texels = 8 + 2 * ((tc + 1 + 3) & ~3)
        img = (n64.CI8 if bits == 8 else n64.CI4)(ent[texels:texels + w * h * bits // 8], w, h)
        img.set_palette(ent[8:8 + 2 * (tc + 1)])
        pal = img.palette + [(0, 0, 0, 255)] * (256 - len(img.palette))
        idx = img.parse()
        if len(idx) < w * h:
            raise ValueError("texels past the entry")
        px = b"".join(bytes(pal[i]) for i in idx)
    else:
        need = 8 + w * h * bits // 8
        if need > len(ent):
            raise ValueError("texels past the entry")
        img = (n64.RGBA16 if f == 4 else n64.RGBA32)(ent[8:need], w, h)
        px = bytes(img.parse())
    return w, h, px, name


def png_bytes(w: int, h: int, rgba: bytes) -> bytes:
    fh = io.BytesIO()
    png.Writer(w, h, alpha=True, greyscale=False).write_array(fh, rgba)
    return fh.getvalue()


# --- node matrices (Model_BuildNodeMatrices) ----------------------------------------------

def euler_rows(r: tuple[float, float, float]) -> list[list[float]]:
    """Rotation rows as Model_BuildNodeMatrices builds them (row vectors: v' = v * rot)."""
    sx, cx = math.sin(r[0]), math.cos(r[0])
    sy, cy = math.sin(r[1]), math.cos(r[1])
    sz, cz = math.sin(r[2]), math.cos(r[2])
    return [[cy * cz, cy * sz, -sy],
            [sx * sy * cz - cx * sz, sx * sy * sz + cx * cz, sx * cy],
            [cx * sy * cz + sx * sz, cx * sy * sz - sx * cz, cx * cy]]


def node_matrices(m: dict, pose: list | None = None) -> list[list[list[float]]]:
    """Per node, the 4x4 matrix (row vectors, translation in row 3) the game builds for model
    `m` with node poses `pose` (per node (scale, rot, trans); None: the bind pose), starting
    from the model scale as ModelActor_Draw does. Rotations accumulate as angles down the tree."""
    nodes = m["nodes"]
    out: list = [None] * len(nodes)
    s = m["scale"]

    def build(n: int, pscale, prot, ptrans, prow):
        if pose is not None:
            ps, pr, t = pose[n]
            scale = [pscale[i] * ps[i] for i in range(3)]
            rot = [prot[i] + pr[i] for i in range(3)]
        else:
            scale = list(pscale)
            rot = [prot[i] + nodes[n]["rot"][i] for i in range(3)]
            t = nodes[n]["trans"]
        trans = [ptrans[c] + (t[0] * prow[0][c] + t[1] * prow[1][c] + t[2] * prow[2][c]) * pscale[c]
                 for c in range(3)]
        rows = euler_rows(rot)
        out[n] = [[rows[r][c] * scale[r] for c in range(3)] + [0.0] for r in range(3)] + [trans + [1.0]]
        for ch in nodes[n]["children"]:
            build(ch, scale, rot, trans, rows)

    if nodes:
        build(m["root"], (s, s, s), (0.0, 0.0, 0.0), (0.0, 0.0, 0.0),
              [[1.0, 0, 0], [0, 1.0, 0], [0, 0, 1.0]])
    return out


def to_columns(m: list[list[float]]) -> list[list[float]]:
    """Row-vector matrix -> column-vector matrix (transpose)."""
    return [[m[c][r] for c in range(4)] for r in range(4)]


def mat_mul(a, b):
    return [[sum(a[r][k] * b[k][c] for k in range(4)) for c in range(4)] for r in range(4)]


def mat_inv(a):
    """Inverse of an affine 4x4 (column vectors)."""
    m = [row[:3] for row in a[:3]]
    det = (m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
           + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]))
    inv = [[(m[(c + 1) % 3][(r + 1) % 3] * m[(c + 2) % 3][(r + 2) % 3]
             - m[(c + 1) % 3][(r + 2) % 3] * m[(c + 2) % 3][(r + 1) % 3]) / det for c in range(3)] for r in range(3)]
    t = [-sum(inv[r][k] * a[k][3] for k in range(3)) for r in range(3)]
    return [inv[0] + [t[0]], inv[1] + [t[1]], inv[2] + [t[2]], [0.0, 0.0, 0.0, 1.0]]


def decompose(a) -> tuple[list[float], list[float], list[float]]:
    """(translation, rotation quaternion xyzw, scale) of an affine column-vector matrix."""
    t = [a[0][3], a[1][3], a[2][3]]
    cols = [[a[0][c], a[1][c], a[2][c]] for c in range(3)]
    sc = [math.sqrt(sum(v * v for v in col)) or 1.0 for col in cols]
    x = [v / sc[0] for v in cols[0]]
    y = [cols[1][i] - sum(cols[1][k] * x[k] for k in range(3)) * x[i] for i in range(3)]
    ny = math.sqrt(sum(v * v for v in y)) or 1.0
    y = [v / ny for v in y]
    z = [x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]
    if sum(z[i] * cols[2][i] for i in range(3)) < 0:
        sc[2] = -sc[2]
    r = [[x[0], y[0], z[0]], [x[1], y[1], z[1]], [x[2], y[2], z[2]]]
    tr = r[0][0] + r[1][1] + r[2][2]
    if tr > 0:
        s = math.sqrt(tr + 1.0) * 2
        q = [(r[2][1] - r[1][2]) / s, (r[0][2] - r[2][0]) / s, (r[1][0] - r[0][1]) / s, 0.25 * s]
    elif r[0][0] > r[1][1] and r[0][0] > r[2][2]:
        s = math.sqrt(1.0 + r[0][0] - r[1][1] - r[2][2]) * 2
        q = [0.25 * s, (r[0][1] + r[1][0]) / s, (r[0][2] + r[2][0]) / s, (r[2][1] - r[1][2]) / s]
    elif r[1][1] > r[2][2]:
        s = math.sqrt(1.0 + r[1][1] - r[0][0] - r[2][2]) * 2
        q = [(r[0][1] + r[1][0]) / s, 0.25 * s, (r[1][2] + r[2][1]) / s, (r[0][2] - r[2][0]) / s]
    else:
        s = math.sqrt(1.0 + r[2][2] - r[0][0] - r[1][1]) * 2
        q = [(r[0][2] + r[2][0]) / s, (r[1][2] + r[2][1]) / s, 0.25 * s, (r[1][0] - r[0][1]) / s]
    n = math.sqrt(sum(v * v for v in q))
    return t, [v / n for v in q], sc


def world_matrices(m: dict, pose: list | None = None) -> list[list[list[float]]]:
    """Per node, the game's node matrix as a column-vector matrix in output space: X negated
    (MIRROR), so that a model looks as the game shows it (main.c draws with guPerspective
    aspect -4/3, which mirrors X on screen)."""
    return [[[row[c] * MIRROR[r] * MIRROR[c] for c in range(4)] for r, row in enumerate(to_columns(x))]
            for x in node_matrices(m, pose)]


def local_trs(m: dict, world: list) -> list[tuple]:
    """Per node, glTF (T, R, S) relative to its parent (the model root relative to the object),
    from world_matrices."""
    out = []
    for k, nd in enumerate(m["nodes"]):
        p = nd["parent"]
        loc = world[k] if p < 0 else mat_mul(mat_inv(world[p]), world[k])
        out.append(decompose(loc))
    return out


# --- geometry -----------------------------------------------------------------------------

def replay(m: dict) -> tuple[list, list[str]]:
    """Replays the command stream; returns (triangles, notes). A triangle is
    ((texture, cms, cmt) or None, [3 vertex states]); a vertex state is
    (vertex index, node or -1, rgba override or None, st override or None)."""
    slots: list = [None] * 32
    node, tex, base, vi = -1, None, 0, 0
    tris, notes = [], []
    for op, c in commands(m):
        if op == 0:      # G_MTX: node matrix c[1] | c[2] << 8 from segment 1
            node = c[1] | c[2] << 8
        elif op == 1:    # G_VTX: c[1] & 0x3F vertices into the buffer at base
            n = c[1] & 0x3F
            if base + n > 32:
                raise ValueError("vertex buffer overflow")
            for k in range(n):
                slots[base + k] = (vi + k, node, None, None)
            vi += n
            base += n
        elif op in (2, 3):  # G_MODIFYVTX: G_MWO_POINT_RGBA / G_MWO_POINT_ST of buffer entry c[1]
            s = slots[c[1]]
            if s is None:
                raise ValueError("edit of an empty vertex buffer entry")
            if op == 2:
                slots[c[1]] = (s[0], s[1], tuple(c[2:6]), s[3])
            else:
                slots[c[1]] = (s[0], s[1], s[2], struct.unpack(">hh", c[2:6]))
        elif op in (4, 5):  # one or two triangles, 5-bit buffer indices
            base = 0
            for w in [c[2] | c[1] << 8] + ([c[4] | c[3] << 8] if op == 5 else []):
                ids = (w & 0x1F, (w >> 5) & 0x1F, (w >> 10) & 0x1F)
                if any(slots[i] is None for i in ids):
                    raise ValueError("triangle on an empty vertex buffer entry")
                tris.append((tex, [slots[i] for i in ids]))
        elif op == 6:    # texture c[2], S clamp/mirror c[4] & 3, T (c[4] >> 2) & 3
            tex = (c[2], c[4] & 3, (c[4] >> 2) & 3)
    if vi != m["nvtx"]:
        notes.append(f"{vi} of {m['nvtx']} vertices loaded")
    return tris, notes


# --- glTF ---------------------------------------------------------------------------------

FLOAT, U8, U16, U32 = 5126, 5121, 5123, 5125
WRAP = {0: 10497, 1: 33648, 2: 33071, 3: 33071}  # G_TX_WRAP, G_TX_MIRROR, G_TX_CLAMP (mirror+clamp: clamp)


class Gltf:
    """Minimal glTF 2.0 binary writer."""

    def __init__(self):
        self.bin = bytearray()
        self.j: dict = {"asset": {"version": "2.0", "generator": "hercules-decomp tools/libherc/models.py"},
                        "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "buffers": [{"byteLength": 0}],
                        "bufferViews": [], "accessors": []}

    def add(self, key: str, obj: dict) -> int:
        self.j.setdefault(key, []).append(obj)
        return len(self.j[key]) - 1

    def view(self, data: bytes, target: int | None = None) -> int:
        while len(self.bin) % 4:
            self.bin.append(0)
        v = {"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(data)}
        if target:
            v["target"] = target
        self.bin += data
        return self.add("bufferViews", v)

    def accessor(self, values: list, kind: str, comp: int = FLOAT, target: int | None = None,
                 minmax: bool = False) -> int:
        width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[kind]
        fmt = {FLOAT: "f", U8: "B", U16: "H", U32: "I"}[comp]
        flat = [x for v in values for x in (v if width > 1 else (v,))]
        acc = {"bufferView": self.view(struct.pack(f"<{len(flat)}{fmt}", *flat), target),
               "componentType": comp, "count": len(values), "type": kind}
        if minmax:
            cols = list(zip(*values)) if width > 1 else [values]
            acc["min"] = [min(c) for c in cols]
            acc["max"] = [max(c) for c in cols]
        return self.add("accessors", acc)

    def image(self, data: bytes, name: str) -> int:
        return self.add("images", {"bufferView": self.view(data), "mimeType": "image/png", "name": name})

    def glb(self) -> bytes:
        while len(self.bin) % 4:
            self.bin.append(0)
        self.j["buffers"][0]["byteLength"] = len(self.bin)
        js = json.dumps(self.j, separators=(",", ":")).encode()
        js += b" " * (-len(js) % 4)
        total = 12 + 8 + len(js) + 8 + len(self.bin)
        return (struct.pack("<4sII", b"glTF", 2, total) + struct.pack("<I4s", len(js), b"JSON") + js
                + struct.pack("<I4s", len(self.bin), b"BIN\0") + bytes(self.bin))


def build(m: dict, name: str, tex_entries: list, anims: list | None = None) -> tuple[Gltf, dict]:
    """glTF of model `m`. `tex_entries[i]` is texture i's entry bytes (None: unresolved).
    `anims`: [(name, times, per-frame local TRS lists)] for the model nodes.
    Returns the glTF and statistics."""
    tris, notes = replay(m)
    g = Gltf()
    lit = bool(m["flags"] & FLAG_NORMALS)
    nodes = m["nodes"]
    skinned = bool(nodes)
    bind = world_matrices(m) if skinned else []
    stats = {"tris": len(tris), "notes": notes, "textures": 0, "unresolved": []}

    # nodes: 0 object root, 1..n model nodes, then the mesh node
    g.add("nodes", {"name": name})
    g.j["scenes"][0]["nodes"] = [0]
    if skinned:
        trs = local_trs(m, bind)
        for k, nd in enumerate(nodes):
            t, r, s = trs[k]
            g.add("nodes", {"name": nd["name"], "translation": t, "rotation": r, "scale": s})
        for k, nd in enumerate(nodes):
            if nd["children"]:
                g.j["nodes"][k + 1]["children"] = [c + 1 for c in nd["children"]]
        g.j["nodes"][0]["children"] = [m["root"] + 1]

    # textures
    tex_img: dict[int, tuple[int, int, int, str]] = {}  # texture -> (image, w, h, alpha mode)
    for i, ent in enumerate(tex_entries):
        if ent is None:
            continue
        try:
            w, h, px, fmt = texture_rgba(ent)
        except ValueError as e:
            stats["unresolved"].append(f"texture {i} {m['textures'][i]['name']}: {e}")
            continue
        alphas = set(px[3::4])
        mode = "OPAQUE" if alphas == {255} else "MASK" if alphas <= {0, 255} else "BLEND"
        tex_img[i] = (g.image(png_bytes(w, h, px), m["textures"][i]["name"]), w, h, mode)
        stats["textures"] += 1

    materials: dict = {}

    def material(key) -> int:
        if key in materials:
            return materials[key]
        mat: dict = {"pbrMetallicRoughness": {"metallicFactor": 0.0, "roughnessFactor": 1.0},
                     "doubleSided": False}
        if not lit:
            mat["extensions"] = {"KHR_materials_unlit": {}}
            g.j.setdefault("extensionsUsed", ["KHR_materials_unlit"])
        if key is None:
            mat["name"] = "untextured"
        else:
            ti, cms, cmt = key
            mat["name"] = f"{m['textures'][ti]['name']}" if ti < len(m["textures"]) else f"texture {ti}"
            if ti in tex_img:
                img, _, _, mode = tex_img[ti]
                smp = g.add("samplers", {"magFilter": 9729, "minFilter": 9729, "wrapS": WRAP[cms], "wrapT": WRAP[cmt]})
                tx = g.add("textures", {"source": img, "sampler": smp})
                mat["pbrMetallicRoughness"]["baseColorTexture"] = {"index": tx}
                if mode != "OPAQUE":
                    mat["alphaMode"] = mode
                    if mode == "MASK":
                        mat["alphaCutoff"] = 0.5
        materials[key] = g.add("materials", mat)
        return materials[key]

    # vertices: bind pose (model space); skinned vertices keep their node as joint
    joint_of = {-1: 0}
    joint_of.update({k: k + 1 for k in range(len(nodes))})

    def xform(n: int, v, w: float = 1.0):
        v = [v[0] * MIRROR[0], v[1], v[2]]
        if n >= 0:
            b = bind[n]
            v = [b[r][0] * v[0] + b[r][1] * v[1] + b[r][2] * v[2] + b[r][3] * w for r in range(3)]
        return v

    def xnormal(n: int, v):
        v = xform(n, v, 0.0)
        ln = math.sqrt(sum(x * x for x in v)) or 1.0
        return [x / ln for x in v]

    groups: dict = {}
    for key, vs in tris:
        groups.setdefault(key, []).append(vs)
    prims = []
    for key, tl in groups.items():
        size = None
        if key is not None and key[0] in tex_img:
            size = tex_img[key[0]][1:3]
        elif key is not None and key[0] < len(tex_entries) and tex_entries[key[0]] is not None:
            size = (1 << tex_entries[key[0]][2], 1 << tex_entries[key[0]][3])
        index: dict = {}
        pos, nrm, col, uv, jnt, idx = [], [], [], [], [], []
        for vs in tl:
            # in game space the drawn side is counter-clockwise; the mirror to output space makes
            # it clockwise (the game culls G_CULL_FRONT on its mirrored screen), so reverse
            for st in (vs[0], vs[2], vs[1]):
                if st not in index:
                    vi, n, rgba, stv = st
                    x, y, z, _f, s, t, c0, c1, c2, _c3 = m["vtx"][vi]
                    index[st] = len(pos)
                    pos.append(xform(n, (x, y, z)))
                    if lit:
                        nb = [b - 256 if b > 127 else b for b in (c0, c1, c2)]
                        nrm.append(xnormal(n, nb))
                    else:
                        cc = rgba[:3] if rgba is not None else (c0, c1, c2)
                        col.append([v / 255.0 for v in cc])
                    if stv is not None:   # G_MWO_POINT_ST values are post-scale texel coordinates (s10.5)
                        ts = (stv[0] / 32.0, stv[1] / 32.0)
                    else:
                        ts = (s * TEXTURE_SCALE / 32.0, t * TEXTURE_SCALE / 32.0)
                    uv.append([ts[0] / size[0], ts[1] / size[1]] if size else [0.0, 0.0])
                    jnt.append([joint_of[n], 0, 0, 0])
                idx.append(index[st])
        attrs = {"POSITION": g.accessor(pos, "VEC3", target=34962, minmax=True)}
        if lit:
            attrs["NORMAL"] = g.accessor(nrm, "VEC3", target=34962)
        else:
            attrs["COLOR_0"] = g.accessor(col, "VEC3", target=34962)
        if key is not None:
            attrs["TEXCOORD_0"] = g.accessor(uv, "VEC2", target=34962)
        if skinned:
            attrs["JOINTS_0"] = g.accessor(jnt, "VEC4", U16, target=34962)
            attrs["WEIGHTS_0"] = g.accessor([[1.0, 0.0, 0.0, 0.0]] * len(jnt), "VEC4", target=34962)
        prims.append({"attributes": attrs, "indices": g.accessor(idx, "SCALAR", U32 if len(pos) > 0xFFFF else U16,
                                                                 target=34963),
                      "material": material(key)})
        if key is not None and key[0] not in tex_img:
            nm = m["textures"][key[0]]["name"] if key[0] < len(m["textures"]) else str(key[0])
            msg = f"texture {key[0]} {nm} not resolved"
            if not any(u.startswith(f"texture {key[0]} ") for u in stats["unresolved"]):
                stats["unresolved"].append(msg)

    if prims:
        mesh = g.add("meshes", {"name": name, "primitives": prims})
        if skinned:
            ibm = [[1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]]
            for b in bind:
                inv = mat_inv(b)
                ibm.append([inv[r][c] for c in range(4) for r in range(4)])  # column-major
            skin = g.add("skins", {"joints": list(range(len(nodes) + 1)), "skeleton": 0,
                                   "inverseBindMatrices": g.accessor(ibm, "MAT4")})
            mn = g.add("nodes", {"name": f"{name} mesh", "mesh": mesh, "skin": skin})
            g.j["scenes"][0]["nodes"].append(mn)
        else:
            g.j["nodes"][0]["mesh"] = mesh

    for aname, times, frames in anims or []:
        tacc = g.accessor(times, "SCALAR", minmax=True)
        samplers, channels = [], []
        for k in range(len(nodes)):
            for path, j in (("translation", 0), ("rotation", 1), ("scale", 2)):
                vals = [fr[k][j] for fr in frames]
                if path == "rotation":  # keep neighbouring quaternions in the same hemisphere
                    for i in range(1, len(vals)):
                        if sum(a * b for a, b in zip(vals[i], vals[i - 1])) < 0:
                            vals[i] = [-v for v in vals[i]]
                kind = "VEC4" if path == "rotation" else "VEC3"
                samplers.append({"input": tacc, "output": g.accessor(vals, kind), "interpolation": "LINEAR"})
                channels.append({"sampler": len(samplers) - 1, "target": {"node": k + 1, "path": path}})
        g.add("animations", {"name": aname, "samplers": samplers, "channels": channels})
    return g, stats


# --- which texture bank a model uses ------------------------------------------------------

def levels(ver: str) -> list[tuple[int, int, str]]:
    """gLevelTable: (mojo ID, texture bank ID, name) of each level with a MOJO."""
    o = romdata.sym_rom("gLevelTable", ver)
    rom = romdata.rom(ver)
    out = []
    for k in range(64):
        mojo, bank = struct.unpack_from(">ii", rom, o + k * 0x14)
        nm = rom[o + k * 0x14 + 8:o + k * 0x14 + 0x14].split(b"\0")[0].decode()
        if mojo >= 0:
            out.append((mojo, bank, nm))
    return out


def mojo_models(d: bytes) -> list[tuple[int, str]]:
    """(model ID, object name) of the MOJO object chunks 0x11/0x21/0x22 (Mojo_LoadLevel)."""
    out, o = [], 4
    while o + 4 <= len(d):
        t, ln = struct.unpack_from(">HH", d, o)
        if t == 0xFFFF:
            break
        if t in (0x11, 0x21, 0x22) and o + 0x10 <= len(d):
            out.append((struct.unpack_from(">H", d, o + 0xE)[0], d[o + 4:o + 0xE].split(b"\0")[0].decode("latin-1")))
        if ln & ~1 == 0:
            break
        o += ln & ~1
    return out


def model_banks(ver: str, ents: list[dict]) -> dict[int, tuple[int, str, str]]:
    """Model ID -> (texture bank ID, level name, evidence) for the models a level's MOJO places
    (Mojo_LoadLevel sets the level's bank with chunk 0x13 before loading its objects)."""
    out: dict = {}
    for mojo, bank, nm in levels(ver):
        for mid, obj in mojo_models(ents[mojo]["data"]):
            out.setdefault(mid, (bank, nm, f"MOJO {mojo} ({nm}) object {obj}"))
    return out


# --- model and animation loads in the code -------------------------------------------------

MODEL_LOADERS = ("Resource_LoadModel", "func_8001B018", "ModelSlot_LoadWithGeom", "ModelSlot_Load")
SKA_LOADERS = ("Resource_LoadSka",)
A1 = 5


@functools.cache
def jal_sites(ver: str) -> dict[int, list[tuple[int, str, str]]]:
    """Callee vram -> [(vram of the jal, function, TU)] over the version's code."""
    rom = romdata.rom(ver)
    funcs = romdata.functions(ver)
    starts = [f[0] for f in funcs]
    out: dict = {}
    for o in range(0x1000, romdata.segments(ver)["rsc"][0], 4):
        w = struct.unpack_from(">I", rom, o)[0]
        if w >> 26 == 3:
            va = o + romdata.VRAM_TO_ROM
            i = bisect.bisect_right(starts, va) - 1
            out.setdefault(0x80000000 | (w & 0x3FFFFFF) << 2, []).append((va, funcs[i][1], funcs[i][2]))
    return out


@functools.cache
def code_loads(ver: str) -> list[tuple[int, str, str, str, int]]:
    """Calls of the model and SKA loaders with a constant resource ID (second argument, $a1) in
    the version's code: (vram, function, TU, 'model'|'ska', ID), by address."""
    rom = romdata.rom(ver)
    sites = jal_sites(ver)
    out = []
    for names, kind in ((MODEL_LOADERS, "model"), (SKA_LOADERS, "ska")):
        for name in names:
            for va, fn, tu in sites.get(romdata.sym_addr(name, ver), []):
                o = va - romdata.VRAM_TO_ROM
                for k in [1] + [-j for j in range(1, 12)]:  # delay slot, then backwards
                    x = struct.unpack_from(">I", rom, o + 4 * k)[0]
                    op = x >> 26
                    if k < 0 and (op in (2, 3) or x == 0x03E00008):
                        break
                    if x >> 16 in (0x2405, 0x3405):  # addiu/ori $a1, $zero, imm
                        out.append((va, fn, tu, kind, x & 0xFFFF))
                        break
                    if (op == 0 and (x >> 11) & 0x1F == A1 and x & 0x3F not in (8, 9)) or \
                       ((8 <= op <= 15 or 0x20 <= op <= 0x27) and (x >> 16) & 0x1F == A1):
                        break  # $a1 set from a register
    return sorted(out)


# --- driver -------------------------------------------------------------------------------

def bank_entry(bank: bytes, k: int) -> bytes | None:
    n = struct.unpack_from(">I", bank, 0)[0]
    if not 0 <= k < n:
        return None
    offs = [struct.unpack_from(">I", bank, 4 + 4 * i)[0] for i in range(n)] + [len(bank)]
    return bank[offs[k]:offs[k + 1]]


def model_textures(ver: str, ents: list[dict], types: list[str], banks: dict, mid: int, m: dict
                   ) -> tuple[list, str, str]:
    """Texture entry bytes per texture of model `mid` (None if unresolved), the bank used and
    the evidence for it. Bank textures (TexBank_Get) use the bank of the level whose MOJO
    places the model; for a model no MOJO places, the bank of the nearest placed model that
    uses bank textures (archive neighbour, inferred)."""
    d = m["data"]
    out, bank_id, ev = [], None, ""
    if any(t["bank"] is not None for t in m["textures"]):
        if mid in banks:
            bank_id, lvl, ev = banks[mid]
        else:
            cands = [k for k in banks if types[k] == "model" and _uses_bank(ents[k]["data"])]
            if cands:
                near = min(cands, key=lambda k: (abs(k - mid), k))
                bank_id, lvl, _ = banks[near]
                ev = f"inferred: archive neighbour {near} ({lvl})"
    for t in m["textures"]:
        if t["bank"] is None:
            out.append(d[t["offset"]:])
        elif bank_id is not None:
            out.append(bank_entry(ents[bank_id]["data"], t["bank"]))
        else:
            out.append(None)
    return out, "" if bank_id is None else str(bank_id), ev


def _uses_bank(d: bytes) -> bool:
    if len(d) < 0x2C or struct.unpack_from(">H", d, 0)[0] != MODEL_VERSION:
        return False
    nt = struct.unpack_from(">h", d, 0x10)[0]
    ot = struct.unpack_from(">I", d, 0x18)[0]
    return any(struct.unpack_from(">I", d, ot + 12 * k + 4)[0] == 0 for k in range(nt))


def model_loaders(ver: str) -> dict[int, list[str]]:
    """Model ID -> functions that load it with a constant ID."""
    loads: dict[int, list[str]] = {}
    for _va, fn, _tu, kind, rid in code_loads(ver):
        if kind == "model" and fn not in loads.get(rid, []):
            loads.setdefault(rid, []).append(fn)
    return loads


def model_name(mid: int, nm: dict, loads: dict) -> str:
    if mid in nm:
        return nm[mid]
    if mid in loads:
        return "loaded by " + loads[mid][0]
    return ""


def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    types = [rsc.classify(e["data"])[0] for e in ents]
    nm = rsc.names(ver, ents)
    banks = model_banks(ver, ents)
    loads = model_loaders(ver)
    mdir = out / "models"
    mdir.mkdir(parents=True, exist_ok=True)
    stats = {"models": 0, "glb": 0, "textured": 0, "problems": []}
    rows = []
    for e, t in zip(ents, types):
        if t != "model":
            continue
        i, d = e["index"], e["data"]
        name = model_name(i, nm, loads)
        stem = f"{i:04d}_model" + (f"_{images.slug(name)}" if name else "")
        (mdir / f"{stem}.bin").write_bytes(d)
        stats["models"] += 1
        glb, note, bank, ev, ntri, nimg = "", "", "", "", "", ""
        try:
            m = parse(d)
            tex, bank, ev = model_textures(ver, ents, types, banks, i, m)
            g, st = build(m, f"{i:04d}", tex)
            (mdir / f"{stem}.glb").write_bytes(g.glb())
            bank_tex = {t["bank"]: e for t, e in zip(m["textures"], tex) if t["bank"] is not None and e}
            (mdir / f"{stem}.gfx.c").write_text(gfx.listing(d, stem, bank_tex))
            glb, ntri, nimg = f"{stem}.glb", st["tris"], st["textures"]
            stats["glb"] += 1
            notes = st["notes"] + st["unresolved"]
            if st["unresolved"]:
                stats["problems"].append(f"model {i}: geometry written; " + "; ".join(st["unresolved"]))
            else:
                stats["textured"] += 1
            note = "; ".join(notes)
        except (ValueError, IndexError, ZeroDivisionError) as ex:
            note = f"not converted: {ex}"
            stats["problems"].append(f"model {i}: {ex}")
            m = None
        rows.append([i, f"{e['rom']:X}", f"{len(d):X}", nm.get(i, ""), ", ".join(loads.get(i, [])),
                     m["flags"] if m else "", "normals" if m and m["flags"] & FLAG_NORMALS else "colors" if m else "",
                     m["nvtx"] if m else "", ntri, len(m["nodes"]) if m else "",
                     len(m["textures"]) if m else "", nimg, bank, ev, note, f"{stem}.bin", glb])
    with (mdir / "index.tsv").open("w", newline="") as fh:
        wr = csv.writer(fh, delimiter="\t", lineterminator="\n")
        wr.writerow(["id", "rom", "size", "name", "loaded_by", "flags", "shading", "vertices", "triangles",
                     "nodes", "textures", "textures_png", "texbank", "texbank_evidence", "note", "raw", "glb"])
        wr.writerows(rows)
    return stats
