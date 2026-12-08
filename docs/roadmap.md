# Roadmap

Priorities: clean structure first (TU boundaries, code purpose, asset identification), then
readable C, then byte-matching C. Every step keeps all four versions building byte-identical.

## 1. Splat, library detection, compiler — done

- [x] splat configs for us/p1999/p2000; main segment mapped (`docs/rom_layout.md`)
- [x] libgultra 2.0I objects identified (ultra64) and split per object
- [x] compiler: SN cc1n64 2.7.2 Build 0001, `-O2 -G0`, asn64 (`docs/compiler.md`)
- [x] resolve identical-code libultra objects from call sites and globals (all 157 identified)
- [x] libultra linked from the `ultralib` submodule's libgultra 2.0I archive (`ultralib` segments,
  `tools/ultralib.py`): 163 objects match the ROM in all four versions. Boundaries corrected on
  the way: `audio/heapcheck` was the last two instructions of `epirawread` (same bytes as
  `alHeapCheck`), `__udivdi3` is libgcc's first function (not `io/dp`'s), the 0x60 zero bytes
  before `setintmask` are `os/parameters` (`osTvType`..., absolute), and the data-only objects
  `libm_vals`, `vitbl` and `vimodentsclan1`/`vimodepallan1`/`vimodempallan1` sit in link order.
  All libultra statics, globals and commons are named from the objects (status `lib`)
- [x] `lib/libmus` confirmed via its command table (`Fstop`/`Fwave`) and bank format
- [x] split `lib/libmus` block at its padding (see step 4)
- [x] p2000: 1484/1505 functions byte-identical to us, so the same toolchain is implied
  (confirm on one of its four changed functions when C exists)

## 2. Prototype research — done

- [x] version relationships and chronology hypothesis (`docs/versions.md`)
- [x] resource archive format and per-version counts
- [x] cross-version function mapping into `atlas/symbols.csv` (`tools/version_map.py`): 1480
  functions in every version, 2 PAL-only; differences in `docs/version_diffs.md`
- [x] string → function inventory (`tools/string_xref.py`, `research/strings/`)
- [x] resource archive format, size field, terminator, cross-version diff (`tools/rsc.py`)
- [x] audio: four libmus banks + 18 sequences located from code/data, split per piece
- [x] decode resource types (`docs/resources.md`, `tools/rsc.py types`): models, SKA animations,
  MOJO levels, texture banks, dialog, images, TLUTs; `bankN_tbl` = libmus fx banks; headerless
  CI8/I8 images with dimensions and consumers, `strings` consumers
- [x] p1999's extra audio decoded: six endlessly looping ~1.5-minute samples (streamed music, by
  shape), two shorter cues, a 0.5 s sound, and one headerless ~61 s stream; no code references
  (`docs/resources.md`)
- [x] F3DEX 1.23 microcode is `gspF3DEX_fifo` (no `.NoN` tag; clears DPC xbus)
- [x] map `.rodata`/`.data`/`.bss` labels across versions (`tools/data_map.py`): all 3,707 us
  labels named once in the atlas; 3,701–3,707 paired per version, version-only labels tagged
  (`D_pal_…`); every data label in every version now comes from the atlas
- [x] cart addresses in the songs table: `audio`'s `.data` is C, `gSongTable` entries are
  `CART(audio_seq_NN_ROM_START/END)`, the same segment symbols the bank loaders use

## 3. Matching build — done

- [x] `make all-versions`: disassembly + bins rebuild all four ROMs byte-identically (PAL added)
- [x] C wired: `cpp → cc1n64 → modern-asn64 → as`, versioned `INCLUDE_ASM`, `-DVERSION_*`
- [x] every compiled TU is a C file of `INCLUDE_ASM` stubs (`tools/gen_c.py`): 203 in `src/`
  and `lib/*/src/`; 20 hand-written TUs are committed `hasm` sources (`boot/entry.s`, the libsn
  run `lib/libsn/src/host_exc.s`, 18 libultra `.s`; libultra has since been replaced by the
  ultralib archive, step 1)

## 4. TU boundaries — in progress

Tools: `tools/tu_scan.py` (per-gap evidence, `research/tu/<block>_text.tsv`),
`tools/tu_evidence.py` (per-function review sheets, `research/tu/review/`), `tools/tu_split.py`
(apply a spec to every config, `research/tu/*.spec`), `tools/tu_owner.py` (`.rodata`/`.data` owners).

- [x] hand-written run split off the libsn C object at `host_vector_stubs` (compiled and hand-written
  code cannot share an object): `game` is now 48 TUs
