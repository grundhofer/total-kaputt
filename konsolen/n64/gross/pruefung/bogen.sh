#!/bin/bash
# Bilderbogen: bogen.sh AUS.png SPALTEN BREITE BILD...   Reihenfolge wie angegeben, zeilenweise
set -eu; A=$1; S=$2; B=$3; shift 3; Z=$((($# + S - 1) / S)); L=$(mktemp); trap 'rm -f "$L"' EXIT
for f in "$@"; do echo "file '$(cd "$(dirname "$f")" && pwd)/$(basename "$f")'"; echo "duration 1"; done > "$L"
ffmpeg -v error -y -f concat -safe 0 -i "$L" -vf "scale=$B:$((B * 3 / 4)):flags=area,fps=1,tile=${S}x$Z:padding=3" -frames:v 1 "$A"
