#!/bin/sh
# Baut die Hoerprobe und nimmt sie in PCSX-Redux auf (ohne Fenster, es wird nichts abgespielt). hoeren.sh TEIL BILDER ZIEL.wav
set -eu
hier=$(cd "$(dirname "$0")" && pwd); P=$(cd "$hier/../../../.." && pwd); T=${TON_TMP:?}/ps1_$1; mkdir -p "$T"
cat >"$T/Makefile" <<EOF
PROG := probe
QUELLEN := $hier/probe.c $hier/../ton_ps1.c
AUS := $T
ZUSATZ_CFLAGS := -DTEIL=$1 -I$hier/.. -Wa,-I$hier/..
alles: $T/probe.exe
include $P/konsolen/ps1/kette/ps1.mk
EOF
make -s -B -C "$T" alles >&2
printf '{"dauer": %s, "variablen": {"ladetakte":"u32","takt_max":"u32","bild":"u32"}, "lesen": [%s]}' "$2" "$2" >"$T/ablauf.json"
python3 -B "$P/konsolen/ps1/kette/test/lauf.py" "$T/probe.elf" "$T/ablauf.json" --aus "$T/lauf" --ton --frist 500 >&2
cp "$T/lauf/ton.wav" "$3"
