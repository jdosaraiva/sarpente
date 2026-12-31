#---------------------------------------------------------------------------------
# S@rpente — Makefile para devkitPPC/libogc (Wii), baseado no modelo oficial.
# Roda dentro da imagem devkitpro/devkitppc. Gera sarpente.elf e sarpente.dol.
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITPPC)),)
$(error "Defina DEVKITPPC. Use a imagem devkitpro/devkitppc.")
endif

include $(DEVKITPPC)/wii_rules

TARGET		:=	sarpente
BUILD		:=	obj
SOURCES		:=	source
DATA		:=
INCLUDES	:=	source

CFLAGS		=	-g -O2 -Wall -Wextra -std=gnu11 $(MACHDEP) $(INCLUDE) -I$(PORTLIBS_PATH)/ppc/include/freetype2
LDFLAGS		=	-g $(MACHDEP) -Wl,--wrap=GX_Init -Wl,-Map,$(notdir $@).map

# GRRLIB v4.6.1, compilada à parte em /docker/jogo-wii/grrlib/instalado na VPS
# e montada em /grrlib pelo compilar.sh. Ela depende de libpng, libjpeg e
# freetype, que já vêm nos portlibs da imagem.
GRRLIB		?=	/grrlib
LIBS		:=	-lgrrlib -lpngu -lpng16 -ljpeg -lfreetype -lbz2 -lz \
			-laesnd -lfat -lwiiuse -lbte -logc -lm
LIBDIRS		:=	$(GRRLIB) $(PORTLIBS)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export LD	:=	$(CC)
export OFILES	:=	$(CFILES:.c=.o)

export INCLUDE	:=	$(foreach dir,$(INCLUDES), -iquote $(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD) \
			-I$(LIBOGC_INC)

export LIBPATHS	:=	-L$(LIBOGC_LIB) $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(OUTPUT).elf $(OUTPUT).dol

#---------------------------------------------------------------------------------
else

DEPENDS	:=	$(OFILES:.o=.d)

$(OUTPUT).dol: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
