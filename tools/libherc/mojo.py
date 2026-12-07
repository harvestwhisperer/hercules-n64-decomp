"""`mojo` resources (level layouts) as JSON, one file per level.

Each entry is written raw (`.bin`) and as `.json`: the chunks Mojo_LoadLevel
(src/game/world/mojo) reads, grouped as the loader builds objects. A group starts at chunk 0x01
(the template reset); its model chunk (0x11/0x21/0x22) or actor type (0x31), draw class (0x04)
and properties (0x03) make the template, and every position chunk (0x12, 0x24, 0x33, 0x53)
creates one instance from it, rotated by a following 0x02. Layout: include/types/mojo.h
(`MojoChunk`, `MojoParams`); docs/resources.md "mojo"; output: docs/assets.md.
"""
from __future__ import annotations

import csv
import functools
import json
import re
import struct
from pathlib import Path

from . import romdata
from .romdata import rsc

# Section markers: chunk -> section (Mojo_LoadLevel resets the template at 0x10 and 0x20).
SECTIONS = {0x50: "player", 0x10: "scenery", 0x20: "objects", 0x30: "actors"}
SECTION_ENDS = (0x5F, 0x1F, 0x2F, 0x3F)

# Draw classes (chunk 0x04, property 3; Mojo_SetDrawClass).
DRAW_CLASS = {0: "opaque", 1: "not drawn", 2: "translucent", 3: "translucent, pulsing",
              4: "scrolling texture (t + 4)", 5: "scrolling texture (t + 1)",
              6: "scrolling texture (every 2nd frame)", 7: "cut-out",
              11: "cloud, 32x32 tile", 12: "scrolling texture (every 2nd frame), opaque"}

# Property keys (chunk 0x03; Mojo_SetProperty). 11..21 are the eleven parameters p0..p10
# (Object unk_2C..unk_54, MojoParams), each set only when non-zero.
PROP = {0: "unused", 1: "unused", 2: "unused", 3: "draw class (ignored here)", 4: "kind",
        5: "actor type (ignored here)", 6: "unk_84/unk_94 preset", 7: "unk_C8",
        8: "unused", 9: "unused", 10: "unused"}
PROP.update({11 + k: f"p{k}" for k in range(11)})

# Object kinds (property 4; Mojo_SetProperty; research/decomp/mojo.md).
KIND = {
    0x41: "sound emitter once gDialogVars.cyclopsState is set",
    0x42: "switch (func_8003D4CC marker, gSwitchObjects)",
    0x43: "removed until gDialogVars.cyclopsState is set",
    0x44: "removed while gDialogVars.cyclopsState is set",
    0x45: "type 0x3C: func_8005C028",
    0x46: "sound emitter (SoundEmitter_Create(p2, p6, p3))",
    0x47: "Mnemosyne water (MnemWater_Update)",
    0x48: "Mnemosyne door (MnemDoor_Update)",
    0x49: "Mnemosyne spout (MnemSpout_Update)",
    0x4A: "Mnemosyne target (MnemTarget_Update)",
    0x4B: "particle generator 0x4B (ParticleGen_Create)",
    0x4C: "particle generator 0x4C (ParticleGen_Create)",
    0x4D: "particle generator 0x4D (ParticleGen_Create)",
    0x4E: "particle generator 0x4E (ParticleGen_Create)",
    0x4F: "chest, model slot 0x3B (Chest_Update)",
    0x50: "moving trap (MovingTrap_Update)",
    0x51: "fire (Fire_Create)",
    0x52: "chest, model slot 0x3A (Chest_Update)",
    0x53: "warp (Warp_Update)",
    0x54: "warp-in point (gWarpInPoints)",
    0x55: "stored in D_801517D8[p3] in area 0xB",
    0x56: "unk_170 = func_8000D170",
    0x57: "GENOBJ camera (gGenObjCameras)",
    0x59: "sets D_800BDD58",
    0x5A: "story-script object (stored by area and p1)",
    0x5B: "breakable wall (type 0x40, health p5)",
    0x5C: "breakable wall (type 0x40, health p5)",
    0x5D: "spawner of actor type p9 (Spawner_Update)",
    0x5E: "dummy 0x5E (Dummy_Init)",
    0x5F: "dummy 0x5F (Dummy_Init)",
    0x60: "dummy 0x60 (Dummy_Init)",
    0x61: "push block (PushBlock_Init)",
    0x62: "climbable vine (type 0x22)",
    0x63: "throwable (Throwable_Init)",
}

