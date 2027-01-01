#!/bin/sh
# Beliebige Tastenskripte gegen die fertige ROM: lauf.sh [--ram 4] NAME|DATEI.skript ...   Ergebnis: build/lauf/<Name>/ (mit --ram 4: <Name>_4mb), dazu <Name>.txt
# NAME ohne .skript: pruefung/NAME.skript. ZUGLEICH=N, hoechstens vier. Braucht emulator/n64pruef (zweites Pad, EEPROM)
set -eu; G=$(cd "$(dirname "$0")/.." && pwd); K=$(cd "$G/../../.." && pwd)/ketten/n64; A=$G/build/lauf
if [ "${1:-}" = --einer ]; then d=$2; [ -f "$d" ] || d=$G/pruefung/$2.skript; n=$(basename "$d" .skript)$NACH; rm -rf "${A:?}/${n:?}"; e=0
  "$G/pruefung/emu.sh" "$E" "$ROM.z64" --elf "$ROM.elf" --skript "$d" --start pruef_bereit --aus "$A/$n" --max-sekunden 1500 $RAM > "$A/$n.txt" 2>&1 || e=$?
  echo "$n: Rueckgabe $e: $(tail -1 "$A/$n.txt" | cut -c1-200)"; [ $e = 0 ] || grep FEHLER "$A/$n.txt" | head -5; exit $e; fi
E=$K/bin/n64pruef; if [ "$(uname)" = Darwin ]; then E=$G/emulator/n64pruef; M=$K/bau/ares/n64pruef; [ ! -f "$M/libMoltenVK.dylib" ] || export GRANITE_VULKAN_LIBRARY="$(cd "$M" && pwd)/libMoltenVK.dylib"; fi
mkdir -p "$A"; RAM=; NACH=; [ "${1:-}" != --ram ] || { RAM="--ram $2"; NACH=_${2}mb; shift 2; }
ROM=$A/rom$$; cp "$G/spiel.z64" "$ROM.z64"; cp "$G/build/spiel.elf" "$ROM.elf"; export RAM ROM NACH E; trap 'rm -f "$A"/rom$$.z64 "$A"/rom$$.elf' EXIT
printf '%s\n' "$@" | xargs -n 1 -P "${ZUGLEICH:-4}" "$0" --einer
