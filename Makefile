.SUFFIXES:
.SECONDARY:

MAKEFLAGS += --no-print-directory

ifeq ($(OS),Windows_NT)
	$(error "need linux environment, abort)
endif

ifeq ($(strip $(DEVKITPRO)),)
	$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitpro)
endif

ifeq ($(strip $(DEVKITARM)),)
	$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM)
endif

# ==================
# = PROJECT CONFIG =
# ==================

BUILD_NAME := fe6re

ROM := $(BUILD_NAME).gba
ELF := $(ROM:%.gba=%.elf)
MAP := $(ROM:%.gba=%.map)
SYM := $(ROM:%.gba=%.sym)

DEPENDS :=

# `clean` removes every gitignored product (PNG / banim / font bins), so a
# clean tree needs a resource pass before anything can be assembled.  Run it
# in its own make pass and only then build the ROM, otherwise -j would start
# the .s compile before .incbin inputs exist.
.PHONY: all
all: assets
	@$(MAKE) -s $(ROM) $(SYM)

CACHE_DIR := .cache_dir
$(shell mkdir -p $(CACHE_DIR) > /dev/null)

CLEAN_FILES1 :=
CLEAN_FILES2 :=
CLEAN_FILES3 :=
CLEAN_FILES4 :=
CLEAN_DIRS   := $(CACHE_DIR) .release_dir $(shell find -name __pycache__)

# ====================
# = TOOL DEFINITIONS =
# ====================

ifeq ($(OS),Windows_NT)
  EXE := .exe
else
  EXE :=
  UNAME_S := $(shell uname -s)
endif

PYTHON := python3
TOOLCHAIN ?= $(DEVKITARM)
AGBCC_HOME ?= tools/agbcc

ifneq (,$(TOOLCHAIN))
  export PATH := $(TOOLCHAIN)/bin:$(PATH)
endif

PREFIX := arm-none-eabi-

export OBJCOPY := $(PREFIX)objcopy
export AS := $(PREFIX)as
export CC := $(PREFIX)gcc
export CPP := $(PREFIX)cpp
export LD := $(PREFIX)ld
export STRIP := $(PREFIX)strip

GRIT := $(DEVKITPRO)/tools/bin/grit
LZSS := $(DEVKITPRO)/tools/bin/gbalzss
GRITLZ77ARGS      := -gu 16 -gzl -gB 4 -p! -m! -ft bin -fh!
GRIT4BPPARGS      := -gu 16 -gB 4 -p! -m! -ft bin -fh!
GRIT2BPPARGS      := -gu 16 -gb -gB 2 -p! -m! -ft bin -fh!
GRITPALETTEARGS	  := -g! -m! -p -ft bin -fh!
MAPPALETTEARGS    := -pn 160
BTLPALETTEARGS    := -pn 80

SHASUM ?= sha1sum

# ================
# = BUILD CONFIG =
# ================

C_GENERATED_OBJ :=

HACK_SRC  := src
HACK_DIRS := $(HACK_SRC) gamedata gameinfo

# find $(1) for name $(2), skip */unused/*
find-src = $(shell find $(1) -name '$(2)' -not -path '*/unused/*')

C_SRCS   := $(call find-src,$(HACK_DIRS),*.c)
S_SRCS   := $(call find-src,$(HACK_DIRS),*.S)
ASM_SRCS := $(call find-src,$(HACK_DIRS),*.s)

SRC_DIRS := $(HACK_DIRS)
LIB_DIRS := $(DEVKITPRO)/libgba $(AGBCC_HOME)

# =========
# = Texts =
# =========
TEXT_DIR := texts
TEXT_TOOLS := tools/texttools

TEXT_DECODER := $(PYTHON)  $(TEXT_TOOLS)/textdecoder.py
TEXT_DPARSER := $(PYTHON) $(TEXT_TOOLS)/textdeparser.py
TEXT_PROCESS := $(PYTHON) $(TEXT_TOOLS)/textprocess-chax.py
TEXT_PROCESS_HD := $(PYTHON) $(TEXT_TOOLS)/textprocess-header.py
TEXT_ENCODE := tools/textencode/textencode

