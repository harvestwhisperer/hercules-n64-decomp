#!/usr/bin/env python3
"""Semantic store/call comparison: sem.py ROM.s OURS.o FUNC [ELF]
Symbolically executes straight-line code, resolving %hi/%lo to absolute addresses, and compares
the multiset of (stores, calls, branch conditions) per segment (segments end at calls/branches)."""
import sys, re, subprocess, difflib, collections

import os
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../.."))
rom_s, ours_o, func = sys.argv[1:4]
elf = sys.argv[4] if len(sys.argv) > 4 else REPO + "/build/us/hercules.us.elf"

syms = {}
for line in subprocess.run(["mips-linux-gnu-nm", elf], capture_output=True, text=True).stdout.splitlines():
    p = line.split()
    if len(p) == 3:
        syms.setdefault(p[2], int(p[0], 16))


ROD = {}
ROMBIN = open(REPO + "/baserom.z64", "rb").read()


def rodword(key):
    if isinstance(key, int):
        o = key - 0x7FFFF400
        return int.from_bytes(ROMBIN[o:o + 4], 'big')
    return int.from_bytes(OURROD[key:key + 4], 'big')


def symaddr(name):
    m = re.match(r'\.rodata(?:\+(0x[0-9a-fA-F]+))?$', name)
    if m:
        return ('rod', int(m.group(1) or '0', 16))
    m = re.match(r'(\w+)(?:\+(0x[0-9a-fA-F]+|\d+))?$', name)
    if m is None:
        return ('sym', name)
    base, off = m.group(1), m.group(2)
    a = syms.get(base)
    if a is None:
        m2 = re.match(r'(?:D_|func_|jtbl_)([0-9A-Fa-f]{8})$', base)
        a = int(m2.group(1), 16) if m2 else ('sym', base)
    if isinstance(a, tuple):
        return a
    return a + (int(off, 0) if off else 0)


# ---------- parse ROM ----------
FMAP = {}
for i, n in enumerate(['fv0', 'fv1', 'ft0', 'ft1', 'ft2', 'ft3', 'fa0', 'fa1', 'ft4', 'ft5', 'fs0', 'fs1', 'fs2', 'fs3', 'fs4', 'fs5']):
    FMAP['$' + n] = 'f%d' % (2 * i)
    FMAP['$' + n + 'f'] = 'f%d' % (2 * i + 1)

def parse_rom(path):
    insns = []
    for line in open(path):
        line = line.split('/*')[0] if '*/' not in line else re.sub(r'/\*.*?\*/', '', line)
        line = line.strip()
        if not line or line.startswith('.') and not line.startswith('.L'):
            continue
        if line.endswith(':'):
            insns.append(('label', line[:-1]))
            continue
        if line.startswith(('glabel', 'endlabel', 'nonmatching', 'dlabel', 'enddlabel')):
            continue
        p = line.split(None, 1)
        op = p[0]
        args = [a.strip() for a in p[1].split(',')] if len(p) > 1 else []
        for k, x in enumerate(args):
            mm = re.match(r'^\((0x[0-9A-Fa-f]+) (>>|&) (0x[0-9A-Fa-f]+|\d+)\)$', x)
            if mm:
                v = int(mm.group(1), 16); w = int(mm.group(3), 0)
                args[k] = hex(v >> w if mm.group(2) == '>>' else v & w)
        rel = None
        nargs = []
        for a in args:
            m = re.match(r'%(hi|lo)\(([^)]+)\)(\(\$\w+\))?$', a)
            if m:
                rel = (m.group(1), m.group(2))
                nargs.append('0' + (m.group(3) or ''))
            else:
                nargs.append(a)
        if op in ('jal', 'j', 'b') or op.startswith('b'):
            # branch target label or func
            pass
        nargs = [FMAP.get(x, x).replace('$', '') for x in nargs]
        nargs = [re.sub(r'\((\$\w+)\)', lambda mm: '(' + mm.group(1).replace('$', '') + ')', x) for x in nargs]
        if op in ('beqz', 'bnez', 'beqzl', 'bnezl'):
            op = {'beqz': 'beq', 'bnez': 'bne', 'beqzl': 'beql', 'bnezl': 'bnel'}[op]
            nargs = [nargs[0], 'zero', nargs[1]]
        if op == 'b':
            op = 'beq'; nargs = ['zero', 'zero', nargs[0]]
        insns.append((op, nargs, rel))
    return insns


