# Hercules: The Legendary Journeys (N64) decompilation
#
#   make setup   [VERSION=us|p1999|p2000|pal]   prepare the first build: tools, libraries, split
#   make split   [VERSION=...]                  regenerate asm/ + assets/ with splat
#   make         [VERSION=...]                  build the ROM: shiftable (code, data and assets
#                                               free to move), padded, header CRC recomputed
#   make verify  [VERSION=...]                  check the code against the original ROM (the assets
#                                               are rebuilt with zero padding: tools/verify_code.py)
#   make SHIFT_PAD=0x10                         link with that many bytes inserted at the start of
#                                               each section class, into build/<ver>/shift/ (test)
#   make shift-check [VERSION=...]              link with SHIFT_PAD and check every address moved
#   make all-versions                       split + build + verify every version
#   make clean / distclean
#
# One codebase builds every version; VERSION selects config/<ver>/ and the -DVERSION_* macro.
# C: src/ (game) and lib/<lib>/src/ (libraries), shared by all versions; INCLUDE_ASM pulls
# asm/<ver>/nonmatchings/<tu>/<func>.s. libultra is linked from the ultralib submodule's
# libgultra 2.0I archive (tools/setup/setup_ultralib.sh).

# no built-in rules: splat's .d files -include a .d per object, which `%: %.o` would try to make
MAKEFLAGS += --no-builtin-rules

VERSION ?= us
VERSIONS := us p1999 p2000 pal

BASEROM_us    := baserom.z64
BASEROM_p1999 := prototype-1999.z64
BASEROM_p2000 := prototype-2000.z64
BASEROM_pal   := baserom-pal.z64
BASEROM := $(BASEROM_$(VERSION))
VERSION_DEFINE_us    := VERSION_US
VERSION_DEFINE_p1999 := VERSION_P1999
VERSION_DEFINE_p2000 := VERSION_P2000
VERSION_DEFINE_pal   := VERSION_PAL
ifeq ($(BASEROM),)
$(error Unknown VERSION '$(VERSION)'; expected one of: $(VERSIONS))
endif
ifeq ($(filter setup clean distclean,$(MAKECMDGOALS))$(wildcard lib/libmus/src/player.c),)
$(error Missing lib/libmus/src; run 'make setup')
endif

BASENAME  := hercules.$(VERSION)
BUILD_DIR := build/$(VERSION)
ASM_DIR   := asm/$(VERSION)
ASSET_DIR := assets/$(VERSION)
OVERRIDE_DIR := overrides/$(VERSION)
OVERRIDE_LIST := $(BUILD_DIR)/overrides.list
CONFIG    := config/$(VERSION)
SPLAT_YAML:= $(CONFIG)/splat.$(VERSION).yaml

# The ROM layout is `spec`: cpp with the version macro, then tools/mkldscript.py writes the
# linker script. SHIFT_PAD links the same objects into build/<ver>/shift/ (spec: -DSHIFT_PAD).
ifdef SHIFT_PAD
OUT_DIR := $(BUILD_DIR)/shift
SPEC_DEFINES := -DSHIFT_PAD=$(SHIFT_PAD)
else
OUT_DIR := $(BUILD_DIR)
SPEC_DEFINES :=
endif
ROM := $(OUT_DIR)/$(BASENAME).z64
ELF := $(OUT_DIR)/$(BASENAME).elf
SPEC := spec
SPEC_PROCESSED := $(OUT_DIR)/spec
LD_SCRIPT := $(OUT_DIR)/$(BASENAME).ld
LD_MAP := $(OUT_DIR)/$(BASENAME).map

# ---------------------------------------------------------------- toolchain
CROSS   ?= mips-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
PYTHON  ?= python3
SPLAT   ?= splat

ASFLAGS := -G0 -EB -march=vr4300 -mabi=32 -mips3 -Iinclude -I.
LDFLAGS := -T $(LD_SCRIPT) -T config/n64_fixed_syms.ld -T config/bounds.ld -T $(CONFIG)/alias_syms.txt -Map $(LD_MAP) --no-check-sections \
           --no-warn-rwx-segments
# keep the relocations in the ELF for tools/verify_code.py and tools/shift_check.py
LDFLAGS += --emit-relocs

