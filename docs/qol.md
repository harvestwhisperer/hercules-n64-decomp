# dev-qol: changes to the game

Branch `dev-qol` is `dev` (the matching source, built shiftable) plus changes to the game's code:
dead code removed, fake matches rewritten as plain C, bugs fixed, and quality-of-life changes. Its
ROM does not match the retail one. Mods branch from it.

## Rules

- It builds the retail versions only, `us` and `pal`; each must pass `make shift-check`
  (`make all-versions` runs split, build and shift-check for both). A change applies to both
  unless it touches a version difference. The prototypes (`p1999`, `p2000`) are not built here:
  their `#if` branches are gone from the source and `spec`, but their splat configs and atlas
  columns stay, as master generates them (deleting them would conflict with every merge).
- Changes edit the code directly (no `BUGFIX`-style switches): the matching code is on `master`
  and `dev`. Comments describe the code as it is now (CLAUDE.md rule 8); what changed and why is
  logged here.
- The atlas describes the ROM: symbols removed here keep their rows, and symbols that exist only
  on this branch (new static helpers) get no row.
- The vendored libraries (libultra from the `ultralib` archive, libmus, zlib, libgcc) are not
  edited, and libultra stays whole: its exception handler is entered by the hardware, not by a
  call, and references the debugger, 64DD and other pieces the game never uses, so by archive
  rules (keep what a linked object references) only two tiny objects could go.
- Every change is checked with `tools/qol_report.py`, which compiles each C file from `dev` and
  from the working tree in `us` and `pal` and lists the functions and data each change
  removed, added or changed: it must list exactly what the change meant to touch.

## Tools

- `tools/dead_code.py [-v VER] [--all] [--tsv OUT]`: what no path from `entrypoint` reaches, from
  the linked ELF's relocations (a symbol is dead when it is unreachable in every version that has
  it). It over-links where an address is ambiguous (one past an object's end, an array indexed
  from 1), so it can miss dead data but does not report live code as dead; removing a symbol that
  is still named somewhere fails the build. `research/qol/dead_code.tsv` is its output for `dev`.
- `tools/qol_report.py [--base REV] [file.c ...]`: the per-function change list against `dev`.

## Log

Each entry: what changed, where, and why, in every version built unless noted.

### Prototype builds dropped

`p1999` and `p2000` are no longer built (`Makefile` `VERSIONS`): their branches of the version
`#if`s are removed (their high jump on L, their own level table, the 1999 extra audio
segment, the blank-name header), and `common.h` accepts `VERSION_US` or `VERSION_PAL`.
`lib/libsn/src/host_exc` is split as `asm`, so the split does not write its source back.

### Dead code

Everything `tools/dead_code.py` finds unreachable in all four versions, outside the vendored
libraries (`research/qol/dead_code.tsv` keeps the full list, libraries included):

- Whole objects: `lib/libsn` (`host_io`, `host_exc`: the SN debugger's host I/O and exception
  monitor, never installed), `src/game/gfx/dlconv` (command stream to display list converters
  with no caller), `src/game/gfx/spritetex` (`LoadSpriteTex32`, used only by the unused
  `Draw3DSprite`), `src/tu_8DA70` (`func_8008CE70`). Their types and headers went with them
  (`include/types/libsn.h`, `Sprite3DVars`).
- Functions: `Pak_Check`, `Rumble_MotorInit` (cont); `Heap_Check`, `Heap_GetFreeTotal` (heap);
  `TexList_GetData`, `TexList_GetRenderClass` (resource); `Rsc_RawRead`, `Rsc_Swap16` (rsc);
  `atof`, `atoi`, `ftoa`, `isalpha`, `isdigit`, `isprint`, `stricmp`, `strlwr`, `strnicmp`,
  `tolower`, `toupper` (string); `Tlut_ClearAlphaAll` (draw2d); `Sprite_DrawGlow` (effects);
  `Draw3DSprite`, `Obj_InViewRange` (objdraw); `Game_FreeSharedResources` (which ran `destroy`
  on free object slots), `func_80010AB8` (game); `ipow` (motion); `find_hole_after` (object).
- Data nothing reads: 11 display lists in `main.c` and the table of pointers to them, a zeroed
  0x3004-byte array and other blobs there, `gTexList`, `sHeapLargestBlock`, and 50-odd unnamed
  `.bss`/`.data` placeholders (`D_…`) in main, game, camera, resource, memory and others.
