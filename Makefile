#---------------------------------------------------------------------------------
# W.o.b.b.l.y R.a.l.l.y  -  PS3 (PSL1GHT)  -  make pkg
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(PSL1GHT)),)
$(error "Define PSL1GHT en tu entorno:  export PSL1GHT=/usr/local/ps3dev")
endif

include $(PSL1GHT)/ppu_rules

TARGET		:=	WobblyRally
BUILD		:=	build
SOURCES		:=	source
DATA		:=	data
INCLUDES	:=	source

TITLE		:=	W.o.b.b.l.y R.a.l.l.y
APPID		:=	WBRL00001
CONTENTID	:=	UP0001-$(APPID)_00-0000000000000000
SFOXML		:=	$(CURDIR)/sfo.xml
ICON0		:=	$(CURDIR)/ICON0.PNG
PIC1		:=	$(CURDIR)/PIC1.PNG

CFLAGS		=	-O2 -Wall -mcpu=cell $(MACHDEP) $(INCLUDE) -ffast-math -Wno-misleading-indentation
CXXFLAGS	=	$(CFLAGS) -std=gnu++14 -fno-exceptions -fno-rtti
LDFLAGS		=	$(MACHDEP) -Wl,-Map,$(notdir $@).map

LIBS		:=	-lrsx -lgcm_sys -lio -laudio -lsysutil -lsysmodule -lrt -llv2 -lm

LIBDIRS		:=	$(PORTLIBS)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export BUILDDIR	:=	$(CURDIR)/$(BUILD)
export DEPSDIR	:=	$(BUILDDIR)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.S)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

export LD	:=	$(CXX)
export OFILES	:=	$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.S=.o) $(addsuffix .o,$(BINFILES))
export BINFILES	:=	$(BINFILES)
export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) $(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD)
export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib) $(LIBPSL1GHT_LIB)

.PHONY: $(BUILD) clean pkg

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo limpiando ...
	@rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self $(OUTPUT)*.pkg

pkg: $(BUILD)
	@echo "Creando PKG ..."
	@rm -rf $(BUILDDIR)/pkg
	@mkdir -p $(BUILDDIR)/pkg/USRDIR/maps
	@cp $(ICON0) $(BUILDDIR)/pkg/ICON0.PNG
	@if [ -f $(PIC1) ]; then cp $(PIC1) $(BUILDDIR)/pkg/PIC1.PNG; fi
	@cp -r $(CURDIR)/pkgfiles/USRDIR/. $(BUILDDIR)/pkg/USRDIR/ 2>/dev/null || true
	@$(FSELF) $(OUTPUT).elf $(BUILDDIR)/pkg/USRDIR/EBOOT.BIN
	@$(SFO) --title "$(TITLE)" --appid "$(APPID)" -f $(SFOXML) $(BUILDDIR)/pkg/PARAM.SFO
	@$(PKG) --contentid $(CONTENTID) $(BUILDDIR)/pkg/ $(OUTPUT).pkg
	@echo "Listo: $(OUTPUT).pkg"

else

DEPENDS	:=	$(OFILES:.o=.d)

$(OUTPUT).self: $(OUTPUT).elf
$(OUTPUT).elf:	$(OFILES)

-include $(DEPENDS)

endif
