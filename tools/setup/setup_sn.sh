#!/usr/bin/env bash
# Install the SN Systems N64 toolchains into tools/sn/ (gitignored; proprietary binaries).
#
#   tools/setup/setup_sn.sh
#
# Kits (Windows PE executables, run under wibo):
#   tools/sn/gcc-2.7.2-sn0001/  cc1n64 "2.7.2.SN32.3.7 Build 0001" + Psy-Q ASN64 2.56 (the build)
#   tools/sn/gcc-2.8.1-sn/      cc1n64 "2.8.1 SN32 BUILD 4.0.0010" + SN ASN64 2.78 (comparison only)
#   tools/sn/psyq-obj-parser    SN/Psy-Q object -> ELF converter (for the real-asn64 path)
#
# Downloads the copies decomp.me uses: github.com/decompme/compilers and
# github.com/marijnvdwerf/sn64. To use local copies instead, set SN272_DIR / SN281_DIR (folders
# with cc1n64.exe and asn64.exe) and OBJPARSER (the psyq-obj-parser file). Every installed file
# is checked against its sha256.
#
# The asn64 emulator in front of GNU as is committed: tools/modern-asn64/.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
DST="$ROOT/tools/sn"
DECOMPME="https://github.com/decompme/compilers/releases/download/compilers"
SN64="https://github.com/marijnvdwerf/sn64/releases/download/1%2C0%2C0%2C2"

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
fetch() { curl -fsSL --retry 3 -o "$2" "$1"; }  # url file

if [ -z "${SN272_DIR:-}" ]; then
  SN272_DIR="$TMP/sn272"; mkdir "$SN272_DIR"
  fetch "$DECOMPME/n64_sn272_0001.tar.gz" "$TMP/sn272.tar.gz"
  tar xzf "$TMP/sn272.tar.gz" -C "$SN272_DIR"
fi
if [ -z "${SN281_DIR:-}" ]; then
  SN281_DIR="$TMP/sn281"; mkdir "$SN281_DIR"
  for f in cc1n64.exe asn64.exe; do fetch "$SN64/$f" "$SN281_DIR/$f"; done
fi
if [ -z "${OBJPARSER:-}" ]; then
  mkdir "$TMP/objparser"
  fetch "$DECOMPME/psyq-obj-parser.tar.gz" "$TMP/objparser.tar.gz"
  tar xzf "$TMP/objparser.tar.gz" -C "$TMP/objparser"
  OBJPARSER="$TMP/objparser/psyq-obj-parser"
fi

install_file() {  # src dst sha256
  echo "$3  $1" | sha256sum -c --quiet - || { echo "error: $1 is not the expected file" >&2; exit 1; }
  mkdir -p "$(dirname "$DST/$2")"
  cp "$1" "$DST/$2" && chmod +x "$DST/$2"
}
install_file "$SN272_DIR/cc1n64.exe" gcc-2.7.2-sn0001/cc1n64.exe f19bab2b617b50ab949e437284f3e2a6b19fe69e6f2e9d54b2994e801bbb5179
install_file "$SN272_DIR/asn64.exe"  gcc-2.7.2-sn0001/asn64.exe  bd3a745f4c6948ce2f1637b07c9bef52ae072b1b22db59f973ea3f89e767bc55
install_file "$SN281_DIR/cc1n64.exe" gcc-2.8.1-sn/cc1n64.exe     d90df1028c46d826e37146dbcc3e3385f78c59e05a9ddd952daa94c9ad379d9c
install_file "$SN281_DIR/asn64.exe"  gcc-2.8.1-sn/asn64.exe      53e3a9f8b7b9a06c8f5a781f01074441df3469e6bbe2df5438ba4e2d8fcf3819
install_file "$OBJPARSER"            psyq-obj-parser             4fba623a31bb5830ceea95b5081bc13504629686b0b4904c533b7be2a5f2377a

command -v wibo >/dev/null || echo "warning: wibo not on PATH (needed to run the .exe tools)"
echo "SN toolchains installed in $DST"
