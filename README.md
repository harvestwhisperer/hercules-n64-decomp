# Hercules: The Legendary Journeys (N64) decompilation

A research decompilation of *Hercules: The Legendary Journeys* for the Nintendo 64, covering
the US and European releases and two prototype builds from one codebase.

**Status:** all four versions rebuild byte-identically from one shared source tree: C files of
`INCLUDE_ASM` stubs (no decompiled functions yet) plus hand-written `.s`.
See `docs/roadmap.md`.

| Version | ROM file (not included) | sha1 |
|---|---|---|
| US retail | `baserom.z64` | `5c3c4345be505763fc51a9e3713f5787e4044646` |
| Europe retail | `baserom-pal.z64` | `d2e26f4aecf488f87e1ab36395280385b060d229` |
| Prototype ("1999") | `prototype-1999.z64` | `be4b9ea4c81b1555d1099fb4815409e56d09368e` |
| Prototype ("2000") | `prototype-2000.z64` | `f00eca97139ba1df4b1ca97c69e2cd5c6960f4a3` |

## Setup

Requirements: `mips-linux-gnu-` binutils, Python 3, [wibo](https://github.com/decompals/wibo)
(for the SN toolchain).

```
pip install --user -r tools/requirements.txt
tools/setup/setup_sn.sh          # SN Systems toolchains (see the script for sources)
tools/setup/setup_ultralib.sh    # libgultra 2.0I from the ultralib submodule (downloads its GCC)
tools/setup/setup_libmus.py      # downloads the libmus source
# place the ROMs in the repo root
make all-versions                # split + build + verify every version
```

Single version: `make split VERSION=us && make -j VERSION=us` (`us`, `pal`, `p1999`, `p2000`).

Progress: `make progress VERSION=us` reports matched code for one version; `tools/progress.py`
reports all four. Both need `make split` first. "done" counts matched C plus libultra (linked from
ultralib's source); "matched" counts C only.

Layout: game code in `src/`, libraries in `lib/<lib>/src/` (libmus, zlib, gcc, libsn); libultra is
linked from the `ultralib` submodule's libgultra 2.0I archive; `asm/<version>/` is generated per
version and pulled in by `INCLUDE_ASM`.

## Documentation

- `CLAUDE.md` — project rules and workflow
- `atlas/README.md` — symbol/type/TU registry and how to change it
- `docs/compiler.md` — toolchain identification and evidence
- `docs/rom_layout.md` — ROM map
- `docs/versions.md` — how the four builds relate
- `docs/roadmap.md` — plan and status
