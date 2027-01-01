#!/bin/sh
# Gemeinsamer Start aller Prüfungen: emu.sh PRUEFPROGRAMM ROM --skript DATEI ...   Alle Angaben gehen unverändert an das Prüfprogramm.
# Nur das Skript bekommt am Ende eine Zeile dazu, die die Sprachfrage beim ersten Start abschaltet. Darum gelten alle Tastenskripte weiter, mit denselben Zeiten und Zeilennummern.
# Wer die Frage selbst prüft, schreibt ins Skript: 0 setze pruef_ohne_frage 0
# MacBook: emulator/n64pruef sucht MoltenVK dort, wo es gebaut wurde. Den Ordner gibt es nach dem Umkopieren nicht mehr, darum hier aus der Kette
V=$(cd "$(dirname "$0")/../../../.." && pwd)/ketten/n64/quellen/ares/.deps/ares-deps-macos-universal/lib/libMoltenVK.dylib
[ -n "${GRANITE_VULKAN_LIBRARY:-}" ] || [ ! -f "$V" ] || export GRANITE_VULKAN_LIBRARY="$V"
set -eu; T=$(mktemp); trap 'rm -f "$T"' EXIT; n=$#; war=
while [ $n -gt 0 ]; do a=$1; shift; n=$((n - 1))
  if [ "$war" = --skript ] && ! grep -q pruef_ohne_frage "$a"; then { cat "$a"; echo; echo '0 setze pruef_ohne_frage 1'; } > "$T"; set -- "$@" "$T"; else set -- "$@" "$a"; fi; war=$a; done
e=0; "$@" || e=$?; exit $e
