# Bauregeln fuer ein PS1-Programm. Vor dem Einbinden setzen:
#   PROG    Name ohne Endung
#   QUELLEN eigene .c- und .S-Dateien
#   AUS     Ausgabeordner (sonst build/PROG neben dieser Datei)
KETTE   := $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))
WURZEL  := $(abspath $(KETTE)/../../..)
GCC_BIN ?= $(WURZEL)/ketten/ps1/gcc/bin
AUS     ?= $(KETTE)/build/$(PROG)
CC      := $(GCC_BIN)/mipsel-none-elf-gcc
PLATTE  := $(KETTE)/platte
OPT     ?= -O3
# GCC 16 zieht fluechtige Registerzugriffe sonst zusammen und liest 32-Bit-Register mit lhu/lbu.
CFLAGS  := -std=gnu99 $(OPT) -g -march=r3000 -msoft-float -mno-abicalls -fno-pic -G8 -ffreestanding \
           -fno-strict-aliasing -ffunction-sections -fdata-sections -mno-check-zero-division -fno-fuse-ops-with-volatile-access \
           -Wall -Wextra -I$(PLATTE) $(ZUSATZ_CFLAGS)
OBJ     := $(AUS)/start.o $(AUS)/ps1.o $(patsubst %,$(AUS)/%.o,$(basename $(notdir $(QUELLEN))))
VPATH   := $(PLATTE) $(sort $(dir $(QUELLEN)))

$(AUS)/$(PROG).exe: $(AUS)/$(PROG).elf $(PLATTE)/exe.py
	python3 $(PLATTE)/exe.py $< $@
$(AUS)/$(PROG).elf: $(OBJ) $(PLATTE)/ps1.ld
	$(CC) -nostdlib -T $(PLATTE)/ps1.ld -G8 -Wl,--gc-sections -Wl,-Map=$(AUS)/$(PROG).map -o $@ $(OBJ) -lgcc
$(AUS)/%.o: %.c | $(AUS)
	$(CC) $(CFLAGS) -MMD -c -o $@ $<
$(AUS)/%.o: %.S | $(AUS)
	$(CC) $(CFLAGS) -c -o $@ $<
$(AUS):
	mkdir -p $@
-include $(OBJ:.o=.d)
