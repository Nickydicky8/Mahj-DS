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

# Text shown in DS menus, TWiLight Menu++ and emulator ROM lists
GAME_TITLE	:= Mahj DS
GAME_SUBTITLE	:= American Mah Jongg
GAME_AUTHOR	:= 2026 card

# Source code and headers
SOURCEDIRS	:= source
INCLUDEDIRS	:= source

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
