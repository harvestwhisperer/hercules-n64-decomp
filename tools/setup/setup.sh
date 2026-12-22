#!/usr/bin/env bash
# Prepare a fresh clone for its first build; `make setup` runs this, then splits the ROM.
#
#   tools/setup/setup.sh ROM
#
# Checks the system tools, then installs what is missing: the Python packages, the SN toolchains
# (setup_sn.sh), the library sources (setup_libmus.py) and the libultra archive
# (setup_ultralib.sh). What is already there is left alone, so it can be run again at any time.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
ROM="$1"
PYTHON="${PYTHON:-python3}"
# called from make: its flags and VERSION= are not for ultralib's own makefile
unset MAKEFLAGS MFLAGS MAKEOVERRIDES MAKELEVEL VERSION

missing=()
for t in git curl tar make cc "$PYTHON" wibo mips-linux-gnu-{cpp,as,ld,objcopy}; do
  command -v "$t" >/dev/null || missing+=("$t")
done
if [ ${#missing[@]} -gt 0 ]; then
  echo "error: not installed: ${missing[*]}" >&2
  echo "  mips-linux-gnu-*: your distribution's MIPS binutils and cpp (Debian: binutils-mips-linux-gnu, cpp-mips-linux-gnu)" >&2
  echo "  wibo: https://github.com/decompals/wibo/releases, somewhere on PATH" >&2
  exit 1
fi

if ! "$PYTHON" -c 'import splat, spimdisasm, rabbitizer, crunch64, n64img, ipl3checksum, pygfxd, mapfile_parser' 2>/dev/null; then
  echo "== Python packages"
  "$PYTHON" -m pip install -r tools/requirements.txt || {
    echo "error: install tools/requirements.txt yourself (in a virtual environment, or with pip's --break-system-packages), then run 'make setup' again" >&2
    exit 1
  }
fi
command -v splat >/dev/null || { echo "error: splat is installed but not on PATH (pip puts it in ~/.local/bin)" >&2; exit 1; }

if [ ! -e tools/sn/psyq-obj-parser ]; then  # the last file setup_sn.sh installs
  echo "== SN toolchains"
  tools/setup/setup_sn.sh
fi
if [ ! -e lib/libmus/src/player.c ]; then
  echo "== libmus source"
  "$PYTHON" tools/setup/setup_libmus.py
fi
if [ ! -e ultralib/build/I/libgultra/libgultra.a ]; then
  echo "== libultra (ultralib)"
  tools/setup/setup_ultralib.sh
fi

if [ ! -e "$ROM" ]; then
  echo "error: the tools are ready, but $ROM is missing: put it in the repo root and run 'make setup' again" >&2
  exit 1
fi
