"""splat segment type `rsc`: the resource archive, written as one file per resource.

    - name: rsc
      type: rsc
      start: 0xBCBC0

Writes assets/<ver>/rsc/ (libherc.rsc_split: each resource as its type's editable file, plus
rsc.json); the build packs it back into the archive (libherc.rsc_pack, Makefile).
"""
import sys
from pathlib import Path

from splat.segtypes.common.bin import CommonSegBin
from splat.util import options

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from libherc import rsc_split  # noqa: E402


class N64SegRsc(CommonSegBin):
    def split(self, rom_bytes):
        out = options.opts.asset_path / "rsc"
        ver = options.opts.asset_path.name
        s = rsc_split.split(ver, rom_bytes[self.rom_start:self.rom_end], out)
        self.log(f"Wrote {s['entries']} resources ({s['converted']} converted, {s['padding_only']} of them "
                 f"with zero padding) to {out}")