TEXT_MAIN := $(TEXT_DIR)/texts.txt
TEXT_DEFS := $(TEXT_DIR)/textdefs.txt
TEXT_SRC  := $(TEXT_MAIN) $(shell find $(TEXT_DIR) -type f -name "*.txt")

TEXT_HEADER := include/constants/msg.h
MSG_LIST    := $(TEXT_DIR)/msg_generated.c

# this should just be used for testing
$(TEXT_MAIN):
	@echo "[GEN]	$@"
	@$(TEXT_DECODER) > $@

$(MSG_LIST): $(TEXT_SRC) $(TEXT_DEFS)
	@echo "[GEN]	$@"
	@$(TEXT_PROCESS) $(TEXT_MAIN) $(TEXT_DEFS) $@ utf8

$(TEXT_HEADER): $(TEXT_SRC) $(TEXT_DEFS)
	@echo "[GEN]	$@"
	@$(TEXT_PROCESS_HD) $(TEXT_MAIN) $(TEXT_DEFS) $@ utf8

C_GENERATED_OBJ += $(MSG_LIST:%.c=%.o)
CLEAN_FILES1 += $(MSG_LIST) # $(TEXT_HEADER)

# ============
# = Spritans =
# ============

GBAGFX := tools/gbagfx/gbagfx$(EXE)

%.1bpp: %.png
	@echo "[GEN]	$@"
	@ $(GBAGFX) $< $@

%.4bpp: %.png
	@echo "[GEN]	$@"
	@ $(GBAGFX) $< $@

%.8bpp: %.png
	@echo "[GEN]	$@"
	@ $(GBAGFX) $< $@

%.gbapal: %.pal
	@echo "[GEN]	$@"
	@ $(GBAGFX) $< $@

%.gbapal: %.png
	@echo "[GEN]	$@"
	@$(GBAGFX) $< $@

%.lz: %
	@echo "[LZ ]	$@"
	@$(GBAGFX) $< $@

%.rl: %
	@echo "[LZ ]	$@"
	@$(GBAGFX) $< $@

# gret related
%.agbpal: %.png
	@echo "[GEN]	$@"
	@cd $(dir $<) && $(GRIT) $(notdir $<) $(GRITPALETTEARGS)
	@mv $(basename $<).pal.bin $@

%.lz77: %.png
	@echo "[LZ ]	$@"
	@cd $(dir $<) && $(GRIT) $(notdir $<) $(GRITLZ77ARGS)
	@mv $(basename $<).img.bin $@

%.img.bin %.map.bin %.pal.bin &: %.png
	@echo "[GEN]	$@"
	@$(GRIT) $< -gB 4 -gzl -m -mLf -mR4 -mzl -pn 16 -ftb -fh! -o $@

# 64-colour variant: 4 banks of 16, chosen per tile by the map's palette bits.
# -pn must match the PNG's colour count or grit trims the palette without
# rewriting the map.  pal is 128 B here (4 banks), not 32 B.
%.p64img.bin %.p64map.bin %.p64pal.bin &: %.png
	@echo "[GEN]	$@"
	@$(GRIT) $< -gB 4 -gzl -m -mLf -mR4 -mzl -pn 64 -ftb -fh! -o $*.img.bin
	@mv $*.img.bin $*.p64img.bin
	@mv $*.map.bin $*.p64map.bin
	@mv $*.pal.bin $*.p64pal.bin

CONTENTS_DIR := contents

