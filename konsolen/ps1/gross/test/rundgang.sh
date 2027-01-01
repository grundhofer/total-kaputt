#!/bin/bash
# Alle drei Haeuser zu Fuss gewinnen, nur mit Tasten: Ladungen anbringen, Lunte, hinaus, hinter die Saecke. Verlangt drei Sterne.   test/rundgang.sh [15 16 17]
cd "$(dirname "$0")/.." || exit 2; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; i=0
for h in ${@:-15 16 17}; do case $h in
  15) w="h106 r27 b X l27 h68 r60 b X r24 O h170 r42 h86 b p220 b p150 b p150 p150 b";;
  16) w="h126 b l21 X r21 R8 l84 h32 r21 X l21 O h82 l42 h128 e18 b p200 b p200 p200 b p200 b p200 p150 b";;
  17) w="h119 b l42 h36 l42 h22 r22 o30 X b O u28 l22 h130 r42 h28 b p150 b p200 p180 b";; esac
  (nice python3 test/innen.py $h "$w" --name weg --soll "haengt == 0 and zustand == 17 and in_erg == 0 and in_sterne[$((h-15))] == 7" > "$T/$h" 2>&1 || touch "$T/schlecht"; echo "Haus $h: $(tail -1 "$T/$h")  $(tail -2 "$T/$h" | head -1 | cut -c1-230)") & i=$((i+1)); [ $((i%2)) = 0 ] && wait; done; wait; [ ! -e "$T/schlecht" ]
