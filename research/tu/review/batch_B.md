# TU cut review: batch B

TUs: tu_18AA0, tu_1B7A0, tu_1D580, tu_1DB90. Evidence: `research/tu/review/<tu>.txt`, m2c on
`asm/us/nonmatchings/src/game/<tu>/`, `research/tu/owners.tsv`, `asm/us/data/main.{rodata,data,bss}.s`.

**Result: three new cuts.** `boot` (high), `sign` (high), `SiLock_Init` (high).
tu_1D580 stays one object.

One kind of evidence shows up at all three cuts. The last `.data` item of the earlier group is a
single `s32`, accessed only with `lw`/`sw`. It is followed by 12 zero bytes up to a 16-aligned
address, and the later group's `.data` starts there. Inside one object, an `s32` would not be
followed by 12 bytes of padding. The certain boundaries tu_1B7A0|tu_1D580|tu_1DB90|tu_1F3B0 show
the same pattern (`D_800ADFD0` table, `sHeapBytesUsed`, then the next object at a 16-aligned address).

---

## src/game/world/object

Purpose: two objects.
1. A pool allocator for game objects: slots of 0x198 bytes in `.bss` `sObjPool`, with the
   pool bounds `gObjPoolStart`/`gObjPoolEnd`/`sObjPoolLast` and the live count `gObjCount`. Its
   strings are `find_hole:` and `find_hole_after:`.
2. The game's main object: `boot`, `idle`, PRE-NMI and main threads, the per-frame main loop,
   frame timing and perspective setup, the fatal-error screen printer and VI setup.

```
src/game/world/object Obj_NoOp candidate pad; object pool (0x198-byte slots), find_hole strings
src/game/core/main boot candidate rodata; boot/idle/main threads and main loop (entry stub calls boot)
```

### Cut at boot → `src/game/core/main`: **high**
Of the two candidates the earlier `.rodata` analysis left open, boot starts the TU and
Obj_DestroyOutsideRange does not.
- **`.rodata` (this is what forces a cut somewhere in the range).** `D_80001034` is `.float 256`
  (used by `Obj_Create`), followed by 8 zero bytes up to `0x80001040`. `D_80001040`
  (`.float 1`, used by `prenmi_proc`) needs only 4-byte alignment. So an object starts at
  `.rodata` `0x80001040`, and the `.text` cut must lie after `Obj_Create` and at or before
  `prenmi_proc`. Only Obj_DestroyOutsideRange and boot are `ro ok` in that range.
- **Why not Obj_DestroyOutsideRange.** Obj_DestroyType, 80018580, 8001860C, 800186BC and 80018728 all walk the
  same 0x198-byte pool between `gObjPoolStart` and `gObjPoolEnd`. They call the slot destructor at
  `+0x174` or search slots by type, with 0xF423F as the wildcard. Obj_DestroyOutsideRange is "call the
  destructor of every object whose type is outside [a,b]", which is the same family. Cutting
  there would split the pool API in the middle.
- **Why boot.** It is the `boot()` entry called by the entry stub
  (`jal 0x80018850`). It calls `osInitialize`, reads 16 words of PI I/O at 0xFFB000 and starts
  the idle thread `idle`. From here on, nothing touches the pool globals except as an
  external caller. The pool group calls nothing in the main group except `DebugPrintf`/`fatal_error`
  (the debug and fatal printers, used from 18 TUs).
- **`.data`.** The pool data is `sObjPoolLimit..sObjPoolLast`. `sObjPoolLast` is a plain word (only `lw`),
  then come 12 zero bytes, and `0x800A88B0` holds `DF000000 00000000` (gSPEndDisplayList). That
  is the first of the display lists (`D_800A8D48..sRdpInitDL`) used by the frame code
  `Gfx_BeginFrame`. So a new object's `.data` starts at `0x800A88B0`.

### Rejected `ro ok` candidates
- `Obj_ResetPool`, `find_hole`, `find_hole_after`: pool reset, `find_hole` and `find_hole_after`.
  They use the same pool globals and `.data` as the rest of the pool group.
- `Frame_Advance` (end of frame: timing, frame-rate scale `gDeltaTime`, then calls
  `Gfx_EndFrame`/`Gfx_BeginFrame`/`Gfx_LoadProjection`): called only by the main loop `Game_Update`.
  The `.data` contradicts a cut here. `sRestartRequested` (main loop flag, `mainproc`) and
  `sAreaChangeStep` (`Area_ChangeStep`) sit between `gDisplayListIndex` and `gFramebufferIndex`/`sFrameMsCapped`, which
  the post-80019910 functions use. With a cut, the earlier object's data would follow the later
  object's data.
