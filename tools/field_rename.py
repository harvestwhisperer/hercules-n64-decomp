#!/usr/bin/env python3
"""Rename struct fields, using the compiler to find every access.

    tools/field_rename.py MAP.tsv [-j N]

MAP.tsv lines: `Struct<TAB>old_field<TAB>new_field[<TAB>why]` (Struct = typedef name in
a header). Field names like `unk_74` repeat across structs, so a text replace is unsafe:
this renames the member in its typedef (include/, src/, lib/), compiles every C file under src/
that mentions the old name (mips-linux-gnu-gcc -fsyntax-only with the build's flags, all four
versions, with and without NON_MATCHING) and rewrites exactly the tokens it reports as
"'Struct' has no member named 'old'" (column-exact, also inside macro bodies), so other structs'
same-named fields stay. Renames whose names overlap (chains, swaps) go in separate rounds, in map
order. Prints the accesses it could not fix. Comments are not updated.
"""
import argparse
import collections
import concurrent.futures as cf
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSIONS = {"us": "VERSION_US", "pal": "VERSION_PAL", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000"}
# The build's cpp flags; the check compiler is GCC for MIPS (column-exact errors, macro bodies
# reported at the definition), not cc1n64, which gives only lines.
CPPFLAGS = ("-nostdinc -undef -D__GNUC__=2 -D__OPTIMIZE__ -Dmips -D__mips__ -D__mips "
            "-D_MIPS_SZINT=32 -D_MIPS_SZLONG=32 -D_LANGUAGE_C -D_MIPSEB -D__CHAR_UNSIGNED__ "
            "-DBUILD_VERSION=VERSION_I -DF3DEX_GBI_2 -Iinclude -I. -Iultralib/include").split()
CHECK = ["mips-linux-gnu-gcc", "-std=gnu89", "-fsyntax-only", "-w", "-fno-builtin", "-fmax-errors=0"]
# file:line:col: error: 'Object' {aka 'struct Object'} has no member named 'unk_74'
ERR = re.compile(r"^([^:\s]+\.[ch]):(\d+):(\d+): error: '(?:struct |union )?(\w+)'"
                 r"(?: \{aka '[^']*'\})? has no member named '(\w+)'", re.M)


def find_body(text, name):
    """(start, end) of the braces of `typedef struct|union name { ... } name;`."""
    m = re.search(r"typedef\s+(?:struct|union)\s+%s\s*\{" % re.escape(name), text)
    if not m:
        return None
    depth, i = 0, m.end() - 1
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return m.end(), i
        i += 1
    return None


def header_files():
    """The project's headers: shared types in include/, TU headers next to their sources."""
    return [h for d in ("include", "src", "lib")
            for h in sorted(glob.glob(os.path.join(ROOT, d, "**/*.h"), recursive=True))]


def mask_comments(text):
    """text with comment bodies blanked (same length), so names in comments never match."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


def member_spans(name, field):
    """(header, text, [(start, end)]) of the declarator `field` in typedef `name`'s body."""
    pat = re.compile(r"\b%s\b(?=\s*[;\[:,)])" % re.escape(field))
    for h in header_files():
        t = open(h).read()
        masked = mask_comments(t)
        body = find_body(masked, name)
        if body:
            s, e = body
            return h, t, [(m.start() + s, m.end() + s) for m in pat.finditer(masked[s:e])]
    return None, None, None


def rename_member(name, old, new, check_only=False):
    h, t, spans = member_spans(name, old)
    if h is None:
        return f"struct {name} not found in include/, src/ or lib/"
    if len(spans) != 1:
        return f"{name}.{old}: {len(spans)} declarations in {h}"
    if not check_only:
        if member_spans(name, new)[2]:
            return f"{name}.{new} already exists in {h}"
        s, e = spans[0]
        open(h, "w").write(t[:s] + new + t[e:])
    return None


def compile_one(args):
    path, ver, nm = args
    flags = CPPFLAGS + ["-D" + VERSIONS[ver]] + (["-DNON_MATCHING"] if nm else [])
    p = subprocess.run(CHECK + flags + [path], cwd=ROOT, capture_output=True, text=True,
                       env=dict(os.environ, LC_ALL="C"))
    return p.stdout + p.stderr


def compile_all(files, jobs):
    """Member errors {(file, line, col, struct, field)} over all versions, with and without
    NON_MATCHING."""
    work = [(f, v, nm) for f in files for v in VERSIONS for nm in (False, True)]
    with cf.ThreadPoolExecutor(jobs) as ex:
        out = "\n".join(ex.map(compile_one, work))
    return {(f, int(l), int(c), st, fld) for f, l, c, st, fld in ERR.findall(out)}


def batches(pairs):
    """Group (struct, old, new) renames into rounds. A rename whose old or new name is already
    used by a round goes in a later one, so chains (`a`->`b` then `c`->`a`) apply in map order
    and the compiler still flags every stale access."""
    out = []
    for st, old, new in pairs:
        k = 0
        for i, b in enumerate(out):
            if {old, new} & (b["olds"] | b["news"]):
                k = i + 1
        if k == len(out):
            out.append({"pairs": [], "olds": set(), "news": set()})
        out[k]["pairs"].append((st, old, new))
        out[k]["olds"].add(old)
        out[k]["news"].add(new)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("map")
    ap.add_argument("-j", type=int, default=os.cpu_count())
    a = ap.parse_args()
    os.chdir(ROOT)
    os.makedirs("build", exist_ok=True)
    pairs = []
    for line in open(a.map):
        if not line.strip() or line.startswith("#"):
            continue
        st, old, new = line.rstrip("\n").split("\t")[:3]
        if old != new:
            pairs.append((st, old, new))
    # every field must exist before anything changes (chained names are checked per round)
    seen = set()
    for st, old, new in pairs:
        if (st, old) not in seen:
            err = rename_member(st, old, new, check_only=True)
            if err:
                sys.exit(err)
        seen.add((st, new))
    sources = sorted(glob.glob("src/**/*.c", recursive=True))
    manual = []
    for n, b in enumerate(batches(pairs), 1):
        for st, old, new in b["pairs"]:
            err = rename_member(st, old, new)
            if err:
                sys.exit(err)
        names = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, sorted(b["olds"]))))
        files = [f for f in sources if names.search(open(f).read())]
        print(f"batch {n}: {len(b['pairs'])} fields, {len(files)} files")
        renamed = {(st, old): new for st, old, new in b["pairs"]}
        for _round in range(6):
            errs = sorted(e for e in compile_all(files, a.j) if (e[3], e[4]) in renamed)
            if not errs:
                break
            edits = collections.defaultdict(list)  # file -> [(line, col, old, new)]
            for f, l, c, st, fld in errs:
                edits[f].append((l, c, fld, renamed[(st, fld)]))
            for f, es in edits.items():
                lines = open(f).read().split("\n")
                for l, c, old, new in sorted(set(es), reverse=True):  # right to left keeps columns
                    ln = lines[l - 1]
                    # GCC points at the member, or at its `.`/`->` when it has no suggestion
                    m = re.compile(r"(?:->|\.)?\s*(%s)\b" % re.escape(old)).match(ln, c - 1)
                    if not m:
                        manual.append(f"{f}:{l}:{c}: expected `{old}` there")
                        continue
                    lines[l - 1] = ln[:m.start(1)] + new + ln[m.end(1):]
                open(f, "w").write("\n".join(lines))
        else:
            manual.append(f"batch {n}: still failing after 6 rounds")
        left = [e for e in compile_all(files, a.j) if e[4] in b["olds"] | b["news"]]
        manual += [f"{f}:{l}:{c}: '{st}' has no member `{fld}`" for f, l, c, st, fld in sorted(left)]
    for m in dict.fromkeys(manual):
        print("MANUAL", m)
    return 1 if manual else 0


if __name__ == "__main__":
    sys.exit(main())
