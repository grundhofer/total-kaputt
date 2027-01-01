#!/bin/sh
# Partien zu zweit: Pilot spielt, daraus Tastenskript, dieses noch einmal ohne Pilot. duell.sh HAUS WEG zwei|ein [AUSORDNER]. RAM=4 davor: ohne Expansion Pak. Nach jeder Änderung an Ablauf oder Regeln neu. Vorher bauen, dazu emulator/bauen.sh
# Duldet die Wiederholung ohne Pilot einen Lauf nicht, mit VERSATZ=n davor andere Zeiten nehmen
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$H/..; A=${4:-$G/build/duell}; N=$1$2_$3; mkdir -p "$A"; K=$G/../../../ketten/n64; E=$G/emulator/n64pruef; [ "$(uname)" = Darwin ] || E=$K/bin/n64pruef; M=$K/bau/ares/n64pruef/libMoltenVK.dylib; [ ! -f "$M" ] || export GRANITE_VULKAN_LIBRARY="$(cd "$(dirname "$M")" && pwd)/libMoltenVK.dylib"
P="$H/emu.sh $E $G/spiel.z64 --elf $G/build/spiel.elf --start pruef_bereit --max-sekunden 900 ${RAM:+--ram $RAM}"
node "$H/duell.mjs" pilot $1 $2 $3 > "$A/$N.pilot"; $P --skript "$A/$N.pilot" --aus "$A/$N-pilot" > "$A/$N-pilot.txt" 2>&1 || cat "$A/$N-pilot.txt"
node "$H/duell.mjs" tasten $1 $2 $3 "$A/$N-pilot/protokoll.txt" > "$H/duell_$N.skript"
$P --skript "$H/duell_$N.skript" --aus "$A/$N" > "$A/$N.txt" 2>&1 && echo "$N gut" || { echo "$N FEHLER"; grep -v "^gut" "$A/$N.txt"; exit 1; }
