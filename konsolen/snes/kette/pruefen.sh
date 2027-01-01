#!/bin/sh
# Laesst ein ROM ohne Fenster und ohne Ton durch seinen Pruefplan laufen.
#   pruefen.sh [probe|messung] [pruefplan.lua]
# Ergebnis: build/<name>/lauf/ (PNG, bericht.txt, messung.csv). Ende 0 = bestanden.
# BL_RAM=Random|AllZeros|AllOnes  Speicherinhalt beim Einschalten (Vorgabe Random)
set -eu
hier=$(cd "$(dirname "$0")" && pwd)
name=${1:-probe}
M=${BL_MESEN:-$hier/../../../ketten/snes/mesen/kopflos/Mesen}
rom=$hier/build/$name/$name.sfc
plan=${2:-$hier/$name/pruefplan.lua}
case $plan in /*) ;; *) plan=$PWD/$plan ;; esac
[ -x "$M" ] || { echo "Mesen fehlt: $M - siehe LIESMICH.md, einrichten.sh" >&2; exit 1; }
[ -f "$rom" ] || "$hier/bauen.sh" "$name"
export BL_PLAN="$plan"
export BL_PRUEFSTAND="$hier/pruefstand/pruefstand.lua"
export BL_SYMBOLE="$hier/build/$name/${name}_symbole.lua"
export BL_AUSGABE="${BL_AUSGABE:-$hier/build/$name/lauf}"
mkdir -p "$BL_AUSGABE"
bericht=${BL_AUSGABE:?}/bericht.txt
: > "$bericht"                       # alter Bericht darf nicht als neuer gelten
ende=0
# disableFrameSkipping: sonst laesst Mesen im Schnelllauf Bilder aus und Fotos sind veraltet
# --testRunner: kein Fenster, kein Ton, volle Geschwindigkeit, Einstellungen bleiben unveraendert
"$M" --testRunner --timeout="${BL_FRIST:-120}" --enableStdout \
    --debug.scriptWindow.allowIoOsAccess=true --debug.scriptWindow.scriptTimeout=10 \
    --snes.disableFrameSkipping=true --snes.port1.type=SnesController \
    --snes.ramPowerOnState="${BL_RAM:-Random}" \
    "$hier/pruefstand/lauf.lua" "$rom" >"$BL_AUSGABE/mesen.log" 2>&1 || ende=$?
if [ -s "$bericht" ]; then
    cat "$bericht"
else
    echo "Kein Bericht, Mesen endete mit $ende (255 = Frist abgelaufen). Letzte Meldungen:" >&2
    grep -v Uninitialized "$BL_AUSGABE/mesen.log" | tail -20 >&2
    [ "$ende" -ne 0 ] || ende=3
fi
exit $ende
