#!/bin/bash
# Bilderbogen aus Tastenskripten: serie.sh [-s SPALTEN] [-b BREITE] SKRIPT:VON:BIS:SCHRITT ...   VON, BIS, SCHRITT in VI. Ergebnis: build/serie/<Skript>.png (Bilder zeilenweise), Protokoll daneben
# SKRIPT = Name in pruefung/ oder Pfad. Ein zweites Stueck desselben Skripts: als NAME+2:VON:...
set -u; G=$(cd "$(dirname "$0")/.." && pwd); P=$(cd "$G/../../.." && pwd); S=6; B=320; A=$G/build/serie; mkdir -p "$A"; cd "$P"
while :; do case ${1:-} in -s) S=$2; shift 2;; -b) B=$2; shift 2;; *) break;; esac; done
l=(); for q in "$@"; do IFS=: read -r s v b d <<< "$q"; f=${s%+*}; [ -f "$G/$f" ] && f=$G/$f; [ -f "$f" ] || f=$G/pruefung/$f.skript; n=$(basename "${s%+*}" .skript); [ "${s%+*}" = "$s" ] || n=${n}_${s#*+}; n=s_$n
  { grep -v '^#' "$f" | grep -v ' ende$\| bild \| erwarte ' | awk -v b="$b" '$1 < b'; for ((i = v; i < b; i += d)); do echo "$i bild f"; done; echo "$((b + 2)) ende"; } | sort -s -n -k1,1 > "$A/$n.skript"; l+=("$n"); done
(cd "$G" && ZUGLEICH=2 pruefung/lauf.sh $(printf "build/serie/%s.skript " "${l[@]}") 2>&1) || true
for n in "${l[@]}"; do ls "$G/build/lauf/$n/"*-f.png > /dev/null 2>&1 || { echo "$n: keine Bilder"; continue; }; "$G/pruefung/bogen.sh" "$A/$n.png" $S $B "$G/build/lauf/$n/"*-f.png; cp "$G/build/lauf/$n/protokoll.txt" "$A/$n.txt" 2>/dev/null; done