def parse_ours(path, func):
    out = subprocess.run(["mips-linux-gnu-objdump", "-dr", "-M", "no-aliases", path],
                         capture_output=True, text=True).stdout
    lines = out.splitlines()
    insns = []
    inf = False
    labels = set()
    raw = []
    for l in lines:
        if re.match(r'^[0-9a-f]+ <' + re.escape(func) + '>:', l):
            inf = True
            continue
        if inf and re.match(r'^[0-9a-f]+ <', l) and '<BRANCH_LABEL' not in l and '<.L' not in l:
            break
        if not inf:
            continue
        m = re.match(r'\s+([0-9a-f]+):\s+[0-9a-f]{8}\s+(\S+)\s*(.*)$', l)
        if m:
            raw.append([int(m.group(1), 16), m.group(2), m.group(3), None])
            continue
        m = re.match(r'\s+[0-9a-f]+: R_MIPS_(HI16|LO16|26)\s+(\S+)', l)
        if m and raw:
            raw[-1][3] = (m.group(1), m.group(2))
    base = raw[0][0] if raw else 0
    # branch targets
    for off, op, args, rel in raw:
        if op.startswith('b') or op == 'j':
            t = args.split(',')[-1].strip().split()[0]
            try:
                labels.add(int(t, 16))
            except ValueError:
                pass
    for off, op, args, rel in raw:
        if off in labels:
            insns.append(('label', 'L%x' % off))
        a = [x.strip() for x in args.split(',')] if args else []
        a = [re.sub(r'<.*>', '', x).strip().replace('$', '') for x in a]
        r = None
        if rel:
            kind = {'HI16': 'hi', 'LO16': 'lo', '26': 'jal'}[rel[0]]
            r = (kind, rel[1])
        if op.startswith('b') or op == 'j':
            a[-1] = 'L' + a[-1]
        insns.append((op, a, r))
    return insns


def _add(x, k):
    if isinstance(x, int):
        return x + k
    if isinstance(x, tuple) and x[0] == 'rod':
        return ('rod', x[1] + k)
    return (x, k) if k else x


def is_branch(op):
    return op.startswith('b') or op in ('j', 'jr', 'jal', 'jalr')


