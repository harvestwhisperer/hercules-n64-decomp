#!/usr/bin/env python3
"""Rename struct fields, using the compiler to find every access.

    tools/field_rename.py MAP.tsv [-j N]

MAP.tsv lines: `Struct<TAB>old_field<TAB>new_field[<TAB>why]` (Struct = typedef name in
atlas/include). Field names like `unk_74` repeat across structs, so a text replace is unsafe:
this renames the member in the struct body, compiles every C file under src/ that mentions the
old name (cpp + cc1n64, all four versions, with and without NON_MATCHING) and rewrites only the
`.old` / `->old` on the lines the compiler reports as "has no member named `old'" (or in the
function-like macro used there). Renames whose names overlap (chains, swaps) go in separate
rounds, in map order. Prints the accesses it could not fix.
"""
import argparse
import collections
import concurrent.futures as cf
import glob
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSIONS = {"us": "VERSION_US", "pal": "VERSION_PAL", "p1999": "VERSION_P1999", "p2000": "VERSION_P2000"}
CPPFLAGS = ("-nostdinc -undef -D__GNUC__=2 -D__OPTIMIZE__ -Dmips -D__mips__ -D__mips "
            "-D_MIPS_SZINT=32 -D_MIPS_SZLONG=32 -D_LANGUAGE_C -D_MIPSEB -D__CHAR_UNSIGNED__ "
            "-DBUILD_VERSION=VERSION_I -DF3DEX_GBI_2 -Iinclude -Iatlas/include -Iultralib/include").split()
CC1 = ["wibo", "tools/sn/gcc-2.7.2-sn0001/cc1n64.exe", "-quiet", "-G0", "-O2", "-fno-builtin"]
ERR = re.compile(r"^([^:\s]+\.[ch]):(\d+): (?:structure|union) has no member named `(\w+)'", re.M)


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


def mask_comments(text):
    """text with comment bodies blanked (same length), so names in comments never match."""
    return re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


def member_spans(name, field):
    """(header, text, [(start, end)]) of the declarator `field` in typedef `name`'s body."""
    pat = re.compile(r"\b%s\b(?=\s*[;\[:,)])" % re.escape(field))
    for h in glob.glob(os.path.join(ROOT, "atlas/include/**/*.h"), recursive=True):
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
        return f"struct {name} not found under atlas/include"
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
    with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build")) as d:
        i = os.path.join(d, "in.i")
        flags = CPPFLAGS + ["-D" + VERSIONS[ver]] + (["-DNON_MATCHING"] if nm else [])
        p = subprocess.run(["mips-linux-gnu-cpp"] + flags + ["-o", i, path], cwd=ROOT,
                           capture_output=True, text=True)
        if p.returncode:
            return p.stderr
        p = subprocess.run(CC1 + [i, "-o", os.path.join(d, "out.s")], cwd=ROOT,
                           capture_output=True, text=True)
        return p.stdout + p.stderr


def compile_all(files, jobs):
    work = [(f, v, nm) for f in files for v in VERSIONS for nm in (False, True)]
    with cf.ThreadPoolExecutor(jobs) as ex:
        return "\n".join(ex.map(compile_one, work))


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
        oldmap = collections.defaultdict(dict)  # old -> {struct: new}
        for st, old, new in b["pairs"]:
            err = rename_member(st, old, new)
            if err:
                sys.exit(err)
            oldmap[old][st] = new
        names = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, sorted(b["olds"]))))
        files = [f for f in sources if names.search(open(f).read())]
        print(f"batch {n}: {len(b['pairs'])} fields, {len(files)} files")
        for _round in range(6):
            out = compile_all(files, a.j)
            errs = sorted({(f, int(l), fld) for f, l, fld in ERR.findall(out) if fld in oldmap})
            if not errs:
                break
            for f, l, fld in errs:
                news = set(oldmap[fld].values())
                if len(news) != 1:
                    manual.append(f"{f}:{l}: `{fld}` renamed differently in {sorted(oldmap[fld])}")
                    continue
                new = news.pop()
                lines = open(f).read().split("\n")
                acc = re.compile(r"(->|\.)(\s*)%s\b" % re.escape(fld))
                fixed = acc.sub(r"\1\2" + new, lines[l - 1])
                if fixed != lines[l - 1]:
                    lines[l - 1] = fixed
                else:
                    # the access is in the body of a function-like macro used on this line
                    done = False
                    for k, ln in enumerate(lines):
                        m = re.match(r"\s*#\s*define\s+(\w+)\(", ln)
                        if not m or not re.search(r"\b%s\s*\(" % m.group(1), lines[l - 1]):
                            continue
                        j = k
                        while True:
                            if acc.search(lines[j]):
                                lines[j] = acc.sub(r"\1\2" + new, lines[j])
                                done = True
                            elif re.search(r"(->|\.)\s*%s\b" % re.escape(new), lines[j]):
                                done = True  # fixed for an earlier use of the macro
                            if not lines[j].rstrip().endswith("\\"):
                                break
                            j += 1
                    if not done:
                        manual.append(f"{f}:{l}: no `.{fld}`/`->{fld}` on the line or in its macros")
                        continue
                open(f, "w").write("\n".join(lines))
        else:
            manual.append(f"batch {n}: still failing after 6 rounds")
        bad = [e for e in ERR.findall(compile_all(files, a.j)) if e[2] in b["news"]]
        manual += [f"{f}:{l}: `{fld}` missing (an access of another struct was renamed?)" for f, l, fld in bad]
    for m in dict.fromkeys(manual):
        print("MANUAL", m)
    return 1 if manual else 0


if __name__ == "__main__":
    sys.exit(main())
