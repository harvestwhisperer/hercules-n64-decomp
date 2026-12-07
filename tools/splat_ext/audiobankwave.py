"""splat segment type `audiobankwave`: the wave data of a libmus bank, which the `audiobank`
segment before it writes (audiobank.py); this one writes nothing."""
from splat.segtypes.common.bin import CommonSegBin


class N64SegAudiobankwave(CommonSegBin):
    def split(self, rom_bytes):
        pass