- [x] first cut: `game` → 47 TUs (44 padding starts, 2 from `.rodata` object padding:
  `Minotaur_Create`, `Witch_Create`); `lib/libmus` block → 1 stray object, 6 libmus objects and
  9 zlib files. All 47 cuts agree with `.rodata` (no label shared by two game TUs, order kept).
- [x] `.rodata`/`.data` owner per label recorded in the atlas `tu` column (`.rodata` certain;
  `.data` inferred, see `research/tu/owners.tsv`)
- [x] semantic review of the 48 game TUs (`research/tu/review/batch_*.md`, per-function sheets
  from `tools/tu_evidence.py`): 12 more cuts in 9 TUs → `game` is 60 TUs
  (`research/tu/review.spec`). `MATRIX.c` is now `src/game/math/matrix`. Of the two `.rodata`-forced
  pairs, `boot` (boot) and `Mtx3_RotateX` (vector math) start TUs.
  Medium confidence: `src/game/gfx/renderstate` (render state), `src/game/core/zlib_hook` (zlib yield
  hook), and the exact start of `src/game/world/actor` (`Obj_Distance`, or `Obj_DistanceTo`).
  New evidence used: `.data` object padding (a lone word, then zeros to a 16-aligned start)
  and `.bss` gaps before a 16-aligned static; jump tables within one object are only
  8-aligned, so a 4-byte `.rodata` pad is no boundary but an 8-byte one is.
- [x] libsn moved out of the game code: `lib/libsn/src/host_io` (C) and `lib/libsn/src/host_exc`
  (hand-written) (`docs/compiler.md`)
- [x] names from the review applied through the journal: 23 TU ids (one from `RESOURCE.c`, the
  rest `tentative`), 140 symbols (16 `named` from their own messages, the rest `tentative`)
- [x] `.bss` layout understood: per object, statics then the commons it declares first, in object
  order (`docs/rom_layout.md`); `modern-asn64` emits the same per-object layout
- [x] library `.bss` named from the objects (`tools/bss_lib.py`): 119 symbols (libmus 46, zlib 5,
  libultra 68), status `lib`, with size, TU and scope, identical offsets in all versions. The 15
  libultra commons references could not tell apart are now placed exactly from the ROM's
  relocations of the linked objects (`tools/ultralib.py`); only `__osEepromTimer` is unreferenced
  and keeps the gap it fills
- [x] `.bss` cut per TU (`tools/sect_split.py`): 68 pieces, generated `bss` until a TU's C
  defines it
- [x] zlib as real C: `lib/zlib/src` is the patched 1.0.8 source; its `.rodata`/`.data`/`.bss`
  come from the objects (first real C in the build)
- [x] libmus as real C: `lib/libmus/src` is the 3.14 source with the three dated changes reverted;
  its `.rodata`/`.data`/`.bss` come from the objects, all four versions match
- [x] game `.bss` owners (`tools/tu_owner.py`): every label owned, 37 game/libsn pieces; scope
  `global` where certain (used by two TUs, or by a TU other than its owner): 657 game labels; the
  other 426 stay blank (static, or a common only its owner uses)
- [x] libmus: `tu_8DA90` is all of `player.o`; the run after it is `player_fx`, `aud_dma` +
  `aud_sched` (one more cut, at `__MusIntSchedInit`), `aud_thread`, `aud_samples`, `lib_memory`
  (`docs/compiler.md`). `.data` owners fixed from the archive (`player_fx` from `0x800BA170`,
  `aud_sched` has its own piece)
- [x] libmus source reproduced: 3.14 minus three dated changes compiles to all seven objects
  (`tools/setup/setup_libmus.py`)
- [x] zlib confirmed: 1.0.8 plus ten yield-hook calls compiles to all nine objects
  (`tools/src_check.py zlib`). Its pieces also fixed three `.rodata`/`.data` owners
  (`inflate_copyright`, the `z_errmsg` strings, `inflate_mask`) and gave libgcc's `__clz_tab`
  its own `.rodata` piece
- [x] libsn and libgcc as real C: `lib/libsn/src/host_io.c` (25 functions,
  all match; `host_mem_map` in C) and `lib/gcc/src/libgcc.c` (GCC 2.7.2
  `libgcc2.c` `L_udivdi3`, built with `-fno-inline`); the hand-written `host_exc.s` is commented
  and its routines named (`tentative`)
- [ ] identify `src/tu_8DA70` (one unreferenced function before libmus, in C: stores its
  argument in `.bss` and returns its square; no strings, no counterpart in libmus 3.14)
