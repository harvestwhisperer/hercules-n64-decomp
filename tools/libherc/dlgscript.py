"""Dialog resources (`dialog`, docs/resources.md) as script text: one logic file per dialog
prefix, one text file per language, and back.

The six languages of a prefix share their logic (names, conditions, changes, animations,
camera, sound, choices); only their texts differ, and a few scalar fields in some files. The
split writes the logic once, `<prefix>.dlg`, and per language `NNNN_dialog_<prefix>_<lang>.txt`
with its texts and those fields. A language whose logic differs in anything else gets its own
logic file (`<prefix>_<lang>.dlg`: `en2`, the earlier English script). The build makes each
language's resource from its text file and the logic file its `rsc.json` row names.

Logic file: one block per dialog, `;` starts a comment.

    dialog NAME                     the dialog's name (unique in the file; the game compares it)
        face none|player|N [right]  face (28 = player, -1 = none), on the left unless `right`
        box N                       Dialog.unk_4 (0 when left out)
        if LEFT OP RIGHT goto NAME  condition: the first that holds switches to dialog NAME
        camera OBJ [eye E] mode M   camera cut (eye 19, none, when left out)
        sound S bank B              sound effect, played once
        animate OBJ anim A speed S loops L [count C]   (count = loops when left out)
        set TARGET = N | += N | -= N | = TARGET * M + A    change (value = value * mul + add)
        goto NAME | end             next dialog (end: none)
        choice                      a choice of the question: its `set`, `if` and `goto`/`end`
                                    follow, up to the next `choice` or `dialog` (the split notes
                                    the choice's text in the logic file's first language)

LEFT and TARGET are a dialog variable (`DialogVars` field name, include/types/dialog.h:
`chironPath`, `areaVars[3]`; or `var N`) or an item count (`count(ITEM_DATE_PIE)`, the
include/ids/items.h macro, or `count(item N)`). RIGHT is a number or an item (`ITEM_DATE_PIE`,
`item N`: the item's index). OP: == < <= > >= & && | || !=. NAME may also be `#N`, the
dialog's index. Within a dialog the statements go in the order above, which is the order
Dialog_Update runs them in; the changes and `goto` apply after the last page (at once when the
language's text has no pages). `page_index N`, `choice_index N` set the Dialog fields of those
names (0 when left out).

Text file:

    unk2 0xB702                     DialogFile's unknown header word
    [NAME]                          a dialog of the logic file that has text in this language
    page "..."                      its pages, in order
    question "..."                  the question its choices answer
    choice "..."                    the choices' texts, one per `choice` of the logic file
    face/box/sound/goto/end/page_index/choice_index   this language's value of that field

Strings are in the font's characters (`\\\\` a backslash, `\\"` a quote, `\\xNN` a byte outside
the font). `recpad HEX` (in a section, or after a choice's text) and `pad N HEX` (file level)
keep leftover bytes some files hold in their padding.
"""
from __future__ import annotations

import collections
import functools
import re
from pathlib import Path

from . import dialogfile
from .codecs import ascii_decode, ascii_encode, text_decode, text_encode

ROOT = Path(__file__).resolve().parents[2]
HEADERS = ("include/types/dialog.h", "include/ids/items.h")  # the names scripts use
OPS = ("==", "<", "<=", ">", ">=", "&", "&&", "|", "||", "!=")
FACE_PLAYER, FACE_NONE, EYE_NONE = 28, -1, 19
NAME_RE = re.compile(r"[A-Za-z0-9_]+")
SCALARS = ("box", "face", "faceRight", "sfx", "sfxBank", "next", "page", "choice")
# statement order within a dialog and within a choice (Dialog_Update)
RANK = {"face": 0, "box": 0, "page_index": 0, "choice_index": 0, "if": 1, "camera": 2, "sound": 3,
        "animate": 4, "set": 5, "goto": 6, "end": 6, "choice": 7}
CHOICE_RANK = {"set": 0, "if": 1, "goto": 2, "end": 2}