- `Game_Reset`, `func_8001AA30`: called only by `mainproc` (the reset branch of the main
  loop), so they are static-style helpers of the main object. `Game_Reset`'s `.data`
  neighbourhood (`sViewports`) is not 16-aligned either.
- `ScreenShake` (screen shake: random offsets into `D_800A9570/72`): `Viewport_Reset` (VI init)
  and `ScreenShake_End` (called only by the main loop) write the same `D_800A9570/72`. Also, `.data`
  `D_800A9580..gLight2`, used by `Gfx_BeginFrame`/`Gfx_SetupView` earlier in the object,
  lies after `D_800A9570`.
- Not `ro ok`, but noted: `Mempak_RunCommand` (`bad mempak command id`) and `Time_ElapsedMs` are
  `ro ALIGN`.

### Note on existing data
`D_800A88B8` (0x490 bytes of zero, referenced only by tu_13540 `RenderState_Set`) is inside the new
main object's `.data` run. The likely explanation is a global defined in main and used extern
from tu_13540, so the owner "conflict" in `owners.tsv` is expected and not a boundary problem.

### Names (suggestions)
- `find_hole` → `find_hole`: own message prefix `find_hole:no more OBJECTS\n`. It scans
  for a free 0x198-byte slot and grows the high-water mark.
- `find_hole_after` → `find_hole_after`: own message prefix `find_hole_after:no more OBJECTS\n`.
- `boot` → `boot`, `idle` → `idle`: the SDK `boot()`/`idle()` pattern. boot
  calls `osInitialize` and starts the idle thread (id 1). idle calls `osCreatePiManager`, starts
  the main thread (id 3, `mainproc`) and the PRE-NMI thread, then `osSetThreadPri(0,0)` and
  loops forever. The entry stub calls boot.
- `mainproc` → `mainproc` (or `game_main`): the main thread body. It runs init (VI mode,
  `Rsc_LoadIndex` RSC init, the "CODE TOO BIG" check of `_end` against 0x801DA800), then the
  `Game_Update` loop forever.
- `prenmi_proc` → `prenmi_proc`: waits on event 0xE (`OS_EVENT_PRENMI`), stops the rumble on
  4 channels (`Rumble_StopNow`), calls tu_24270 `Audio_MuteSfxNow`/`Audio_StopSongNow` three times each, then `osViBlack`.
- `fatal_error` → `fatal_error` (printf-like): it formats `%d/%x/%s/%c` into a buffer, prints
  through `DebugPrintf` with `"\n\n%s\n\n"`, draws the text for 3 frames and hangs.
  `DebugPrintf` is an empty printf-style debug stub (fmt plus varargs), called from 5 other TUs.
- File name: `src/game/core/main` would fit the content, but no `__FILE__` string supports it. Keep
  `tu_19450`.

---

## src/game/core/resource

Purpose: two objects.
1. RESOURCE.c (`__FILE__` `D:/Dev/Hercules/RESOURCE.c` at line 0x14B in `rsc_get_data`). This is
   the resource table `gResources` (0x8B6 entries of 12 bytes: data, size, allocation tag), the
   allocation tag `gAllocTag`, and texture/sector slot tables (`gModelSlotDL`, `gModelSlotRsc`,
   0x267 entries) with RSP-version and sector checks.
2. A small integer and float math library: sign, random-in-range, atan/atan2, abs, tan,
   fixed-point s16 rotation matrices, sins/coss wrappers and a table atan2.

```
src/game/core/resource ModelSlots_Clear candidate pad; RESOURCE.c __FILE__ (rsc_get_data); resource table and texture slots
src/game/math/mathutil sign candidate data pad; math helpers (sign, guRandom range, atan2, sin/cos, rot matrices)
```
(The first line is the existing `tu_1B7A0` entry. Renaming it to `src/game/core/resource` is a
`tu-rename` for the coordinator; keep `tu_1B7A0` if you prefer.)

### Cut at sign → `src/game/math/mathutil`: **high**
- **Purpose and call graph.** Everything before this point handles resource tables. It calls
  RSC loading (`Rsc_Read`/`Rsc_GetSize`), malloc and `fatal_error`. From `sign`
  on, the functions are pure math: `sign(x)`, `guRandom() % (hi-lo) + lo`, `guRandom`, a
  30-constant polynomial atan (`atanf`), atan2f (`atan2f`), atan2 to a u16 angle,
  abs, `tanf` = sinf/cosf, s16 3x3 rotation about X/Y/Z, identity matrix, `sins`/`coss`
  wrappers, x·cos>>15 and x·sin>>15, and table atan2. Their only callees are each other and
  libultra math (`sqrtf`, `sinf`, `cosf`, `sins`, `coss`, `guRandom`). The two groups never call
  each other.