- Evidence, strongest first:
  - inter-object padding: zero words after a function's last `jr $ra` slot up to a 16-byte
    boundary (43 in us `.text`; the linker zero-fills, verified in all versions). A pad is a
    sure boundary, but **no pad proves nothing**: a TU can end exactly on a 16-byte boundary
    (254 functions in us do), so padding finds only a subset of the splits;
  - cross-version spacing: two functions whose relative distance differs between versions
    must have an object boundary between them (padding appears/disappears when a TU's size
    changes by a non-multiple of 16; p2000's +0xBC/+0xC0 deltas and PAL's many deltas);
  - `.rodata` ownership: merged `.rodata` is in object order, so the first `.rodata` symbol a
    function references orders TUs (splat "may belong to" hints, `tools/string_xref.py`);
    steps in the per-version `.rodata` delta (`research/version_map/data_us_*.tsv`) mark
    object-alignment padding, e.g. 8 zero bytes in p2000 before the `DLHIND_*` strings;
  - `__FILE__` strings (`MEMORY.c`, `MATRIX.c`, `RESOURCE.c`) and debug-string families;
  - call locality and `static`-looking helpers (called only from neighbours);
  - final pass: semantic review of each TU to find the remaining pad-less splits
- [x] `.rodata`/`.data` cut per TU in every config (`tools/sect_split.py`, from the atlas `tu`
  column): 78 `.rodata` and 68 `.data` pieces. C TUs use `.rodata` with
  `migrate_rodata_to_functions` (each function's constants travel with its `INCLUDE_ASM`; the
  rest are `INCLUDE_RODATA` stubs placed by `tools/gen_c.py`); `hasm` TUs `.rodata`/`.data`;
  other `.data` stays generated asm (`data`) until written in C. 15 object starts before the
  first referenced label got atlas rows (notes "object start ...")
- [x] per-ucode split of RSP text/data: six microcodes, `textbin` + `databin` each
  (`docs/rom_layout.md`); `.data` owners of `rsp/` TUs are kept by `tu_owner.py`
- [x] TUs added/dropped/moved per version in `atlas/tus.csv`: none added or dropped (blank range =
  absent); the one move (PAL links `spsetpc` before `sptask`) is in its notes as `moved in pal`,
  which `atlas.py tus`/`lint` require for any TU out of us order

## 5. Decompilation and atlas building

m2c baseline per function (`python3 <m2c>/m2c.py -t mips-gcc-c`), structs/prototypes/globals
into headers (`include/types/`, `<tu>.h`) and `atlas/symbols.csv`, version differences as `#if` blocks. SDK types come
from the `ultralib` submodule (its headers; libultra itself is linked from its archive); a TU's exported prototypes and globals go in
`<tu>.h` next to its source (e.g. `src/game/core/memory.h`).

- [x] `src/game/core/memory` in C (4 functions, all matching; `.data`/`.bss` still generated)
- [x] `src/game/math/matrix` in C: 5 of 6 functions match; `RotMat_LoadObjF` differs only in float
  register allocation (C under `NON_MATCHING`, asm built). Model matrices are F3DEX2 `gSPMatrix`
  loads from `Mtx[0x140][2]` (index, frame buffer)
- [x] `src/game/core/string` in C: all 23 helpers match (several loops are `goto` loops: the
  original's loops were not rotated by GCC's loop optimizer). `src/game/core/sprintf` in C under
  `NON_MATCHING` (asm built); its `va_arg` is in `include/stdarg.h`
- [x] `src/game/math/vecmath` in C: all 16 match. It showed the game is built with `-fno-builtin`
  and `sqrtf` → `__builtin_sqrtf` (`docs/compiler.md`)
- [x] first parallel decomp pass, six TUs, readable C for every function (evidence per TU in
  `research/decomp/<tu>.md`); 82 of 89 functions match, the other 7 are C under `NON_MATCHING`:
  - `src/game/core/sched` 10/10: the game's scheduler, NuSystem `nusched.c` structure with SGI
    `sched.c`'s client API and messages (`types/sched.h`); its `.bss` is the three 0x2000 thread stacks
  - `src/game/math/quat` 5/5: quaternions (`eulertoquat`, `quatslerp`, ...), called by the camera only
  - `src/game/math/mathutil` 20/22: random numbers, `atanf`/`atan2f`/`tanf`, integer `atan`, fixed-point
    `Mtx3i_*`
  - `src/game/core/heap` 10/12: first-fit heap over `main_BSS_END..0x803FFFF0` with tagged blocks
  - `src/game/world/object` 13/15: the object pool, 300 `Object`s of 0x198 bytes (`types/object.h`)
  - `src/game/core/audio` 24/25: audio command thread, songs, effect banks and sound emitters over libmus
    (`lib/libmus/src/libmus.h`)
