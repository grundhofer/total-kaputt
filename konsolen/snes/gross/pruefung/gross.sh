#!/bin/sh
# Schlusspruefung der grossen Fassung in Teilen, die einander nicht brauchen: gross.sh [TEIL ...]   ohne Angabe alle, nacheinander. Vorher bauen.sh
# Teile: a1 a2 b1 b2 (Loesungen mit drei Wartezeiten) fallen neben arten speicher sprache einschalten nachbau (nachbau braucht den Compiler des Macs, 2 s)
s=$(cd "$(dirname "$0")/.." && pwd); cd "$s" || exit 2; e=0; export BL_FRIST=${BL_FRIST:-900}; mkdir -p build/gross; echo "ROM $(cksum < build/spiel/bruchlast.sfc | cut -d" " -f1)"
r() { n=$1; shift; if env "$@" > "build/gross/$n.txt" 2>&1 && ! grep -q "FEHLER" "build/gross/$n.txt"; then echo "ok      $n"; else echo "FEHLER  $n, siehe build/gross/$n.txt"; grep "FEHLER" "build/gross/$n.txt" | head -5 | cut -c1-200; e=1; fi; }
for t in ${*:-a1 a2 b1 b2 fallen neben arten speicher sprache einschalten nachbau}; do case $t in
  a1) r a1 BL_LUECKE=1 BL_GRENZEN=1 pruefung/partien.sh "1A 2A 3A 4A 5A 6A 7A" "0 7 23" ;;
  a2) r a2 BL_LUECKE=1 BL_GRENZEN=1 pruefung/partien.sh "8A 9A 10A 11A 12A 13A 14A" "0 7 23" ;;
  b1) r b1 BL_LUECKE=1 BL_GRENZEN=1 pruefung/partien.sh "1B 2B 3B 4B 5B 6B 7B" "0 7" ;;
  b2) r b2 BL_LUECKE=1 BL_GRENZEN=1 pruefung/partien.sh "8B 9B 10B 11B 12B 13B 14B 7C 13C" "0 7" ;;
  fallen) r fallen pruefung/partien.sh "1X 2P 2Q 2X 3X 4X 4Y 5X 6X 7X 8V 8X 9X 9Y 10X 10Y 11X 11Y 12X 12Y 13X 14X 14Y" 0 ;;
  neben) for p in fehl frei reste oberflaeche saetze; do r $p BL_NAME=$p ./pruefen.sh plaene/$p.lua & done; wait; for p in fehl frei reste oberflaeche saetze; do grep -q "ERGEBNIS: bestanden" build/gross/$p.txt || e=1; done ;;
  arten) r arten pruefung/arten.sh ;;
  speicher) r speicher pruefung/speicher.sh ;;
  sprache) r sprache pruefung/sprache.sh ;;
  einschalten) for m in AllZeros AllOnes; do r einschalten-$m BL_RAM=$m pruefung/partien.sh "1A 13A 14A" 50; done ;;
  nachbau) for z in 15 16; do r gleiches-geld-$z python3 pruefung/nachbau/schaden.py $z gleich; grep -q "gleich 60 von 60" build/gross/gleiches-geld-$z.txt || { echo "FEHLER  gleiche Ladungen, anderer Betrag (Karte $z)"; e=1; }; done; r duell-nachbau python3 pruefung/nachbau/zuzweit.py 200 ;;
  *) echo "unbekannter Teil $t"; exit 2 ;;
esac; done
[ $e = 0 ] && echo "ALLES BESTANDEN" || echo "ES GAB FEHLER"; exit $e
