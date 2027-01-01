#!/bin/bash
# Sprachfrage beim ersten Start, nur mit Controllertasten: Englisch und Deutsch wählen, neu starten, löschen, kaputter Spielstand, Modul ohne EEPROM.
# Vorher bauen, dazu emulator/bauen.sh (braucht --eeprom, vom eigenen emulator/n64pruef). rom.sh [AUSORDNER]
# Zwei unabhängige Ketten zu je sechs Läufen nebeneinander, also zwei Emulatoren
set -u; H=$(cd "$(dirname "$0")" && pwd); G=$(cd "$H/../.." && pwd); A=${1:-$G/build/sprache}; rm -rf "$A"; mkdir -p "$A"
M=$G/../../../ketten/n64/bau/ares/n64pruef/libMoltenVK.dylib; [ ! -f "$M" ] || export GRANITE_VULKAN_LIBRARY="$(cd "$(dirname "$M")" && pwd)/libMoltenVK.dylib"
# lauf NAME [Schalter]: das Skript kommt von der Eingabe
lauf() { n=$1; shift; { echo '0 setze pruef_ohne_frage 0'; cat; } > "$A/$n.skript"; "$H/../emu.sh" "$G/emulator/n64pruef" "$G/spiel.z64" --elf "$G/build/spiel.elf" --skript "$A/$n.skript" --start pruef_bereit --aus "$A/$n" --max-sekunden 550 "$@" > "$A/$n.txt" 2>&1 && echo "$n gut" || { touch "$A/fehler"; echo "$n FEHLER"; grep -v '^gut' "$A/$n.txt"; }; }
gefragt() { printf '20 erwarte pruef_frage == 1\n60 erwarte pruef_zustand == 0\n60 bild frage\n200 erwarte pruef_frage == 1\n'; }
gewaehlt() { printf '260 erwarte pruef_frage == 0\n260 erwarte pruef_sprache == %s\n260 erwarte pruef_zustand == 0\n260 erwarte pruef_sp_schreibt == 0\n260 erwarte pruef_sp_nr == %s\n300 bild titel\n' $1 $2; }
bleibt() { printf '20 erwarte pruef_sp_lage == 2\n20 erwarte pruef_frage == 0\n20 erwarte pruef_sprache == %s\n60 bild titel\n100 tippe START\n340 erwarte pruef_zustand == 1\n340 bild menue\n350 ende\n' $1; }
englisch() {
{ gefragt; echo '210 tippe RUNTER'; echo '222 bild english'; echo '230 tippe A'; gewaehlt 1 1; echo '310 ende'; } | lauf 1-englisch --eeprom "$A/en.eep"
bleibt 1 | lauf 2-englisch-wieder --eeprom "$A/en.eep"
# Spielstand löschen: die Sprache bleibt, die Frage kommt nicht wieder
lauf 5-loeschen --eeprom "$A/en.eep" <<X
60 tippe START
332 tippe HOCH
344 tippe A
380 tippe HOCH
392 tippe HOCH
410 halte A
520 halte nichts
560 tippe B
600 erwarte pruef_sp_schreibt == 0
600 erwarte pruef_sp_nr == 2
600 erwarte pruef_sprache == 1
610 ende
X
bleibt 1 | lauf 6-geloescht-wieder --eeprom "$A/en.eep"
# In den Optionen umgestellt: gilt auch nach dem Neustart
lauf 7-optionen --eeprom "$A/en.eep" <<X
60 tippe START
332 tippe HOCH
344 tippe A
384 tippe A
404 tippe B
460 erwarte pruef_sprache == 0
460 erwarte pruef_sp_schreibt == 0
470 ende
X
bleibt 0 | lauf 8-optionen-wieder --eeprom "$A/en.eep"
}
deutsch() {
{ gefragt; echo '205 tippe RECHTS'; echo '215 tippe LINKS'; echo '230 tippe START'; gewaehlt 0 1; echo '310 ende'; } | lauf 3-deutsch --eeprom "$A/de.eep"
bleibt 0 | lauf 4-deutsch-wieder --eeprom "$A/de.eep"
# beide Abschriften kaputt: das ist kein gültiger Spielstand, also wieder fragen
node -e 'const f=require("fs"),b=f.readFileSync(process.argv[1]);b[40]^=16;b[216]^=16;f.writeFileSync(process.argv[2],b)' "$A/de.eep" "$A/kaputt.eep"
{ echo '20 erwarte pruef_sp_lage == 3'; gefragt; echo '210 tippe HOCH'; echo '230 tippe A'; gewaehlt 1 1; echo '310 ende'; } | lauf 9-kaputt --eeprom "$A/kaputt.eep"
bleibt 1 | lauf 10-kaputt-wieder --eeprom "$A/kaputt.eep"
}
# Modul ohne EEPROM: fragt jedes Mal, läuft danach normal
ohne() { { echo '20 erwarte pruef_sp_lage == 0'; gefragt; echo '210 tippe RUNTER'; echo '230 tippe A'; gewaehlt 1 0; echo '310 ende'; } | lauf 11-ohne-$1; }
englisch & { deutsch; ohne 1; ohne 2; } & wait
[ ! -e "$A/fehler" ] && echo "ALLES GUT" || { echo FEHLER; exit 1; }
