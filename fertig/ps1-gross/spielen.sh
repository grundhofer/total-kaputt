#!/bin/sh
# Oeffnet Total Kaputt (PS1) in einem Fenster mit Ton. Emulator: PCSX-Redux mit OpenBIOS aus ketten/ps1/, eigene Einstellungen und Memory Cards in emulator/
set -eu
H=$(cd "$(dirname "$0")" && pwd); P=$H/../..; A=$P/ketten/ps1/redux/PCSX-Redux.app/Contents; E=$H/emulator; R=$A/MacOS/PCSX-Redux; B=$A/Resources/share/pcsx-redux/resources/openbios.bin; a=${1:-}
SOLL=435bc2d0994a3c076906dce21c5a9a230d2e9b33      # SHA-1 des geprueften Programms total-kaputt.exe. Traegt konsolen/ps1/gross/uebergeben.sh ein
case "$a" in ""|--cd|--stumm|--pruefen|-h|--hilfe|--help) ;; *) echo "unbekannt: $a (spielen.sh [--cd] [--stumm] [--pruefen] [--hilfe])" >&2; exit 2;; esac
cat <<'TEXT'
TOTAL KAPUTT (PS1, große Fassung)

  Tastatur            Pad        Wirkung
  Pfeiltasten         Kreuz      zielen; im Menü: wählen
  Leertaste           Kreuz-X    Werkzeug, Hammer halten = stark; im Menü: ja
  D (halten)          Kreis      Ladungen zünden; im Menü: zurück
  W                   Quadrat    Werkzeug wechseln
  S                   Dreieck    Zündstufe
  Q / A               L1 / L2    Ansicht drehen
  F + Pfeiltasten     R2         Kamera neigen (hoch, runter), Abstand (links, rechts)
  R (halten)          R1         Last zeigen
  Rücktaste           Select     Zug zurück
  Eingabe             Start      Pause; halbe Sekunde halten = nochmal

  SCHADEN (wenig Ladung, viel Schaden): Ladungen mit Kreuz-X legen oder wieder nehmen, Dreieck stellt die Zündstufe (auch einer Ladung,
  auf die man zeigt), Quadrat zeigt die Rückseite, Kreis halten zündet alle. Select sofort nochmal, die Ladungen liegen schon.
  ZU ZWEIT (wer das Haus umwirft, gewinnt): abwechselnd genau ein Zug, Kreuz-X zieht, Quadrat wechselt das Werkzeug. Ein Pad weitergeben oder zwei Pads.
  BEGEHEN (zu Fuß durchs Haus): hoch/runter gehen, links/rechts drehen, L1 / L2 seitwärts, R2 + Kreuz Blick, Kreuz-X Ladung anbringen,
  Quadrat Hammer oder Ladung, Dreieck Zündstufe, Kreis halten = Lunte anzünden. Dann hinaus und hinter die Säcke.

  Beim ersten Start fragt das Spiel nach der Sprache; später steht sie unter OPTIONEN.
  Beenden: Cmd+Q oder Fenster schließen. Ein Pad am Mac geht auch. Der Spielstand liegt auf der Memory Card in emulator/memcard1.mcd.
  Schalter: --cd (vom CD-Abbild starten)  --stumm (ohne Ton)  --pruefen (Selbsttest ohne Fenster und Ton)  --hilfe

TEXT
case "$a" in -h|--hilfe|--help) exit;; esac
[ -x "$R" ] || { echo "PCSX-Redux fehlt: erst make -C konsolen/ps1/kette einrichten" >&2; exit 1; }
IST=$(shasum "$H/total-kaputt.exe" | cut -d' ' -f1); [ "$IST" = "$SOLL" ] || { echo "total-kaputt.exe ist nicht das gepruefte Programm: $IST statt $SOLL" >&2; [ "$a" != --pruefen ] || exit 1; }
if [ "$a" = --pruefen ]; then      # zweimal von der Sprachfrage bis in Level 1 und ein Schlag: einmal das Programm, einmal das CD-Abbild. Eigene leere Memory Cards, der Spielstand bleibt unberuehrt
  T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; e=0
  for w in exe cd; do      # beide zugleich, rund 20 Sekunden
    mkdir "$T/$w"; case $w in exe) set -- "-loadexe=$H/total-kaputt.exe";; cd) set -- "-iso=$H/total-kaputt.cue";; esac
    printf 'AUS = "%s"\n' "$T/$w/ergebnis.txt" > "$T/$w/aus.lua"
    (cd "$T/$w"; SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy exec "$R" -no-ui -testmode -safe "-portable=$T/$w" "-memcard1=$T/$w/1.mcd" "-memcard2=$T/$w/2.mcd" -noupdate "-bios=$B" -fastboot -2mb -softgpu -interpreter -debugger -no-gdb -no-webserver -bustiming -gpudrawtiming "$@" "-dofile=$T/$w/aus.lua" "-dofile=$E/adressen.lua" "-dofile=$E/selbsttest.lua" -run >"$T/$w/log" 2>&1 </dev/null) &
  done; wait
  for w in exe cd; do printf '%-4s' $w; cat "$T/$w/ergebnis.txt" 2>/dev/null || { echo "FEHLER: der Emulator lieferte nichts"; tail -3 "$T/$w/log"; }; grep -q "^gut" "$T/$w/ergebnis.txt" 2>/dev/null || e=1; done; exit $e
fi
# Nur beim ersten Start, spaetere eigene Aenderungen bleiben. Tasten sind SDL-Scancodes: 44 Leertaste, 26 W, 29 Y (deutsche Tastatur)
[ -f "$E/pcsx.json" ] || echo '{"pads":[{"Connected":true,"Keyboard_PadCross":44,"Keyboard_PadSquare":26,"Keyboard_PadL3":29}],"emulator":{"AutoUpdate":false,"ShownAutoUpdateConfig":true}}' >"$E/pcsx.json"
if [ "$a" = --cd ]; then set -- "-iso=$H/total-kaputt.cue"; else set -- "-loadexe=$H/total-kaputt.exe"; fi
[ "$a" != --stumm ] || export SDL_AUDIO_DRIVER=dummy SDL_AUDIODRIVER=dummy
exec "$R" "-portable=$E" "-memcard1=$E/memcard1.mcd" "-memcard2=$E/memcard2.mcd" -noupdate "-bios=$B" -fastboot -2mb "$@" -run >"$E/fenster.log" 2>&1
