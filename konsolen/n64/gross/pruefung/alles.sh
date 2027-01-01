#!/bin/sh
# Alle Pruefskripte gegen die fertige ROM, dann dieselben Eingriffe auf dem Mac: die Pruefsummen muessen gleich sein. Hoechstens vier Laeufe zugleich.
# Aufruf: alles.sh [--ram 4] [level8A frei ...]     ohne Namen alle 35. Bilder und Messwerte: build/pruefung/<Skript>/
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$(cd "$H/.." && pwd); R=$(cd "$G/../../.." && pwd); A=$G/build/pruefung; rm -rf "$A"; mkdir -p "$A"; r=0; export H R A RAM=
cp "$G/spiel.z64" "$A/spiel.z64"; cp "$G/build/spiel.elf" "$A/spiel.elf"; if [ "${1:-}" = --ram ]; then RAM="--ram $2"; shift 2; fi
[ $# -gt 0 ] || set -- level8A level8B level4A level4B level7A level7B level5A level5B level6A level6B level2A level2B level1A level1B level3A level3B level9A level9B level10A level10B level11A level11B level12A level12B level13A level14A level14B level15A level15B level16A level16B level17A level17B stahl_frei scheitern frei
printf '%s\n' "$@" | xargs -P 4 -I% sh -c '"$H/emu.sh" "$R/ketten/n64/bin/n64pruef" "$A/spiel.z64" --elf "$A/spiel.elf" --skript "$H/%.skript" --start pruef_bereit --aus "$A/%" --max-sekunden 550 $RAM > "$A/%.txt" 2>&1' || r=1
for f in "$A"/*.txt; do echo "$(basename "$f" .txt): $(tail -1 "$f" | cut -d, -f1)"; done
set -- "$A"/level*/protokoll.txt; [ ! -f "$1" ] || "$H/spiel/mac.sh" nach "$@" || r=1
[ $r = 0 ] && echo "ALLES GUT" || echo "FEHLER"; exit $r
