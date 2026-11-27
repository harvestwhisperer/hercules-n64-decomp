#!/usr/bin/env bash
# Install the SN Systems N64 toolchains into tools/sn/ (gitignored; proprietary binaries).
#
#   tools/setup/setup_sn.sh
#
# Kits (Windows PE executables, run under wibo):
#   tools/sn/gcc-2.7.2-sn0001/  cc1n64 "2.7.2.SN32.3.7 Build 0001" + Psy-Q ASN64 2.56
#   tools/sn/gcc-2.8.1-sn/      cc1n64 "2.8.1 SN32 BUILD 4.0.0010" + SN ASN64 2.78
#   tools/sn/psyq-obj-parser    SN/Psy-Q object -> ELF converter (for the real-asn64 path)
#   tools/sn/modern-asn64.py    asn64 emulator in front of GNU as (accepts splat's GNU-syntax asm)
#
# Sources default to external/; override
# with SN272_DIR / SN281_DIR / OBJPARSER / MODERN_ASN64. The 2.8.1 cc1n64 is also published at
# github.com/marijnvdwerf/sn64 (release 1,0,0,2).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SN272_DIR="${SN272_DIR:-external/toolchains/gcc-2.7.2-sn0001}"
SN281_DIR="${SN281_DIR:-external/toolchains/gcc-2.8.1-sn}"
OBJPARSER="${OBJPARSER:-external/toolchains/psyq-obj-parser/psyq-obj-parser}"
MODERN_ASN64="${MODERN_ASN64:-external/paperboy-n64/tools/modern-asn64}"
DST="$ROOT/tools/sn"

install_kit() {  # src dst
  mkdir -p "$2"
  for f in cc1n64.exe asn64.exe; do cp "$1/$f" "$2/$f"; done
  chmod +x "$2"/*.exe
}
install_kit "$SN272_DIR" "$DST/gcc-2.7.2-sn0001"
install_kit "$SN281_DIR" "$DST/gcc-2.8.1-sn"
cp "$OBJPARSER" "$DST/psyq-obj-parser" && chmod +x "$DST/psyq-obj-parser"
cp "$MODERN_ASN64/modern-asn64.py" "$DST/modern-asn64.py"
[ -f "$MODERN_ASN64/LICENSE" ] && cp "$MODERN_ASN64/LICENSE" "$DST/modern-asn64.LICENSE"

command -v wibo >/dev/null || echo "warning: wibo not on PATH (needed to run the .exe tools)"
echo "SN toolchains installed in $DST:"
for k in gcc-2.7.2-sn0001 gcc-2.8.1-sn; do
  printf '  %-18s %s\n' "$k" "$(strings -n 8 "$DST/$k/cc1n64.exe" | grep -E 'SN32' | sed -n 1p)"
done
