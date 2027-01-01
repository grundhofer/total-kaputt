# Ein Befehl bauen:   make -C konsolen/ps1/kette
# Ein Befehl testen:  make -C konsolen/ps1/kette test
PROG    := probe
QUELLEN := probe/probe.c
ZUSATZ_CFLAGS = -I$(AUS)
.DEFAULT_GOAL := alles
.PHONY: alles test gegenprobe cd zeitpruefung einrichten sauber
include ps1.mk

alles: $(AUS)/$(PROG).exe
$(AUS)/probe.o: $(AUS)/daten.h
$(AUS)/daten.h: probe/bilder.py | $(AUS)
	python3 probe/bilder.py $@

test: alles
	python3 test/lauf.py $(AUS)/$(PROG).elf test/probe.json --ton
cd: $(AUS)/$(PROG).cue
$(AUS)/$(PROG).cue: $(AUS)/$(PROG).exe platte/cd.py
	python3 platte/cd.py $(WURZEL)/ketten/ps1/mkpsxiso/bin/mkpsxiso $< $@
gegenprobe: alles cd
	python3 test/gegenprobe.py $(AUS)/$(PROG).elf test/probe.json --kern swanstation
	python3 test/gegenprobe.py $(AUS)/$(PROG).elf test/probe.json --kern mednafen_psx
zeitpruefung:
	python3 test/zeitpruefung.py
einrichten:
	./einrichten.sh
sauber:
	rm -rf $(KETTE)/build
