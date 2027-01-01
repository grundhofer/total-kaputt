#!/bin/sh
# Die neuen Spielarten nur mit dem Pad: arten.sh [NAME ...]   ohne Angabe alle. Betraege aus dem Nachbau (pruefung/nachbau/schaden.py)
s=$(cd "$(dirname "$0")/.." && pwd); export BL_FRIST=${BL_FRIST:-300}; e=0; k=0; p=""
los() { n=$1; pl=$2; shift 2; env BL_NAME="$n" "$@" "$s/pruefen.sh" "$s/plaene/$pl.lua" > "$s/build/$n.txt" 2>&1 & p="$p $!"; k=$((k + 1)); if [ $k -ge ${BL_ZUGLEICH:-4} ]; then alle; fi; }
alle() { for q in $p; do wait "$q" || e=1; done; p=""; k=0; }
l=${*:-werk halle zweit1 zweit2 nschaden nzweit nfrei}
for w in $l; do case $w in
  werk) los werk schaden BL_KARTE=1 BL_LADUNGEN="0,4,3,4;2,4,5,2;1,0,3,2" BL_SOLL=1750 BL_LUECKE=1 ;;
  halle) los halle schaden BL_KARTE=2 BL_LADUNGEN="9,3,8,3;7,0,6,1" BL_SOLL=1669 BL_LUECKE=1 ;;
  zweit1) los zweit1 zweit BL_HAUS=1 BL_PADS=2 BL_ZIELE="${BL_ZIELE1:-2,0,2;3,0,2;6,0,2;7,0,2;2,0,3;7,0,3;3,1,2;6,1,2;7,1,3;7,0,6;7,0,7;6,0,7;2,0,7;3,0,7;2,0,6}" BL_LUECKE=1 ;;
  zweit2) los zweit2 zweit BL_HAUS=5 BL_ZIELE="${BL_ZIELE2:-2,0,2;3,0,2;6,0,2;7,0,2;7,0,7;6,0,7;2,0,7;3,0,7;2,1,2;3,1,2;6,1,2;7,1,2;7,1,7}" ;;
  nschaden|nzweit|nfrei) los $w neben BL_TEIL=${w#n} ;;
esac; done; alle
for w in $l; do echo "== $w"; grep -v "Bild .*->" "$s/build/$w.txt"; done; exit $e
