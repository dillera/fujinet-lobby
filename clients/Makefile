PRODUCT = lobby
PLATFORMS += adam
#PLATFORMS += adam_cpm
PLATFORMS += apple2
PLATFORMS += atari
PLATFORMS += atari5200
PLATFORMS += atari7800
PLATFORMS += c64
PLATFORMS += coco
PLATFORMS += msdos
PLATFORMS += model2
PLATFORMS += msxrom
PLATFORMS += pmd85
PLATFORMS += zxspectrum

# You can run 'make <platform>' to build for a specific platform,
# or 'make <platform>/<target>' for a platform-specific target.
# Example shortcuts:
#   make coco        → build for coco
#   make apple2/disk → build the 'disk' target for apple2

# SRC_DIRS and INCLUDE_DIRS may use the literal %PLATFORM% token.
# It expands to the chosen PLATFORM plus any of its combos.
SRC_DIRS = src src/%PLATFORM%
INCLUDE_DIRS = include include/%PLATFORM%

CFLAGS = -DBUILD_$(PLATFORM_UC)

# FUJINET_LIB can be
# - a version number such as 4.7.6
# - a directory which contains the libs for each platform
# - a zip file with an archived fujinet-lib
# - a URL to a git repo
# - empty which will use whatever is the latest
# - undefined, no fujinet-lib will be used
FUJINET_LIB = https://github.com/FujiNetWIFI/fujinet-lib.git

# HIRESTXT_LIB can be
# - a version number such as 0.5.0.2
#   (0.5.1.7+ defaults to the no-VT52 build; append +vt52 for the full one)
# - a directory which contains the built library
# - a URL to a git repo
# - empty which will use whatever is the latest
# - undefined, no hirestxt-mod will be used
# Only used for coco/dragon builds.
#
# Pinned so a new hirestxt-mod release can't change the build.
HIRESTXT_LIB = 0.5.1.7

# Define extra dirs ("combos") that expand with a platform.
# Format: platform+=combo1,combo2
PLATFORM_COMBOS = \
  c64+=commodore \
  atarixe+=atari \
  msxrom+=msx \
  msxdos+=msx \
  adam_cpm+=adam

# Empty suppresses the framework re-adding BASIC.SYSTEM to the apple2 disk.
DISK_BASIC_SYSTEM =

include mekkogx/toplevel-rules.mk

# If you need to add extra platform-specific steps, do it below:
#   coco/r2r:: coco/custom-step1
#   coco/r2r:: coco/custom-step2
# or
#   apple2/disk: apple2/custom-step1 apple2/custom-step2

# The top 1K of RAM is the 40x24 text screen (src/atari5200/conio.c)
LDFLAGS_EXTRA_ATARI5200 = -Wl -D,__RESERVED_MEMORY__=0x400
# fujinet-atari5200.h is in the lib's source tree, not its include dir
CFLAGS_EXTRA_ATARI5200 = --include-dir $(FUJINET_LIB_INCLUDE)/../bus/atari5200

# The atari7800 target is only on this branch of fujinet-lib-experimental so
# far; switch to the default once fujinet-lib main has it
ifeq ($(PLATFORM),atari7800)
  FUJINET_LIB = https://github.com/tschak909/fujinet-lib-experimental.git\#add-atari7800
endif

LDFLAGS_EXTRA_MODEL2 = -pragma-define:CRT_TRIM_BSS=1

# Adam system font instead of the z88dk default
LDFLAGS_EXTRA_ADAM = -pragma-redirect:CRT_FONT=_font_8x8_coleco_adam_system

AUTOEXEC_MSDOS = src/msdos/AUTOEXEC.BAT

# The disk boots FreeDOS: the FujiNet ISA card's ROM boots slot 1 with no DOS
# loaded. KERNEL.SYS goes on first (its boot sector wants it contiguous), the
# boot code replaces mformat's after its BPB (bytes 0-2 and 62-509).
FREEDOS_MSDOS = src/msdos/freedos
CONFIG_SYS_MSDOS = src/msdos/CONFIG.SYS

