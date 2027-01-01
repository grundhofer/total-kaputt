# Total Kaputt 64. Bauen: ../kette/bauen.sh .   Pruefen: ../kette/pruefen.sh . spiel
BUILD_DIR = build
LIBDRAGON_PREVIEW = 2
TON = ../../../spiel/ton/n64
include $(N64_INST)/include/n64.mk
include $(N64_INST)/include/t3d.mk

N64_CFLAGS += -std=gnu2x -DST_PROFIL=3 -DAB_MESSEN -I../kette -I../../../kern2/kern/include -Ikern -Iquelle -Ilevel -Wno-error
quellen = main.c abriss.c haus.c ziel.c requisiten.c anzeige.c klang.c pilot.c level.c level_n64.c uebergabe.c ton_n64.c welt.c netz.c licht.c stuecke.c teilchen.c rueckrufe.c bild.c statik.c koerper.c rspq_gross.c
quellen += modus.c speicher.c karten.c duell.c zuzweit.c      # Spielarten, Speichern, zu zweit
quellen += schaden.c schaden_level.c schaden_kleid.c schaden_spiel.c      # Schadensmodus
quellen += kleid.c umgebung.c wirkung.c liste_haeuser.c      # Kleider, Level 9 bis 12
quellen += zufuss.c zf_pilot.c figur.c innen.c raum.c zufuss_level.c      # Spielart "Zu Fuss"
quellen += stahl.c stahl_bild.c stahl_bedien.c stahl_modus.c      # Stahl, Level 13 bis 17, vier Werkzeuge
vpath %.c quelle kern level $(TON) $(BUILD_DIR)

all: spiel.z64

# Die Warteschlange zum RSP fasst bei libdragon nur 2 x 2 KB. Ein schweres Bild braucht mehr, dann wartet die CPU beim Listenbau auf RSP und RDP.
# Deshalb dieselbe Quelle noch einmal uebersetzt, nur mit 2 x 32 KB. Sie ersetzt beim Binden das Stueck aus der Bibliothek
LD_QUELLE = /quellen/libdragon
$(BUILD_DIR)/rspq_gross.c: $(LD_QUELLE)/src/rspq/rspq.c Makefile
	@mkdir -p $(BUILD_DIR)
	sed 's/rspq_init_context(&lowpri, RSPQ_DRAM_LOWPRI_BUFFER_SIZE)/rspq_init_context(\&lowpri, 0x2000)/' $< > $@ && grep -q 'lowpri, 0x2000' $@
$(BUILD_DIR)/rspq_gross.o: N64_CFLAGS += -I$(LD_QUELLE)/src/rspq -I$(LD_QUELLE)/src -I$(LD_QUELLE)/build/rspq -w
$(BUILD_DIR)/koerper.o: N64_CFLAGS += -include level/haerte.h
$(BUILD_DIR)/uebergabe.o: N64_CFLAGS += -include quelle/ue_haken.h
$(BUILD_DIR)/spiel.elf: $(quellen:%.c=$(BUILD_DIR)/%.o)
$(BUILD_DIR)/spiel.dfs: $(wildcard $(TON)/dfs/ton/*) $(wildcard daten/kleid/*)
	@rm -rf $(BUILD_DIR)/dfs; mkdir -p $(BUILD_DIR)/dfs; cp -R $(TON)/dfs/. daten/kleid $(BUILD_DIR)/dfs/
	$(N64_MKDFS) $@ $(BUILD_DIR)/dfs >/dev/null
spiel.z64: $(BUILD_DIR)/spiel.dfs
spiel.z64: N64_ROM_TITLE = "TOTAL KAPUTT 64"
spiel.z64: N64_ROM_CONTROLLER1 = n64
spiel.z64: N64_ROM_CONTROLLER2 = n64
spiel.z64: N64_ROM_SAVETYPE = eeprom4k
clean:
	rm -rf $(BUILD_DIR) *.z64

-include $(wildcard $(BUILD_DIR)/*.d)
.PHONY: all clean
