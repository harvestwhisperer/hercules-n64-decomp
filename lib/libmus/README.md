# libmus 3.14 (altered)

Software Creations' N64 music library ("Nintendo 64 Music Tools Programmers Library", (c) 1997/1998
Software Creations (Holdings) Ltd.), version 3.14, as Hercules links
it: the seven objects `player`, `player_fx`, `aud_dma`, `aud_sched`, `aud_thread`, `aud_samples`,
`lib_memory`, plus the headers they include. `player.c` `#include`s `player_commands.c`,
`player_api.c` and `player_fifo.c`; those three are not objects of their own.

**This is an altered version.** Hercules' copy predates three changes dated in the 3.14 comments,
so they are reverted here:

- 98.12.15 `__MusIntGetNewNote`: rests store their velocity again;
- 99.01.12 (v3.13) `__MusIntDmaSample`: no `keep_count` refresh on a buffer hit;
- 99.01.29 `__MusIntProcessEnvelope`: the `env_count` decrement and check are back.

Otherwise the files are the 3.14 source. It is proprietary, so `src/` is not in this repository:
`tools/setup/setup_libmus.py` downloads it and makes the changes. `libmus.h` is the
public API the game includes (`src/game/core/audio.h`).

Build settings (`Makefile`): `SUPPORT_NAUDIO` and `_AUDIODEBUG` off (`libaudio.h`, release
build), `_OLD_AUDIO_LIBRARY` on (libultra 2.0I's `init_lpfilter`, before 2.0J's
`_init_lpfilter`). Compiled like the game's C (SN cc1n64 2.7.2, `-O2 -G0`), every object matches
the ROM in all four versions (`docs/compiler.md`).
