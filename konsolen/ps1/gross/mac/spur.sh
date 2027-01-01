#!/bin/bash
# Rechenteil des Spiels auf dem Mac (oder Linux): gleiche Quellen wie die ROM, ohne Bild. Baut nach build/mac/mac und startet es.
#   mac/mac.sh plan 0 5/1/3 5/1/6/2      ein Plan auf Karte 0 (Marktplatz) oder 1 (Hafen), mit Ablauf und Rechnung
#   mac/mac.sh gleich 0 300 1            300 zufaellige Plaene doppelt, dazwischen immer ein anderer: gleiches Geld?
#   mac/mac.sh suche 0 4000 1            zufaellige Plaene: Geld, Marken, Kette, Takte, Pruefsumme, Ladungen
#   mac/mac.sh einzeln 0                 jede Zelle des Ziels mit einer Ladung (Stufe 1)
set -eu; H=$(cd "$(dirname "$0")" && pwd); S=$H/..; W=$S/../../..; A=$S/build/mac; mkdir -p "$A"; B=$S/build
[ -f "$B/texte.h" ] || make -s -C "$S" >/dev/null 2>&1
Q="spiel.c bruecke.c haus.c bauplan.c gitter.c licht.c effekte.c wucht.c kleid.c kleid_tab.c umgebung.c koerper_ps1.c uebergabe_ps1.c statik_ps1.c feuer_ps1.c schaden.c schaden_karten.c anzeige.c mac/mac.c level/level_ps1.c"
neu=; [ -x "$A/mac_spur" ] || neu=1; for q in $Q welt.h kleid.h schaden.h mac/ps1.h fremd/koerper.c; do [ "$S/$q" -nt "$A/mac" ] && neu=1; done
if [ -n "$neu" ]; then ( cd "$S"; ${CC:-cc} -O2 -w -std=gnu11 -fwrapv -DMAC -DSPUR=${SPUR:-1} -DST_PROFIL=2 -DLV_OHNE_WEGE -DST_STAHL_KLEIN=1 -DLV_ANZAHL=17 -DKOE_NX=24 -DKOE_NY=12 -DKOE_NZ=12 -Imac -I"$B" -I"$B/kern" -I. -Ifremd -I"$W/kern2/level" -I"$W/haeuser/erzeugt" -I"$W/spiel/ton" $Q "$W/haeuser/erzeugt/haeuser.c" -o "$A/mac_spur" ) ; fi
exec "$A/mac_spur" "$@"