- [x] open from that pass: what lives in the heap's permanently reserved `0x801B5000..0x80296000`;
  the audio thread's stack inside `sAudioThread` (thread 0x1B0 + stack 0x800) has no label.
  Closed: the reserved range is six 320×240 16-bit buffers (Z buffer, both framebuffers, three
  unused) and the stack is `sAudioStack` (below).
- [x] second pass, six workers, 15 TUs, 110 functions: 103 match in every version, 7 are C under
  `NON_MATCHING` (PAL `mainproc` stays asm in PAL only). First C with version differences: PAL's
  `boot`, `idle`, `prenmi_proc`, `Gfx_WaitFrame`, `Game_InitGlobals`, the fade resource IDs
  (`docs/version_diffs.md`):
  - `src/game/core/main` 26/26 (PAL 25): boot, idle/main/pre-NMI threads, main loop, frame begin/end
  - `src/game/core/resource` 24/27: resource table, model slots, ska slots, texture bank, sectors
  - `src/game/core/rsc` 4/6 and `src/game/gfx/renderstate` 5/5: archive reader; packed render-mode word
  - `src/game/core/rumble`, `tu_23C40` (texture-state cache), `tu_25AE0`, `tu_26510` (object motion
    helpers): 16/16
  - `src/game/gfx/fade` 6/6, `tu_272F0` 6/7, `tu_7A5D0` (graphics task sender) 4/4
  - `src/game/actors/braxis` 3/4 (the Braxis boss), `src/game/math/mtxf` 5/5, `tu_63160` (push block) 1/1,
    `tu_66480` (event triggers) 3/3
- [x] third pass, six workers, 10 TUs, 131 functions (+2 PAL-only): 114 match in every version,
  17 are C under `NON_MATCHING`:
  - `src/game/ui/save` 33/36 + PAL's 2: boot screens and the save / Controller Pak menu state machine,
    the save file (3 slots of 0x520, `gSaveFile`)
  - `src/game/ui/dialog` 13/15: dialog files (`include/types/dialog.h` `Dialog*`), layout, conditions, choices
  - `src/game/core/cont` 34/39: controllers, SI lock, rumble motor thread, Controller Pak file I/O;
    `tu_27150` (`Lights_Set`) 1/1, `src/game/core/zlib_hook` 1/1
  - bosses and enemies: `src/game/actors/minotaur` 11/12, `src/game/actors/mnem` 5/6, `src/game/actors/witch` 6/8,
    `src/game/actors/harpy` 6/8
  - `src/game/world/geometry` 4/5: collision triangles from model commands, segment/triangle tests
- [x] open from that pass: `gSfxVolume` is the effects volume to `audio` (scalar) and the base of
  kill counters indexed by `Object.unk_34` to the enemies; `ParticleGen_Create`'s arguments depend on
  the effect type; `Object` fields are reused per object type (`unk_40`, `unk_7C`, `unk_80`, `unk_88`
  hold different things), which may want per-type unions; the harpy and witch call
  `Obj_PushOut` with three of its four arguments (no prototype in their original source);
  the resource TU's model tables (`gModelSlotTriBounds`, `gModelSlotTris`, `gModelSlotVtx`, ...) deserve typed
  declarations in `resource.h` (`src/game/world/geometry` casts).
  Closed: `gSfxVolume` is only the effects volume, beside `gSpawnGroupKills[8]`; per-type words
  are the `ObjectVars` views; the model tables are declared in `resource.h`; the 3-argument
  `Obj_PushOut` calls and `ParticleGen_Create`'s per-type arguments stay as casts, as the original
  calls them (below).
- [x] fourth pass, six workers, 8 TUs, 136 functions: 92 match in every version, 44 are C under
  `NON_MATCHING`:
  - `src/game/ui/pause` 19/20: pause screens (Vital Statistics, Inventory, Map), the "PAUSED" debug
    menu and its level-select pages (opened only by p2000); PAL's localized titles
  - `src/game/gfx/camera` 19/21: camera modes (`gCameraModes`), follow camera, `ModifyCamera` presets,
    checkpoint copies; `src/game/world/collision` 6/7: floor landing, wall sliding, segment test
  - `src/game/gfx/objdraw` 13/20: object draw callbacks, immediate-mode draw helpers
  - enemies: `src/game/actors/cyclops` 8/12 (boss), `src/game/actors/thief` 8/11, `tu_54760` 7/10 (unnamed
    four-legged enemy)
  - `src/game/actors/npc` 12/35: town NPCs and their dialog triggers; its 17 creators differ only in
    where the int → float conversions are scheduled among the field stores
  - `modern-asn64.py`: hazard `nop` between a compare and its `bc1*` across a label