msdos/disk-post::
	img=$(R2R_DIR)/msdos/$(PRODUCT).img; \
	$(RM) $$img; \
	dd if=/dev/zero of=$$img bs=1024 count=$(DISK_SIZE_KB); \
	mformat -i $$img -f $(DISK_SIZE_KB) -v LOBBY; \
	dd if=$(FREEDOS_MSDOS)/bootsect.bin of=$$img bs=1 count=3 conv=notrunc; \
	dd if=$(FREEDOS_MSDOS)/bootsect.bin of=$$img bs=1 skip=62 seek=62 count=448 conv=notrunc; \
	mcopy -i $$img $(FREEDOS_MSDOS)/KERNEL.SYS $(FREEDOS_MSDOS)/COMMAND.COM "::/"; \
	mcopy -t -i $$img $(CONFIG_SYS_MSDOS) "::CONFIG.SYS"; \
	mcopy -t -i $$img $(AUTOEXEC_MSDOS) "::AUTOEXEC.BAT"; \
	mcopy -i $$img $(CACHE_PLATFORM)/disk/* "::/"

########################################
# CoCo

# There are two lobbies on the disk with proportional type, and lobload runs the right one:
#   lobby3.bin  for the CoCo 3
#   lobby2.bin  for a CoCo 1 or 2 with at least 32K
# They are made by building this platform again, with PRODUCT=lobby3 and PRODUCT=lobby2. lobby.bin
# is the text client, which can be started with LOADM"LOBBY":EXEC.
LOBBY_BITMAP = lobby3 lobby2
COCO_BITMAP = $(if $(filter coco,$(PLATFORM)),$(filter $(LOBBY_BITMAP),$(PRODUCT)))

ifneq ($(COCO_BITMAP),)
COCO_DIRS_lobby3 = src/coco3
COCO_DIRS_lobby2 = src/coco2 src/bitmap/mono
SRC_DIRS = src/bitmap src/bitmap/cmoc $(COCO_DIRS_$(PRODUCT))
# Only the text client needs this
HIRESTXT_LIB = __UNDEFINED__
# BASIC and its disk buffers stay, as they start the games, and so does its stack, at the end of
# memory. On a CoCo 1 or 2 the screen is in BASIC's graphics pages, from $$0E00 to $$25FF.
LDFLAGS_EXTRA_COCO = $(if $(filter lobby3,$(PRODUCT)),--org=0E00,--org=2600) --limit=7D00
else
# Disk BASIC's own reserved workspace (FCBs, sector buffers) and the
# hirestxt screen buffer both live below $2600; code must load above that,
# not merely above the screen buffer. Use cmoc's stock $2800 default.
LDFLAGS_EXTRA_COCO = --org=2800 --limit=7C00

AUTOEXEC_COCO = src/coco/autoexec.bas
LOBLOAD_COCO = src/coco/lobload/lobload.c
LOBLOAD_BIN = $(R2R_DIR)/coco/lobload.bin
LOBBY_BITMAP_BINS = $(LOBBY_BITMAP:%=$(R2R_DIR)/coco/%.bin)
DISK_EXTRA_DEPS_COCO := $(AUTOEXEC_COCO) $(LOBLOAD_BIN) $(LOBBY_BITMAP_BINS)

ifeq ($(PLATFORM),coco)
$(LOBLOAD_BIN): $(LOBLOAD_COCO) | $(R2R_PD)
	cmoc -o $@ $<

$(LOBBY_BITMAP_BINS): $(R2R_DIR)/coco/%.bin: FORCE
	$(MAKE) -f mekkogx/platforms/coco.mk PRODUCT=$* product

.PHONY: FORCE
FORCE:
endif

coco/disk-post::
	decb copy -t $(AUTOEXEC_COCO) $(R2R_DIR)/coco/$(PRODUCT).dsk,AUTOEXEC.BAS
	decb copy -b -2 $(LOBLOAD_BIN) $(R2R_DIR)/coco/$(PRODUCT).dsk,LOBLOAD.BIN
	decb copy -b -2 $(R2R_DIR)/coco/lobby3.bin $(R2R_DIR)/coco/$(PRODUCT).dsk,LOBBY3.BIN
	decb copy -b -2 $(R2R_DIR)/coco/lobby2.bin $(R2R_DIR)/coco/$(PRODUCT).dsk,LOBBY2.BIN
endif
CFLAGS_EXTRA_COCO += -Wno-const

########################################
# Atari, Apple II, C64 and CoCo: the client with proportional type, in src/bitmap

ifneq ($(filter atari apple2 c64,$(PLATFORM)),)
BITMAP_DIRS_apple2 = src/bitmap/mono
BITMAP_DIRS_c64 = src/bitmap/mono
SRC_DIRS = src/bitmap src/bitmap/cc65 $(BITMAP_DIRS_$(PLATFORM)) src/%PLATFORM%
endif

ifneq ($(filter atari apple2 c64,$(PLATFORM))$(COCO_BITMAP),)

# propfont draws the text: https://github.com/nwah/propfont
PROPFONT_COMMIT = 9a67ff0bdbeffa24729103fc79cf9d401bf920cd
PROPFONT_URL = https://github.com/nwah/propfont/archive/$(PROPFONT_COMMIT).tar.gz
PROPFONT_DIR = $(CACHE_DIR)/propfont-$(PROPFONT_COMMIT)
# The Atari has the one with half of the shift tables, which draws 9% slower and takes 2K less
PROPFONT_LIB = $(PROPFONT_DIR)/build/propfont-$(PLATFORM)$(if $(filter atari,$(PLATFORM)),-2k).lib

$(PROPFONT_DIR)/Makefile:
	mkdir -p $(CACHE_DIR)
	curl -sSfL $(PROPFONT_URL) | tar -xz -C $(CACHE_DIR)
	@# The same condition, in a way that older versions of ca65 can read too
	sed 's/\.or \.not COLOR$$/.or COLOR = 0/' $(@D)/src/cc65/propfont.s > $(@D)/propfont.s
	mv $(@D)/propfont.s $(@D)/src/cc65/propfont.s
	touch $@

$(PROPFONT_LIB): | $(PROPFONT_DIR)/Makefile
	$(MAKE) -C $(PROPFONT_DIR) build/$(@F)

ifeq ($(COCO_BITMAP),)
CFLAGS_EXTRA_$(PLATFORM_UC) = -Cl
EXTRA_INCLUDE_$(PLATFORM_UC) = src/$(PLATFORM) src/bitmap $(PROPFONT_DIR)/src/cc65
EXTRA_C_DEPS_$(PLATFORM_UC) = $(PROPFONT_LIB)
LIBS_EXTRA_$(PLATFORM_UC) = $(PROPFONT_LIB)
endif

ASFLAGS_EXTRA_ATARI = --bin-include-dir src/bitmap/fonts
EXTRA_S_DEPS_ATARI = src/bitmap/fonts/Helvetica-Bold-10.pf

# The OS puts the 8K bitmap at the top of memory, where cc65 would have its stack: go below
# it and its display list, which start at $$A036. cc65 checks that when the program starts.
LDFLAGS_EXTRA_ATARI = -Wl -D,__RESERVED_MEMORY__=0x1BF0,-D,__STACKSIZE__=0x200 \
  -m $(OBJ_DIR)/lobby.map

# The Apple II's screen has 7 pixels in a byte, so its font has to be converted
APPLE2_FONTS = $(CACHE_DIR)/apple2-fonts
ASFLAGS_EXTRA_APPLE2 = --bin-include-dir $(APPLE2_FONTS)
EXTRA_S_DEPS_APPLE2 = $(APPLE2_FONTS)/apple2e.pf $(APPLE2_FONTS)/Helvetica-Bold-10.pf
$(APPLE2_FONTS)/%.pf: src/bitmap/fonts/%.pf | $(PROPFONT_DIR)/Makefile
	mkdir -p $(@D)
	python3 $(PROPFONT_DIR)/tools/pf7.py $< $@

# The program goes above the hi-res page, and up to ProDOS. propfont.cfg gives it more zero page.
LDFLAGS_EXTRA_APPLE2 = -C $(PROPFONT_DIR)/src/apple2/propfont.cfg --start-addr 0x4000 \
  -Wl -D,__HIMEM__=0xBF00,-D,__STACKSIZE__=0x400 -m $(OBJ_DIR)/lobby.map

ASFLAGS_EXTRA_C64 = --bin-include-dir src/bitmap/fonts
EXTRA_S_DEPS_C64 = src/bitmap/fonts/Helvetica-Bold-10.pf

# The program goes up to the screen's colors at $$8C00, with the bitmap at $$A000, where BASIC is off.
# propfont.cfg gives it more zero page.
LDFLAGS_EXTRA_C64 = -C $(PROPFONT_DIR)/src/c64/propfont.cfg \
  -Wl -D,__STACKSIZE__=0x400 -m $(OBJ_DIR)/lobby.map

# propfont draws in the CoCo 2's 256x192. The patch, from FujiNet News, makes that the CoCo 3's
# 320x192.
PROPFONT_COCO3 = $(PROPFONT_DIR)-coco3
PROPFONT_COCO = $(if $(filter lobby3,$(PRODUCT)),$(PROPFONT_COCO3),$(PROPFONT_DIR))
# The CoCo 1 and 2 have the one without shift tables, which is a little slower and takes 2K less
PROPFONT_COCO_NAME = propfont-coco$(if $(filter lobby2,$(PRODUCT)),-0k)
PROPFONT_COCO_LIB = $(PROPFONT_COCO)/build/lib$(PROPFONT_COCO_NAME).a

$(PROPFONT_DIR)/build/lib$(PROPFONT_COCO_NAME).a: | $(PROPFONT_DIR)/Makefile
	$(MAKE) -C $(PROPFONT_DIR) build/$(@F)

$(PROPFONT_COCO3)/build/libpropfont-coco.a: src/coco3/propfont-320.patch | $(PROPFONT_DIR)/Makefile
	rm -rf $(PROPFONT_COCO3)
	mkdir -p $(PROPFONT_COCO3)
	cp -R $(PROPFONT_DIR)/Makefile $(PROPFONT_DIR)/src $(PROPFONT_COCO3)
	patch -d $(PROPFONT_COCO3) -p1 < $<
	$(MAKE) -C $(PROPFONT_COCO3) TARGET=coco

# propfont reads a font by columns here
COCO_FONTS = $(CACHE_DIR)/coco-fonts
EXTRA_ASM_DEPS_COCO = $(COCO_FONTS)/Helvetica-Bold-10.pf $(COCO_FONTS)/coco2.pf $(COCO_FONTS)/coco3.pf
$(COCO_FONTS)/%.pf: src/bitmap/fonts/%.pf | $(PROPFONT_DIR)/Makefile
	mkdir -p $(@D)
	python3 $(PROPFONT_DIR)/tools/pfcol.py $< $@

ifneq ($(COCO_BITMAP),)
EXTRA_INCLUDE_COCO = $(SRC_DIRS) $(PROPFONT_COCO)/src/cmoc
EXTRA_C_DEPS_COCO = $(PROPFONT_COCO_LIB)
LIBS_EXTRA_COCO = -L$(PROPFONT_COCO)/build -l$(PROPFONT_COCO_NAME)
endif
endif

# In front of the program goes a part that turns off BASIC before the rest loads, from FujiNet News
# A build that stops before that must not leave the program behind: the next one would use it.
.DELETE_ON_ERROR:
atari/executable-post::
	cl65 -t none -o $(OBJ_DIR)/nobasic.xex src/atari/loader/nobasic.s
	cat $(OBJ_DIR)/nobasic.xex $(EXECUTABLE) > $(OBJ_DIR)/whole.xex
	mv $(OBJ_DIR)/whole.xex $(EXECUTABLE)

atari/r2r-post::
	cp $(R2R_DIR)/atari/$(PRODUCT).com $(R2R_DIR)/atari/$(PRODUCT).xex

# ZX Spectrum: the lobby runs from RAM at 8000h, as CONFIG does: no tape
# loader, the stack under FF58h, a map to check BSS against it.
LDFLAGS_EXTRA_ZXSPECTRUM = -pragma-define:CRT_DISABLELOADER=1 \
  -pragma-define:REGISTER_SP=0xFF58 -pragma-define:CLIB_EXIT_STACK_SIZE=0 -m

# The card boots it as a 16K Interface 2 cartridge, lobby.rom, which unpacks
# it to 8000h (src/zxspectrum/cart/lobbycart.asm). It needs 48K.
CART_ZXSPECTRUM = src/zxspectrum/cart

zxspectrum/executable-post::
	rm -rf $(OBJ_DIR)/cart
	mkdir -p $(OBJ_DIR)/cart
	cp $(CART_ZXSPECTRUM)/*.asm $(OBJ_DIR)/cart/
	z88dk-zx0 -f $(EXECUTABLE:.tap=.bin) $(OBJ_DIR)/cart/lobby.zx0
	cd $(OBJ_DIR)/cart && z88dk-z80asm -b -m -o=lobbycart.bin lobbycart.asm
	python3 -c 'import sys; img = open(sys.argv[1], "rb").read(); \
	  sys.exit("lobby.rom: %d bytes, more than 16K" % len(img)) if len(img) > 16384 else None; \
	  open(sys.argv[2], "wb").write(img + b"\xff" * (16384 - len(img)))' \
	  $(OBJ_DIR)/cart/lobbycart.bin $(R2R_PD)/$(PRODUCT_BASE).rom

