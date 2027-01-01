#!/bin/sh
# Skripte des Schadensmodus gegen die ROM: lauf.sh [--ram 4] DATEI.skript ...   Ergebnis: build/lauf/<Name>/. ZUGLEICH=N, hoechstens vier
set -eu; G=$(cd "$(dirname "$0")/../.." && pwd); R=$(cd "$G/../../.." && pwd); A=$G/build/lauf
if [ "${1:-}" = --einer ]; then n=$(basename "$2" .skript); rm -rf "$A/$n"; e=0
  "$G/pruefung/emu.sh" "$R/ketten/n64/bin/n64pruef" "$ROM.z64" --elf "$ROM.elf" --skript "$2" --start pruef_bereit --aus "$A/$n" --max-sekunden 1500 $RAM > "$A/$n.txt" 2>&1 || e=$?
  echo "$n: Rueckgabe $e: $(tail -1 "$A/$n.txt" | cut -c1-200)"; exit $e; fi
mkdir -p "$A"; RAM=; [ "${1:-}" != --ram ] || { RAM="--ram $2"; shift 2; }; ROM=$A/rom$$; cp "$G/spiel.z64" "$ROM.z64"; cp "$G/build/spiel.elf" "$ROM.elf"; export RAM ROM; trap "rm -f $ROM.z64 $ROM.elf" EXIT
printf '%s\n' "$@" | xargs -n 1 -P "${ZUGLEICH:-4}" "$0" --einer
