# Hercules: The Legendary Journeys (N64) decompilation

A matching decompilation of *Hercules: The Legendary Journeys* for the Nintendo 64, covering
the US and European releases and two prototype builds from one codebase.

**Status:** all four versions rebuild byte-identically from from the C code with one shared source tree. 
libmus and zlib are their original sources plus small patches, libgcc and libsn's host I/O are matching C, 
and libultra is linked from ultralib.

| Version | ROM file (not included) | sha1 |
|---|---|---|
| US retail | `baserom.z64` | `5c3c4345be505763fc51a9e3713f5787e4044646` |
| Europe retail | `baserom-pal.z64` | `d2e26f4aecf488f87e1ab36395280385b060d229` |
| Prototype ("1999") | `prototype-1999.z64` | `be4b9ea4c81b1555d1099fb4815409e56d09368e` |
| Prototype ("2000") | `prototype-2000.z64` | `f00eca97139ba1df4b1ca97c69e2cd5c6960f4a3` |

## AI Disclosure

The game was 100% decompiled via Claude Opus with some human guidance and project scaffolding.

## Setup

Requirements: `mips-linux-gnu-` binutils and cpp, a host C compiler, curl, Python 3 with pip, [wibo](https://github.com/decompals/wibo)
(for the SN toolchain).

```
# place the ROMs in the repo root
make setup                       # installs what is missing, then splits the us ROM
make -j                          # build and verify us
make all-versions                # split + build + verify every version
```

`make setup` installs the Python packages (`tools/requirements.txt`) and runs the scripts in
`tools/setup/`: `setup_sn.sh` downloads the SN Systems toolchains, `setup_libmus.py` the libmus
source, and `setup_ultralib.sh` builds libgultra 2.0I from the ultralib submodule (it downloads its
GCC). Another version: `make setup VERSION=pal && make -j VERSION=pal` (`us`, `pal`, `p1999`,
`p2000`).

Progress: `make progress VERSION=us` reports matched code for one version; `tools/progress.py`
reports all four. Both need `make split` first. "done" counts matched C, hand-written asm (the boot stub and libsn's
exception layer) and libultra (linked from ultralib's source); "matched" counts C only.

Layout: game code in `src/`, libraries in `lib/<lib>/src/` (libmus, zlib, gcc, libsn); libultra is
linked from the `ultralib` submodule's libgultra 2.0I archive; `asm/<version>/` is generated per
version and pulled in by `INCLUDE_ASM`.

## Modding

Modding is supported via the dev (basic shiftability with no code changes) and dev-qol (shiftability with some quality 
of life fixes) branches.

### Modern GCC

On `dev-qol`, `make MODERN_GCC=1 [VERSION=pal]` compiles the game and every library, libultra too,
with the system's `mips-linux-gnu-gcc` instead of the SN and KMC compilers. The ROM goes to
`build/<version>-modern/`, next to the normal build. Run `make split` for the version first. Tested
with GCC 14.2, in mupen64plus only: not on a console yet.

## Documentation

- `CLAUDE.md` — project rules and workflow
- `atlas/README.md` — symbol/type/TU registry and how to change it
- `docs/engine.md` — how the engine works: runtime, objects, levels, rendering, audio, formats
- `docs/resources.md` — resource archive entry formats
- `docs/assets.md` — asset extraction and converted formats
- `docs/compiler.md` — toolchain identification and evidence
- `docs/rom_layout.md` — ROM map
- `docs/versions.md` — how the four builds relate
- `docs/version_diffs.md` — code differences between versions
- `docs/nonmatching.md` — non-matching functions: tiers, recipes, permuter workflow
- `docs/game_bugs.md` — bugs in the original game code
- `docs/roadmap.md` — plan and status
