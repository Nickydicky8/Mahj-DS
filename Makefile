#---------------------------------------------------------------------------------
# Mahj DS - Nintendo DS homebrew Makefile.
# Mirrors devkitPro's current nds-examples templates/arm9/Makefile (calico /
# libnds 2.x era). Requires devkitARM + libnds from devkitPro; the GitHub
# Actions workflow provides them through the devkitpro/devkitarm Docker image.
#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

# Text shown in the DS menu, TWiLight Menu++ and emulator ROM lists.
GAME_TITLE     := Mahj DS
GAME_SUBTITLE1 := American Mah Jongg
GAME_SUBTITLE2 := 2026 card

include $(DEVKITARM)/ds_rules

#---------------------------------------------------------------------------------
# TARGET   name of the output (.nds / .elf)
# GRAPHICS directories of PNG + .grit files converted by grit (retro pixel art, later)
# ICON     32x32 menu icon (blank = devkitPro default icon)
# NITRO    unused: the card is drawn by the game, no files are bundled
#---------------------------------------------------------------------------------
TARGET   := MahjDS
BUILD    := build
SOURCES  := source
INCLUDES := include
DATA     :=
GRAPHICS :=
AUDIO    :=
ICON     :=
NITRO    :=

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH     := -march=armv5te -mtune=arm946e-s

CFLAGS   := -g -Wall -Wextra -O2 -ffunction-sections -fdata-sections \
            $(ARCH) $(INCLUDE) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions

ASFLAGS  := -g $(ARCH)
LDFLAGS   = -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

#---------------------------------------------------------------------------------
# libraries (order is important)
#---------------------------------------------------------------------------------
LIBS     := -lnds9

ifneq ($(strip $(NITRO)),)
LIBS     := -lfilesystem -lfat $(LIBS)
endif

ifneq ($(strip $(AUDIO)),)
LIBS     := -lmm9 $(LIBS)
endif

LIBDIRS  := $(LIBNDS) $(PORTLIBS)

#---------------------------------------------------------------------------------
# no real need to edit anything past this point
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT  := $(CURDIR)/$(TARGET)

export VPATH   := $(CURDIR)/$(subst /,,$(dir $(ICON)))\
                  $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))\
                  $(foreach dir,$(DATA),$(CURDIR)/$(dir))\
                  $(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir))

export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES  := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
PNGFILES  := $(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.png)))
BINFILES  := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifneq ($(strip $(NITRO)),)
export NITRO_FILES := $(CURDIR)/$(NITRO)
endif

ifneq ($(strip $(AUDIO)),)
export MODFILES := $(foreach dir,$(notdir $(wildcard $(AUDIO)/*.*)),$(CURDIR)/$(AUDIO)/$(dir))
ifneq ($(strip $(NITRO)),)
export SOUNDBANK := $(NITRO_FILES)/soundbank.bin
else
export SOUNDBANK := soundbank.bin
BINFILES += $(SOUNDBANK)
endif
endif

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES_BIN     := $(addsuffix .o,$(BINFILES))
export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES         := $(PNGFILES:.png=.o) $(OFILES_BIN) $(OFILES_SOURCES)
export HFILES         := $(PNGFILES:.png=.h) $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE  := $(foreach dir,$(INCLUDES),-iquote $(CURDIR)/$(dir))\
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include)\
                   -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

ifeq ($(strip $(ICON)),)
icons := $(wildcard *.bmp)
ifneq (,$(findstring $(TARGET).bmp,$(icons)))
export GAME_ICON := $(CURDIR)/$(TARGET).bmp
else
ifneq (,$(findstring icon.bmp,$(icons)))
export GAME_ICON := $(CURDIR)/icon.bmp
endif
endif
else
ifeq ($(suffix $(ICON)), .grf)
export GAME_ICON := $(CURDIR)/$(ICON)
else
export GAME_ICON := $(CURDIR)/$(BUILD)/$(notdir $(basename $(ICON))).grf
endif
endif

.PHONY: $(BUILD) clean

#---------------------------------------------------------------------------------
$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds $(SOUNDBANK)

#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(OUTPUT).nds: $(OUTPUT).elf $(NITRO_FILES) $(GAME_ICON)
$(OUTPUT).elf: $(OFILES)

$(OFILES_SOURCES) : $(HFILES)

$(OFILES): $(SOUNDBANK)

$(SOUNDBANK) : $(MODFILES)
	mmutil $^ -d -o$@ -hsoundbank.h

%.bin.o %_bin.h : %.bin
	@echo $(notdir $<)
	@$(bin2o)

%.s %.h: %.png %.grit
	grit $< -fts -o$*

$(GAME_ICON): $(notdir $(ICON))
	@echo convert $(notdir $<)
	@grit $< -g -gt -gB4 -gT FF00FF -m! -p -pe 16 -fh! -ftr

-include $(DEPSDIR)/*.d

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