@functools.cache
def var_names() -> tuple[dict[int, str], dict[str, int]]:
    """gDialogVars word index <-> DialogVars field name (include/types/dialog.h)."""
    body = re.search(r"typedef struct DialogVars \{(.*?)\} DialogVars;",
                     (ROOT / HEADERS[0]).read_text(), re.S).group(1)
    names = {}
    for m in re.finditer(r"/\* 0x([0-9A-F]+) \*/ s32 (\w+)(?:\[(\d+)\])?;", body):
        off, name, n = int(m.group(1), 16) // 4, m.group(2), m.group(3)
        if n is None:
            names[off] = name
        else:
            for k in range(int(n)):
                names[off + k] = f"{name}[{k}]"
    return names, {v: k for k, v in names.items()}


@functools.cache
def item_names() -> tuple[dict[int, str], dict[str, int]]:
    """Item index <-> ITEM_* macro (include/ids/items.h)."""
    names: dict[int, str] = {}
    for m in re.finditer(r"^#define\s+(ITEM_\w+)\s+(\d+)", (ROOT / HEADERS[1]).read_text(), re.M):
        names.setdefault(int(m.group(2)), m.group(1))
    return names, {v: k for k, v in names.items()}


# --- writing ------------------------------------------------------------------------------

def _str(b: bytes) -> str:
    return '"' + text_decode(b).replace('"', '\\"') + '"'


def _var(i: int) -> str:
    return var_names()[0].get(i, f"var {i}")


def _item(i: int) -> str:
    return item_names()[0].get(i, f"item {i}")


class Unwritable(ValueError):
    pass


class Writer:
    def __init__(self, dialogs: list[dict]):
        self.names = [ascii_decode(d["name"]) for d in dialogs]
        if not all(NAME_RE.fullmatch(n) for n in self.names):
            raise Unwritable("a dialog name is not an identifier")
        self.unique = {n for n, k in collections.Counter(self.names).items() if k == 1}

    def ref(self, n: int) -> str:
        """A dialog by name, or by index (#N) when the name is not unique or there is none."""
        return self.names[n] if 0 <= n < len(self.names) and self.names[n] in self.unique else f"#{n}"

    @staticmethod
    def change(target: str, mul: int, add: int) -> str:
        if mul == 0:
            return f"set {target} = {add}"
        if mul == 1:
            return f"set {target} += {add}" if add >= 0 else f"set {target} -= {-add}"
        return f"set {target} = {target} * {mul} + {add}"

    def ops(self, var_ops: list, item_ops: list) -> list[str]:
        return ([self.change(_var(i), m, a) for i, m, a in var_ops]
                + [self.change(f"count({_item(i)})", m, a) for i, m, a in item_ops])

    def conds(self, conds: list) -> list[str]:
        out = []
        for idx, kind, op, value, ref, nxt in conds:
            if kind not in (0, 1) or not 0 <= op < len(OPS) or (ref != -1 and (ref & 0x4000 or value != ref)):
                raise Unwritable(f"condition {idx, kind, op, value, ref, nxt}")
            left = _var(idx) if kind == 0 else f"count({_item(idx)})"
            right = str(value) if ref == -1 else _item(ref)
            out.append(f"if {left} {OPS[op]} {right} goto {self.ref(nxt)}")
        return out

    def scalars(self, d: dict) -> dict[str, str]:
        """The statements of the fields a text file may override, by field (all of them)."""
        face = {FACE_PLAYER: "player", FACE_NONE: "none"}.get(d["face"], str(d["face"]))
        if d["faceRight"] not in (0, 1):
            raise Unwritable(f"faceRight {d['faceRight']}")
        return {"face": "face " + face + (" right" if d["faceRight"] else ""), "box": f"box {d['box']}",
                "page": f"page_index {d['page']}", "choice": f"choice_index {d['choice']}",
                "sound": f"sound {d['sfx']} bank {d['sfxBank']}",
                "next": f"goto {self.ref(d['next'])}" if d["next"] != -1 else "end"}

    def dialog(self, d: dict) -> list[str]:
        sc = self.scalars(d)
        head = [sc["face"]] + [sc[k] for k in ("box", "page", "choice") if d[k]]
        sound = [sc["sound"]] if d["sfx"] or d["sfxBank"] else []
        nxt = sc["next"]
        body = head + self.conds(d["conds"])
        for obj, obj2, mode in d["cams"]:
            body.append(f"camera {obj}" + (f" eye {obj2}" if obj2 != EYE_NONE else "") + f" mode {mode}")
        body += sound
        for obj, anim, speed, loops, count in d["anims"]:
            body.append(f"animate {obj} anim {anim} speed {speed} loops {loops}" + (f" count {count}" if count != loops else ""))
        body += self.ops(d["varOps"], d["itemOps"])
        if nxt != "end" or not d["choices"]:
            body.append(nxt)
        lines = [f"dialog {ascii_decode(d['name'])}"] + ["    " + x for x in body]
        for c in d["choices"]:
            text = text_decode(c["text"])
            lines.append(f'    choice                      ; "{text[:40]}{"..." if len(text) > 40 else ""}"')
            lines += ["        " + x for x in self.ops(c["varOps"], c["itemOps"]) + self.conds(c["conds"])]
            lines.append("        " + (f"goto {self.ref(c['next'])}" if c["next"] != -1 else "end"))
        return lines


