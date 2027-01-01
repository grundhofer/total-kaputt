#!/bin/sh
# Alle Pruefungen der grossen SNES-Fassung, stumm und ohne Fenster. Vorher konsolen/snes/gross/bauen.sh. Ausgaben in konsolen/snes/gross/build/gross/, Ende 1 bei jedem Fehler.
# Dauer allein auf einem Rechner rund eine Stunde. In Teilen: konsolen/snes/gross/pruefung/gross.sh TEIL ...
H=$(cd "$(dirname "$0")" && pwd); s=$(cd "$H/../../konsolen/snes/gross" && pwd); cd "$s" || exit 2; e=0; z=$s/build/gross; mkdir -p "$z"
cmp -s "$H/total-kaputt.sfc" build/spiel/bruchlast.sfc && echo "ok      ROM in fertig/snes-gross gleich dem Bau" || { echo "FEHLER  ROM in fertig/snes-gross ist nicht der letzte Bau"; e=1; }
pruefung/gross.sh || e=1
python3 pruefung/gegenprobe.py partie-1A partie-6A partie-9A partie-11A partie-13A partie-14A werk halle > "$z/bsnes.txt" 2>&1 || e=1      # zweite Meinung: dieselben Knoepfe in bsnes
grep -q "Schadensmodus \[1750, 0\]" "$z/bsnes.txt" && grep -q "Schadensmodus \[0, 1669\]" "$z/bsnes.txt" && echo "ok      bsnes: dieselben Betraege im Schadensmodus" || { echo "FEHLER  bsnes: Schadensmodus"; e=1; }
"$H/spielen.sh" --pruefen | tail -1 || e=1
[ $e = 0 ] && echo "ALLES BESTANDEN" || echo "ES GAB FEHLER"; exit $e
