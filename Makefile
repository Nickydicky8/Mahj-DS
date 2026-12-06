# Mahj DS - Nintendo DS build with BlocksDS (https://blocksds.skylyrac.net).
#
# BlocksDS replaced devkitPro in v21: ROMs from devkitPro's current libnds 2.x
# ("calico") boot to white screens in DraStic, melonDS with JIT, and DeSmuME.
# This short file sets the project details and reuses BlocksDS's standard
# ARM9 build rules (default ARM7 core). The GitHub workflow runs it inside the
# official skylyrac/blocksds Docker image.

BLOCKSDS	?= /opt/blocksds/core

# Name of the resulting .nds file
NAME		:= MahjDS

# Version: one line in the VERSION file (also source/version.h; the GitHub
# workflow names the ROMs MahjDS-<version>.nds).
VERSION		:= $(strip $(shell cat VERSION))

# Text shown in DS menus, TWiLight Menu++ and emulator ROM lists
GAME_TITLE	:= Mahj DS
GAME_SUBTITLE	:= American Mah Jongg $(VERSION)
GAME_AUTHOR	:= 2026 card
# 32x32, 16-colour pixel-art icon (project root)
GAME_ICON	:= icon.png

# Source code and headers
SOURCEDIRS	:= source
INCLUDEDIRS	:= source

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile

# ---------------------------------------------------------------------------
# DS-only ROM. BlocksDS's default ROM is an NDS/DSi hybrid ("DSi-enhanced");
# some emulators (RetroArch's melonDS DS core) then insist on DSi mode, which
# needs a DSi NAND image. "-h 0x200" makes a plain NDS ROM, the format DraStic,
# DS-mode emulators and DS/DS Lite flashcarts expect (BlocksDS legacy-support
# guide). It reuses the ELF files built for $(ROM).
# ---------------------------------------------------------------------------
DS_ONLY_ROM	:= $(NAME)-ds.nds

.PHONY: ds-only
ds-only: $(ROM)
	@echo "  NDSTOOL $(DS_ONLY_ROM) (DS-only: arm9=$(ELF) arm7=$(ARM7ELF))"
	$(BLOCKSDS)/tools/ndstool/ndstool -c $(DS_ONLY_ROM) \
		-7 $(ARM7ELF) -9 $(ELF) \
		-b $(GAME_ICON) "$(GAME_TITLE);$(GAME_SUBTITLE);$(GAME_AUTHOR)" \
		-h 0x200
