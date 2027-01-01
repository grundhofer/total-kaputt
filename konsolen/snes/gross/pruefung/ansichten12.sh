#!/bin/sh
# Alle zwoelf Haeuser ueber BL_DIREKT aufnehmen, hoechstens zwei Emulatoren zugleich. ansichten12.sh ["1 2 ..."]   Bilder in build/lauf-dN
s=$(cd "$(dirname "$0")/.." && pwd); e=0; set -- ${1:-1 2 3 4 5 6 7 8 9 10 11 12}
while [ $# -gt 0 ]; do p=""; k=0
  while [ $# -gt 0 ] && [ $k -lt ${BL_ZUGLEICH:-2} ]; do n=$1; shift; k=$((k + 1)); BL_DIREKT=$n BL_NAME=d$n "$s/pruefen.sh" "$s/plaene/blicke.lua" > "$s/build/d$n.txt" 2>&1 & p="$p $!"; done
  for q in $p; do wait "$q" || { e=1; echo "FEHLER in $q"; }; done; done
exit $e
