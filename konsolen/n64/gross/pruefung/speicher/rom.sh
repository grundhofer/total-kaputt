#!/bin/bash
# Spielstand in der ROM, nur mit Controllertasten: leer, geschrieben, wieder gelesen, eine und beide Abschriften kaputt, geloescht, kein EEPROM.
# Vorher bauen, dazu emulator/bauen.sh (braucht --eeprom, vom eigenen emulator/n64pruef). rom.sh [AUSORDNER]
set -u; H=$(cd "$(dirname "$0")" && pwd); G=$H/../..; A=${1:-$G/build/speicher}; rm -rf "$A"; mkdir -p "$A"; r=0; E=$A/stand.eep
M=$G/../../../ketten/n64/bau/ares/n64pruef/libMoltenVK.dylib; [ ! -f "$M" ] || export GRANITE_VULKAN_LIBRARY="$(cd "$(dirname "$M")" && pwd)/libMoltenVK.dylib"
lauf() { n=$1; shift; "$H/../emu.sh" "$G/emulator/n64pruef" "$G/spiel.z64" --elf "$G/build/spiel.elf" --skript "$A/$n.skript" --start pruef_bereit --aus "$A/$n" --max-sekunden 550 "$@" > "$A/$n.txt" 2>&1 && echo "$n gut" || { r=1; echo "$n FEHLER"; grep FEHLER "$A/$n.txt"; }; }
OPT='60 tippe START
332 tippe HOCH
344 tippe A'
cat > "$A/1-leer.skript" <<X
50 erwarte pruef_sp_lage == 1
50 erwarte pruef_sterne_alle == 0
$OPT
384 tippe A
400 erwarte pruef_sprache == 1
404 tippe B
460 erwarte pruef_sp_schreibt == 0
460 erwarte pruef_sp_nr == 1
470 ende
X
# Level 1 gewinnen: Sprache muss vom ersten Lauf her Englisch sein
{ echo '50 erwarte pruef_sp_lage == 2'; echo '50 erwarte pruef_sprache == 1'; grep -v '^#\|ende$' "$H/../level1A.skript"; echo '3000 erwarte pruef_sterne_alle == 3'; echo '3000 erwarte pruef_sp_schreibt == 0'; echo '3000 lies pruef_sp_nr'; echo '3010 ende'; } | sort -s -n -k1,1 > "$A/2-spielen.skript"
cat > "$A/3-gelesen.skript" <<X
50 erwarte pruef_sp_lage == 2
50 erwarte pruef_sterne_alle == 3
50 erwarte pruef_sprache == 1
60 tippe START
320 tippe A
400 bild sterne
410 ende
X
# die juengere Abschrift ist kaputt: die aeltere gilt. Sie hat noch keine Sterne, aber schon die Sprache
cat > "$A/4-eine-kaputt.skript" <<X
50 erwarte pruef_sp_lage == 2
50 erwarte pruef_sterne_alle == 0
50 erwarte pruef_sprache == 1
60 ende
X
cat > "$A/5-beide-kaputt.skript" <<X
50 erwarte pruef_sp_lage == 3
50 erwarte pruef_sterne_alle == 0
50 erwarte pruef_sprache == 0
$OPT
300 bild meldung
384 tippe A
404 tippe B
460 erwarte pruef_sp_schreibt == 0
470 ende
X
cat > "$A/6-danach.skript" <<X
50 erwarte pruef_sp_lage == 2
50 erwarte pruef_sprache == 1
60 ende
X
cat > "$A/7-loeschen.skript" <<X
50 erwarte pruef_sterne_alle == 3
$OPT
380 tippe HOCH
392 tippe HOCH
410 halte A
450 bild halten
520 halte nichts
540 bild geloescht
540 erwarte pruef_sterne_alle == 0
550 tippe B
600 erwarte pruef_sp_schreibt == 0
610 ende
X
cat > "$A/8-geloescht.skript" <<X
50 erwarte pruef_sp_lage == 2
50 erwarte pruef_sterne_alle == 0
50 erwarte pruef_sprache == 1
60 ende
X
cat > "$A/9-ohne.skript" <<X
50 erwarte pruef_sp_lage == 0
$OPT
384 tippe A
410 bild ohne
414 tippe B
460 erwarte pruef_sprache == 1
460 erwarte pruef_zustand == 1
470 ende
X
kaputt() { node -e 'const f=require("fs"),[,d,z,...w]=process.argv,b=f.readFileSync(d);for(const i of w)b[i]^=0x10;f.writeFileSync(z,b)' "$@"; }
lauf 1-leer --eeprom "$E"; lauf 2-spielen --eeprom "$E"; cp "$E" "$A/gewonnen.eep"; lauf 3-gelesen --eeprom "$E"
# welche Abschrift ist die juengere? laufende Nummer steht hinter Kennung und Fassung
J=$(node -e 'const b=require("fs").readFileSync(process.argv[1]);console.log(b.readUInt32BE(4)>b.readUInt32BE(180)?0:176)' "$A/gewonnen.eep")
kaputt "$A/gewonnen.eep" "$A/eine.eep" $((J + 40)); lauf 4-eine-kaputt --eeprom "$A/eine.eep"
kaputt "$A/gewonnen.eep" "$A/beide.eep" 40 216; lauf 5-beide-kaputt --eeprom "$A/beide.eep"; lauf 6-danach --eeprom "$A/beide.eep"
cp "$A/gewonnen.eep" "$A/weg.eep"; lauf 7-loeschen --eeprom "$A/weg.eep"; lauf 8-geloescht --eeprom "$A/weg.eep"; lauf 9-ohne
[ $r = 0 ] && echo "ALLES GUT" || echo FEHLER; exit $r