- **`.data`.** `gAllocTag` is the last resource item: a plain `s32` allocation tag, `lw`/`sw`
  only. It is followed by 12 zero bytes, and the math data starts at the 16-aligned
  `0x800ADED0` (`sPi` = π, then the atan table `sTanTable..D_800ADFD4`).
- **`.rodata`** is consistent: the resource strings end at `0x80001359`, and the math constants
  start at the 16-aligned `0x80001360`. That spot also falls on a `.double` alignment, so it
  proves nothing on its own.
- `RandRange` (random range), the obvious first math function, is `no`. The cut can only be
  at `sign`, which is itself math (`sign`) and is called from tu_63160/tu_72FD0.

### Rejected `ro ok` candidates
- `Resource_LoadModel`, `Resource_Init`, `Resource_GetSize`, `func_8001AFE0`, `func_8001B010`: all of
  them use the same resource table `gResources/F4/F8` or the slot tables `gModelSlotDL/gModelSlotRsc`
  as their neighbours. `ModelSlots_Clear` (the TU start) clears exactly the slot tables that
  `ModelSlot_Load` uses. The `.data` order (`gSkaSlots` used by AC0C, `D_800ADEB8/BC` used by
  AFE0/B038, `gAllocTag` used by ACF4/AD8C) also interleaves across these candidates.
- `TexBank_Set`: sets `gTexBank` from `rsc_get_data` and adds the size to `gTexBankBytes`.
  Those `.bss` items sit inside the slot-table run (`gModelSlotTriCount`, `gModelBytes` used by
  `ModelSlot_Load`), so it belongs to the same object.
- `func_8001C280`, `func_8001C2A0`, `isqrt`, `Mtx3i_RotateZ`, `Mtx3i_Identity`,
  `func_8001C6C0`: all lie between the users of `sPi` (BCC8/C000/C164) and the user of
  `sTanTable` (`iatan`). `sTanTable` is not 16-aligned, so no object can start between
  them. Also, X/Y/Z rotations C1F4/C314/C3A0 are a matching set that share C42C/C69C/C6C0.

### Names (suggestions)
- `rsc_get_data`: get the data pointer of a resource (`NULL guid(%d) %s %d` with `__FILE__`,
  line 331). A guid-based name such as `rsc_get_data` would fit; the evidence is the message plus
  its behaviour.
- `SetAllocTag`/`GetAllocTag`: set/get the allocation tag `gAllocTag`. It is stored in the
  heap block header by tu_1D580 (`Heap_Alloc`) and in the resource table.
- `sign` → `sign`, `abs` → `abs` (static, used only by `iatan2`),
  `tanf` → `tanf`, `atan2f` → `atan2f` (quadrant fix-up with π `sPi`). All
  are behaviour-based. Keep the placeholders if behaviour alone is not enough evidence.
- New TU file name: no `__FILE__` string. Something like `src/game/math/mathutil` would fit, but keep
  `tu_1C7E0`.

---

## src/game/core/heap

Purpose: the game heap, a first-fit allocator over `_end..0x803FFFF0` with 8-byte headers
`{size|free, tag}`. It has free, free-bytes and largest-free statistics, `calloc`, `malloc`, the
core allocator (`OUT OF MEMORY !!!`), heap init with a reserved hole at 0x801B5000, free-by-tag,
coalesce, shrink (`OLD LENGTH TOO SMALL`) and a block-count walk. Globals: `.bss`
`sHeapEnd..sHeapLargestBlock`, `.data` `sHeapInitialized/E4`.

```
src/game/core/heap free candidate pad; heap allocator (malloc/calloc/free strings, zlib zcalloc/zcfree callers)
```

### Rejected `ro ok` candidates
- `calloc` (calloc), `Heap_Init` (heap init), `Heap_Reserve` (reserve block),
  `Heap_Check` (heap walk): every one walks or edits the same block list `sHeapStart` with
  the same header format. CCA0 and CD20 are called only by `Heap_Alloc`, and CCA0 calls
  CD20, so they are helpers of this object. No cut.

### Names (suggestions)
- `malloc` → `malloc`: strings `unaligned malloc !!!` and `zero malloc !!!`.
- `calloc` → `calloc`: strings `unaligned calloc !!!` and `zero calloc !!!`. In zlib 1.0.8
  `zutil.c`, `zcalloc(opaque, items, size)` returns `calloc(items, size)`, and here
  `lib/zlib/src/zutil` `zcalloc` calls calloc.
