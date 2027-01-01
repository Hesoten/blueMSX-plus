# Web build of the core (Emscripten). See README.md.
# Copyright (C) 2026 Hesoten
# SPDX-License-Identifier: BSD-3-Clause
#   make -j8            builds $(OUT)
#   make serve          serves it on http://localhost:8000
ROOT  := ../..
OBJ   := build
OUT   := out
OPT   ?= -O3

CC    := emcc
CXX   := em++

WEB   := $(addprefix Src/Web/,WebMain.c WebPicture.c WebRewind.c WebSave.c WebSettings.c WebStubs.c WebTape.c \
         WebTheme.c WebThemeClassic.c WebTool.cpp)
SRCS  := $(shell cat sources.txt) $(WEB) Src/Emulator/Actions.c \
         $(addprefix Src/Theme/,Theme.c ThemeControls.c ThemeTriggers.c ThemeLoader.cpp)
# Sound tool windows of the Windows version and Dear ImGui.
TOOLS := $(addprefix Src/Win32/ImGui/,ImGuiTheme.cpp ImGuiWidgets.cpp ToolText.cpp LiveFeed.cpp) \
         $(patsubst $(ROOT)/%,%,$(wildcard $(ROOT)/Src/Win32/ImGui/Sound/*.cpp $(ROOT)/Src/Win32/ImGui/AudioViewer/*.cpp \
         $(ROOT)/Src/Win32/ImGui/DetailedMixer/*.cpp $(ROOT)/Src/ThirdParty/imgui/*.cpp))
SRCS  += $(TOOLS)
OBJS  := $(patsubst %,$(OBJ)/%.o,$(SRCS))

INC   := $(addprefix -I$(ROOT)/,Src Src/Utils Src/IoDevice Src/TinyXML Src/Z80 Src/Bios Src/Board \
         Src/Unzip Src/Memory Src/Language Src/Debugger Src/Theme Src/VideoRender Src/Common \
         Src/Resources Src/Input Src/SoundChips Src/BuildInfo Src/VideoChips Src/Media Src/Emulator \
         Src/Arch Src/Resources/classic Src/Resources/classic_dark Src/SoundChips/NukedOPLL \
         Src/SoundChips/OpenMsxY8950Latest Src/SoundChips/Emu8950 Src/SoundChips/Emu2413)
WARN  := -w
FLAGS  = $(OPT) $(WARN) -fno-common -fms-extensions -Wno-incompatible-function-pointer-types \
         -DLSB_FIRST -DNO_ASM -Icompat -include compat/shim.h $(INC) -MMD -MP

REL      := $(ROOT)/ReleaseFiles
# The machines in machines.zip. Add only machines whose ROMs may be redistributed.
MACHINES := "MSX - C-BIOS - JP" "MSX2+ - C-BIOS FDD - JP" "MSXturboR - C-BIOS FDD"
FONTS    := body.ttf body-ja.ttf strong.ttf strong-ja.ttf mono.ttf icons.ttf
# The core opens Theme.xml, and the file system is case-sensitive.
EMBED    := --embed-file "$(REL)/Databases@/Databases" \
            $(foreach f,$(FONTS),--embed-file "$(ROOT)/Src/Web/fonts/$(f)@/fonts/$(f)") \
            --embed-file "$(ROOT)/Src/Resources/classic@/classic" --embed-file "$(ROOT)/Src/Resources/classic_dark@/classic_dark" \
            --embed-file "$(REL)/Themes/DIGIblue_SuiteX2@/Themes/DIGIblue_SuiteX2" \
            --embed-file "$(REL)/Themes/DIGIblue_SuiteX2/theme.xml@/Themes/DIGIblue_SuiteX2/Theme.xml"

# Core functions that the files of Src/Web replace with their own __wrap_* functions.
WRAPS    := tapeInsert tapeSetReadOnly tapeWrite tapeFlush tapeSignalUpdateWav tapeSignalSaveCas
WRAPS    += sramLoad sramSave amdFlashCreate rtcCreate rtcDestroy
WRAPS    += tapeSignalWriteBit diskHasHostMedium
WRAPS    += boardSetFdcActive boardSetHddSdActive diskReadSector diskWriteSector diskWrite _diskWrite2
WRAPS    += actionQuickSaveState actionQuickLoadState updateExtendedRomName updateExtendedDiskName updateExtendedCasName
WRAPS    += boardInsertExternalDevices
comma    := ,
# Functions marked with EMSCRIPTEN_KEEPALIVE are exported.
LDFLAGS  := $(OPT) -fno-common $(addprefix -Wl$(comma)--wrap=,$(WRAPS)) \
            -sMODULARIZE -sEXPORT_NAME=BlueMsxCore -sENVIRONMENT=worker,node \
            -sINCOMING_MODULE_JS_API=instantiateWasm,print,printErr -sEXPORTED_RUNTIME_METHODS=FS,ccall,HEAP16,HEAPU8,HEAP32 \
            -sALLOW_MEMORY_GROWTH -sINITIAL_MEMORY=64MB -sSTACK_SIZE=2MB -sFORCE_FILESYSTEM

#PAGE  := $(wildcard $(ROOT)/Src/Web/page/*)
PAGE  := $(shell find $(ROOT)/Src/Web/page -type f)


all: words $(OUT)/core.js $(OUT)/machines.zip $(OUT)/licenses.txt $(patsubst $(ROOT)/Src/Web/page/%,$(OUT)/%,$(PAGE))

# Fails when a text of the page has no English translation.
words:
	@python3 $(ROOT)/Src/Web/check_lang.py

# The names of the sources and licenses, and the checksums of the embedded files, whose paths may contain spaces and
# so cannot be prerequisites. The file changes only when the list does.
$(OBJ)/inputs.txt: FORCE
	@mkdir -p $(OBJ)
	@{ printf '%s\n' $(SRCS) $(LICENSES); for f in $(EMBED); do case "$$f" in *@*) \
	    find "$${f%@*}" -type f -exec cksum {} +;; esac; done | sort; } > $@.new
	@cmp -s $@.new $@ || cp $@.new $@

$(OUT)/core.js: $(OBJS) $(OBJ)/inputs.txt Makefile
	@mkdir -p $(OUT)
	@echo link $@
	@$(CXX) $(LDFLAGS) $(EMBED) $(OBJS) -o $@

# The paths of the ROMs contain spaces, so the zip is always made, and it replaces the old one only when it is
# different.
$(OUT)/machines.zip: FORCE
	@mkdir -p $(OBJ) $(OUT)
	@python3 $(ROOT)/Src/Web/make_machines.py $(REL)/Machines $(OBJ)/machines.zip $(MACHINES)
	@cmp -s $(OBJ)/machines.zip $@ || mv $(OBJ)/machines.zip $@

#$(OUT)/%: $(ROOT)/Src/Web/page/%
#	@mkdir -p $(OUT)
#	cp $< $@

$(OUT)/%: $(ROOT)/Src/Web/page/%
	@mkdir -p $(@D)
	cp $< $@

# License notices that must be distributed with the binaries. The page shows this file. The paths are relative to
# $(ROOT), and the quotes are for the shell.
LICENSES := ../LICENSE license.txt Src/Web/NOTICES.txt \
            $(patsubst $(ROOT)/%,%,$(filter-out %/WinPcap.txt,$(wildcard $(ROOT)/../licenses/*.txt))) Src/Web/fonts/OFL.txt
ROM_LICENSES := "MSX2+ - C-BIOS FDD - JP/cbios.txt" "MSX2+ - C-BIOS FDD - JP/LICENSE-Nextor.md" \
            "MSX2+ - C-BIOS FDD - JP/LICENSE-TC8566AF.txt" \
            "Shared Roms/LICENSE-KANJI.txt" "Shared Roms/LICENSE-y8960_opll_voices.txt"
$(OUT)/licenses.txt: Makefile $(OBJ)/inputs.txt $(OUT)/machines.zip $(addprefix $(ROOT)/,$(LICENSES))
	@mkdir -p $(OUT)
	@cd $(ROOT) && show() { printf '\n======== %s ========\n\n' "$$1"; cat "$$2"; } && { \
	    for f in $(LICENSES); do show "$${f#../}" "$$f" || exit; done; \
	    for f in $(ROM_LICENSES); do show "$$f" "ReleaseFiles/Machines/$$f" || exit; done; } > $(CURDIR)/$@

# With inlining, ymfm_opn.cpp emits no copy of status(), which other files need at link time.
$(OBJ)/Src/SoundChips/ymfm/ymfm_opn.cpp.o: FLAGS += -fno-inline

$(patsubst %,$(OBJ)/%.o,$(WEB)): WARN := -Wall -Wno-unused-function
$(patsubst %,$(OBJ)/%.o,$(TOOLS) Src/Web/WebTool.cpp): FLAGS += -DIMGUI_USER_CONFIG='"imconfig_web.h"' \
    -I$(ROOT)/Src/Win32/ImGui -I$(ROOT)/Src/ThirdParty/imgui

$(OBJ)/%.c.o: $(ROOT)/%.c
	@mkdir -p $(@D)
	@echo $<
	@$(CC) -std=gnu11 $(FLAGS) -c $< -o $@

$(OBJ)/%.cpp.o: $(ROOT)/%.cpp
	@mkdir -p $(@D)
	@echo $<
	@$(CXX) -std=gnu++20 -Wno-c++11-narrowing $(FLAGS) -c $< -o $@


serve: all
	python3 -m http.server -d $(OUT) 8000

# Writes the files for a web server to $(SITE) and $(SITE).zip. Changes in the files it is built from must be
# committed first.
SITE := site
site: all
	python3 $(ROOT)/Src/Web/site/make_site.py $(OUT) $(SITE)

clean:
	rm -rf $(OBJ) $(OUT) $(SITE) $(SITE).zip

FORCE:
.PHONY: all words FORCE serve site clean
-include $(OBJS:.o=.d)
