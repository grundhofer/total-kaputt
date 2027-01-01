#!/bin/sh
# Ganze Partien nur mit dem Pad, vom Einschalten bis zum Ergebnis. partien.sh ["1A 2A ..."] ["0 1 2"]   ohne Angabe Loesung A aller zwoelf Level
# Zweite Angabe: Wartezeiten in Bildern vor dem Losspielen. Jede verschiebt die Zufallsfolge und die Taktlage, so zeigt sich, wie sicher eine Loesung ist.
s=$(cd "$(dirname "$0")/.." && pwd); export BL_LOESUNGEN=$s/build/spiel/loesungen.lua BL_FRIST=${BL_FRIST:-300}; python3 "$s/pruefung/loesungen.py" "$BL_LOESUNGEN"
e=0; l=${1:-1A 2A 3A 4A 5A 6A 7A 8A 9A 10A 11A 12A}
for t in ${2:-0}; do n=""; [ "$t" = 0 ] || n=-$t
  set -- $l; while [ $# -gt 0 ]; do p=""; k=0            # hoechstens BL_ZUGLEICH (4) Emulatoren auf einmal, die Maschine ist geteilt
  while [ $# -gt 0 ] && [ $k -lt ${BL_ZUGLEICH:-4} ]; do w=$1; shift; k=$((k + 1)); BL_WARTE=$t BL_LEVEL=${w%?} BL_WEG=${w#"${w%?}"} BL_NAME=partie-$w$n "$s/pruefen.sh" "$s/plaene/partie.lua" > "$s/build/partie-$w$n.txt" 2>&1 & p="$p $!"; done
  for q in $p; do wait "$q" || e=1; done; done
  for w in $l; do grep -v "Bild .*->\|^ok" "$s/build/partie-$w$n.txt"; done
done
exit $e
