# Hoerprobe N64. Aufruf ueber hoeren.sh TEIL BILDER ZIEL.wav
TEIL ?= 0
BUILD_DIR = build/$(TEIL)
LIBDRAGON_PREVIEW = 2
include $(N64_INST)/include/n64.mk
N64_CFLAGS += -std=gnu2x -I../../../../konsolen/n64/kette -I.. -DTEIL=$(TEIL) -Wno-error
VPATH = ..
all: teil$(TEIL).z64
$(BUILD_DIR)/teil$(TEIL).elf: $(BUILD_DIR)/probe.o $(BUILD_DIR)/ton_n64.o
$(BUILD_DIR)/teil$(TEIL).dfs: $(wildcard ../dfs/ton/*)
	@mkdir -p $(dir $@)
	$(N64_MKDFS) $@ ../dfs >/dev/null
teil$(TEIL).z64: N64_ROM_TITLE = "Bruchlast Ton"
teil$(TEIL).z64: $(BUILD_DIR)/teil$(TEIL).dfs
-include $(wildcard $(BUILD_DIR)/*.d)
.PHONY: all
