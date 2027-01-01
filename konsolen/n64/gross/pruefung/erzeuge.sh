#!/bin/sh
# Pruefskripte neu machen: der Pilot in der ROM spielt die Loesungen A und B jedes Levels, sein Protokoll wird zu level1A.skript bis level17B.skript (nur Tasten).
# Noetig nach jeder Aenderung, die Kamera, Zeiger, Haeuser oder Ablauf betrifft. Vorher bauen. Hoechstens vier Laeufe zugleich.
# Aufruf: erzeuge.sh [8A 8B 4A ...]     ohne Angabe alle 33
set -eu; H=$(cd "$(dirname "$0")" && pwd); G=$H/..; R=$H/../../../..; T=$(mktemp -d); export H G R T
cp "$G/spiel.z64" "$T/spiel.z64"; cp "$G/build/spiel.elf" "$T/spiel.elf"
[ $# -gt 0 ] || set -- 8A 8B 4A 4B 7A 7B 5A 5B 6A 6B 2A 2B 1A 1B 3A 3B 9A 9B 10A 10B 11A 11B 12A 12B 13A 14A 14B 15A 15B 16A 16B 17A 17B
cat > "$T/eins.sh" <<'X'
q=$1; i=${q%?}; w=${q#"$i"}; ENDE=${ENDE:-6800} node "$H/skripte.mjs" pilot $i $w > "$T/p$q.skript"
"$H/emu.sh" "$R/ketten/n64/bin/n64pruef" "$T/spiel.z64" --elf "$T/spiel.elf" --skript "$T/p$q.skript" --start pruef_bereit --aus "$T/p$q" --max-sekunden 550 > "$T/p$q.txt" 2>&1 || cat "$T/p$q.txt"
[ $q != 1A ] || export MINDESTENS=3000      # daran haengt spiel.skript
grep -q '^ENDE' "$T/p$q/protokoll.txt" || echo "$q: kein Ergebnis"
{ echo "# Level $i, Loesung $w, nur Controllertasten. Erzeugt von erzeuge.sh, nicht von Hand aendern"; node "$H/skripte.mjs" tasten $i $w "$T/p$q/protokoll.txt"; } > "$H/level$q.skript"
echo "$q: $(grep -E '^(PILOT|ENDE)' "$T/p$q/protokoll.txt" | tr '\n' ' ')"
X
printf '%s\n' "$@" | xargs -P 4 -I% sh "$T/eins.sh" %; rm -rf "$T"
# Der Standardlauf (spiel.skript): Level 1 gewinnen, weiter zu Level 2
{ echo "# Level 1 von vorn mit Controllertasten gewinnen, dann WEITER zu Level 2. Erzeugt von pruefung/erzeuge.sh"; echo "0 setze pruef_ohne_frage 1"; grep -v '^#\|ende$' "$H/level1A.skript"; cat <<X
3010 tippe Z
3060 erwarte pruef_zustand == 3
3060 bild wahl2
3070 tippe A
3260 erwarte pruef_zustand == 5
3260 erwarte pruef_haus == 1
3260 bild level2
3270 ende
X
} > "$G/spiel.skript"
