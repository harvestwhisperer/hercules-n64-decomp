#!/usr/bin/env python3
"""m2c_ours.py OBJ OUTDIR FUNC... : spimdisasm an object compiled by compare_func, rename jump-table
refs so m2c accepts them, run m2c on each FUNC -> OUTDIR/FUNC.ours.c"""
import os, re, subprocess, sys
obj, outdir, *funcs = sys.argv[1:]
os.makedirs(outdir, exist_ok=True)
dis = os.path.join(outdir, "dis")
subprocess.run(["python3", "-m", "spimdisasm", "elfObjDisasm", obj, dis], check=True, capture_output=True)
base = os.path.splitext(os.path.basename(obj))[0]
text = open(os.path.join(dis, base + ".text.s")).read()
rod = open(os.path.join(dis, base + ".rodata.s")).read()
refs = set(re.findall(r"RO_([0-9A-F]{8})", text))
text = re.sub(r"RO_([0-9A-F]{8})", r"jtbl_\1", text)
lines = rod.splitlines()
out = []
for l in lines:
    m = re.match(r"\s*/\* ([0-9A-F]{6}) ([0-9A-F]{8}) ", l)
    if m and m.group(2) in refs:
        out.append("dlabel jtbl_" + m.group(2))
    out.append(l)
open(os.path.join(outdir, "t.s"), "w").write(text)
open(os.path.join(outdir, "r.s"), "w").write("\n".join(out) + "\n")
for f in funcs:
    r = subprocess.run(["python3", os.environ["M2C"], "-t", "mips-gcc-c", "-f", f,
                        os.path.join(outdir, "t.s"), os.path.join(outdir, "r.s")], capture_output=True, text=True)
    open(os.path.join(outdir, f + ".ours.c"), "w").write(r.stdout + r.stderr)
    print(f, len((r.stdout + r.stderr).splitlines()), "lines")