# C: SN cc1n64 (GCC 2.7.2 Build 0001) -O2 -G0; asn64 syntax via modern-asn64 + GNU as (docs/compiler.md)
CPP     := $(CROSS)cpp
SN_DIR  := tools/sn
CC1     := wibo $(SN_DIR)/gcc-2.7.2-sn0001/cc1n64.exe
ASN64   := $(PYTHON) tools/modern-asn64/modern-asn64.py
CPPFLAGS := -nostdinc -undef -P -D__GNUC__=2 -D__OPTIMIZE__ -Dmips -D__mips__ -D__mips \
            -D_MIPS_SZINT=32 -D_MIPS_SZLONG=32 -D_LANGUAGE_C -D_MIPSEB -D__CHAR_UNSIGNED__ \
            -D$(VERSION_DEFINE_$(VERSION)) -DBUILD_VERSION=VERSION_I -DF3DEX_GBI_2 -Iinclude -I. \
            -Iultralib/include -I$(BUILD_DIR)/include
CFLAGS  := -quiet -G0 -O2
# game code: no builtins (fabsf is always called, never abs.s); sqrtf -> __builtin_sqrtf in common.h
$(BUILD_DIR)/src/%.o: CFLAGS += -fno-builtin
# zlib is its own 1.0.8 source; lib/zlib/include has the few libc headers it includes
$(BUILD_DIR)/lib/zlib/src/%.o: CPPFLAGS += -Ilib/zlib/include
# libmus is its own 3.14 source (lib/libmus/README.md): <libaudio.h> from PR/, and the libultra 2.0I
# name init_lpfilter (its makefile's USE_OLD_LIBRARY)
$(BUILD_DIR)/lib/libmus/src/%.o: CPPFLAGS += -Iultralib/include/PR -D_OLD_AUDIO_LIBRARY
# libgcc was built without inlining: __udivmoddi4 is a separate function after __udivdi3
$(BUILD_DIR)/lib/gcc/src/%.o: CFLAGS += -fno-inline
C_ASFLAGS := -EB -march=vr4300 -mtune=vr4300 -G0 -I. -Iinclude

# ---------------------------------------------------------------- sources
# Every object the spec includes (C, hand-written asm, splat's bins and microcode).
SPEC_CPP := $(CPP) -P -undef -D$(VERSION_DEFINE_$(VERSION)) $(SPEC_DEFINES)
SPEC_SUBST := sed -e 's|$$(BUILD_DIR)|$(BUILD_DIR)|g' -e 's|$$(VERSION)|$(VERSION)|g'
O_FILES := $(sort $(shell $(SPEC_CPP) $(SPEC) 2>/dev/null | $(SPEC_SUBST) | \
             sed -n 's/^[[:space:]]*include\(section [^ ]*\)\{0,1\} "\(.*\.o\)".*/\2/p'))

.PHONY: all setup extract split verify progress print-cpp clean distclean all-versions atlas lint shift-check FORCE
.DEFAULT_GOAL := all

all: $(ROM)

# everything the first build needs: tools, library sources, libultra (whatever is missing), then the split
setup:
	@PYTHON="$(PYTHON)" tools/setup/setup.sh $(BASEROM)
	@$(MAKE) --no-print-directory split VERSION=$(VERSION)

split:
	$(PYTHON) tools/atlas/atlas.py gen
	rm -rf $(ASM_DIR) $(ASSET_DIR)
	$(SPLAT) split $(SPLAT_YAML)
	$(PYTHON) tools/libherc/code_inc.py $(VERSION) --split

# every asset of the ROM in a standard format, for research (tools/libherc/extract.py)
extract:
	$(LIBHERC).extract -v $(VERSION)

# rewritten only when it changes (the defines, e.g. SHIFT_PAD, are not a file)
$(SPEC_PROCESSED): $(SPEC) FORCE
	@mkdir -p $(dir $@)
	@$(SPEC_CPP) $(SPEC) | $(SPEC_SUBST) > $@.tmp
	@cmp -s $@.tmp $@ && rm $@.tmp || mv $@.tmp $@

FORCE:

$(LD_SCRIPT): $(SPEC_PROCESSED) tools/mkldscript.py
	$(PYTHON) tools/mkldscript.py $< $@