# Model chunk name characters (Mojo_LoadLevel, chunks 0x11/0x21/0x22).
SECTOR_MODES = {"#": 0, "(": 2, "@": 1, "'": 3}
D8 = {"_": 0x3D, "{": 0x41, "}": 0x47, "[": 0x8B, "]": 0x4B}


class MojoError(Exception):
    pass


@functools.cache
def actor_types() -> dict[int, str]:
    """Actor type -> creator call, from the actor_spawn switch in src/game/world/mojo.c."""
    src = (romdata.ROOT / "src/game/world/mojo.c").read_text()
    m = re.search(r"\nObject \*actor_spawn\(.*?\n\}\n", src, re.S)
    out: dict[int, str] = {}
    pending: list[int] = []
    current: list[int] = []
    for line in (m.group(0).splitlines() if m else []):
        if c := re.match(r"\s*case (0x[0-9A-Fa-f]+|\d+):", line):
            pending.append(int(c.group(1), 0))
        elif c := re.match(r"\s*obj = (\w+)\(x, y, z(.*)\);", line):
            args = c.group(2).lstrip(", ").replace("guRandom() % ", "rand % ")
            current, pending = pending, []
            for t in current:
                out[t] = f"{c.group(1)}({args})" if args else c.group(1)
        elif "gBoss = obj" in line:
            for t in current:
                out[t] += ", boss (gBoss)"
    return out


@functools.cache
def story_slots() -> dict[int, dict]:
    """Area -> {p1: variable} where Mojo_LoadLevel stores a story-script object (kinds 0x5A and,
    in area 0xB, 0x55), read from its switch in src/game/world/mojo.c. Key None: any p1."""
    src = (romdata.ROOT / "src/game/world/mojo.c").read_text()
    m = re.search(r"named objects of the story scripts.*?\*gMojoObjectSlot = obj;", src, re.S)
    out: dict[int, dict] = {}
    area = None
    for line in (m.group(0).splitlines() if m else []):
        if c := re.match(r" {24}case (0x[0-9A-Fa-f]+|\d+):", line):
            area = int(c.group(1), 0)
            out[area] = {}
        elif area is None:
            continue
        elif c := re.search(r"case (\d+): gMojoObjectSlot = SLOT\((\w+)\);", line):
            out[area][int(c.group(1))] = c.group(2)
        elif c := re.search(r"if \(obj->unk_30 == (\d+)\)", line):
            pending = int(c.group(1))
            out[area][pending] = None
        elif c := re.search(r"gMojoObjectSlot = SLOT\((\w+)\)( \+ (\w+(?:->\w+)?)\+*)?;", line):
            sym, idx = c.group(1), c.group(3)
            key = next((k for k, v in out[area].items() if v is None), None)
            out[area][key] = (sym if not idx else f"{sym}[{'p3' if idx == 'obj->unk_38' else 'next index'}]")
    return out


def name_handling(name: str) -> tuple[str, list[str]]:
    """What Mojo_LoadLevel does with a model chunk's name: (how the model is loaded, other effects)."""
    c0, c2 = name[:1], name[2:3]
    fx = []
    if ")" in (c0, c2):
        fx.append("draw class 7 (cut-out)")
    if c0 == "-":
        fx.append("no collision")
    if c2 in D8:
        fx.append(f"unk_D8 = 0x{D8[c2]:X}")
    if c0 in ("%", "~", "$"):
        how = {"%": "level model slot; copies not updated (Obj_NoOp)",
               "~": "level model slot; copies not updated, unk_8C = -998",
               "$": "level model slot; unk_8C = -999"}[c0]
    elif c0 in SECTOR_MODES:
        how = f"point list (Sector_Load mode {SECTOR_MODES[c0]}), translated by each position"
    elif c2 == "'":
        how = "point list (Sector_Load mode 4), translated by each position"
    else:
        how = "level model slot (unless a chest kind set the slot)"
    return how, fx


