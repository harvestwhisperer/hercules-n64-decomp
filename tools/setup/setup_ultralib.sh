#!/bin/sh
# Build libgultra 2.0I from the ultralib submodule (decompals/ultralib); the build links its objects.
#
#   tools/setup/setup_ultralib.sh          with ultralib's own GCC 2.7.2, into ultralib/build/I/
#                                          (its setup downloads GCC and binutils to ultralib/tools/)
#   tools/setup/setup_ultralib.sh modern   with ${CROSS}gcc, into ultralib/build/modern/I/
#                                          (make MODERN_GCC=1 runs this)
set -e
cd "$(dirname "$0")/../.."
[ -e ultralib/Makefile ] || git submodule update --init ultralib

if [ "$1" = modern ]; then
  CROSS="${CROSS:-mips-linux-gnu-}"
  log=ultralib/build/modern/I.log
  mkdir -p "$(dirname "$log")"
  echo "building libgultra 2.0I with ${CROSS}gcc (log: $log)"
  # What ultralib's modern makefile leaves out:
  # - AS: a Linux toolchain assembles position-independent code by default, and `la` then loads
  #   from a GOT that does not exist here
  # - WARNINGS (part of its CFLAGS; its -Wno- options GCC 14 needs are repeated):
  #   -fno-merge-constants keeps strings in .rodata, the only read-only section the linker script takes
  # - CPATH: include/sgidefs.h includes "gcc/sgidefs.h", which is in include/compiler/
  CPATH="$PWD/ultralib/include/compiler" make -C ultralib VERSION=I TARGET=libgultra MODERN_GCC=1 \
    BUILD_ROOT=build/modern CROSS="$CROSS" \
    AS="${CROSS}gcc -x assembler-with-cpp -mno-abicalls -fno-PIC" \
    WARNINGS="-fno-merge-constants -w -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration" \
    -j"${JOBS:-$(nproc)}" > "$log" 2>&1 || { tail -20 "$log"; exit 1; }
  exit
fi

make -C ultralib VERSION=I TARGET=libgultra MODERN_LD=1 setup
make -C ultralib VERSION=I TARGET=libgultra MODERN_LD=1 -j"$(nproc)"
