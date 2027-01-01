#!/bin/sh
# Spielt einen Pruefplan ohne Fenster und Ton ab: pruefen.sh plaene/NAME.lua. Ergebnis: build/lauf-NAME/
set -eu
s=$(cd "$(dirname "$0")" && pwd); k=$s/../kette; M=${BL_MESEN:-$k/../../../ketten/snes/mesen/kopflos/Mesen}
plan=${1:-$s/plaene/ruhe.lua}; case $plan in /*) ;; *) plan=$PWD/$plan ;; esac
export BL_PLAN="$plan" BL_PRUEFSTAND="$k/pruefstand/pruefstand.lua" BL_SYMBOLE="$s/build/spiel/bruchlast_symbole.lua" BL_ORDNER="$s/plaene"
export BL_AUSGABE="$s/build/lauf-${BL_NAME:-$(basename "$plan" .lua)}"; mkdir -p "$BL_AUSGABE"; : > "$BL_AUSGABE/bericht.txt"
r="$BL_AUSGABE/lauf-${BL_NAME:-$(basename "$plan" .lua)}.sfc"; sp="$(dirname "$M")/Saves/$(basename "$r" .sfc).srm"; ln -f "$s/build/spiel/bruchlast.sfc" "$r"      # eigener Name je Lauf: sonst teilen sich die Laeufe den Batteriespeicher
[ -n "${BL_SPEICHER:-}" ] || rm -f "$sp"
[ -n "${BL_FRAGE:-}" ] && [ -z "${BL_DIREKT:-}" ] || { rm -f "$r"; python3 "$s/pruefung/pruefrom.py" "$s/build/spiel/bruchlast.sfc" "$BL_SYMBOLE" "$r" "${BL_DIREKT:-0}"; }      # Pruef-ROM: ohne Sprachfrage, mit BL_DIREKT auch ohne Titel gleich in dieses Haus. BL_FRAGE=1: das ROM, wie es ausgeliefert wird
e=0; "$M" --testRunner --timeout="${BL_FRIST:-120}" --enableStdout --debug.scriptWindow.allowIoOsAccess=true --debug.scriptWindow.scriptTimeout=20 \
  --snes.disableFrameSkipping=true --snes.port1.type=SnesController --snes.port2.type=$([ "${BL_PADS:-1}" = 2 ] && echo SnesController || echo None) --snes.ramPowerOnState="${BL_RAM:-Random}" \
  "$k/pruefstand/lauf.lua" "$r" > "$BL_AUSGABE/mesen.log" 2>&1 < /dev/null || e=$?
rm -f "$r"; [ -n "${BL_SPEICHER:-}" ] || rm -f "$sp"
if [ -s "$BL_AUSGABE/bericht.txt" ]; then cat "$BL_AUSGABE/bericht.txt"; else echo "Kein Bericht, Mesen endete mit $e" >&2; grep -v Uninit "$BL_AUSGABE/mesen.log" | tail -20 >&2; [ $e -ne 0 ] || e=3; fi
exit $e