# --- parsing ----------------------------------------------------------------------------------

def chunks(d: bytes) -> list[tuple[int, int, bytes]]:
    """(offset, type, body) of every chunk after the magic, up to and including 0xFFFF."""
    out, o = [], 4
    while True:
        if o + 4 > len(d):
            raise MojoError(f"no 0xFFFF chunk before the end (0x{o:X})")
        t, ln = struct.unpack_from(">HH", d, o)
        size = ln & ~1
        out.append((o, t, d[o + 4:o + size]))
        if t == 0xFFFF:
            return out
        if size < 4:
            raise MojoError(f"chunk 0x{t:X} at 0x{o:X} has size {ln}")
        o += size


def vec(body: bytes) -> list[int]:
    return list(struct.unpack_from(">3i", body, 0))


def layout(d: bytes, model_types: dict[int, str]) -> tuple[dict, list[str]]:
    """Sections of groups. The template (`tmpl` in Mojo_LoadLevel) is reset by 0x01, 0x10 and 0x20
    only, so parameters set before a position stay set for later ones (actor groups often repeat
    0x31/0x03/0x33 without a 0x01): every instance gets the parameters in effect when it was
    created ("params" on the group, or on the instance where they differ)."""
    out: dict = {"sections": {}}
    problems: list[str] = []
    section, group = None, None
    params = [0] * 11
    actor = None  # chunk 0x31 value, kept across groups like the loader's local
    other = []

    def new_group() -> dict:
        g: dict = {}
        out["sections"].setdefault(section or "none", []).append(g)
        return g

    for o, t, body in chunks(d):
        if t in SECTIONS or t in SECTION_ENDS or t == 0xFFFF:
            if t in SECTIONS:
                section = SECTIONS[t]
            elif t != 0xFFFF:
                section = None
            group = None
            if t in (0x10, 0x20):
                params = [0] * 11
            continue
        if t == 0x01:
            group, params = new_group(), [0] * 11
            continue
        if group is None or (t == 0x31 and ("actor_type" in group or "instances" in group)):
            group = new_group()
        if t == 0x13:
            # TexBank_Set(the level table's bank); the chunk's own 16 bytes (a name) are not read
            group["texture_bank_name"] = body.split(b"\0")[0].decode("latin-1")
        elif t == 0x04:
            v = struct.unpack_from(">i", body)[0]
            group["draw_class"] = v
            group["draw_class_name"] = DRAW_CLASS.get(v, "unknown")
        elif t in (0x11, 0x21, 0x22):
            name = body[:10].split(b"\0")[0].decode("latin-1")
            rid = struct.unpack_from(">H", body, 10)[0]
            how, fx = name_handling(name)
            group.update(chunk=f"0x{t:02X}", name=name, model=rid, model_type=model_types.get(rid, "missing"),
                         loading=how)
            if fx:
                group["name_effects"] = fx
            if model_types.get(rid) != "model":
                problems.append(f"0x{o:X} {name}: resource {rid} is {model_types.get(rid, 'missing')}, not a model")
        elif t == 0x03:
            key, value = struct.unpack_from(">ii", body)
            group.setdefault("properties", []).append(
                {"key": key, "name": PROP.get(key, "unknown (ignored)"), "value": value})
            if 11 <= key <= 21 and value != 0:
                params[key - 11] = value
            elif key == 4 and value != 0:
                group["kind"] = value
                group["kind_name"] = KIND.get(value, 'undefined (fatal "Undefined type in mojo!")')
        elif t == 0x31:
            actor = struct.unpack_from(">i", body)[0]
            group["actor_type"] = actor
            group["actor"] = actor_types().get(actor, "none (actor_spawn returns NULL)")
        elif t == 0x51:
            group["player"] = "gPlayer (unless the area is entered without a player start)"
            group["chunk_0x51_body"] = body.hex()
        elif t == 0x52:
            group.setdefault("area_exits", []).append(struct.unpack_from(">i", body)[0])
        elif t in (0x12, 0x24, 0x33, 0x53):
            inst = {"position": vec(body)}
            if t == 0x33 and group.get("actor_type") != actor:
                inst["actor_type"] = actor
            if "instances" not in group:
                group["instances"] = []
                if any(params):
                    group["params"] = list(params)
            elif params != group.get("params", [0] * 11):
                inst["params"] = list(params)
            group["instances"].append(inst)
        elif t == 0x02:
            if group.get("instances"):
                group["instances"][-1]["rotation"] = vec(body)
            else:
                group["rotation_without_position"] = vec(body)
        else:
            other.append({"offset": o, "type": f"0x{t:02X}", "body": body.hex()})
            problems.append(f"0x{o:X}: chunk 0x{t:X} not read by Mojo_LoadLevel")
    for name, gs in out["sections"].items():
        # drop 0x01 chunks followed by nothing; parameters and instances last
        out["sections"][name] = [{k: g[k] for k in sorted(g, key=lambda k: k in ("params", "instances"))}
                                 for g in gs if g]
    if other:
        out["unread_chunks"] = other
    return out, problems


