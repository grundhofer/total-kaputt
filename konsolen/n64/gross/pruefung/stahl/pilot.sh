#!/bin/sh
# Laesst Skripte aus build/stahl gegen die fertige ROM laufen. Aufruf: pilot.sh p13A p14A ...   (build/stahl/p13A.skript muss da sein). Bilder und Protokoll: build/stahl/p13A/
set -eu; G=$(cd "$(dirname "$0")/../.." && pwd); R=$(cd "$G/../../.." && pwd); A=$G/build/stahl; export G R A; mkdir -p "$A"; cp "$G/spiel.z64" "$A/spiel.z64"; cp "$G/build/spiel.elf" "$A/spiel.elf"
printf '%s\n' "$@" | xargs -P "${ZUGLEICH:-3}" -I% sh -c '"$G/pruefung/emu.sh" "$R/ketten/n64/bin/n64pruef" "$A/spiel.z64" --elf "$A/spiel.elf" --skript "$A/%.skript" --start pruef_bereit --aus "$A/%" --max-sekunden 550 ${RAM:+--ram $RAM} > "$A/%.txt" 2>&1; echo "%: $(tail -1 "$A/%.txt")"; grep -hE "^(PILOT|ENDE)" "$A/%/protokoll.txt" | head -5'
