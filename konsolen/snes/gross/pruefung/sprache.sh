#!/bin/sh
# Die Sprachfrage beim ersten Start, mit dem ROM, wie es ausgeliefert wird: waehlen, Titel ansehen, mit dem Stand neu starten. Deutsch, Englisch, und kaputte Batterie
s=$(cd "$(dirname "$0")/.." && pwd); d=$s/../../../ketten/snes/mesen/kopflos/Saves; mkdir -p "$d"; e=0
los() { BL_FRAGE=1 BL_SPEICHER=1 BL_NAME=sprache-$1 BL_TEIL=$2 BL_WAHL=$3 "$s/pruefen.sh" "$s/plaene/sprache.lua" > "$s/build/sprache-$1-$2.txt" 2>&1; }
rm -f "$d"/lauf-sprache-de.srm "$d"/lauf-sprache-en.srm; python3 "$s/pruefung/speicherstand.py" kaputt "$d/lauf-sprache-kaputt.srm"; p=""; k=0
for w in de:0 en:1 kaputt:1; do (los ${w%:*} frage ${w#*:} && los ${w%:*} wieder ${w#*:}) & p="$p $!"; k=$((k + 1)); if [ $k -ge ${BL_ZUGLEICH:-4} ]; then for q in $p; do wait $q || e=1; done; p=""; k=0; fi; done; for q in $p; do wait $q || e=1; done
for w in de en kaputt; do for t in frage wieder; do echo "== $w $t"; grep -v "Bild .*->" "$s/build/sprache-$w-$t.txt" || e=1; done; rm -f "$d/lauf-sprache-$w.srm"; done; exit $e