PNG_FILES := $(shell find $(SRC_DIRS) $(CONTENTS_DIR) -type f -name '*.png')
CLEAN_FILES2 += $(PNG_FILES:%.png=%.4bpp) $(PNG_FILES:%.png=%.4bpp.lz) $(PNG_FILES:%.png=%.4bpp.lz.o)
CLEAN_FILES2 += $(PNG_FILES:%.png=%.gbapal) $(PNG_FILES:%.png=%.gbapal.lz)
CLEAN_FILES2 += $(PNG_FILES:%.png=%.img.bin) $(PNG_FILES:%.png=%.map.bin) $(PNG_FILES:%.png=%.pal.bin)
CLEAN_FILES2 += $(PNG_FILES:%.png=%.p64img.bin) $(PNG_FILES:%.png=%.p64map.bin) $(PNG_FILES:%.png=%.p64pal.bin)

TSA_FILES := $(shell find $(SRC_DIRS) $(CONTENTS_DIR) -type f -name '*.tsa')
CLEAN_FILES2 += $(TSA_FILES:%.tsa=%.tsa.lz)

GFX_TSA_ASM  := $(shell find $(CONTENTS_DIR) -type f -name '*.s')
GFX_TSA_SRC  := $(shell find $(CONTENTS_DIR) -type f -name '*.c')
GFX_TSA_OBJ  := $(GFX_TSA_ASM:%.s=%.o) $(GFX_TSA_SRC:%.c=%.o)
CLEAN_FILES2 += $(GFX_TSA_OBJ) $(GFX_TSA_OBJ:%.o=%.dmp) $(GFX_TSA_OBJ:%.o=%.dmp.lz)

# ==============
# = Banim data =
# ==============

VANILLA_BANIM_DIR := ./contents/banim-data/vanilla
ALL_BANIM_OAMS := $(shell find $(VANILLA_BANIM_DIR) -type f -name "*.oam.s")
ALL_BANIM_PALS := $(shell find $(VANILLA_BANIM_DIR) -type f -name "*.agbpal")
ALL_BANIM_IMGS := $(shell find $(VANILLA_BANIM_DIR) -type f -name '*.png')

BANIM_TOOLS := tools/banimtools
BANIM_LINKER := $(BANIM_TOOLS)/banim_compressing_linker.py
LZSS_COMPRESS  := $(PYTHON) $(BANIM_TOOLS)/lzss_compress.py
PNG_TO_GBA4BPP := $(PYTHON) $(BANIM_TOOLS)/png_to_4bpp.py
PNG_TO_GBA4BPP := $(PYTHON) $(BANIM_TOOLS)/png_to_4bpp.py
FK_COMPRESSOR  := $(PYTHON) $(BANIM_TOOLS)/compressor.py
STRIPER        := $(BANIM_TOOLS)/strip.sh

%.stripped: %
	@echo "[STP]	$@"
	@$(STRIPER) $< $@

%.oamr.elf: %.o
	@echo "[LD ]	$@"
	@$(LD) -T $(BANIM_TOOLS)/link_oamr.ld -o $@ $<

%.oaml.elf: %.o
	@echo "[LD ]	$@"
	@$(LD) -T $(BANIM_TOOLS)/link_oaml.ld -o $@ $<

%.mode.elf: %.o
	@echo "[LD ]	$@"
	@$(LD) -T $(BANIM_TOOLS)/link_mode.ld -o $@ $<

%.script.elf: %.o
	@echo "[LD ]	$@"
	@$(LD) -T $(BANIM_TOOLS)/link_script.ld -o $@ $<

%.oamr.bin: %.oamr.elf
	@echo "[OPY]	$@"
	@$(OBJCOPY) --only-section=.data.oamr -O binary $< $@

%.oaml.bin: %.oaml.elf
	@echo "[OPY]	$@"
	@$(OBJCOPY) --only-section=.data.oaml -O binary $< $@

%.mode.bin: %.mode.elf
	@echo "[OPY]	$@"
	@$(OBJCOPY) --only-section=.data.modes -O binary $< $@

BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.o) $(ALL_BANIM_OAMS:%.s=%.o.bin) $(ALL_BANIM_OAMS:%.s=%.o.bin.lz) $(ALL_BANIM_OAMS:%.s=%.o.bin.lz.o)
BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.oamr.elf) $(ALL_BANIM_OAMS:%.s=%.oamr.bin) $(ALL_BANIM_OAMS:%.s=%.oamr.bin.lz) $(ALL_BANIM_OAMS:%.s=%.oamr.bin.lz.o)
BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.script.bin) $(ALL_BANIM_OAMS:%.s=%.script.bin.lz) $(ALL_BANIM_OAMS:%.s=%.script.bin.lz.o)
BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.oaml.elf) $(ALL_BANIM_OAMS:%.s=%.oaml.bin) $(ALL_BANIM_OAMS:%.s=%.oaml.bin.lz) $(ALL_BANIM_OAMS:%.s=%.oaml.bin.lz.o)
BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.mode.elf) $(ALL_BANIM_OAMS:%.s=%.mode.bin) $(ALL_BANIM_OAMS:%.s=%.mode.bin.o)
BANIM_SRC_GENERATED += $(ALL_BANIM_OAMS:%.s=%.d)

BANIM_PAL_GENERATED += $(ALL_BANIM_PALS:%=%.lz) $(ALL_BANIM_PALS:%=%.lz.o)
BANIM_PAL_GENERATED += $(ALL_BANIM_PALS:%=%.lz.stripped) $(ALL_BANIM_PALS:%=%.lz.stripped.o)

BANIM_IMG_GENERATED += $(ALL_BANIM_IMGS:%.png=%.4bpp) $(ALL_BANIM_IMGS:%.png=%.4bpp.lz) $(ALL_BANIM_IMGS:%.png=%.4bpp.lz.o)

# Demo banim .S files are checked in as-is. Run `make banim` to rebuild from .banim.txt.
.PHONY: banim
banim:
	@$(MAKE) -f gamedata/banim-data/demo/makefile all

# =========
# = Glyph =
# =========
FONT_DIR := fonts
GLYPH_LIST := $(FONT_DIR)/FontList.txt
FONT_BUILD := $(FONT_DIR)/build

GLYPH_GENERATOR := python3 tools/scripts/glyphtools/glyph-installer-generator.py
GLYPH_INSTALLER := $(FONT_BUILD)/glyph_installer.s

$(GLYPH_INSTALLER): $(GLYPH_LIST)
	@echo "[GEN]	$@"
	@mkdir -p $(dir $@)
	@$(GLYPH_GENERATOR) -i $(GLYPH_LIST) > $(GLYPH_INSTALLER)

%_font.2bpp.bin: %_font.png
	@echo "[GEN]	$@"
	@$(GRIT) $< -gB2 -p! -tw16 -th16 -ftb -fh! -o $@
	@mv $(basename $<).img.bin $@

ASM_SRCS += $(GLYPH_INSTALLER)
CLEAN_DIRS += $(FONT_BUILD)

# Every .incbin input of the built assembly tree, computed from the sources
# rather than from what exists on disk, so a clean tree still knows what to
# regenerate.  make builds them with the existing PNG / banim rules.
INC_BIN_ASSETS := $(shell $(PYTHON) tools/asmtools/incbin_assets.py)

.PHONY: assets glyph

# Resource pass for `all`: fonts first (the installer generator also produces
# the GlyphText / GlyphItem PNGs), then every .incbin target.
assets: glyph $(INC_BIN_ASSETS)

glyph: $(GLYPH_INSTALLER)
	@$(MAKE) -s $$(find $(FONT_BUILD) -name '*_font.png' | sed 's/\.png$$/.2bpp.bin/')

# ============
# = Wizardry =
# ============

# == configs ==
INC_DIRS := include include/hacks .
INC_FLAG := $(foreach dir, $(INC_DIRS), -I$(dir)) \
			$(foreach dir, $(LIB_DIRS), -I$(dir)/include)

ARCH := -mcpu=arm7tdmi
CFLAGS := -g $(ARCH) -mtune=arm7tdmi \
		  $(INC_FLAG) \
		  -std=gnu99 -O2 -fno-builtin \
		  -Wall -Wextra -Werror -Wno-unused-parameter
