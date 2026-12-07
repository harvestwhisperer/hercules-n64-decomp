"""splat segment type `fxbank`: a libmus sound effect bank as text.

    - [0xBA5820, fxbank, audio/bank2_tbl]

Writes assets/<ver>/audio/bank2_tbl.mus (libherc.mus: each effect as commands and notes), or
bank2_tbl.bin when the text would not build back to the same bytes; the build assembles the
`.mus` (Makefile).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from song import N64SegSong  # noqa: E402


class N64SegFxbank(N64SegSong):
    KIND = "fxbank"