# image data in the C (`#include "assets/code/<sym>.inc.c"`), written from assets/<ver>/code/
# (PNG or .bin, split from the ROM) or overrides/<ver>/code/
CODE_INC_STAMP := $(BUILD_DIR)/include/assets/code.stamp
$(CODE_INC_STAMP): $(wildcard $(ASSET_DIR)/code/* $(OVERRIDE_DIR)/code/*) $(OVERRIDE_LIST) atlas/symbols.csv \
		tools/libherc/code_inc.py tools/libherc/codecs.py $(shell grep -rl 'assets/code/' src 2>/dev/null)
	@mkdir -p $(dir $@)
	$(PYTHON) tools/libherc/code_inc.py $(VERSION)
	@touch $@

# each initializer comes from the stamp's run (rewritten only when it changes), so an object
# that includes one compares against its new time
$(BUILD_DIR)/include/assets/code/%.inc.c: $(CODE_INC_STAMP)
	@:

.SECONDEXPANSION:
# C file -> preprocessed -> cc1n64 asm -> object; also rebuilt when its INCLUDE_ASM'd asm changes.
$(BUILD_DIR)/%.o: %.c $$(wildcard $(ASM_DIR)/nonmatchings/$$*/*.s) | $(CODE_INC_STAMP)
	@mkdir -p $(dir $@)
	$(CPP) $(CPPFLAGS) -MMD -MP -MT $@ -MF $(@:.o=.d) -o $(@:.o=.i) $<
	$(CC1) $(CFLAGS) $(@:.o=.i) -o $(@:.o=.cc.s)
	$(ASN64) $(AS) $(@:.o=.cc.s) $(C_ASFLAGS) -o $@

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

# libultra (splat segment type `ultralib`): the archive members, each with the commons the
# atlas places in it, and labels.ld (tools/ultralib.py); one run writes every object of the version.
ULTRALIB_A := ultralib/build/I/libgultra/libgultra.a
ULTRALIB_STAMP := $(BUILD_DIR)/lib/libultra/objects.stamp
$(ULTRALIB_A):
	@echo "Missing $(ULTRALIB_A); run tools/setup/setup_ultralib.sh" && false

$(ULTRALIB_STAMP): $(ULTRALIB_A) atlas/symbols.csv $(SPLAT_YAML) tools/ultralib.py
	@mkdir -p $(dir $@)
	$(PYTHON) tools/ultralib.py objs $(VERSION)
	@touch $@

$(BUILD_DIR)/lib/libultra/src/%.o: $(ULTRALIB_STAMP)
	@:

$(BUILD_DIR)/$(ASSET_DIR)/%.o: $$(firstword $$(wildcard $(OVERRIDE_DIR)/$$*.bin) $(ASSET_DIR)/$$*.bin) $(OVERRIDE_LIST)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -I binary -O elf32-tradbigmips -B mips $< $@

# ---------------------------------------------------------------- assets (tools/libherc)
# Splat writes each asset as editable files under assets/<ver>/; these rules build them back.
# A file under overrides/<ver>/ (same path) is used instead: a mod commits only what it changes.
LIBHERC := PYTHONPATH=tools $(PYTHON) -m libherc

# the override files, rewritten only when the set changes (a removed override is no prerequisite)
$(OVERRIDE_LIST): FORCE
	@mkdir -p $(dir $@)
	@find $(OVERRIDE_DIR) -type f 2>/dev/null | sort > $@.tmp; cmp -s $@.tmp $@ && rm $@.tmp || mv $@.tmp $@
HOSTCC  ?= cc

