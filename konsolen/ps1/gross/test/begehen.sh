#!/bin/bash
# Mehrere Begehungen zugleich (hoechstens zwei Emulatoren) und je ein Bilderbogen:   test/begehen.sh NAME "HAUS WEG" ["HAUS WEG"]
cd "$(dirname "$0")/.." || exit 2; N=$1; shift; i=0
for a in "$@"; do h=${a%% *}; (nice python3 test/innen.py "$h" "${a#* }" --name "$N$i-" > "build/$N$i.txt" 2>&1; python3 test/blatt.py "/tmp/$N$i.png" 3 build/test/$N$i-$h/bild_*.png; cut -d' ' -f1-40 "build/$N$i.txt") & i=$((i+1)); [ $((i%2)) = 0 ] && wait; done; wait