def logic_of(f: dict) -> list:
    """What a language must share with the logic file (everything but texts, scalars and junk)."""
    return [(d["name"], d["varOps"], d["itemOps"], d["conds"], d["anims"], d["cams"],
             [(c["next"], c["varOps"], c["itemOps"], c["conds"]) for c in d["choices"]]) for d in f["dialogs"]]


def logic_text(f: dict, title: str) -> str:
    w = Writer(f["dialogs"])
    lines = [f"; {title}", "; syntax: tools/libherc/dlgscript.py", ""]
    for d in f["dialogs"]:
        lines += w.dialog(d) + [""]
    return "\n".join(lines)


def lang_text(f: dict, base: dict, title: str) -> str:
    """The texts of file `f` and its scalar fields where they differ from `base` (its logic)."""
    w = Writer(f["dialogs"])
    lines = [f"; {title}", f"unk2 0x{f['unk2']:04X}"]
    for d, b in zip(f["dialogs"], base["dialogs"]):
        mine, theirs = w.scalars(d), w.scalars(b)
        sec = [v for k, v in mine.items() if v != theirs[k]]
        sec += [f"page {_str(p)}" for p in d["pages"]]
        if d["question"] is not None:
            sec.append(f"question {_str(d['question'])}")
        for c in d["choices"]:
            sec.append(f"choice {_str(c['text'])}" + (f" recpad {c['recpad']}" if c.get("recpad") else ""))
        if d.get("recpad"):
            sec.append(f"recpad {d['recpad']}")
        if sec:
            lines += ["", f"[{w.ref(f['dialogs'].index(d))}]"] + sec
    if f.get("pads"):
        lines.append("")
        lines += [f"pad {k} {v}" for k, v in sorted(f["pads"].items(), key=lambda kv: int(kv[0]))]
    return "\n".join(lines) + "\n"


# --- reading ------------------------------------------------------------------------------

TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|[^\s;"]+|;.*')


def _lines(src: str, what: str):
    """(error prefix, tokens) per non-empty line; strings stay quoted."""
    for no, raw in enumerate(src.splitlines(), 1):
        toks = [t for t in TOKEN.findall(raw) if not t.startswith(";")]
        if toks:
            yield f"{what} line {no}", toks


def _unquote(tok: str) -> bytes:
    if len(tok) < 2 or tok[0] != '"' or tok[-1] != '"':
        raise ValueError(f"{tok!r} is not a quoted string")
    s = "".join('"' if t == '\\"' else t for t in re.findall(r'\\\\|\\"|\\x[0-9A-Fa-f]{2}|.', tok[1:-1], re.S))
    return text_encode(s)


def _int(tok: str) -> int:
    try:
        return int(tok, 0)
    except ValueError:
        raise ValueError(f"{tok!r} is not a number") from None


def _target(toks: list[str]) -> tuple[str, int, list[str]]:
    """('var' or 'item', index, rest) of a variable or `count(...)` item count at toks[0]."""
    t = toks[0]
    if t == "count(item" and len(toks) > 1 and toks[1].endswith(")"):  # count(item N)
        return "item", _int(toks[1][:-1]), toks[2:]
    m = re.fullmatch(r"count\((.*)\)", t)
    if m:
        inner = m.group(1)
        if inner not in item_names()[1]:
            raise ValueError(f"unknown item {inner!r} (include/ids/items.h, or `item N`)")
        return "item", item_names()[1][inner], toks[1:]
    if t.startswith("count(item"):
        raise ValueError("write `count(item N)`")
    if t == "var":
        return "var", _int(toks[1]), toks[2:]
    if t not in var_names()[1]:
        raise ValueError(f"unknown dialog variable {t!r} (DialogVars, or `var N`)")
    return "var", var_names()[1][t], toks[1:]


def _item_ref(toks: list[str]) -> tuple[int, list[str]]:
    if toks[0] == "item":
        return _int(toks[1]), toks[2:]
    return item_names()[1][toks[0]], toks[1:]


class Ref:
    """A dialog name, resolved once all names are known."""
    def __init__(self, tok: str, where: str):
        self.tok, self.where = tok, where

    def resolve(self, index: dict[str, int]) -> int:
        if self.tok.startswith("#") and self.tok not in index:
            return _int(self.tok[1:])
        if self.tok not in index:
            raise ValueError(f"{self.where}: no dialog named {self.tok!r}, or more than one (write #N)")
        return index[self.tok]


def _scalar(d: dict, toks: list[str], where: str) -> bool:
    """Applies a face/box/sound/goto/end/page_index/choice_index statement; False if not one."""
    k = toks[0]
    if k == "face":
        if len(toks) not in (2, 3) or (len(toks) == 3 and toks[2] != "right"):
            raise ValueError("face takes none, player or a number, then optionally right")
        named = {"player": FACE_PLAYER, "none": FACE_NONE}
        d["face"] = named[toks[1]] if toks[1] in named else _int(toks[1])
        d["faceRight"] = 1 if len(toks) == 3 else 0
    elif k in ("box", "page_index", "choice_index"):
        d[{"box": "box", "page_index": "page", "choice_index": "choice"}[k]] = _int(toks[1])
    elif k == "sound":
        if len(toks) != 4 or toks[2] != "bank":
            raise ValueError("sound takes S bank B")
        d["sfx"], d["sfxBank"] = _int(toks[1]), _int(toks[3])
    elif k == "goto":
        d["next"] = Ref(toks[1], where)
    elif k == "end":
        d["next"] = -1
    else:
        return False
    return True


def _cond(toks: list[str], where: str) -> list:
    kind, idx, rest = _target(toks[1:])
    if len(rest) < 4 or rest[-2] != "goto":
        raise ValueError("if takes LEFT OP RIGHT goto NAME")
    op, right = rest[0], rest[1:-2]
    if op not in OPS:
        raise ValueError(f"operator {op!r}: one of {' '.join(OPS)}")
    if right[0] == "item" or right[0] in item_names()[1]:
        ref, extra = _item_ref(right)
        value = ref
    else:
        value, ref, extra = _int(right[0]), -1, right[1:]
    if extra:
        raise ValueError(f"unexpected {' '.join(extra)!r}")
    return [idx, 0 if kind == "var" else 1, OPS.index(op), value, ref, Ref(rest[-1], where)]


def _change(toks: list[str]) -> tuple[str, list[int]]:
    kind, idx, rest = _target(toks[1:])
    if rest[:1] == ["="] and len(rest) == 2:
        return kind, [idx, 0, _int(rest[1])]
    if rest[:1] in (["+="], ["-="]) and len(rest) == 2:
        return kind, [idx, 1, _int(rest[1]) * (1 if rest[0] == "+=" else -1)]
    if rest[:1] == ["="] and len(rest) >= 5 and rest[-4] == "*" and rest[-2] == "+":
        return kind, [idx, _int(rest[-3]), _int(rest[-1])]
    raise ValueError("set takes TARGET = N, += N, -= N or = TARGET * M + A")


def _new_dialog(name: str) -> dict:
    return {"name": ascii_encode(name), "box": 0, "face": FACE_NONE, "faceRight": 0, "next": -1, "sfx": 0,
            "sfxBank": 0, "varOps": [], "itemOps": [], "conds": [], "anims": [], "cams": [], "page": 0,
            "pages": [], "choice": 0, "question": None, "choices": []}


def parse_logic(src: str, what: str = "logic") -> list[dict]:
    dialogs: list[dict] = []
    d = c = None
    rank = 0
    for where, toks in _lines(src, what):
        k = toks[0]
        try:
            if k == "dialog":
                if len(toks) != 2 or not NAME_RE.fullmatch(toks[1]):
                    raise ValueError("dialog takes one name (letters, digits, _)")
                d, c, rank = _new_dialog(toks[1]), None, 0
                dialogs.append(d)
                continue
            if d is None:
                raise ValueError(f"{k!r} before the first dialog")
            ranks = CHOICE_RANK if c is not None and k != "choice" else RANK
            if k not in ranks:
                raise ValueError(f"unknown statement {k!r}" + (" in a choice" if c is not None else ""))
            if ranks[k] < rank and k != "choice":
                raise ValueError(f"{k!r} goes earlier in the {'choice' if c is not None else 'dialog'}"
                                 " (the order Dialog_Update runs them in: tools/libherc/dlgscript.py)")
            rank = ranks[k]
            if k == "choice":
                if len(toks) != 1:
                    raise ValueError("choice takes nothing (its text is in the language files)")
                c = {"text": None, "next": -1, "varOps": [], "itemOps": [], "conds": []}
                d["choices"].append(c)
                rank = 0
            elif c is not None:
                if k == "set":
                    kind, op = _change(toks)
                    c["varOps" if kind == "var" else "itemOps"].append(op)
                elif k == "if":
                    c["conds"].append(_cond(toks, where))
                elif k == "goto":
                    c["next"] = Ref(toks[1], where)
                elif k == "end":
                    c["next"] = -1
            elif _scalar(d, toks, where):
                pass
            elif k == "if":
                d["conds"].append(_cond(toks, where))
            elif k == "camera":
                obj, rest = _int(toks[1]), toks[2:]
                eye = EYE_NONE
                if rest[:1] == ["eye"]:
                    eye, rest = _int(rest[1]), rest[2:]
                if len(rest) != 2 or rest[0] != "mode":
                    raise ValueError("camera takes OBJ [eye E] mode M")
                d["cams"].append([obj, eye, _int(rest[1])])
            elif k == "animate":
                f = dict(zip(toks[2::2], toks[3::2]))
                if toks[2::2][:3] != ["anim", "speed", "loops"] or set(f) - {"anim", "speed", "loops", "count"}:
                    raise ValueError("animate takes OBJ anim A speed S loops L [count C]")
                loops = _int(f["loops"])
                d["anims"].append([_int(toks[1]), _int(f["anim"]), _int(f["speed"]), loops,
                                   _int(f.get("count", str(loops)))])
            elif k == "set":
                kind, op = _change(toks)
                d["varOps" if kind == "var" else "itemOps"].append(op)
        except (ValueError, IndexError, KeyError) as ex:
            raise ValueError(f"{where}: {ex}") from None
    return dialogs


def build(logic_src: str, text_src: str, what: tuple[str, str] = ("logic", "text")) -> bytes:
    """The resource of one language from its logic and text files."""
    dialogs = parse_logic(logic_src, what[0])
    counts = collections.Counter(ascii_decode(d["name"]) for d in dialogs)
    index = {ascii_decode(d["name"]): k for k, d in enumerate(dialogs) if counts[ascii_decode(d["name"])] == 1}
    index.update({f"#{k}": k for k in range(len(dialogs))})
    f = {"unk2": 0, "dialogs": dialogs, "pads": {}}
    d = None
    seen: set[int] = set()
    nchoice = 0
    for where, toks in _lines(text_src, what[1]):
        k = toks[0]
        try:
            if k.startswith("["):
                name = k[1:-1]
                if len(toks) != 1 or not k.endswith("]") or name not in index:
                    raise ValueError(f"{' '.join(toks)}: no such dialog in {what[0]}, or more than one (write #N)")
                if index[name] in seen:
                    raise ValueError(f"[{name}] appears twice")
                seen.add(index[name])
                d, nchoice = dialogs[index[name]], 0
            elif k == "unk2" and d is None:
                f["unk2"] = _int(toks[1])
            elif k == "pad" and len(toks) == 3:
                f["pads"][str(_int(toks[1]))] = toks[2]
            elif d is None:
                raise ValueError(f"{k!r} before the first [dialog]")
            elif k == "page" and len(toks) == 2:
                d["pages"].append(_unquote(toks[1]))
            elif k == "question" and len(toks) == 2:
                d["question"] = _unquote(toks[1])
            elif k == "choice" and len(toks) in (2, 4):
                if nchoice >= len(d["choices"]):
                    raise ValueError(f"more choices than the {len(d['choices'])} of the logic")
                d["choices"][nchoice]["text"] = _unquote(toks[1])
                if len(toks) == 4 and toks[2] == "recpad":
                    d["choices"][nchoice]["recpad"] = toks[3]
                nchoice += 1
            elif k == "recpad" and len(toks) == 2:
                d["recpad"] = toks[1]
            elif not _scalar(d, toks, where):
                raise ValueError(f"unknown statement {k!r}")
        except (ValueError, IndexError) as ex:
            raise ValueError(f"{where}: {ex}") from None
    for d in dialogs:
        if any(c["text"] is None for c in d["choices"]):
            raise ValueError(f"{what[1]}: [{ascii_decode(d['name'])}] needs a choice line for each of its "
                             f"{len(d['choices'])} choices")
        for obj in [d] + d["choices"]:
            if isinstance(obj["next"], Ref):
                obj["next"] = obj["next"].resolve(index)
        for c in d["conds"] + [x for ch in d["choices"] for x in ch["conds"]]:
            if isinstance(c[5], Ref):
                c[5] = c[5].resolve(index)
    return dialogfile.build(f)


# --- split --------------------------------------------------------------------------------

def same(d: bytes, back: bytes) -> bool:
    """`back` builds the resource `d`: the same bytes, or (where the layout writes its padding as
    zeros) the same fields."""
    return back == d or dialogfile.parse(back) == dialogfile.parse(d)


def split_prefix(prefix: str, members: list[tuple[int, str, str, bytes]]) -> tuple[dict[str, bytes], dict[int, dict]]:
    """Script files for the resources of one prefix (id, language, file stem, bytes), and the
    manifest fields (`file`, `logic`) of each resource they rebuild; the others are left out."""
    groups: list[tuple[str, dict, list]] = []  # (logic file, its file, members)
    parsed = []
    for i, lang, stem, d in members:
        f = dialogfile.parse(d)
        parsed.append((i, lang, stem, d, f))
        for g in groups:
            if logic_of(g[1]) == logic_of(f):
                g[2].append(parsed[-1])
                break
        else:
            groups.append((f"{prefix}.dlg" if not groups else f"{prefix}_{lang}.dlg", f, [parsed[-1]]))
    files: dict[str, bytes] = {}
    rows: dict[int, dict] = {}
    for logic_name, head, gm in groups:
        try:
            ltxt = logic_text(head, f"dialog logic of {prefix.upper()}: "
                                    + ", ".join(f"{i} {lang}" for i, lang, *_ in gm))
        except Unwritable:
            continue
        for i, lang, stem, d, f in gm:
            try:
                ttxt = lang_text(f, head, f"{prefix.upper()} {lang} (resource {i}); logic in {logic_name}")
                if not same(d, build(ltxt, ttxt)):
                    continue
            except (Unwritable, ValueError):
                continue
            files[f"{stem}.txt"] = ttxt.encode()
            files[logic_name] = ltxt.encode()
            rows[i] = {"file": f"{stem}.txt", "logic": logic_name}
    return files, rows