- `free` → `free`: zlib `zcfree(opaque, ptr)` is `free(ptr)`, and `zcfree` calls
  it. The behaviour matches too (marks the block free and coalesces).
- `Heap_Alloc`: the internal allocator; `Heap_Shrink`: shrink a block in place ("OLD LENGTH
  TOO SMALL"); `Heap_FreeTag`: free every block with a given tag. Placeholders unless you
  want behaviour names.

---

## src/game/core/rsc

Purpose: two objects.
1. The `.RSC` archive loader. It byte-swaps the little-endian header (`Rsc_Swap32` bswap32,
   `Rsc_Swap16` bswap16), reads the entry count at cart `0xB00BCBC0` (`Too many files in .RSC`),
   loads one resource with PI DMA plus `uncompress` (`Rsc_Read`) and returns a resource size
   (`Rsc_GetSize`). `.bss` `sRscCount/94`, `.data` flag `sRscIndexLoaded`.
2. Controllers and Controller Pak: the SI access mutex (`SiLock_Init`/`sSiLockQueue`), the
   controller read thread, Rumble Pak (`osMotor*`), Controller Pak file I/O (`osPfs*`, the file
   name "HERCULES", `file exists`, `Bad KillPak command`) and the pak status queries used by
   tu_18AA0's main loop and tu_27F10.

```
src/game/core/rsc Rsc_Swap32 candidate pad; .RSC archive loader (PI read, uncompress)
src/game/core/cont SiLock_Init candidate data pad; controller/rumble/controller-pak (cont*, osMotor*, osPfs*, "HERCULES")
```

### Cut at SiLock_Init → `src/game/core/cont`: **high**
- **Subsystem.** Before the cut, the code uses PI only (`osPiGetStatus`, `osPiRawReadIo`, the
  DMA helper in tu_24270, `uncompress`). After it, the code uses SI only (`osContReadData`,
  `osMotorInit/Stop`, `osPfsIsPlug/InitPak/AllocateFile/ReadWriteFile/SearchFile/DeleteFile/...`).
- **Call graph.** No call crosses between the two groups. The RSC functions call only each
  other plus malloc/free and tu_1B7A0, and are called from tu_1B7A0 and tu_18AA0. The controller
  functions call only each other plus libultra and the fatal printer.
- **`.bss`.** RSC `sRscCount`/`sRscIndex` (2 words) are followed by an 8-byte gap, and the
  controller `.bss` starts at the 16-aligned `sMotorMesgBuf` (an OSMesg buffer used by `Cont_Init`).
  By comparison, tu_1D580's 4 words `sHeapEnd..8C` are packed with no gap.
- **`.data`.** `sRscIndexLoaded` (the RSC "initialized" flag, word `lw`/`sw` only) is followed by
  12 zero bytes up to `0x800AE000`. The controller data starts there: an unreferenced word, then
  `sRumblePakFound` (the per-channel `s32[4]`).

### Rejected `ro ok` candidates
- `Rsc_Swap16` (bswap16, unused), `Rsc_LoadIndex` (RSC init), `Rsc_Read` (load
  resource): all of them use `sRscIndex`/`sRscIndexLoaded`. `Rsc_Swap32` is called only by
  CFF0, so it can't be separated from CFF0, and D190/D264 both call CFF0.
- `Rumble_StopNow` (stop rumble on channel n): it uses the same `gSiMesgQueue`/`gPfs` pak
  state as D364/D7B4/D99C/DAA4/E718 on both sides of it.
- Not `ro ok`: `Pak_ReadFile` (`ro SHARED D_800014C0`) and `Pak_Scan` (`ro ALIGN`). The
  controller part therefore stays one object to the TU end.

### Names (suggestions)
- `Rsc_LoadIndex`: `.RSC` init (string `Too many files in .RSC`), already named that way in
  `docs/rom_layout.md`. `Rsc_Read`: load and inflate resource n into a buffer (calls
  `uncompress`). `Rsc_GetSize`: size of resource n. `Rsc_Swap32`/`Rsc_Swap16`:
  32-bit/16-bit byte swap, in place.
- `Rumble_StopNow`: stop rumble on a channel (`osMotorInit` then `osMotorStop`).
  `Cont_Init`: controller init (`osContInit`-style setup plus a thread). `SiLock_Take` and
  `SiLock_Release`: lock/unlock the SI access mutex.
- New TU file name: no `__FILE__` string; keep `tu_1DEA0`.
