"""splat segment type `audiobank`: a libmus wave bank as AIFC samples.

    - [0x77EE60, audiobank, audio/bank1_ptr]       pointer bank ("N64 PtrTablesV2")
    - [0x788280, audiobankwave, audio/bank1_wave]  its wave data ("N64 WaveTables")

The `audiobank` segment writes both as assets/<ver>/audio/bank1/ (libherc.banks: bank.json and
samples/NNN.aifc); the `audiobankwave` segment (audiobankwave.py) writes nothing. The build packs the directory
back into bank1_ptr.bin and bank1_wave.bin (Makefile).
"""
import sys
from pathlib import Path

from splat.segtypes.common.bin import CommonSegBin
from splat.util import log, options

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from libherc import banks  # noqa: E402


class N64SegAudiobank(CommonSegBin):
    def split(self, rom_bytes):
        ptr = rom_bytes[self.rom_start:self.rom_end]
        wave = rom_bytes[self.rom_end:self.rom_end + banks.wave_size(ptr)]
        name = self.name.removesuffix("_ptr")
        out = options.opts.asset_path / self.dir / name
        if not banks.split(ptr, wave, out):
            log.error(f"{self.name}: the bank does not pack back to the same bytes (libherc/banks.py)")
        self.log(f"Wrote {name} to {out}")
