#!/bin/sh
# Bilder jedes Levels im Stand: vorn, dann mit dem Stick dreimal weiter gedreht. Zum Ansehen der Kleider, prueft nichts ausser Absturz.
# Aufruf: schau.sh [--ram 4] [--rdp konsole] 6 7 ...    Bilder und Messwerte: build/schau/l<Nr>/
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$(cd "$H/.." && pwd); R=$(cd "$G/../../.." && pwd); A=$G/build/schau; mkdir -p "$A"; Z=; while [ "${1#--}" != "$1" ]; do Z="$Z $1 $2"; shift 2; done; export R A G Z
for n in "$@"; do
  { echo "60 halte START"; echo "64 halte nichts"; echo "320 halte A"; echo "324 halte nichts"; t=420; i=1
    while [ $i -lt $n ]; do echo "$t halte RECHTS"; echo "$((t + 6)) halte nichts"; t=$((t + 24)); i=$((i + 1)); done
    echo "$((t + 60)) bild wahl"; echo "$((t + 70)) halte A"; echo "$((t + 74)) halte nichts"; echo "$((t + 150)) halte A"; echo "$((t + 154)) halte nichts"; t=$((t + 330)); echo "$t messen stand"; echo "$t bild a"; echo "$((t + 100)) messen stand"
    for b in b c d; do echo "$((t + 110)) halte C-RECHTS"; echo "$((t + 190)) halte nichts"; t=$((t + 110)); echo "$((t + 95)) bild $b"; done
    echo "$((t + 100)) lies pruef_haus pruef_zustand pruef_speicher"; echo "$((t + 101)) ende"; } > "$A/l$n.skript"
done
printf '%s\n' "$@" | xargs -P 4 -I% sh -c '"$G/pruefung/emu.sh" "$R/ketten/n64/bin/n64pruef" "$G/spiel.z64" --elf "$G/build/spiel.elf" --skript "$A/l%.skript" --start pruef_bereit --aus "$A/l%" --max-sekunden 300 $Z > "$A/l%.txt" 2>&1; tail -3 "$A/l%.txt"'
