"""splat segment type `ultralib`: a libultra object linked from ultralib's libgultra 2.0I archive.

    - [0x97AC0, ultralib, lib/libultra/src/os/createthread]

The object is the archive member (the Makefile extracts `<name>.o` from
ultralib/build/I/libgultra/libgultra.a to build/<ver>/<tu>.o); there is no source file in this
repo, the source is ultralib/src/. The code is still disassembled into asm/<ver>/matchings/<tu>/
for reference. A data-only object (vitbl, the vimodes, libm_vals) is a zero-length segment at its
place in link order; its sections are linked from the object like every other one. The
object's .bss entry also takes its COMMON and .scommon, so each common lies in the .bss of the
first object that declares it, as in the ROM.
"""
from splat.segtypes.common.c import CommonSegC


class N64SegUltralib(CommonSegC):
    def get_linker_entries(self):
        # runs before the entries of the object's .bss sibling are made (text precedes bss)
        for sibling in self.siblings.values():
            sibling.bss_contains_common = True
        return super().get_linker_entries()
