#!/bin/sh
# Baut die Hoerprobe und nimmt sie in bsnes auf (ohne Fenster, es wird nichts abgespielt).
# hoeren.sh TEIL BILDER ZIEL.raw   Arbeitet auf einer Kopie der Kette in TON_TMP, konsolen/ bleibt unberuehrt.
set -eu
hier=$(cd "$(dirname "$0")" && pwd); P=$(cd "$hier/../../../.." && pwd); T=${TON_TMP:?}/kette_snes
export BL_CALYPSI=$P/ketten/snes/calypsi BL_WLA=$P/ketten/snes/pvsneslib/pvsneslib/devkitsnes/bin
q=$T/teil$1; z=$T/build/teil$1; mkdir -p "$q" "$z"
for d in bauen.sh start werkzeug; do cp -R "$P/konsolen/snes/kette/$d" "$T/"; done
cp "$hier/probe.c" "$hier/nmi.s" "$q/"; cp "$hier/../ton.bin" "$z/"
BL_CFLAGS="-D TEIL=$1 -I $hier" "$T/bauen.sh" "teil$1" >&2
b=$P/ketten/snes/bsnes
"$b/zweitmeinung" "$b/bsnes_libretro.dylib" "$z/teil$1.sfc" "$2" "$z/wram.bin" "$z/bild.ppm" "$3"
rm -f "$z/bild.ppm"