- [x] open from that pass: the creators' conversion scheduling (npc, thief, `tu_54760`, witch,
  harpy, Braxis) while `Minotaur_Create` matches; arrays the atlas splits into labels
  (`gIconTable`, `gSceneLights`, `gFloorNormal`, `gWallNormal`, `gMessageColor`,
  `sInventoryPage`, ...; element rows carry a note) until auto labels get a version prefix (below);
  `Obj_DistanceXZ`/`Obj_DistanceTo` take floats, which needs `Trigger.unk_14`..`unk_1C` as `f32`;
  npc's `.rodata` starts at us `0x80003EF0` (two "DLCHER_" strings now in `tu_56610`'s
  `D_80003EE8`); draw callbacks stored in `Object.update` return `s32`; `Gfx_SetupView` is called
  with three arguments by `Camera_SetViewRotation`.
  Closed: every creator listed matches now (none is left in `research/nonmatching/tiers.csv`);
  arrays and structs are one atlas row each; `Obj_DistanceXZ`/`Obj_DistanceTo` take `f32`; npc's
  `.rodata` start is fixed; the `s32` draw callbacks and the 3-argument `Gfx_SetupView` call stay,
  as in the original (below).
- [x] fifth pass, six workers, 7 TUs, 137 functions: 97 match in every version, 40 are C under
  `NON_MATCHING`:
  - `src/game/world/mojo` 6/7: the MOJO level loader (`Mojo_LoadLevel`, chunk table in
    `types/mojo.h`, all 54 us levels parse), actor types → creators, models and resources
    (`actor_type_load`, `actor_spawn`); PAL resource IDs via `RES(us, pal)`
  - `src/game/gfx/model` (was `tu_3E260`) 17/23: RSP model → F3DEX2 converters, model actor
    create/draw, the animation API (`ModelActor_SetAnim`, ~140 callers); `src/game/gfx/ska` 8/10: the
    SKA bit-stream animation player, node matrices, drop shadow
  - `src/game/gfx/draw2d` (was `tu_1FCA0`) 22/26: bitmap-font text, image blits, dissolve, TLUT helpers
  - `src/game/player/serena` (was `tu_72FD0`) 10/20: player type 5 ("Serena" in the `%CURRNAME` table),
    bow and first-person aim (`Player_FindAimTarget`), her NPC form; its `.rodata` now starts at
    us `0x800063C0` (the `DLHIND_*` strings)
  - `src/game/actors/ares` 17/25: the shared armed humanoid enemy (type 0x18, about 20 model slots) and
    Ares (slot 0x16, `gBoss`): waves, split into three; `src/game/actors/satyr` 17/26: a bow-carrying
    enemy (actor 13, type 0x1B, model 1882 with `sy*` parts) and the shared arrow object