- Removing the placeholders broke booting on hardware-accurate emulators (black screen in ares
  and Project64, fine in mupen64plus) until `master`'s `modern-asn64` aligned every common by
  its size: two of them were 2-byte `s16`s (`D_800F0E26` after `gPerspNorm` in main,
  `D_800BD9CA` after `gZPressFrame` in game), and without them the next 4-byte common landed on
  a 2-byte boundary (`docs/compiler.md`, `.bss`). Found by bisecting in ares: per commit, per
  file, per placeholder group.

### Fake matches rewritten

- `do { … } while (0)` wrappers around plain statements (they only steered register allocation
  and scheduling to the ROM's): all 16 in the game code are unwrapped, in `Warrior_Wander`,
  `Cyclops_Wander`, `Cyclops_Footsteps`, `Harpy_Contact`, `Chiron_Wander` (two),
  `IceSpell_Update`, `ParticleGen_UpdateDust`, `iatan`, `Hercules_Footsteps`, `Obj_BumpActors`,
  `Collision_SegmentBlocked` (two, nested), `Player_ChooseAttack` and `AstrFire_Update`. No body
  had a `break` or `continue` of its own, so behaviour is unchanged. libgcc's macro wrappers
  stay.
- Stack padding: all 36 never-used locals (`s32 unused[2]`, `u8 unused[96]`, ... that sized the
  ROM's stack frames) are gone, with `Arrow_CreatePlayer`'s `unused = sqrtf(...)` (never read)
  and `EXPORT_NODE`'s `row` (assigned, never read; it ordered a load).
- Every `goto` in the game code is gone:
  - loops: `Geom_BuildModelTris` (command stream), `Heap_FreeTag` (rescans from the start after
    each free, as `free` merges blocks), `iatan` (binary search), `strlen`, `strchr`, `strupr`;
  - jumps over code: `Obj_FindTypeRange` (one sequence of tests for both `flag` values),
    `Save_ReadFile` (early return; the redundant language reset after `SAVE_CLEAR` dropped),
    `Obj_BumpActors` (`continue`), `Warrior_Collide`, `Thief_Contact` (return), `Arrow_CreatePlayer`
    (`else if` chain), `Thief_Wander` (move, and move again after turning only when it left its
    sector), `Thief_Update` (one condition on the player's `knockedDown` word),
    `Iolaus_Update` (lock-on and the animation step as `if`/`else`), `sprintf` (`%2d`..`%5d`
    share the `%d` case);
  - shared tails: `Audio_ThreadMain`'s `set_reverb` and `SoundEmitter_Update`'s `stop` are
    static helpers (`SoundEmitter_SetReverb`, `SoundEmitter_Stop`, and `SoundEmitter_Start` for
    the twice-written bank select and start);
  - `ModelActor_Draw`: the per-slot fade and cull switch is `ModelActor_Visibility`, whose
    macros return `VIS_DRAW`, `VIS_CULL` or `VIS_LATER` instead of jumping to `draw:`/`cull:`.
- Missing return values: `Hercules_Attack` and `Iolaus_Attack` fell off their end in ground
  states other than the ones they test, and their callers test the result; the ROM returned
  what `$v0` held there (-4 and 1), both "busy", so they `return TRUE`. `Hercules_Actions`,
  `Iolaus_Actions` and `Serena_Actions` returned nothing and no caller reads a result: they are
  `void`.
- `Dialog_LayoutText` cleared `gDialogText` with `""[numLines]` (a load from an empty string,
  `numLines` being 0): it stores `'\0'`.

### Bug fixes

From `docs/game_bugs.md` (which describes the retail code) and found on the way. None has been
seen on hardware or an emulator yet.

- Spell effects overrun: the lightning and ice spells record three effects per target (up to five)
  and two more, 17 in all, in the 15-entry `gSpellEffects`; the last two went into the next
  `.bss` variable and were read back from there to end the spell. `gSpellEffects` holds
  `SPELL_EFFECTS_MAX` (17) entries (`game.h`).
- Walk path overruns: Serena's path in area 0x3D has 11 points and Iolaus' path 0 in area 0x3C
  14, in a `WalkPath` of 9 (Serena's ran into pause's `sPauseSavedFov`, Iolaus' into his next
  path). `WalkPath` holds 14 points.
- Sound emitters with a random repeat (`randomRepeat` set) and `randomRange` 0 divided by zero
  (`SoundEmitter_Update`, `Audio_ThreadMain`, `Mojo_LoadLevel`): the random extra delay is
  added only when `randomRange` is non-zero, which is every case the original defined.
- `SoundEmitter_Update` took a bank-1 emitter's volume from bank 2's table when the listener is
  away from it (bank 2's table has 94 entries, bank 1's 149, so effects 94..148 read past it);
  it uses bank 1's table, as the emitter's own position does.
- `Iolaus_InitNpc` destroyed the staff trails but kept the pointers and `destroy =
  Iolaus_Destroy`, so destroying the NPC freed them again: it clears them and sets
  `ModelActor_Destroy`, as `Iolaus_CreateNpc`'s objects have.
- `GrypPlatform_Update`, state 0: the sound is turned on only while the platform still sinks
  (the missing `else`), not through the 130-frame wait.
- `Warrior_Collide`, `Warrior_SpellHit`: the town-person test `vid >= MSLOT_UNK_23 || vid <=
  MSLOT_UNK_32` was always true; it is `&&`, as the same range test in `Warrior_Draw`, so only town
  people mark their dialog trigger done when hit.

### Gameplay: controls, aim and items (batch 1)

Answers to review complaints; research and the items still open: `docs/qol_open.md`. Not yet
tested in play.

- Stick to speed: the three player updates scaled the stick magnitude by 0.925 (full speed, 82,
  at a raw 89, beyond what most controllers give); they scale by `STICK_SPEED_SCALE`
  (`actor.h`, 82/72: full speed at a raw 72). Running jumps reach their full length; walk, run
  and sprint come at less tilt.
- Melee aim: `D_801460C8`, never written in the ROM, is 1: the first punch and each combo
  follow-up turn to the nearest enemy in front (Hercules and Iolaus), and hit arcs are not
  halved (`Obj_InHitArc`). The stick no longer steers during punch animations.
- Arrows at a target: `Arrow_CreatePlayer` takes the exact pitch to the target's aim point when
  the pitch from the bow gauge (or a tapped shot's level pitch) is within `ARROW_AIM_TOLERANCE`
  (0x600, about 8.4°) of it, outside the first-person view. Targeted arrows fly straight, so
  such a shot hits unless something is in the way.
- An item a dialog gives that the inventory lists becomes the current item
  (`Item_SelectGained`, `dialog.c`, after each of the three item-change loops).
- Keys, runes, gems and the torch work without being selected: overrides of `dlobj.dlg` (16),
  `dlchest.dlg` (11) and `dlfores.dlg` (1) for `us` and `pal` test `count(ITEM_…) > 0` where
  they tested `currentItem == ITEM_…`. Every unlock path sets the count to −1 or (the Thrace key,
  which is kept) leads to the same question as the already-used branch.

### Modern GCC build

`make MODERN_GCC=1` builds everything with a current GCC, into `build/<ver>-modern/`; `shift-check`
takes the variable too. The Makefile's comments give the reason for each flag, and
`tools/setup/setup_ultralib.sh modern` builds the libultra archive. Tested with GCC 14.2 in
mupen64plus (US: title, menus, a new game, the first area, pause; sound. PAL: up to the opening
story), not on a console.

What the source depended on in the SN compiler, corrected for both:

- Functions that ended without their return value return what the ROM left in `$v0`:
  `Obj_BumpActors`, `Spawner_Contact`, `ScriptObj_Contact`, `Solid_Contact`, `Obj_InHitArc`,
  `Dummy_Hit`, `Audio_GetSfxVolume`, `Dissolve_Update`, `Serena_TakeHit`.
- The rumble and audio threads' stack tops were the address of the variable after the stack; they
  are the end of the stack itself.
- `Arrow_Update` read `landed` uninitialized for an arrow that is already stuck: it starts `TRUE`.
- `memcpy` and `memset` returned the end of the destination. They return its start, as a compiler
  that calls them expects; nothing in the game reads the result.
- `fatal_error` and `sprintf` read their arguments through `va_arg`.
- `ALIGNED(n)` (`macros.h`) marks the variables that DMA, the RSP or the RDP use, and byte-array
  thread stacks: the SN build aligns every variable by its size, a current GCC by its element type.

### Fade that never ended

`Fade_Update` steps the dissolve twice a frame, but took "all shown" only from the first step and
"all hidden" only from the second. At a steady 60 frames a second the last entry always came in the
second step: after the logos the screen stayed black and the title never loaded (seen with the SN
build of this branch in mupen64plus). It takes either result from either step.

### PAL icon table overrun

`gIconTable` had 274 entries in both versions, but PAL's extra pause title moves the later icons up
by two, to slot 275. The last two were written over the variables after the table: in this branch's
layout `gPlayer` and `gSectorWeather`, so the PAL build crashed in `Area_Enter` before the title. It
has `ICON_COUNT` entries (`include/ids/slots.h`), 276 in PAL.
