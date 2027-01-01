#!/bin/sh
# Spielproben (pruefung/reisen/NAME.lua) nur mit dem Pad: reise.sh NAME[:SCHLUESSEL=WERT...] ...   Bilder in build/lauf-r-NAME.../, danach bogen.sh fuer Kontaktboegen
s=$(cd "$(dirname "$0")/.." && pwd); export BL_RAM=${BL_RAM:-AllZeros} BL_FRIST=${BL_FRIST:-600}; e=0; k=0; p=""
for w in "$@"; do n=${w%%:*}; a=$(echo "$w" | sed 's/^[^:]*:*//; s/:/ /g'); m=r-$(echo "$w" | tr ':=,;' '--..'); rm -rf "$s/build/lauf-$m"
  env $a T_REISE="$s/pruefung/reisen/$n.lua" BL_NAME="$m" "$s/pruefen.sh" "$s/plaene/reise.lua" > /dev/null 2>&1 & p="$p $!"; k=$((k + 1)); if [ $k -ge ${BL_ZUGLEICH:-4} ]; then set -- $p; wait "$1" || e=1; shift; p="$*"; k=$((k - 1)); fi; done
for q in $p; do wait "$q" || e=1; done; exit $e