- [x] open from that pass: names for the type-0x18 enemy family (ares) and the tu_56610 archer
  (no string names them; its `sy*` parts share Serena's prefix); `tu_6BA50` is Hercules and
  `tu_66C50` Iolaus (models, textures); `Object` fields used through casts (`unk_2C`..`unk_54`
  eleven MOJO parameters, `unk_B4`/`unk_B8` health, `unk_AC` an `s32 *`, `unk_5C` weapon object);
  `tu_66480.h` story slots `gGosPedestal0`..`gGosPedestal4` (and `gAresLairObjects`) hold `Object *`;
  `sSerenaPath` (0x70 bytes) gets 11 points in area 0x3D, 0x18 bytes past its end (a game bug,
  or the pause/serena `.bss` cut is later); `ModelHeader` fields (`nodes` → `ModelNode *`,
  `textures` → `ModelTexture *`, display-list count, skeleton scale, root node); the resource TU's
  model tables still want typed declarations in `resource.h`; `ModelActor_Draw` is written with
  macros where the ROM repeats ~30 fade cases.
  Closed: `Warrior_*` and `satyr` (tentative), `hercules`/`iolaus`; the `Object` words are named
  fields (`health`, `maxHealth`, `attachMtx`, ...) or `ObjectVars` views; the pedestal and lair
  slots are `Object *`; `sSerenaPath` is 0x70 bytes and the 11-point path overruns it
  (`docs/game_bugs.md`); `ModelHeader` is typed and the model tables declared in `resource.h`.
  `ModelActor_Draw`'s repeated fade cases are a matching question, tier C in `tiers.csv` (step 7).
- [x] sixth pass, six workers, 7 TUs, 306 functions: 253 match in every version, 53 are C under
  `NON_MATCHING`:
  - player characters: `src/game/player/hercules` (was `tu_6BA50`) 16/24, `src/game/player/iolaus` (was
    `tu_66C50`) 16/23 ("Hercules" types 1–2, "Iolaus" types 3–4 in the `%CURRNAME` table;
    `DLHERC_*` / `DLIOLAS_*` dialogs); hercules' `.rodata` now starts at us `0x800056E0`
  - `src/game/world/level` 44/51: per-area scripts (`*_InitScripts`), front end, demo, story pictures,
    credits
  - `tu_304C0` 60/69: the shared actor toolkit (distances, view cones, lock-on, damage, carrying
    and throwing, spawners, pickups, sector tests)
  - `tu_0A450` 59/68: area entry, player switching, HUD, warps, chests, traps, Mnemosyne objects,
    game over; `tu_7A8B0` 53/66: visual effects (particle generator, ambient particles, weather,
    special-attack effects); `tu_11E80` 5/5: an unused display-list builder (no caller in any ROM)
  - `Trigger` position fields are `f32` (five functions match with it); `modern-asn64.py` shares
    one `nop` between an `mfhi` hazard and a following `mul.s`/`mult`
  - `tools/libherc/extract.py`: images (PNG, indexed PNG with the TLUT), texture banks, libmus
    samples (AIFC + WAV), effects and songs (raw), for every version (`docs/assets.md`)
- [x] open from that pass: `gSfxVolume` is the effects volume in `audio.c` but a per-group kill
  counter array (`[unk_34]++`) in the enemy TUs; `tu_66480.h` level-object slots and
  `gWallObject` declared `s32` hold `Object *`; `Object.unk_190` is an `Object *`;
  `gSceneLights` and `gMenuResIds` are declared locally in two files each;
  `ParticleGen_Create`'s position/rotation parameters (`f32 *`, `s32 *`) are passed through casts;
  `Item_ShowPickup` takes the item (dialog.c calls it without); no internal TU boundary was found
  in `tu_304C0`, `tu_0A450` or `tu_7A8B0` (two unproven candidates in `tu_0A450`); assets: models,
  ska, mojo, dialog and strings are not extracted, songs not converted, p1999's headerless VADPCM
  has no codebook.
  Closed: the declarations in the seventh pass (below); `actor`, `game` and `effects` stay one TU
  each (no section evidence for a cut: `research/decomp/actor.md`, `game.md`, `effects.md`); every
  asset family is extracted, songs as MIDI, and p1999's headerless VADPCM decodes with a codebook
  estimated from the data (`tools/libherc/vadpcm_estimate.py`, `docs/assets.md`).
- [x] seventh pass (identification), six workers by subsystem: every game function is C;
  596 symbol renames (tentative unless noted), 31 types named (`ModelHeader`, `ModelNode`,
  `Ska*`, `CameraMode`, `Sector`, `SaveSlot`, `DialogVars`, `Particle`, `Item`, ...), 114 fields
  renamed with `tools/field_rename.py` (compiler-driven, all versions with and without
  `NON_MATCHING`), 16 TUs named (`game`, `actor`, `effects`, `objdraw`, `satyr`, `wolf`,
  `trigger`, ...); `tu_8DA70` stays unnamed. Closed from the sixth pass:
  - `gSfxVolume` is only the effects volume; the enemies' kill counters are `gSpawnGroupKills[8]`
    at the next word, indexed `[group - 1]` (GCC folds the `- 1` into the address)
  - `Object.update` (0x16C) is the draw callback, now `draw`; the behaviour update at 0x170 is
    `update`; `unk_190` (`sound`) and `gWallObject` are `Object *`, `unk_AC` (`attachMtx`) an
    `s32 *` into `gRotMats`; story slots in `trigger.h` are `Object *`
  - `ModelHeader` pointers are typed; the model slot tables are declared once in `resource.h`
    (two `ModelSlot_*` loaders now match); `gSceneLights`, `gMenuResIds`, `gShadowObjects`,
    `gLevelTable` and ~140 other duplicated local declarations removed
  - `Item_ShowPickup(item)`; `gItems` is `Item[91]`; icon scalars are `gIconTable[]` entries
- [x] open from the seventh pass: the type-0x18 family is `Warrior_*` (tentative, after its
  `WarriorVars` view); the four-legged enemy is a wolf (`src/game/actors/wolf`, `Wolf_*`,
  `WolfVars`; tentative, from its canine models: brown, grey and a skeleton); probable game bugs
  are collected in `docs/game_bugs.md`
- [x] naming pass for the remaining game placeholders (six read-only workers): 110 of 118
  functions named (all tentative; evidence in each TU's `research/decomp/<tu>.md`, "Naming
  pass"), 8 kept with their partial evidence in the atlas notes (empty hooks, the unknown type-6
  object, two unused NPC creators); 4 data labels named with them (`gWarriorAnimSet1Loaded`,
  `gWarriorAnimSet2Loaded`, `gTexList`, `gModelRgba16Repeat`). Library functions all carry their
  library names now (libultra, libmus, zlib, libsn, libgcc); the 127 library `.rodata` labels left
  `auto` are compiler-generated literal pools and jump tables, which have no source names
- [x] source layout: headers beside their sources (`src/game/<group>/<tu>.h`), types in
  `include/types/`; game TUs grouped into `core`, `math`, `gfx`, `world`, `ui`, `player`, `actors`
  for navigation only (the three `__FILE__` strings are `D:/Dev/Hercules/<NAME>.c`: the original
  tree was flat at least for memory, matrix and resource)
- [x] open items closed after the seventh pass:
  - auto labels carry the version in p1999, p2000 and PAL (`symbol_name_format: pal_$VRAM`, so
    `D_pal_…`, `func_p2000_…`), the same tags as the atlas' version-only rows: a version's auto
    label can no longer collide with an atlas name
  - arrays and structs are one atlas row each: 556 sizes filled from the C declarations (`sizeof`
    from the cross compiler, all agreeing with the sizes already there), 477 field/element rows
    deleted (splat writes `gWallNormal + 0x4`), C that used them by name now uses the field
    (`gDialogVars.cyclopsState`, `gAimTarget.box`, `gIconTable[27]`); `tools/tu_owner.py` weighs
    each label by the distinct addresses a TU references in it, so owners do not depend on how
    the atlas splits a struct. `D_800F3ED0` stays: `entry.s` uses it as the boot stack top
  - `gPlayerNames` starts 4 bytes later (`0x800B5F9C`, `char *[35]`, indexed `[lang * 5 + type - 1]`):
    the old label was the last of 30 face TLUT IDs; `gPauseMenu` is pause's (its `.data` piece
    starts at it); `gContHeld` and `gContPrevButtons` are `[4]` like `gContPressed`;
    `gWeatherDrift` is one `f32[3]` (declared in `effects.h`)
  - npc's `.rodata` starts at us `0x80003EF0`: the `DLCHER_ALPSIUS`/`DLCHER_DIALOG` strings
    (`gChironDialogs`) have rows; satyr's 18.0f before them is C
  - the heap's reserved `0x801B5000..0x80296000` is six 320×240 16-bit buffers: the Z buffer and
    both framebuffers, three slots no code uses; the audio stack is `sAudioStack`
  - kept as casts on purpose: the 3-argument `Obj_PushOut` calls (harpy, witch), the
    3-argument `Gfx_SetupView` call, three `s32` draw callbacks (35 others are `void`), and
    `ParticleGen_Create`'s per-type arguments: the original code calls them that way