# zlib 1.0.8 deflate, which the resource archive was compressed with (libherc/deflate.py)
DEFLATE108 := build/tools/deflate108
$(DEFLATE108): $(wildcard tools/deflate108/*.c tools/deflate108/*.h)
	@mkdir -p $(dir $@)
	$(HOSTCC) -O2 -w -Itools/deflate108 -o $@ $(filter %.c,$^)

# resource archive: assets/<ver>/rsc/ (one file per resource + rsc.json) -> rsc.bin; the packer
# also rewrites each model's model.gfx.c, a view and not an input
RSC_SRC := $(ASSET_DIR)/rsc
RSC_BIN := $(BUILD_DIR)/$(ASSET_DIR)/rsc.bin
RSC_FILES := $(filter-out %.gfx.c,$(wildcard $(RSC_SRC)/* $(RSC_SRC)/*/* $(OVERRIDE_DIR)/rsc/* $(OVERRIDE_DIR)/rsc/*/*))
$(RSC_BIN): $(RSC_SRC)/rsc.json $(RSC_FILES) $(OVERRIDE_LIST) $(DEFLATE108) $(wildcard tools/libherc/*.py) \
		include/types/dialog.h include/ids/items.h
	$(LIBHERC).rsc_pack $(RSC_SRC) $@ --override $(OVERRIDE_DIR)/rsc --cache $(BUILD_DIR)/rsc_cache

$(RSC_SRC)/rsc.json:
	@echo "Missing $@; run 'make split VERSION=$(VERSION)' first" && false

# libmus wave banks: assets/<ver>/audio/bankN/ (bank.json + samples/*.aifc) -> bankN_ptr.bin, bankN_wave.bin
$(BUILD_DIR)/$(ASSET_DIR)/audio/bank%_ptr.bin $(BUILD_DIR)/$(ASSET_DIR)/audio/bank%_wave.bin: \
		$(ASSET_DIR)/audio/bank%/bank.json $$(wildcard $(ASSET_DIR)/audio/bank$$*/samples/*.aifc) \
		$$(wildcard $(OVERRIDE_DIR)/audio/bank$$*/*.json $(OVERRIDE_DIR)/audio/bank$$*/samples/*.aifc) $(OVERRIDE_LIST) \
		tools/libherc/banks.py tools/libherc/vadpcm.py
	$(LIBHERC).banks pack $(ASSET_DIR)/audio/bank$* $(BUILD_DIR)/$(ASSET_DIR)/audio/bank$*_ptr.bin \
		$(BUILD_DIR)/$(ASSET_DIR)/audio/bank$*_wave.bin --override $(OVERRIDE_DIR)/audio/bank$*

# libmus songs and sound effect banks: assets/<ver>/audio/seq_NN.mus, bankN_tbl.mus -> .bin
$(BUILD_DIR)/$(ASSET_DIR)/%.bin: $$(firstword $$(wildcard $(OVERRIDE_DIR)/$$*.mus) $(ASSET_DIR)/$$*.mus) $(OVERRIDE_LIST) \
		tools/libherc/mus.py
	$(LIBHERC).mus pack $< $@

# packed assets are kept (make would delete them as intermediate files)
.PRECIOUS: $(BUILD_DIR)/$(ASSET_DIR)/audio/bank%_ptr.bin $(BUILD_DIR)/$(ASSET_DIR)/audio/bank%_wave.bin \
	$(BUILD_DIR)/$(ASSET_DIR)/%.bin

# an asset the build packed (above) -> object
$(BUILD_DIR)/$(ASSET_DIR)/%.o: $(BUILD_DIR)/$(ASSET_DIR)/%.bin
	$(OBJCOPY) -I binary -O elf32-tradbigmips -B mips $< $@

$(ELF): $(O_FILES) $(LD_SCRIPT) $(ULTRALIB_STAMP) $(CONFIG)/alias_syms.txt config/bounds.ld
	$(LD) $(LDFLAGS) -o $@

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) tools/romfix.py $@

verify: $(ROM)
	@$(PYTHON) tools/verify_code.py $(ROM) $(ELF) $(BASEROM)

all-versions:
	@set -e; for v in $(VERSIONS); do $(MAKE) --no-print-directory split VERSION=$$v; $(MAKE) --no-print-directory VERSION=$$v verify; done

# link with SHIFT_PAD (every section class moves) and check that every address in the ROM moved
shift-check:
	$(MAKE) --no-print-directory VERSION=$(VERSION)
	$(MAKE) --no-print-directory VERSION=$(VERSION) SHIFT_PAD=0x10
	$(PYTHON) tools/shift_check.py $(VERSION)

# matched-code report for VERSION (tools/progress.py builds and verifies it first)
progress:
	@$(PYTHON) tools/progress.py $(VERSION)

# the C preprocessor command of this VERSION, for tools
print-cpp:
	@echo $(CPP) $(CPPFLAGS)

atlas:
	$(PYTHON) tools/atlas/atlas.py gen

lint:
	$(PYTHON) tools/atlas/atlas.py lint
	$(PYTHON) tools/gen_c.py --check
	$(PYTHON) tools/sect_split.py --check
	$(PYTHON) tools/rsc.py ids --check

-include $(shell find $(BUILD_DIR) -name '*.d' 2>/dev/null)

clean:
	rm -rf $(BUILD_DIR)

distclean:
	rm -rf build asm assets
