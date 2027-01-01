#!/bin/sh
# Baut die Hoerprobe im Container und nimmt sie in ares auf (ohne Fenster, es wird nichts abgespielt). hoeren.sh TEIL BILDER ZIEL.wav
set -eu
hier=$(cd "$(dirname "$0")" && pwd); P=$(cd "$hier/../../../.." && pwd); b=$hier/build/$1
"$P/konsolen/n64/kette/bauen.sh" "$hier" "TEIL=$1" >&2
mkdir -p "$b/lauf"
printf '1 messen alles\n%s lies bild frei_vorher frei_nachher\n%s messen alles\n%s ende\n' "$(($2 - 1))" "$(($2 - 1))" "$2" >"$b/probe.skript"
"$P/ketten/n64/bin/n64pruef" "$hier/teil$1.z64" --elf "$b/teil$1.elf" --skript "$b/probe.skript" --start pruef_bereit --aus "$b/lauf" --ton --max-sekunden 400 >&2
cp "$b/lauf/ton.wav" "$3"