- [x] `Object` per-type words: `unk_2C`..`unk_9C` are the union `ObjectVars vars` with 98 views
  (`include/types/vars_*.h`): shared ones for code that handles any object (`actor`, `mojo`,
  `prop`, `sprite`, `animTex`, `player`, ...) and one per object layout, keyed by creator,
  update or draw callback (the `type` value does not select a layout). Five research workers
  mapped every word per type, five rewrote their TUs, one finished the cross-group rest: no
  `vars.raw` access is left. cc1n64 output is byte-identical for every file in all versions,
  with and without `NON_MATCHING`
- [x] asset extraction for every resource family (`docs/assets.md`): models (glTF with textures,
  node hierarchy and skin), SKA animations (JSON; glTF on their model for 358 of 389), MOJO
  levels (JSON), dialog scripts and strings (text, the font's own glyph table), songs (MIDI and
  a bank1 SoundFont)

## 6. Humanized C

Readable rewrites on top of a compiling m2c baseline; non-matching allowed (kept under
`#ifdef NON_MATCHING` until step 7).

## 7. Matching C

`tools/compare_func.py` per function; grow the matching set until every TU compiles byte-exact
in all versions.

## 8. Data in C and the spec link — done

- [x] every game and libsn `.data`/`.bss` piece is C (`tools/data_c.py`): definitions in address
  order, typed by the TU's own declarations, values from each version's ROM, pointers as atlas
  symbols (strings an INCLUDE_RODATA stub held become literals, which cc1n64 emits after their
  variable in reverse order of first use), display lists as gbi macros (pygfxd). Unreferenced
  gaps are `D_<vram>` variables (atlas rows, `unreferenced`); a label inside a variable that code
  reaches by name is `FIELD_SYMBOL(name, base, off)`. The configs have no generated `data`/`bss`
  piece left; the last four INCLUDE_RODATA stubs are typed C or literals. Image data in the C
  (fonts, the texgen texture, the frame TLUT) is generated from the ROM at build time
  (`tools/libherc/code_inc.py`, `#include "assets/code/<sym>.inc.c"`), like the other assets
