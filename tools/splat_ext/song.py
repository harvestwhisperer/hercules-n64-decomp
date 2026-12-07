"""splat segment type `song`: a libmus song as text.

    - [0xFD5420, song, audio/seq_00]

Writes assets/<ver>/audio/seq_00.mus (libherc.mus: the channels as commands and notes), or
seq_00.bin when the text would not build back to the same bytes; the build assembles the `.mus`
(Makefile).
"""
import sys
from pathlib import Path

from splat.segtypes.common.bin import CommonSegBin
from splat.util import log, options

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from libherc import mus  # noqa: E402


class N64SegSong(CommonSegBin):
    KIND = "song"

    def split(self, rom_bytes):
        stem = options.opts.asset_path / self.dir / self.name
        path, err = mus.split(self.KIND, rom_bytes[self.rom_start:self.rom_end], stem)
        if err:
            log.write(f"{self.name}: kept as .bin ({err})", status="warn")
        self.log(f"Wrote {self.name} to {path}")
