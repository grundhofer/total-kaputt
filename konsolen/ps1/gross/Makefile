# Das Spiel fuer die PS1. Bauen: make -C konsolen/ps1/gross    Pruefen: make -C konsolen/ps1/gross test
# Fassungen: FASSUNG=name ZUSATZ="-D..." legt alles in build/name. -DPLAN=n Bauplan, -DPROTOKOLL Kernaufrufe mitschreiben,
#            -DPRUEFEN Zeichenliste ablaufen (kostet CPU), -DLUECKEN unbemalte Punkte magenta.
PROG    := bruchlast
HIER    := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
W       := $(HIER)/../../..
AUS     := $(HIER)/build$(if $(FASSUNG),/$(FASSUNG))
QUELLEN := haupt.c ablauf.c bild.c anzeige.c szene.c pad.c karte.c spiel.c bruecke.c haus.c bauplan.c gitter.c licht.c effekte.c wucht.c klang.c koerper_ps1.c uebergabe_ps1.c spad_ruf.S statik_ps1.c feuer_ps1.c bank.S texte.c kleid.c kleid_tab.c umgebung.c kleid_lager.S schaden.c schaden_karten.c schaden_spiel.c zuzweit_spiel.c innen.c $(W)/erweiterung/inhalt/zuzweit/zuzweit.c $(HIER)/level/level_ps1.c $(W)/haeuser/erzeugt/haeuser.c
KERN    := $(AUS)/kern
ZUSATZ_CFLAGS = -I$(AUS) -I$(KERN) -I$(HIER) -I$(HIER)/fremd -I$(W)/kern2/level -I$(W)/haeuser/erzeugt -I$(W)/spiel/ton -I$(W)/erweiterung/inhalt/zuzweit -DST_PROFIL=2 -DKOE_GTE -DLV_OHNE_WEGE -DST_STAHL_KLEIN=1 -DLV_ANZAHL=17 -I$(HIER)/../kette/platte $(ZUSATZ) -Wno-misleading-indentation
.DEFAULT_GOAL := alles
.PHONY: alles test
override PLATTE := $(HIER)/platte
include $(HIER)/../kette/ps1.mk
VPATH += $(HIER)/../kette/platte
CC := $(CC) -Wl,--wrap=irq_c -Wl,--no-check-sections
$(AUS)/koerper_ps1.o: CFLAGS += -O2      # spart 38 KB; mit -O3 passt das Spiel samt Stahlbau nicht in 2 MB
alles: $(AUS)/$(PROG).exe
	@python3 $(HIER)/stapel.py 990 $(AUS)/$(PROG).elf $(GCC_BIN)/mipsel-none-elf-objdump st_tick
$(OBJ): $(KERN)/statik.h
$(OBJ): $(AUS)/kleid_bild.h
$(AUS)/anzeige.o $(AUS)/szene.o $(AUS)/bild.o: $(AUS)/bilder.h
$(OBJ): $(AUS)/texte.h
$(AUS)/texte.h $(AUS)/texte.c: $(AUS)/bilder.h
$(AUS)/bilder.h: $(HIER)/anzeige.py $(W)/spiel/texte/texte.tsv | $(AUS)
	python3 $(HIER)/anzeige.py $(AUS)/bilder.h $(AUS)/texte.h $(AUS)/texte.c
$(AUS)/texte.o: $(AUS)/texte.c
	$(CC) $(CFLAGS) -c -o $@ $<
$(AUS)/bank.o: $(HIER)/bank.S $(W)/spiel/ton/ps1/ton.vb | $(AUS)
	$(CC) $(CFLAGS) -Wa,-I$(W)/spiel/ton/ps1 -c -o $@ $<
$(KERN)/statik.h: $(HIER)/breit.py $(W)/kern2/kern/include/statik.h $(W)/kern2/kern/include/stoffe.h | $(AUS)
	python3 $(HIER)/breit.py $(KERN)
# Kleider: Bilder, Paletten und Ruhezustaende in einem Block (kleid.bin). Er liegt in der EXE ueber .bss und kostet im Spiel keinen Arbeitsspeicher
$(AUS)/ruhe.bin $(AUS)/ruhe_tab.h: $(AUS)/ruhe.h $(HIER)/ruhe_packen.py
	python3 $(HIER)/ruhe_packen.py $(AUS)/ruhe.h $(AUS)/ruhe.bin $(AUS)/ruhe_tab.h
$(AUS)/kleid.bin $(AUS)/kleid_bild.h $(AUS)/last_pal.h: $(HIER)/kleid.py $(HIER)/grafik.py $(W)/erweiterung/gebaeude/bild/texturen.py $(AUS)/ruhe.bin $(AUS)/bilder.h
	python3 $(HIER)/kleid.py $(AUS)/ruhe.bin $(AUS)/kleid.bin $(AUS)/kleid_bild.h
$(AUS)/kleid_lager.o: $(AUS)/kleid.bin
$(AUS)/kleid_lager.o: CFLAGS += -Wa,-I$(AUS)
$(AUS)/statik_ps1.o: $(W)/kern2/kern/src/statik.c
$(AUS)/bruecke.o $(AUS)/kleid.o: $(AUS)/ruhe_tab.h
RUHE    ?= 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17
$(AUS)/ruhe.h: $(HIER)/Makefile $(HIER)/einschwingen.c $(HIER)/bauplan.c $(W)/kern2/kern/src/statik.c $(HIER)/level/level_ps1.c $(KERN)/statik.h
	cc -O2 -w -DST_PROFIL=2 -DLV_ANZAHL=17 -DLV_OHNE_WEGE -I$(KERN) -I$(HIER) -I$(W)/kern2/level -I$(W)/haeuser/erzeugt $(HIER)/einschwingen.c $(HIER)/bauplan.c $(W)/kern2/kern/src/statik.c $(W)/kern2/level/level.c $(HIER)/level/level_ps1.c $(W)/haeuser/erzeugt/haeuser.c -o $(AUS)/einschwingen
	$(AUS)/einschwingen $(RUHE) > $@
test: alles
	cc -O2 -w -DST_PROFIL=2 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12 -DKOE_SCHLAG_AB=2 -DLV_ANZAHL=17 -DLV_OHNE_WEGE -I$(KERN) -I$(HIER) -I$(HIER)/fremd -I$(W)/kern2/level -I$(W)/haeuser/erzeugt $(HIER)/test/ue_probe.c $(HIER)/bauplan.c $(HIER)/fremd/koerper.c $(W)/kern2/kern/src/statik.c $(W)/kern2/level/level.c $(HIER)/level/level_ps1.c $(W)/haeuser/erzeugt/haeuser.c -o $(AUS)/ue_probe && $(AUS)/ue_probe
	python3 $(HIER)/test/pruefen.py --rechnen
	python3 $(HIER)/test/ablauf.py
	python3 $(HIER)/test/siege.py A