- [x] `.bss` order: cc1n64 emits `.lcomm`/`.comm` at the end of the file in order of first
  declaration, and modern-asn64 puts the statics first. Labels before the first one another TU
  uses are `static`, the rest commons; the TU's `.bss` definitions come before the TU headers
  that declare some of them (`docs/compiler.md`)
- [x] `spec` + `tools/mkldscript.py` write the linker script (makerom-style spec,
  with `order` for this game's merged section classes and `includesection` for libgcc's
  `.rodata`); splat only splits. All four ROMs match from it. Aliases are relative
  (`gPakNoteErrRecs = gPakNoteErr`) and the TLB vector in `host_exc.s` is a named constant, so
  splat's undefined-symbol files are no longer linked

## 9. Asset build

Every asset is split by splat into editable files under `assets/<ver>/` and packed back by the
build (`tools/libherc/`; `docs/assets.md` "Build"). All four ROMs match from
the packed assets.

- [x] `tools/libherc/`: the asset modules (former `tools/assets/`) as one package, with the build
  modules beside the export ones
- [x] resource archive: splat segment `rsc` writes one file per resource + `rsc.json`;
  `libherc.rsc_pack` rebuilds it with zlib 1.0.8's deflate (`tools/deflate108/`, host tool), which
  reproduces every stream of every version (modern zlib misses 56 per version: 1.0.8 ends blocks
  early in `_tr_tally`)
- [x] codecs: TLUTs, CI8, I8 and RGBA16/32 images as PNG, string tables as text (460 of 2197
  resources in us); every one encodes back to the same bytes
- [x] wave banks 1–4: splat segments `audiobank`/`audiobankwave` write AIFC samples + `bank.json`;
  `libherc.banks` rebuilds pointer and wave bank (one layout in every bank of every version)
- [x] codecs for texture banks (index + PNG per entry), dialog files (JSON; `dialogfile.py`
  rebuilds every file of every version, with the leftover padding bytes some hold) and levels
  (`mojo`, JSON per chunk): 795 of 2197 resources in us
- [x] songs and sound effect banks: splat segments `song`/`fxbank` write libmus text (`.mus`:
  commands and notes by name, volume streams as runs; `libherc/mus.py`), assembled back by the
  build; all 21 files of every version rebuild exactly
- [x] the three leftover resources: `text_c` as `.h`, `ska_le` and `tab_le` as JSON; 2197 of 2197
  resources in us converted. p1999's extra audio stays `.bin` (unreferenced, no bank layout)
- [x] dialog files as scripts (`libherc/dlgscript.py`): the logic of a prefix once (`<prefix>.dlg`:
  conditions, changes, animations, camera, choices; `DialogVars` field names, `ITEM_*` macros,
  dialogs by name), the texts per language (`NNNN_dialog_<prefix>_<lang>.txt`); all 231 (us) and
  198 (PAL) files rebuild exactly, from 63 and 42 logic files
- [x] animations (`ska`: JSON of offsets from the bind pose; the encoder reproduces the original
  bit widths) and models (`model.json` + PNG textures; `modelfile.py`): 2194 of 2197 resources in
  us converted, every one rebuilding exactly
- [x] model command streams as text (`commands.txt`: commands by name, node and texture names in
  comments; `libherc/modelcmd.py`), checked when the build reads them (buffer indices, vertex
  loads); the F3DEX2 list the game builds from them, as gbi macros, in the export (`.gfx.c`,
  `libherc/gfx.py`)
- [x] mods: `overrides/<ver>/` replaces split files at the same path when the build packs; a mod
  branch (from `dev-qol` or `dev`) commits only the files it changes (`docs/assets.md`)
- [x] string tables named by set and language (`0529_strings_credits_en.txt`)

## 10. Shiftable build (`dev`) — done

- [x] every `dev` build is shiftable (no option): the same objects linked without the original
  layout's helpers (libultra label addresses, `rom_pad`); the ROM is padded and its CRCs
  recomputed (`tools/romfix.py`). Its header, boot code, code and data are the retail ROM's
  (`make verify`).
  `config/bounds.ld` asserts the 1 MiB IPL3 load window and the heap's reserved buffers
- [x] `make shift-check`: links with 0x10 bytes inserted at the start of each section class
  (`pad` in `spec`) and checks every word of the main segment against the unshifted build
  (`tools/shift_check.py`): 0 problems in all four versions (it does flag a planted hard-coded
  pointer)
- [x] assets without the padding leftovers: dialog files and models are written with zeros
  where the ROM's hold leftover bytes (`docs/assets.md`); `make verify` checks the ROM up to the
  end of the code (`tools/verify_code.py`: the code's references to the moved audio segments and the
  header CRCs may differ)
- [ ] boot the shifted ROM in an emulator (no emulator on the build machine)