def story(lay: dict, areas: list[int]) -> None:
    """Names the story-script variable each kind 0x5A (and area 0xB kind 0x55) object goes to."""
    for g in lay["sections"].get("objects", []) + lay["sections"].get("scenery", []):
        if g.get("kind") not in (0x5A, 0x55):
            continue
        for inst in g.get("instances", []):
            p = inst.get("params", g.get("params", [0] * 11))
            found = {}
            for a in areas:
                slots = story_slots().get(a, {})
                if g["kind"] == 0x55 and a != 0xB:
                    continue
                if (v := slots.get(p[1], slots.get(None))) is not None:
                    found[a] = v
            if found:
                inst["stored_in"] = found if len(found) > 1 else next(iter(found.values()))


def levels(ver: str) -> dict[int, list[tuple[int, str, int]]]:
    """mojo ID -> [(area, level name, texture bank ID)] from gLevelTable (64 x {mojo, texbank, name[12]})."""
    o = romdata.sym_rom("gLevelTable", ver)
    rom = romdata.rom(ver)
    out: dict[int, list] = {}
    for k in range(64):
        mojo, bank = struct.unpack_from(">ii", rom, o + k * 0x14)
        nm = rom[o + k * 0x14 + 8:o + k * 0x14 + 0x14].split(b"\0")[0].decode("latin-1")
        if mojo >= 0:
            out.setdefault(mojo, []).append((k, nm, bank))
    return out


def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    types = {e["index"]: rsc.classify(e["data"])[0] for e in ents}
    lv = levels(ver)
    mdir = out / "mojo"
    mdir.mkdir(parents=True, exist_ok=True)
    stats = {"raw": 0, "json": 0, "groups": 0, "problems": []}
    rows = []
    for e in ents:
        if types[e["index"]] != "mojo":
            continue
        i, d = e["index"], e["data"]
        areas = lv.get(i, [])
        name = areas[0][1] if areas else ""
        stem = f"{i:04d}_mojo" + (f"_{re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_').lower()}" if name else "")
        (mdir / f"{stem}.bin").write_bytes(d)
        stats["raw"] += 1
        note, n = "", ""
        try:
            lay, probs = layout(d, types)
            story(lay, [a for a, _, _ in areas])
            doc = {"resource": i, "version": ver, "level": name,
                   "areas": [{"area": a, "name": nm, "texture_bank": b} for a, nm, b in areas]}
            doc.update(lay)
            with (mdir / f"{stem}.json").open("w") as fh:
                json.dump(doc, fh, indent=1, ensure_ascii=False)
                fh.write("\n")
            stats["json"] += 1
            n = sum(len(g) for g in lay["sections"].values())
            stats["groups"] += n
            if probs:
                note = "; ".join(probs)
                stats["problems"] += [f"mojo {i}: {p}" for p in probs]
        except (MojoError, struct.error) as ex:
            note = str(ex)
            stats["problems"].append(f"mojo {i}: {ex}")
        rows.append([i, f"{e['rom']:X}", f"{len(d):X}", name, " ".join(str(a) for a, _, _ in areas),
                     " ".join(str(b) for _, _, b in areas), n, note, f"{stem}.bin", f"{stem}.json" if n != "" else ""])
    with (mdir / "index.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["id", "rom", "size", "level", "areas", "texture_banks", "groups", "note", "raw", "json"])
        w.writerows(rows)
    return stats