# A global without an initializer must stay a real definition, not a COMMON
# symbol: section attributes (EWRAM_OVERLAY, GAMEINFO_DATA, ...) only apply to
# definitions, and a COMMON would be collected by the linker script's
# `*(COMMON)` into the IWRAM .bss.  The toolchain default already does this
# (GCC 10+), but pin it so a toolchain switch cannot silently move data.
CFLAGS += -fno-common
CFLAGS += -fno-jump-tables
# The IWRAM data layout relies on declaration order; GCC defaults to
# reordering top-level data, which changes the addresses the startup
# code and the stored pointers expect. Keep this file in source order.
src/Common/sys/iwram-data.o: CFLAGS += -fno-toplevel-reorder
# savemenu_2 deliberately type-puns the BG registers as 32-bit words;
# keep the deprecated alias behaviour of the original build.
src/Common/menu/savemenu_2.o: CFLAGS += -fno-strict-aliasing
# movepath cuts a path to index -1 in the original build; keep that
# behaviour instead of adding a guard that changes the path.
src/Common/map/movepath.o: CFLAGS += -Wno-array-bounds -Wno-stringop-overflow
# CFLAGS += -fno-inline

# Pass include dirs to GAS (.include); required on devkitARM 16+ where gcc no
# longer forwards -I to the assembler when compiling .S/.s via the driver.
ASM_WA_INC := $(foreach dir, $(INC_DIRS), -Wa,-I$(dir)) \
              $(foreach dir, $(LIB_DIRS), -Wa,-I$(dir)/include)
ASM_CC_FLAGS := -x assembler-with-cpp $(ASM_WA_INC)

# Dependency files: one .cache_dir/<stem>.d per object, keeping the source
# directory in the path so same-named files in different directories never
# share a .d.
#
# The C compiler records the #include graph with -MMD.  The assembler has to
# record .include / .incbin itself: GNU as --MD does that, but it also lists
# the cpp temporary .s that the GCC driver feeds it and deletes afterwards, so
# asmdep.py drops that entry and merges the two files.
CDEPFLAGS   = -MMD -MP -MF $(CACHE_DIR)/$*.cpp.d -MQ $*.o
ASDEPFLAGS  = -Wa,--MD,$(CACHE_DIR)/$*.asm.d
DEPS_MERGE  := $(PYTHON) tools/asmtools/asmdep.py merge

# == hacks ==
%.o:        EXT_FLAGS := -mthumb -mthumb-interwork
%.asm:      EXT_FLAGS := -mthumb -mthumb-interwork
%.arm.o:    EXT_FLAGS := -marm
%.arm.asm:  EXT_FLAGS := -marm
%iwram.o:   EXT_FLAGS := -marm -mlong-calls
%iwram.asm: EXT_FLAGS := -marm -mlong-calls

%.o: %.c
	@echo "[CC ]	$@"
	@mkdir -p $(dir $@) $(dir $(CACHE_DIR)/$*.d)
	@$(CC) $(CFLAGS) $(EXT_FLAGS) $(CDEPFLAGS) -g -c $< -o $@
	@mv $(CACHE_DIR)/$*.cpp.d $(CACHE_DIR)/$*.d

%.asm: %.c
	@echo "[CC ]	$@"
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) $(EXT_FLAGS) -S $< -o $@ -fverbose-asm

%.o: %.S
	@echo "[AS ]	$<"
	@mkdir -p $(dir $@) $(dir $(CACHE_DIR)/$*.d)
	@$(CC) $(CFLAGS) $(EXT_FLAGS) $(ASM_CC_FLAGS) $(CDEPFLAGS) $(ASDEPFLAGS) -g -c $< -o $@
	@$(DEPS_MERGE) --out $(CACHE_DIR)/$*.d --cpp $(CACHE_DIR)/$*.cpp.d --asm $(CACHE_DIR)/$*.asm.d

