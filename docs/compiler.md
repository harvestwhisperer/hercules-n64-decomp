# Compiler identification

**Result: SN Systems `cc1n64` "GNU C 2.7.2.SN32.3.7 Build 0001", `-O2 -G0`, assembled by SN `asn64`.**
Confirmed on retail US game code; p1999 code is byte-identical apart from asset IDs, so the
same toolchain applies there. p2000 has not been probed separately yet (its functions are
shifted; probe once cross-version function mapping exists).

| Toolchain | Leaf float probes (3) | Non-leaf probes (3) |
|---|---|---|
| **SN 2.7.2 Build 0001 + Psy-Q ASN64 2.56** | 3/3 | 3/3 |
| SN 2.7.2 Build 0001 + `modern-asn64.py` → GNU as | 3/3 | 3/3 |
| SN 2.8.1 BUILD 4.0.0010 + SN ASN64 2.78 | 2/3 (`mtc1` scheduled first) | 0/3 (fills `jr $ra` slot) |
| KMC GCC 2.7.2 + KMC as 2.6 | 1/3 (`li.s` → `lui/mtc1`) | 0/3 |
| egcs 1.1.1 + GNU as | 0/3 | 0/3 |

**Game code is built with `-fno-builtin`**: 33 functions outside `src/game/math/vecmath` call the
game's own `fabsf` (`jal`), and no game code has `abs.s`, which GCC's builtin `fabsf` would
inline wherever a prototype is visible. Yet all 45 `sqrtf` calls are the builtin's expansion
(`sqrt.s`, with a `sqrtf` call only for NaN), so the game mapped `sqrtf` to `__builtin_sqrtf`
(`include/common.h`). The libraries (zlib, libmus) match with builtins on.

**Matching patterns seen so far** (details in `research/decomp/*.md`; recipes from the review of
the non-matching functions are in `docs/nonmatching.md`):
- many loops are not rotated: a test at the top and a `j` back is written `while (TRUE) { ...; if (...) break; ... }`
  or with `goto`; only `bgtzl`-style loops come from a plain `while`/`for`;
- an empty 8-byte stack frame comes from an unused `s32 unused[2]` local;
- callers never zero-extend a returned 16-bit angle: such functions return `s32` (with a `(u16)`
  cast inside), as if the callers saw no prototype or an `int` one;
- declaration order of locals and the order of independent stores (e.g. struct field inits)
  decide register allocation and delay-slot filling;
- a constant written as one expression (`x * 3.1415927f / 32768.0f / 2.0f`) differs from the
  same steps in separate statements;
- cartridge addresses are `CART(<segment>_ROM_START)` from splat's segment symbols, and sizes use
  the segment's own `_ROM_END` (one source for every version).
- `x >= a && x < b` is folded into one unsigned range test, which the ROM never has: write
  `(x >= a ? x < b : FALSE)` (`IN_RANGE` in `include/macros.h`) or nested `if`s;
- `const char *` parameters let the compiler reuse `*p` loads; the game's prototypes use `char *`
  (`fatal_error`);
- in `a = b = c;` the store to `b` comes first; `return x++;` keeps the new value in `$v1`;
- a global's address kept in `$sN` across a call, or a float argument loaded with `lw`, means the
  global is an array element or struct member;
- a call whose argument differs by branch (cross-jumped in the ROM) is two calls in an if/else;
- `compare_func.py` masks relocations, so a wrong order of stores to different globals passes it:
  only the full build catches that.