def run(insns):
    regs = {'zero': 0}
    segs = []
    cur = []
    hi = {}

    def val(r):
        if r == 'zero':
            return 0
        return regs.get(r, ('in', r))

    def setr(r, v):
        if r != 'zero':
            regs[r] = v

    def memaddr(arg, rel):
        m = re.match(r'(-?\w+)\((\w+)\)', arg)
        off = int(m.group(1), 0)
        b = val(m.group(2))
        if rel and rel[0] == 'lo':
            a = symaddr(rel[1])
            bv = val(m.group(2))
            if not (isinstance(bv, tuple) and bv[0] == 'hi'):
                return ('JT',)
            if isinstance(a, tuple) and a[0] == 'rod':
                return ('ROD', int.from_bytes(OURROD[a[1] + off:a[1] + off + 4], 'big'))
            if isinstance(a, int) and a < 0x80010000:
                return ('ROD', rodword(a + off))
            return ('A', a + off if isinstance(a, int) else a)
        if isinstance(b, tuple) and b[0] == 'A':
            return ('A', b[1] + off) if isinstance(b[1], int) else ('A', (b[1], off))
        if isinstance(b, tuple) and b[0] == 'hi':
            return ('A?', b[1], off)
        return ('M', b, off)

    pending = None  # (event) to emit after delay slot
    i = 0
    n = len(insns)
    while i < n:
        ins = insns[i]
        if ins[0] == 'label':
            # join point: forget temporaries (not s-regs / sp)
            for k in list(regs):
                if not (k.startswith('s') or k in ('sp', 'fp', 'zero', 'ra')):
                    regs[k] = ('join', k)
            segs.append(cur); cur = []
            i += 1
            continue
        op, a, rel = ins
        ev = None
        if op == 'lui':
            if rel and rel[0] == 'hi':
                setr(a[0], ('hi', rel[1]))
            else:
                setr(a[0], int(a[1], 0) << 16)
        elif op in ('addiu', 'ori', 'addi') and len(a) == 3:
            s = val(a[1])
            if rel and rel[0] == 'lo':
                setr(a[0], ('A', _add(symaddr(rel[1]), int(a[2], 0))))
            elif isinstance(s, int):
                imm = int(a[2], 0)
                setr(a[0], (s + imm) & 0xFFFFFFFF if op != 'ori' else s | (imm & 0xFFFF))
            elif isinstance(s, tuple) and s[0] == 'A' and isinstance(s[1], int) and op == 'addiu':
                setr(a[0], ('A', s[1] + int(a[2], 0)))
            else:
                setr(a[0], (op, s, int(a[2], 0)))
        elif op in ('addu', 'or') and len(a) == 3 and a[2] == 'zero':
            setr(a[0], val(a[1]))
        elif op in ('sw', 'sh', 'sb', 'swc1', 'sdc1', 'swl', 'swr', 'sd'):
            ev = ('store', op, memaddr(a[1], rel), val(a[0]))
            cur.append(ev)
        elif op in ('lw', 'lh', 'lhu', 'lb', 'lbu', 'lwc1', 'ldc1', 'lwl', 'lwr', 'ld'):
            ad = memaddr(a[1], rel)
            if op in ('lwc1', 'ldc1'):
                setr(a[0], ('load', op, ad))
            else:
                setr(a[0], ('load', op, ad))
        elif op == 'jal':
            tgt = symaddr(rel[1]) if rel else symaddr(a[0])
            pending = ('call', tgt)
        elif op == 'jalr':
            pending = ('callr', val(a[-1]))
        elif is_branch(op):
            pending = ('br', op, tuple(val(x) for x in a[:-1]) if op not in ('j', 'jr', 'b') else ())
        elif op.startswith('c.'):
            setr('fcc', (op,) + tuple(val(x) for x in a))
        elif op in ('bc1t', 'bc1f', 'bc1tl', 'bc1fl'):
            pending = ('br', op, (val('fcc'),))
        elif op in ('mult', 'multu', 'div', 'divu'):
            aa = a[1:] if len(a) == 3 else a
            setr('hilo', (op,) + tuple(val(x) for x in aa))
        elif op in ('mflo', 'mfhi'):
            setr(a[0], (op, val('hilo')))
        elif op == 'mtc1':
            setr(a[1], val(a[0]))
        elif op == 'mfc1':
            setr(a[0], val(a[1]))
        elif op in ('break', 'nop', 'teq', 'tne'):
            pass
        else:
            # generic op
            if a:
                setr(a[0], (op,) + tuple(val(x) if not re.match(r'^-?(0x[0-9a-fA-F]+|\d+)$', x) else int(x, 0) for x in a[1:]))
        if pending is not None and is_branch(op):
            # execute delay slot
            i += 1
            if i < n and insns[i][0] != 'label':
                # process delay slot instruction by recursion trick: handle stores/sets inline
                dop, da, drel = insns[i]
                # simple approach: re-run single instruction
                sub = run_one(dop, da, drel, regs, val, setr, memaddr)
                if sub:
                    cur.append(sub)
            if pending[0] in ('call', 'callr'):
                pending = pending + (tuple(_h(val(r)) for r in ('a0', 'a1', 'a2', 'a3', 'f12', 'f14')),)
                for k in list(regs):
                    if k[0] in 'avt' and k not in ('at',) or k == 'at':
                        regs[k] = ('ret', str(pending[1]))
            cur.append(pending)
            segs.append(cur); cur = []
            pending = None
        i += 1
    segs.append(cur)
    return segs


def _h(v):
    return v


