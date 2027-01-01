#!/bin/sh
# Batteriespeicher: neuer Stand, Stromausfall beim Schreiben, Ueberlauf des Zaehlers, alte Staende mit 12 und 8 Haeusern, kaputte und leere Batterie. speicher.sh [FALL ...]
s=$(cd "$(dirname "$0")/.." && pwd); d=$s/../../../ketten/snes/mesen/kopflos/Saves; mkdir -p "$d"; e=0; p=""
los() { f=$1; case $f in kaputt|leer) q= ;; *) q=1 ;; esac      # mit gueltigem Stand laeuft das ausgelieferte ROM: die Sprachfrage darf nicht kommen
  BL_FRAGE=$q BL_NAME=speicher-$2 BL_FALL=$f BL_SPEICHER=1 "$s/pruefen.sh" "$s/plaene/speicher.lua" > "$s/build/speicher-$f.txt" 2>&1; }
l=${*:-zwei strom umlauf alt12 alt8 kaputt leer}; k=0
for f in $l; do python3 "$s/pruefung/speicherstand.py" $f "$d/lauf-speicher-$f.srm"; los $f $f & p="$p $!"; k=$((k + 1)); if [ $k -ge ${BL_ZUGLEICH:-4} ]; then for q in $p; do wait $q || e=1; done; p=""; k=0; fi; done
for q in $p; do wait $q || e=1; done
case " $l " in *" zwei "*) los wieder zwei || e=1; l="$l wieder" ;; esac
for f in $l; do echo "== $f"; grep -v "Bild .*->" "$s/build/speicher-$f.txt"; rm -f "$d/lauf-speicher-$f.srm"; done; exit $e
