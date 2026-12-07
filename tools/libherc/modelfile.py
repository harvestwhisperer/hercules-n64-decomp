"""`model` resources (RSP model, version 0x0103; docs/resources.md "model") as data, and back.

`parse` reads the header, nodes, texture table, textures, vertices and display lists; `build`
lays them out in the order every model of every version has them:

    header (0x28 bytes) and `ext`, the bytes up to the first table (they start with 0x40 and end
    with a level name; not read by the game's converters)
    node table, node names, child index lists (2-aligned; one per node, an empty one pointing at
    where it would start); an empty node table has offset 0
    texture table, texture names, texture data (8-aligned)
    vertices (16-aligned), display lists (command streams, each ending with 0xFF, up to the end;
    `dl_count` is the header's +08 count, the "#dls" of the debug print, not their number)

Each block starts at the next aligned position after the previous one, the padding zero. Where a
model differs (a longer gap, or nonzero bytes in it), `gaps` keeps that gap's bytes by block
number, so the model rebuilds as it was; `offsets` keeps the table offset of an empty table that
does not point where the builder would.
"""
from __future__ import annotations

import struct

HEADER = 0x28
NODE = 0x28
TEXTAB = 0x0C
VTX = 0x10
CMD_LEN = {0: 3, 1: 2, 2: 6, 3: 6, 4: 3, 5: 5, 6: 8}


def _cstr(d: bytes, o: int) -> bytes:
    return d[o:d.index(0, o)]


def texture_size(ent: bytes) -> int:
    f, _, lw, lh, tc = ent[:5]
    bits = {1: 4, 3: 8, 4: 16, 5: 32}[f]
    tlut = 2 * ((tc + 1 + 3) & ~3) if f in (1, 3) else 0
    return 8 + tlut + (1 << lw) * (1 << lh) * bits // 8


def parse(d: bytes) -> dict:
    (version, flags, nv, ndl, nn, root, nt, u12, ono, ote, ovt, ocm) = struct.unpack_from(">HHiihhhHIIII", d, 0)
    scale = struct.unpack_from(">f", d, 0x24)[0]
    m = {"version": version, "flags": flags, "dl_count": ndl, "root": root, "u12": u12, "scale": scale}
    blocks = []  # (offset, size, align) in layout order
    nodes = []
    for k in range(nn):
        o = ono + k * NODE
        name, parent, nch, choff, w0c = struct.unpack_from(">IhhII", d, o)
        node = {"name": _cstr(d, name), "parent": parent,
                "children": list(struct.unpack_from(f">{nch}h", d, choff)) if nch else [],
                "trans": list(struct.unpack_from(">3f", d, o + 0x10)),
                "rot": list(struct.unpack_from(">3f", d, o + 0x1C))}
        if w0c:
            node["w0C"] = w0c
        nodes.append((node, name, choff))
    m["nodes"] = [n for n, _, _ in nodes]
    if nn:
        blocks.append((ono, nn * NODE, 4))
        blocks += [(name, len(n["name"]) + 1, 1) for n, name, _ in nodes]
        blocks += [(choff, 2 * len(n["children"]), 2) for n, _, choff in nodes]
    texs = []
    for k in range(nt):
        name, tex, idx, w0a = struct.unpack_from(">IIhH", d, ote + k * TEXTAB)
        t = {"name": _cstr(d, name) if name else None, "index": idx, "w0A": w0a,
             "texture": d[tex:tex + texture_size(d[tex:])] if tex else None}
        texs.append((t, name, tex))
    m["textures"] = [t for t, _, _ in texs]
    if nt:
        blocks.append((ote, nt * TEXTAB, 4))
        blocks += [(name, len(t["name"]) + 1, 1) for t, name, _ in texs if name]
        blocks += [(tex, len(t["texture"]), 8) for t, _, tex in texs if tex]
    m["vertices"] = [list(struct.unpack_from(">3hH2h4B", d, ovt + k * VTX)) for k in range(nv)]
    blocks.append((ovt, nv * VTX, 16))
    dls, p = [], ocm
    while p < len(d):
        cmds = []
        while d[p] != 0xFF:
            n = CMD_LEN[d[p]]
            cmds.append(d[p:p + n])
            p += n
        p += 1
        dls.append(cmds)
    m["dls"] = dls
    blocks.append((ocm, p - ocm, 1))
    first = blocks[0][0]
    if first < HEADER:
        raise ValueError("a table starts inside the header")
    m["ext"] = d[HEADER:first]
    gaps, pos = {}, first
    for k, (off, size, align) in enumerate(blocks):
        if k:
            gap = d[pos:off]
            if off < pos:
                raise ValueError(f"block {k} at 0x{off:X} overlaps the one before (ends 0x{pos:X})")
            if gap != bytes(-pos % align):
                gaps[str(k)] = gap.hex()
        pos = off + size
    m["gaps"] = gaps
    b_ono, b_ote = struct.unpack_from(">II", build(m), 0x14)
    offsets = {}
    if not nn and ono != b_ono:
        offsets["nodes"] = ono
    if not nt and ote != b_ote:
        offsets["textures"] = ote
    if offsets:
        m["offsets"] = offsets
    if build(m) != d:
        raise ValueError("does not rebuild to the same bytes")
    return m


def build(m: dict) -> bytes:
    out = bytearray(HEADER) + m["ext"]
    gaps = m.get("gaps", {})
    count = [0]

    def put(b: bytes, align: int) -> int:
        k = str(count[0])
        count[0] += 1
        if count[0] > 1:
            out.extend(bytes.fromhex(gaps[k]) if k in gaps else bytes(-len(out) % align))
        pos = len(out)
        out.extend(b)
        return pos

    nodes, texs = m["nodes"], m["textures"]
    offsets = m.get("offsets", {})
    ono = offsets.get("nodes", 0)
    if nodes:
        ono = put(bytes(NODE * len(nodes)), 4)
        names = [put(n["name"] + b"\0", 1) for n in nodes]
        childs = [put(struct.pack(f">{len(n['children'])}h", *n["children"]), 2) for n in nodes]
        for k, n in enumerate(nodes):
            rec = struct.pack(">IhhII3f3f", names[k], n["parent"], len(n["children"]), childs[k],
                              n.get("w0C", 0), *n["trans"], *n["rot"])
            out[ono + k * NODE:ono + (k + 1) * NODE] = rec
    ote = offsets.get("textures", len(out))
    if texs:
        ote = put(bytes(TEXTAB * len(texs)), 4)
        names = [put(t["name"] + b"\0", 1) if t["name"] is not None else 0 for t in texs]
        datas = [put(t["texture"], 8) if t["texture"] is not None else 0 for t in texs]
        for k, t in enumerate(texs):
            out[ote + k * TEXTAB:ote + (k + 1) * TEXTAB] = struct.pack(">IIhH", names[k], datas[k], t["index"], t["w0A"])
    ovt = put(b"".join(struct.pack(">3hH2h4B", *v) for v in m["vertices"]), 16)
    ocm = put(b"".join(b"".join(cmds) + b"\xff" for cmds in m["dls"]), 1)
    struct.pack_into(">HHiihhhHIIIIf", out, 0, m["version"], m["flags"], len(m["vertices"]), m["dl_count"],
                     len(nodes), m["root"], len(texs), m["u12"], ono, ote, ovt, ocm, m["scale"])
    return bytes(out)