%.o: %.s
	@echo "[AS ]	$<"
	@mkdir -p $(dir $@) $(dir $(CACHE_DIR)/$*.d)
	@$(CC) $(CFLAGS) $(EXT_FLAGS) $(ASM_CC_FLAGS) $(CDEPFLAGS) $(ASDEPFLAGS) -g -c $< -o $@
	@$(DEPS_MERGE) --out $(CACHE_DIR)/$*.d --cpp $(CACHE_DIR)/$*.cpp.d --asm $(CACHE_DIR)/$*.asm.d

%.dmp: %.o
	@echo "[OCP]	$@"
	@$(OBJCOPY) -S $< -O binary $@

# ===========
# = Targets =
# ===========

C_OBJS := $(C_SRCS:%.c=%.o)
ASM_OBJS := $(ASM_SRCS:%.s=%.o) $(S_SRCS:%.S=%.o)

# mssfx.S .incbin's the compressed TSA blobs, which make cannot see on its own.
# They are gitignored build products, so give the assembler an explicit
# dependency or a clean tree would fail on a missing .dmp.lz.
MSS_TSA_LZ := $(patsubst %.c,%.dmp.lz,$(wildcard contents/statscreen/Modern/Tsa_Mss_*.c))
$(S_SRCS:.S=.o): $(MSS_TSA_LZ)

ALL_OBJS := $(C_OBJS) $(ASM_OBJS)
ALL_DEPS := $(ALL_OBJS:%.o=$(CACHE_DIR)/%.d)

ifneq (clean,$(MAKECMDGOALS))
  -include $(ALL_DEPS)
  .PRECIOUS: %.d
endif

# pre-generate new c files
ALL_OBJS += $(C_GENERATED_OBJ)

CLEAN_FILES1 += $(ALL_OBJS) $(ALL_OBJS:%.o=%.asm) $(ALL_DEPS)

# ===========
# = RECIPES =
# ===========

LDS := lds/gba_cart.lds
LIBS := $(foreach dir,$(LIB_DIRS),-L$(dir)/lib)
LD_LDFLAGS = -T $(LDS) -Map $(MAP) $(LIBS)
CC_LDFLAGS = -T $(LDS) -Wl,-Map $(MAP) $(LIBS)

%.gba: %.elf
	@echo "[OPY]	$@"
	@$(OBJCOPY) --strip-debug -O binary $< $@
	@gbafix $@ -t$(BUILD_NAME) -c0000 -m00

%.sym: %.elf
	@echo "[SYM]	$@"
	@python3 tools/scripts/elf2sym.py $< | python3 tools/scripts/sym_modify.py > $@

LIB_DIRS   := $(DEVKITPRO)/libgba
LIB_PATHES := $(foreach dir,$(LIB_DIRS),-L$(dir)/lib)

LIB_FLAGS := -lmm -lgba
LIB_FLAGS += -lc -lgcc

$(ELF): $(ALL_OBJS) lds/*.lds
	@echo "[LD ]	$@"
	@$(LD) $(LD_LDFLAGS) $(ALL_OBJS) $(LIB_PATHES) $(LIB_FLAGS) -o $@
#	@$(CC) $(CC_LDFLAGS) $(ALL_OBJS) -lmm -lgba -lc -lgcc -o $@

CLEAN_FILES1 += $(ROM) $(ELF) $(MAP) $(SYM)

# ==============
# = Make clean =
# ==============
CLEAN_DIRS += $(shell find . -type d -name "__pycache__")

clean:
	@rm -f $(CLEAN_FILES1)
	@rm -f $(CLEAN_FILES2)
	@rm -f $(CLEAN_FILES3)
	@rm -f $(CLEAN_FILES4)
	@rm -f $(BANIM_SRC_GENERATED)
	@rm -f $(BANIM_PAL_GENERATED)
	@rm -f $(BANIM_IMG_GENERATED)
	@rm -rf $(CLEAN_DIRS)
	@echo "all cleaned..."

.PHONY: clean
