"""`dialog` resources (dialog scripts, one entry per language) as readable text scripts.

Each entry is written raw (`.bin`) and as `.txt`: every dialog of the file with its conditions,
pages, question and choices, variable and item changes, animations, camera and sound, in the
order Dialog_Update (src/game/ui/dialog) interprets them. Layout: include/types/dialog.h
(`DialogFile`, `Dialog`, `DialogChoice`, `DialogOp`, `DialogCond`, `DialogAnim`, `DialogCam`);
docs/resources.md "dialog"; output: docs/assets.md.
"""
from __future__ import annotations

import csv
import functools
import re
import struct
from pathlib import Path

from . import romdata
from . import strings
from .romdata import rsc

VAR_COUNT = 0x5C   # gDialogVars words ("dialogtrigger ... out of range")
ITEM_COUNT = 91    # gItems ("dialoginventory ... out of range")
FACE_COUNT = 29    # faces 0..28 are drawn; 28 is the player's face (chosen by gPlayer->vid)
OPS = ("==", "<", "<=", ">", ">=", "&", "&&", "|", "||", "!=")  # DialogCond.op (Dialog_EvalIf)


class DialogError(Exception):
    pass


@functools.cache
def var_names() -> dict[int, str]:
    """gDialogVars word index -> field name, from the DialogVars body in include/types/dialog.h."""
    text = (romdata.ROOT / "include/types/dialog.h").read_text()
    body = re.search(r"typedef struct DialogVars \{(.*?)\} DialogVars;", text, re.S).group(1)
    out = {}
    for m in re.finditer(r"/\* 0x([0-9A-F]+) \*/ s32 (\w+)(?:\[(\d+)\])?;", body):
        off, name, n = int(m.group(1), 16), m.group(2), m.group(3)
        if n is None:
            out[off // 4] = name
        else:
            for k in range(int(n)):
                out[off // 4 + k] = f"{name}[{k}]"
    return out


def var(i: int) -> str:
    nm = var_names().get(i)
    return f"var {i} ({nm})" if nm else f"var {i}"


# --- parsing (Dialog_Relocate: offsets from the file start) -----------------------------------

def cstr(d: bytes, o: int) -> bytes:
    if not 0 <= o < len(d):
        raise DialogError(f"string offset 0x{o:X} outside the file")
    end = d.find(b"\0", o)
    return d[o:end if end >= 0 else len(d)]


def records(d: bytes, n: int, o: int, fmt: str) -> list[tuple]:
    size = struct.calcsize(fmt)
    if n <= 0:
        return []
    if o + n * size > len(d):
        raise DialogError(f"{n} records of {size} bytes at 0x{o:X} run past the file")
    return [struct.unpack_from(fmt, d, o + k * size) for k in range(n)]


def parse(d: bytes) -> list[dict]:
    count, _, table = struct.unpack_from(">hHI", d, 0)
    out = []
    for i in range(count):
        o = table + 0x4C * i
        (name, unk4, face, right, nxt, sfx, bank, nvar, pvar, nitem, pitem, ncond, pcond, nanim, panim,
         ncam, pcam, npage, _page, ppage, nchoice, _choice, pquestion, pchoices) = struct.unpack_from(
            ">IhhhhhhhxxIhxxIhxxIhxxIhxxIhhIhhII", d, o)
        dlg = dict(index=i, name=cstr(d, name).decode("latin-1"), box=unk4, face=face, right=right, next=nxt,
                   sfx=sfx, bank=bank, vars=records(d, nvar, pvar, ">hhh"), items=records(d, nitem, pitem, ">hhh"),
                   conds=records(d, ncond, pcond, ">6h"), anims=records(d, nanim, panim, ">5h"),
                   cams=records(d, ncam, pcam, ">3h"),
                   pages=[cstr(d, p) for (p,) in records(d, npage, ppage, ">I")],
                   question=cstr(d, pquestion) if nchoice > 0 else None, choices=[])
        for (text, cv, pv, ci, pi, cc, pc, cn) in records(d, nchoice, pchoices, ">IhxxIhxxIhxxIhxx"):
            dlg["choices"].append(dict(text=cstr(d, text), vars=records(d, cv, pv, ">hhh"),
                                       items=records(d, ci, pi, ">hhh"), conds=records(d, cc, pc, ">6h"),
                                       next=cn))
        out.append(dlg)
    return out


# --- text script ------------------------------------------------------------------------------

class Writer:
    def __init__(self, dialogs: list[dict], items: list[str]):
        self.dialogs, self.items, self.lines, self.bad = dialogs, items, [], []

    def text(self, b: bytes) -> str:
        s, bad = strings.decode(b)
        self.bad += bad
        return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'

    def ref(self, n: int) -> str:
        if 0 <= n < len(self.dialogs):
            return f"[{n}] {self.dialogs[n]['name']}"
        return f"[{n}] (no such dialog: ChainDialog fails)"

    def item(self, i: int) -> str:
        if i == 2:
            return "item 2 (player health)"
        nm = self.items[i] if 0 <= i < len(self.items) else ""
        return f'item {i} ("{nm}")' if nm else f"item {i}"

    @staticmethod
    def change(mul: int, add: int) -> str:
        if mul == 0:
            return f"= {add}"
        if mul == 1:
            return f"+= {add}" if add >= 0 else f"-= {-add}"
        return f"= x * {mul} + {add}"

    def ops(self, ind: str, vars_: list, items: list) -> None:
        for i, mul, add in vars_:
            tgt = var(i) if 0 <= i < VAR_COUNT else f"var {i} (out of range: fatal)"
            self.lines.append(f"{ind}set {tgt} {self.change(mul, add)}")
        for i, mul, add in items:
            if not 0 <= i < ITEM_COUNT:
                self.lines.append(f"{ind}give item {i} (out of range: fatal) {self.change(mul, add)}")
            elif i == 2:
                self.lines.append(f"{ind}give {self.item(i)} += {add}")
            else:
                self.lines.append(f"{ind}give {self.item(i)} {self.change(mul, add)}")

    def conds(self, ind: str, conds: list) -> None:
        for idx, kind, op, value, ref, nxt in conds:
            left = (var(idx) if kind == 0 else f"{self.item(idx)} count" if kind == 1
                    else f"<kind {kind}: fatal> {idx}")
            if ref == -1:
                right = str(value)
            elif ref & 0x4000:
                right = f"var 0x{ref:X} (index taken as 0x4000: out of range, fatal)"
            else:
                right = self.item(ref)  # an item reference is the index itself (currentItem == item n)
            opname = OPS[op] if 0 <= op < len(OPS) else f"<op {op}: fatal>"
            self.lines.append(f"{ind}if {left} {opname} {right}: goto {self.ref(nxt)}")

    def dialog(self, dlg: dict) -> None:
        L = self.lines
        L.append(f"[{dlg['index']}] {dlg['name']}")
        face = dlg["face"]
        if 0 <= face < FACE_COUNT:
            who = "player" if face == 28 else str(face)
            L.append(f"    face {who} {'right' if dlg['right'] > 0 else 'left'}")
        else:
            L.append("    no face")
        if dlg["box"]:
            L.append(f"    box {dlg['box']}")
        self.conds("    ", dlg["conds"])
        nxt = dlg["next"]
        if not dlg["pages"]:
            # no pages: the changes and `next` apply at once
            self.ops("    ", dlg["vars"], dlg["items"])
            if nxt != -1:
                L.append(f"    goto {self.ref(nxt)}")
        if dlg["cams"]:
            obj, obj2, mode = dlg["cams"][0]
            extra = f" second {obj2}" if 0 <= obj2 < 19 else ""
            L.append(f"    camera target {obj}{extra} mode {mode}")
            for obj, obj2, mode in dlg["cams"][1:]:
                L.append(f"    camera target {obj} second {obj2} mode {mode} (unused: only the first is read)")
        if dlg["sfx"] > 0:
            L.append(f"    sound {dlg['sfx']} bank {dlg['bank']}")
        for obj, anim, speed, loops, _count in dlg["anims"]:
            rep = "looping" if loops == 99 else "once" if loops == 1 else f"{loops} times"
            L.append(f"    animate actor {obj} anim {anim} speed {speed} {rep}")
        for k, p in enumerate(dlg["pages"]):
            L.append(f"    page {k + 1}: {self.text(p)}")
        if dlg["pages"]:
            self.ops("    after the last page: ", dlg["vars"], dlg["items"])
            if dlg["choices"]:
                L.append("    (pages and choices: the pages start over instead of asking the question)")
            elif nxt != -1:
                L.append(f"    goto {self.ref(nxt)}")
        if dlg["choices"] and (dlg["pages"] or nxt == -1):
            L.append(f"    question: {self.text(dlg['question'])}")
            for k, c in enumerate(dlg["choices"]):
                L.append(f"    choice {k + 1}: {self.text(c['text'])}")
                self.ops("        ", c["vars"], c["items"])
                self.conds("        ", c["conds"])
                L.append(f"        goto {self.ref(c['next'])}" if c["next"] != -1 else "        end")
        elif dlg["choices"]:
            L.append(f"    (question and {len(dlg['choices'])} choices not reached: next comes first)")
        if not dlg["choices"] and nxt == -1:
            L.append("    end")
        L.append("")


HEADER = """\
# {title}
# Each dialog runs as Dialog_Update reads it: its conditions first (the first that holds
# switches to its dialog), the camera cut, sound and animations, then its pages one by one;
# the variable/item changes apply after the last page, or at once when there are no pages, and
# only once until the dialog is left. A choice applies its own changes and conditions when
# picked. Changes: value = value * mul + add. "end" closes the dialog box.
"""


def script(dialogs: list[dict], items: list[str], title: str) -> tuple[str, list[int]]:
    w = Writer(dialogs, items)
    for dlg in dialogs:
        w.dialog(dlg)
    return HEADER.format(title=title) + "\n" + "\n".join(w.lines), w.bad


def extract(ver: str, out: Path) -> dict:
    ents = romdata.rsc_entries(ver)
    nm = rsc.names(ver, ents)
    ddir = out / "dialog"
    ddir.mkdir(parents=True, exist_ok=True)
    stats = {"raw": 0, "txt": 0, "dialogs": 0, "problems": []}
    item_tables: dict[int, list[str]] = {}
    rows = []
    for e in ents:
        if rsc.classify(e["data"])[0] != "dialog":
            continue
        i, d = e["index"], e["data"]
        name = nm.get(i, "")
        m = re.fullmatch(r"dialog (\S+) (\S+)", name)
        prefix, lang = (m.group(1), m.group(2)) if m else ("", "")
        stem = f"{i:04d}_dialog" + (f"_{prefix}_{lang}" if m else "")
        (ddir / f"{stem}.bin").write_bytes(d)
        stats["raw"] += 1
        li = rsc.LANGS.index(lang) if lang in rsc.LANGS else 0
        if li not in item_tables:
            item_tables[li] = strings.table(ver, ents, "items", li)
        note, n, txt = "", "", ""
        try:
            dialogs = parse(d)
            text, bad = script(dialogs, item_tables[li], f"dialog resource {i} ({name or 'unnamed'}), "
                                                        f"{len(dialogs)} dialogs, {ver}")
            (ddir / f"{stem}.txt").write_text(text, encoding="utf-8")
            stats["txt"] += 1
            stats["dialogs"] += len(dialogs)
            n, txt = len(dialogs), f"{stem}.txt"
            if bad:
                note = "bytes outside the font: " + " ".join(f"{c:02X}" for c in sorted(set(bad)))
        except (DialogError, struct.error) as ex:
            note = str(ex)
            stats["problems"].append(f"dialog {i}: {ex}")
        rows.append([i, f"{e['rom']:X}", f"{len(d):X}", prefix, lang, n, note, f"{stem}.bin", txt])
    with (ddir / "index.tsv").open("w", newline="") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(["id", "rom", "size", "prefix", "language", "dialogs", "note", "raw", "txt"])
        w.writerows(rows)
    return stats
