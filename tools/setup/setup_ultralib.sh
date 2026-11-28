#!/bin/sh
# Build libgultra 2.0I from the ultralib submodule (decompals/ultralib); the build links its objects.
# ultralib's setup downloads its own GCC 2.7.2 / binutils into ultralib/tools/ (gitignored there).
set -e
cd "$(dirname "$0")/../.."
git submodule update --init ultralib
make -C ultralib VERSION=I TARGET=libgultra MODERN_LD=1 setup
make -C ultralib VERSION=I TARGET=libgultra MODERN_LD=1 -j"$(nproc)"
