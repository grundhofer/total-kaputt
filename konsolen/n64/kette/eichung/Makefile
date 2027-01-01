# Eich-ROM: misst CPU, Speicher, RSP und RDP. Laeuft auch auf echter Hardware.
BUILD_DIR = build
include $(N64_INST)/include/n64.mk

N64_CFLAGS += -std=gnu2x -I..
quellen = eichung.c

all: eichung.z64

$(BUILD_DIR)/eichung.elf: $(quellen:%.c=$(BUILD_DIR)/%.o)
eichung.z64: N64_ROM_TITLE = "Bruchlast Eichung"
eichung.z64: N64_ROM_CONTROLLER1 = n64

clean:
	rm -rf $(BUILD_DIR) *.z64

-include $(wildcard $(BUILD_DIR)/*.d)
.PHONY: all clean
