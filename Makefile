# Hercules: The Legendary Journeys (N64) decompilation
#
#   make split   [VERSION=us|p1999|p2000]   regenerate asm/ + assets/ with splat
#   make         [VERSION=...]              build and verify against the original ROM
#   make all-versions                       split + build + verify every version
#   make clean / distclean
#
# One codebase builds every version; VERSION selects config/<ver>/ and the -DVERSION_* macro.

VERSION ?= us
VERSIONS := us p1999 p2000

BASEROM_us    := baserom.z64
BASEROM_p1999 := prototype-1999.z64
BASEROM_p2000 := prototype-2000.z64
BASEROM := $(BASEROM_$(VERSION))
ifeq ($(BASEROM),)
$(error Unknown VERSION '$(VERSION)'; expected one of: $(VERSIONS))
endif

BASENAME  := hercules.$(VERSION)
BUILD_DIR := build/$(VERSION)
ASM_DIR   := asm/$(VERSION)
ASSET_DIR := assets/$(VERSION)
CONFIG    := config/$(VERSION)
SPLAT_YAML:= $(CONFIG)/splat.$(VERSION).yaml

ROM := $(BUILD_DIR)/$(BASENAME).z64
ELF := $(BUILD_DIR)/$(BASENAME).elf
LD_SCRIPT := $(BUILD_DIR)/$(BASENAME).ld
LD_MAP := $(BUILD_DIR)/$(BASENAME).map

# ---------------------------------------------------------------- toolchain
CROSS   ?= mips-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
PYTHON  ?= python3
SPLAT   ?= splat

ASFLAGS := -G0 -EB -march=vr4300 -mabi=32 -mips3 -Iinclude -I.
LDFLAGS := -T $(LD_SCRIPT) -T config/n64_fixed_syms.ld -T $(CONFIG)/undefined_syms_auto.txt -T $(CONFIG)/undefined_funcs_auto.txt \
           -Map $(LD_MAP) --no-check-sections

# C compilation (SN ccn64 2.7.2 + asn64) is not wired yet; see docs/compiler.md.

# ---------------------------------------------------------------- sources
S_FILES   := $(shell find $(ASM_DIR) -name '*.s' 2>/dev/null)
BIN_FILES := $(shell find $(ASSET_DIR) -maxdepth 1 -name '*.bin' 2>/dev/null)
O_FILES   := $(foreach f,$(S_FILES),$(BUILD_DIR)/$(f:.s=.o)) \
             $(foreach f,$(BIN_FILES),$(BUILD_DIR)/$(f:.bin=.o))

.PHONY: all split verify clean distclean all-versions atlas lint
.DEFAULT_GOAL := all

all: verify

split:
	$(PYTHON) tools/atlas/atlas.py gen
	rm -rf $(ASM_DIR) $(ASSET_DIR) $(LD_SCRIPT)
	$(SPLAT) split $(SPLAT_YAML)

$(LD_SCRIPT):
	@echo "Missing $(LD_SCRIPT); run 'make split VERSION=$(VERSION)' first" && false

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/$(ASSET_DIR)/%.o: $(ASSET_DIR)/%.bin
	@mkdir -p $(dir $@)
	$(OBJCOPY) -I binary -O elf32-tradbigmips -B mips $< $@

$(ELF): $(O_FILES) $(LD_SCRIPT)
	$(LD) $(LDFLAGS) -o $@

$(ROM): $(ELF)
	$(OBJCOPY) -O binary $< $@

verify: $(ROM)
	@$(PYTHON) tools/verify_rom.py $(ROM) $(BASEROM)

all-versions:
	@set -e; for v in $(VERSIONS); do $(MAKE) --no-print-directory split VERSION=$$v; $(MAKE) --no-print-directory VERSION=$$v; done

atlas:
	$(PYTHON) tools/atlas/atlas.py gen

lint:
	$(PYTHON) tools/atlas/atlas.py lint

clean:
	rm -rf $(BUILD_DIR)

distclean:
	rm -rf build asm assets