- compare trees: an `||` of simple comparisons is folded into `or`, and a `switch` or `||` over
  0/1/2/3 into a range test; the ROM's trees come from a `switch` with case lists (`case 0x2E ...
  0x30: case 0x32:`) or from an `if`/`else if` chain, so try both. Float ranges are written
  `!(t < lo) && t < hi` (`t >= lo` gives `c.le`); `x < hi ? x >= lo : FALSE` keeps the upper bound
  first;
- `slt $reg, $x` with the limit in a register (not `slti`) means the limit was a variable;
- a function that sets no `$a0` before a call passes its own first argument on: `f(s32 x) { g(x); }`;
- `blez` before a loop and `bnez` at its end come from `if (n > 0) do { ... } while (--n != 0);`;
- a global read as an array element (`gContPressed[0]`, `extern s32 gContPressed[4]`) schedules
  differently from a scalar: when one global's loads move across stores through pointers, try
  declaring it as an array;
- struct parameters (`Vec3f *a`, then `a->x`) let gcc assume a load through them cannot alias a
  scalar global, which moves global stores into FP-compare delay slots (`src/game/world/geometry`);
- declaring a local in the inner block that uses it changes its stack slot; one temporary per
  normalisation, and `t = a - b; t = a / t;` rather than `a / (a - b)`, follow the ROM's spills;
- `angle = atan2s(...) & 0xFFFF;` as its own statement before using `angle + 0x8000`;
- a 15-byte `lw lw lw lh lb` copy is `__builtin_memcpy(dst, "hercdatafile44", 15)` with a
  4-aligned destination (game code is `-fno-builtin`, so the original named the builtin).
- a `switch` whose cases 1–4 share the `default` body still lists them as case labels, or the
  jump table disappears;
- a global stored as an array element (`gIconTable[13] = 0`, `X[0] = obj`) keeps its place among
  stores through pointers; as a scalar it is scheduled differently;
- code repeated in every branch (a shared "moved → sfx" tail, a ground snap) is merged by the
  compiler into the ROM's single tail: write it in each branch;
- choosing between two calls from two tests: `if (c ? !f() : g()) call(A); else call(B);`
  (`x = c ? a : b` compiles to set-on-condition instructions);
- operand order picks the saved registers: `limit > f()` and `f() < limit` allocate
  `$s0`/`$s1` differently;
- a clamp is `x < 0 ? 0 : (x > 255 ? 255 : x)`, not an `if`/`else if` chain;
- `a = obj->unk_8; a *= 3.1415927f / 32768.0;` gives the ROM's float → double → float angle
  scaling;
- unused locals (`Vec3f`, `char unused[32]`) reproduce gaps in the ROM's stack frame.
- `ABS(x)` (`x >= 0 ? x : -x`) is the `bgez; move; subu` abs; `if (d < 0) d = -d` gives `bltzl`;
- `x == -1 || x == -2` compiles to the ROM's unsigned range test; `(w & 0xFFFF) > 0` to
  `lhu` + `bgtz`;
- an argument that differs per branch around one call is two calls in the source; a parameter
  copied into a local (`fx = ground`) can fix the prologue order.
- jump-table values that the ROM sends to the epilogue (or the end of the `switch`) are explicit
  empty `case` labels; without them the table starts higher or shrinks, and only the full build
  notices (relocations are masked);
- a compare tree `== 0x1A; < 0x1B; == 0x19` is a three-case `switch` with two empty cases; GNU
  case ranges (`case 1 ... 4:`) reproduce range trees;
- `x - (flag != 0)` is turned into branches unless the comparison is its own variable first;
- `width + 1` as a variable divisor gives `div`, a constant gives a reciprocal multiply;
- `*(table[i] + j)` reproduces the ROM's address order for struct copies where `table[i][j]` does
  not;
- a local `debug = 0` before a loop keeps in-loop `DebugPrintf` calls as dead code while prints
  before the loop are folded away (their strings stay unreferenced in `.rodata`).
- `bltzl $v; negu $v, $v` in place is gcc's `abssi2`, scheduled as one unit: write `x = ABS(x)`;
  `if (x < 0) x = -x` is a real branch (`Carried_Update`);
- a non-void function that falls off its end keeps `$v0` live at the exit, which stops a
  `li $v0` from filling a delay slot (`Iolaus_Actions` is `s32` with no return);
- gcc does not rebalance a two-node case list (`case 1 ... 10:` / `case 11:`): the range becomes
  the root; the ROM's `< 11`, `> 0`, `== 11` tree needed explicit gotos (`Iolaus_Update`);
- `if (a == 0 && b == 0 && c == 0) {...} else { x = 0; }` gives three `bnel` with the store in each
  delay slot; nested `if`s give branches where `&&` gives set-on-condition;
- identical local array initializers are pooled once per file: a function in C whose partner is
  still `INCLUDE_ASM` grows `.rodata` by the duplicate (`FrontEnd_LanguageMenuUpdate`);
- `a = b = 0.0f` gives `mtc1 $zero` and two `swc1`; a load stored before a function-pointer
  store is scheduled first.
- `compare_func.py` adds `-fno-builtin` only for files under `src/`: scratch copies elsewhere need
  `--opt="-O2 -fno-builtin"`.

`include/include_asm.h` wraps every `INCLUDE_ASM`/`INCLUDE_RODATA` in `.pushsection`/`.popsection`:
cc1n64 only emits a section directive when its own idea of the current section changes, so a forced
`.text` after an include would put the next string literal in `.text` when the last thing the
compiler emitted was `.rodata` data.

`-O1` fails 5/6; `-O2`, `-O3` and `-O2 -g` all match. `-O2` is the baseline; `-O3` differs only
where it would inline, so watch for that if a TU's small static functions are missing.

Reproduce (after `tools/setup/setup_sn.sh` and `make VERSION=us`):

```
tools/compare_func.py -t sn272 research/compiler/probe_float.c   Mtx3_Identity Vec3_Dot Vec3_Scale
tools/compare_func.py -t sn272 research/compiler/probe_nonleaf.c Game_Init ModelActor_Destroy WarpFx_Create
```

## Evidence from the ROM before probing

- **GCC-family codegen**: moves are `addu rd, rs, $zero` (9,739 in game text, zero `or` moves);
  branch-likely used; `break 6`/`break 7` division traps.
- **Assembler is asn64, not GNU as**: 1,012 float constants whose low 16 bits are zero (`1.0f`,
  `100.0f`, …) are loaded with `lui $at / lwc1 %lo` from per-TU `.rodata`; there are no `lui/mtc1`
  float materializations. GNU as expands `li.s` inline; asn64 pools it into `.rodata`.
- **Not egcs-era SN**: across all `.text`, 1,069 `jr $ra` delay slots are `nop` and 233 hold the
  stack restore; only 14 of those 233 are in game code (the rest are libultra). egcs and SN 2.8.1
  put the stack restore in the slot.
- **libsn**: `host_lock` (`x = getSR(); setSR(x & ~1); return x & 1;`, first function of
  `lib/libsn/src/host_io`) is SN host-I/O code. The whole object is libsn, and so is the hand-written run
  after it, `lib/libsn/src/host_exc.s`. `host_io` is C compiled like the
  game (all 25 functions match; `research/decomp/host_io.md`); `host_exc.s` is the SN monitor's
  exception layer (vector hooks, context save/restore, `break 1` service calls), commented in place.
- `-G0`: only 3 `$gp`-relative accesses in all of game text.
- Source paths in strings: `D:/Dev/Hercules/MEMORY.c`, `MATRIX.c`, `RESOURCE.c` (Windows-hosted build).

## Libraries (not compiled by us)

- **libgultra 2.0I** — the GCC-built libultra (`ultra64 identify --align 4 --min-size 8`; 148/149
  objects agree on 2.0I `libgultra.a`; the outlier is the tail of 2.0I `mtxcatf.o`).
  rmon/kdebugserver are linked in. The build links the members of the 2.0I `libgultra.a` that
  decompals/ultralib builds from source (the `ultralib` submodule, `MODERN_LD=1`, no original
  archive needed): all 163 objects (158 with code, 5 data-only) equal the ROM in every version
  outside relocated fields, and the link layout puts every referenced symbol at its ROM address
  (`tools/ultralib.py check`). Only the commons need help: the SN linker placed each in the first
  object that declares it, but in its own order, at most 8-aligned and once overlapping
  (`__osProfileListEnd` inside `__osBaseTimer`), so the build defines them at their atlas addresses.
- **libgcc** 64-bit division at the end of `.text`: `__udivdi3`, `__udivmoddi4` and `__clz_tab`,
  the `L_udivdi3` member of GCC 2.7.2's `libgcc2.c`. **Compiled from source like the game**
  (`lib/gcc/src/libgcc.c`) with `-fno-inline`, which leaves the `static inline __udivmoddi4` as a
  separate function after `__udivdi3`, and with the `umul_ppmm` whose asm string holds the
  `mflo`/`mfhi` (the 2.7.2 `longlong.h` form with `=l`/`=h` outputs schedules them apart).
- **zlib 1.0.8** inflate side (string `inflate 1.0.8 Copyright 1995-1998 Mark Adler`), linked after
  libmus: `uncompr`, `inflate`, `adler32`, `infblock`, `infcodes`, `inftrees`, `infutil`, `inffast`, `zutil`.
  **Compiled from source like the game**: zlib 1.0.8 plus ten calls to the game's
  `zlib_YieldHook` (`research/zlib/hercules-vs-1.0.8.patch`) reproduces all nine objects
  (`.text` word for word, `.rodata`/`.data` sizes exact). The hook is called at the top of the
  state loops of `inflate`, `inflate_blocks` and `inflate_codes`, before each `inflate_trees_*`
  / `inflate_codes_free` call in `inflate_blocks`, and per new sub-table in `huft_build`; it
  yields the thread while a flag is set, so decompression does not starve other threads.
  `lib/zlib/src` is that source (patched; `lib/zlib/README.md`), built as real C.
- **libmus** (`lib/libmus/*`): seven objects in the order of libmus 3.14's `libgmus.a`: `player`, `player_fx`, `aud_dma`, `aud_sched`, `aud_thread`,
  `aud_samples`, `lib_memory`; all 135 functions named from it (status `lib`). Banks are
  "N64 PtrTablesV2". The `F*` names are confirmed by the command `jumptable` (45 slots, same
  order as the 3.14 source); `player_fx`'s parameter tables are byte-identical to 3.14.
  **Hercules compiled libmus from source with the game's own compiler and flags** (SN cc1n64
  2.7.2, `-O2 -G0`): the 3.14 source, minus three changes dated in its comments, reproduces all
  seven objects' `.text` word for word (`tools/setup/setup_libmus.py` reverts them;
  `tools/src_check.py libmus`). `lib/libmus/src` is that source (patched; `lib/libmus/README.md`),
  built as real C with `-D_OLD_AUDIO_LIBRARY` (libultra 2.0I's `init_lpfilter`).
  So Hercules' libmus predates 98.12.15 (rest velocities in `__MusIntGetNewNote`), 99.01.12
  ("v3.13", `keep_count` in `__MusIntDmaSample`) and 99.01.29 (`env_count` check in
  `__MusIntProcessEnvelope`). The 3.14 archive differs more because it was built with `-O3`
  (it inlines `Fdefa`, `__MusIntFifoProcess` and others). With the indexed-load expansion below, all seven match exactly.

## Toolchain files

`tools/setup/setup_sn.sh` installs (gitignored) into `tools/sn/`:

| Path | Contents |
|---|---|
| `gcc-2.7.2-sn0001/` | `cc1n64.exe` 2.7.2.SN32.3.7 Build 0001, `asn64.exe` (Psy-Q ASN64 2.56) |
| `gcc-2.8.1-sn/` | `cc1n64.exe` 2.8.1 SN32 BUILD 4.0.0010, `asn64.exe` (SN ASN64 2.78); comparison only |
| `psyq-obj-parser` | SN object → ELF, for the real-asn64 path |
| `tools/modern-asn64/` | asn64 emulator in front of GNU as ([RocketRet/modern-asn64](https://github.com/RocketRet/modern-asn64), public domain, as adapted by [paperboy-n64](https://github.com/marijnvdwerf/paperboy-n64); committed and extended) |

The `.exe` files run under `wibo`.

## Build pipeline for C (step 7, not wired yet)

`cpp` → `wibo cc1n64.exe -quiet -O2 -G0` → `modern-asn64.py mips-linux-gnu-as -EB -march=vr4300 -G0`.
The real asn64 cannot read splat's GNU-syntax `INCLUDE_ASM` bodies, so mixed C/asm TUs must
go through `modern-asn64.py`. `compare_func.py` uses the same path by
default; `--as asn64` runs the real Psy-Q ASN64 2.56, which is close but not the game's exact
assembler: it splits `s.d $f20` (a callee-saved FP register pair) into two `swc1`, while the ROM
has one `sdc1`, as GNU as emits (`src/game/math/matrix`).

**asn64 expansions added to `modern-asn64.py`**: an indexed load from a symbol (`lw $4,sym($2)`)
is built in `$at` (`lui $at,%hi(sym); addu $at,$at,$2; lw $4,%lo(sym)($at)`); GNU as would use
the destination register. Found in libmus `ChangeCustomEffect` (`EffectList[type]`); any C that
indexes a global array needs it. `multu` gets the same treatment as `mult` (HI/LO hazard `nop`s
after `mfhi`/`mflo`, no `multu` in a delay slot): found in zlib `adler32` (`% 65521` by
reciprocal multiply).

When cc1n64 puts a label between a float compare and its `bc1*` (no `#nop` comment, the branch
opening a `.set noreorder` block), asn64 still emits the hazard `nop` before the branch, after
the label; `modern-asn64.py` does the same (`Obj_CollideWalls`).

In `mfhi; mul.s; mult`, the one `nop` that asn64 puts before the `mult` covers both the HI/LO
hazard and the `mul.s`/`mult` separation (`mfhi; mul.s; nop; mult`); `modern-asn64.py` no longer
adds a second one (`ParticleGen_UpdateSmoke`).

A load or store of a symbol (`lw $2,gContStickY`) expands to `lui` + the access, so it counts as
two instructions in the HI/LO hazard countdown after `mflo`/`mfhi`; counting it as one, as
`modern-asn64.py` did, inserted a `nop` that asn64 does not (`Serena_Update`).

**`.bss`**: cc1n64 emits a global without initializer as `.comm` and a static as `.lcomm`.
`modern-asn64.py` turns both into the object's `.bss`: the statics in order (local symbols), then
the commons, each aligned by its size: 8 when larger than 4 bytes, else 4 or 2 when the size is
a multiple of it (`comm_align`). That is the ROM's layout per object (libmus: all seven objects'
`.bss` fit exactly; every common of all four versions already sits at that alignment), so a C
TU can take its `.bss` from its own object. The alignment matters once the layout moves (`dev`):
a 4-byte common after a 2-byte one would otherwise land on a 2-byte boundary, and its `lw`/`sw`
raises an address error on hardware (and in ares and Project64; mupen64plus's recompiler ignores
it). A common declared in several C files would be defined in each; declare it `extern` outside
its owner.

Order: cc1n64 writes the `.lcomm`/`.comm` lines at the end of the file, in order of each
variable's **first declaration** (an `extern` in a header counts), not of its definition. So a
TU's `.bss` definitions go before the TU headers that declare some of them (`tools/data_c.py`
puts them there with a one-line comment). Statics come first in the object whatever the order,
so a label after the first common in the ROM cannot be static. An unused static tentative
definition is still emitted.

Initialized data is emitted at its definition, in file order; `= 0` stays in `.data`. Strings
in an initializer are deferred until after the variable and come out in reverse order of first
use (identical ones merged): a variable whose strings sit at a given place in `.rodata` must be
defined there, between the functions around it. An unused `static const` is still emitted at its
definition. A read of a `const` array element whose initializer is visible is folded to the
constant, so data read by code with a load is not visible at that point (`trigger.c`'s forward
`static const char D_80004FB0[16];`). Arrays, structs and unions are at least word-aligned.

cc1n64's `.rdata` (read-only data, including pooled float constants) is emitted as `.rodata`:
GNU as allocates only that name.

`tools/src_check.py libmus|zlib` compiles a library's original source plus our patch with this
pipeline and compares every object with the ROM; a new asn64 difference shows up there first.

Splat disassembles with its `GCC` preset, not `SN64`: the SN64 preset emits asn64 syntax
(numeric registers, two-operand `div`) that GNU as silently expands differently.
