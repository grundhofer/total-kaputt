#!/bin/sh
# Baut und prueft eine ROM ohne Fenster und ohne Ton.
# Aufruf: pruefen.sh [Ordner] [Name] [weitere Schalter fuer n64pruef]
#   erwartet Ordner/Name.z64, Ordner/build/Name.elf und Ordner/Name.skript
#   Ergebnis: Ordner/build/pruefung/ (Bilder, messwerte.json, bilder.csv, protokoll.txt)
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
ordner=$(cd "${1:-$hier/probe}" && pwd); name=${2:-$(basename "$ordner")}
[ $# -gt 0 ] && shift; [ $# -gt 0 ] && shift
n64pruef="$hier/../../../ketten/n64/bin/n64pruef"
[ -x "$n64pruef" ] || { echo "n64pruef fehlt, erst einrichten.sh starten" >&2; exit 2; }
"$hier/bauen.sh" "$ordner" >/dev/null
aus="$ordner/build/pruefung"
rm -rf "$aus"; mkdir -p "$aus"
exec "$n64pruef" "$ordner/$name.z64" --elf "$ordner/build/$name.elf" --skript "$ordner/$name.skript" \
  --start pruef_bereit --aus "$aus" "$@"
