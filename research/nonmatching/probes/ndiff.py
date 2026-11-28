#!/usr/bin/env python3
"""ndiff.py A.c B.c : diff two m2c outputs with variable names, block labels and decls normalized."""
import re, sys, difflib


def norm(path):
    out = []
    for l in open(path).read().splitlines():
        s = l.strip()
        if re.match(r"^(s32|u32|f32|f64|s16|u16|s8|u8|\?|void|M2C_UNK|s64|u64)\s*\*?\s*(var|temp|sp)\w*;$", s):
            continue
        if s.startswith("extern") or s.endswith("/* extern */") or s.endswith("/* static */"):
            continue
        s = re.sub(r"\b(var|temp)_\w+", "V", s)
        s = re.sub(r"\bblock_\d+", "B", s)
        s = re.sub(r"\bsp[0-9A-F]+\b", "SP", s)
        out.append(s)
    return out


a, b = norm(sys.argv[1]), norm(sys.argv[2])
for l in difflib.unified_diff(a, b, "rom", "ours", n=int(sys.argv[3]) if len(sys.argv) > 3 else 2, lineterm=""):
    print(l)