def run_one(op, a, rel, regs, val, setr, memaddr):
    if op in ('sw', 'sh', 'sb', 'swc1', 'sdc1'):
        return ('store', op, memaddr(a[1], rel), val(a[0]))
    if op == 'lui':
        setr(a[0], ('hi', rel[1]) if rel else int(a[1], 0) << 16)
    elif op in ('addiu', 'ori') and len(a) == 3:
        s = val(a[1])
        if rel and rel[0] == 'lo':
            setr(a[0], ('A', _add(symaddr(rel[1]), int(a[2], 0))))
        elif isinstance(s, int):
            imm = int(a[2], 0)
            setr(a[0], (s + imm) & 0xFFFFFFFF if op == 'addiu' else s | (imm & 0xFFFF))
        else:
            setr(a[0], (op, s, int(a[2], 0)))
    elif op in ('addu', 'or') and len(a) == 3 and a[2] == 'zero':
        setr(a[0], val(a[1]))
    elif op in ('lw', 'lh', 'lhu', 'lb', 'lbu', 'lwc1'):
        setr(a[0], ('load', op, memaddr(a[1], rel)))
    elif op in ('nop', 'break'):
        pass
    elif op == 'mtc1':
        setr(a[1], val(a[0]))
    elif op == 'mfc1':
        setr(a[0], val(a[1]))
    elif op.startswith('c.'):
        setr('fcc', (op,) + tuple(val(x) for x in a))
    elif op in ('mult', 'multu', 'div', 'divu'):
        aa = a[1:] if len(a) == 3 else a
        setr('hilo', (op,) + tuple(val(x) for x in aa))
    elif op in ('mflo', 'mfhi'):
        setr(a[0], (op, val('hilo')))
    elif a:
        setr(a[0], (op,) + tuple(val(x) if not re.match(r'^-?(0x[0-9a-fA-F]+|\d+)$', x) else int(x, 0) for x in a[1:]))
    return None


def canon(v):
    s = repr(v)
    s = re.sub(r"\('join', '\w+'\)", 'J', s)
    s = re.sub(r"\('in', '\w+'\)", 'IN', s)
    s = re.sub(r"\('f', '\$?\w+'\)", 'F', s)
    s = re.sub(r"\('ret', '[^']*'\)", 'RET', s)
    s = re.sub(r"\('addiu', IN, -\d+\)", 'SP', s)
    s = re.sub(r"\('rod', 0\)", 'ROD', s)
    return s


import os
NARGS = {}
for kv in os.environ.get('NARGS', '').split(','):
    if '=' in kv:
        k, v = kv.split('='); NARGS[k] = int(v)
DEFN = int(os.environ.get('DEFN', '4'))


def trim(e):
    if e[0] in ('call', 'callr') and len(e) > 2:
        t = e[1]
        name = t if isinstance(t, str) else next((k for k, v in syms.items() if v == t and not k.endswith('NON_MATCHING')), t)
        n = NARGS.get(name, DEFN) if isinstance(name, str) else DEFN
        return (e[0], name, e[2][:n])
    return e


def segsig(seg):
    return tuple(sorted(canon(trim(e)) for e in seg))


import tempfile
_tf = tempfile.mktemp(dir=os.path.dirname(os.path.abspath(__file__)))
subprocess.run(["mips-linux-gnu-objcopy", "-O", "binary", "-j", ".rodata", ours_o, _tf])
OURROD = open(_tf, 'rb').read()
os.unlink(_tf)
rom = run(parse_rom(rom_s))
ours = run(parse_ours(ours_o, func))
rom = [s for s in rom if s]
ours = [s for s in ours if s]
rs = [segsig(s) for s in rom]
os_ = [segsig(s) for s in ours]
sm = difflib.SequenceMatcher(None, os_, rs, autojunk=False)
nd = 0
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        continue
    nd += 1
    a = collections.Counter(e for s in os_[i1:i2] for e in s)
    b = collections.Counter(e for s in rs[j1:j2] for e in s)
    print('=== %s ours segs %d-%d rom segs %d-%d' % (tag, i1, i2, j1, j2))
    for e in sorted((a - b).elements()):
        print('  ours-only', e)
    for e in sorted((b - a).elements()):
        print('  rom-only ', e)
print('segments ours %d rom %d, differing hunks %d' % (len(os_), len(rs), nd))
