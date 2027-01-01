# Vorlage fuer eigene ROMs. Aufruf ueber ../bauen.sh, nicht direkt.
BUILD_DIR = build
include $(N64_INST)/include/n64.mk
include $(N64_INST)/include/t3d.mk

N64_CFLAGS += -std=gnu2x -I..
quellen = probe.c

all: probe.z64

$(BUILD_DIR)/probe.elf: $(quellen:%.c=$(BUILD_DIR)/%.o)
probe.z64: N64_ROM_TITLE = "Bruchlast Probe"
probe.z64: N64_ROM_CONTROLLER1 = n64

clean:
	rm -rf $(BUILD_DIR) *.z64

-include $(wildcard $(BUILD_DIR)/*.d)
.PHONY: all clean
