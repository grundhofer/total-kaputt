#!/bin/sh
# Oeffnet das ganze Spiel Total Kaputt 64 (N64) in einem Fenster mit Ton. Kern: ares aus ketten/n64/, Fenster: emulator/fenster.cpp
set -eu
H=$(cd "$(dirname "$0")" && pwd)
case "${1:-}" in -h|--hilfe|--help|"") ;; --stumm|--ram4|--pruefen) ;; *) echo "unbekannt: $1 (spielen.sh [--stumm] [--ram4] [--pruefen] [--hilfe])" >&2; exit 2;; esac
[ -x "$H/emulator/fenster" ] || { echo "Baue das Fenster, das dauert einmal rund 10 Sekunden ..."; "$H/emulator/bauen.sh"; }
if [ "${1:-}" = --pruefen ]; then   # ohne Fenster, ohne Ton: beantwortet die Sprachfrage, gewinnt Haus 1 mit Tasten, rund 60 s. Das letzte Bild muss auf den Punkt stimmen, der Spielstand geschrieben sein
  T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; cd "$T"
  SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy "$H/emulator/fenster" "$H/total-kaputt-64.z64" --probe "$H/emulator/probe-level1.txt" --eeprom "$T/stand" 2>/dev/null
  [ "$(md5 -q 5.bmp)" = d36259449ded58f81eb2fecf8d94fe25 ] || { echo "FEHLER: das letzte Bild ist anders"; exit 1; }
  [ "$(xxd -s 192 -l 1 -p stand)" = 07 ] || { echo "FEHLER: die drei Sterne stehen nicht im Spielstand"; exit 1; }   # zweite Abschrift, die erste schreibt schon die Sprachfrage
  echo "GUT: Sprache gewählt, Haus 1 gewonnen, drei Sterne, Spielstand geschrieben"; exit 0
fi
cat <<'TEXT'
TOTAL KAPUTT 64      17 Aufträge, 6 Häuser zu Fuß, 2 Schadenskarten, Spiel zu zweit, freies Spiel

  Tastatur            Pad am Mac               N64    Wirkung
  Pfeiltasten         linker Stick             Stick  zielen; am Bildrand dreht die Ansicht; Menü
  Umschalt dazu       Stick halb                      fein zielen
  Leertaste           A / Kreuz                A      Werkzeug benutzen, halten = stärker; im Menü: ja
  X (halten)          Schultertaste hinten     Z      zünden, Seil lösen; im Ergebnis: weiter
  Q                   B, X / Kreis, Viereck    B      Werkzeug wechseln; im Menü: zurück
  A / D               rechter Stick            C      Ansicht drehen
  W                   rechter Stick hoch       C      Zündstufe
  S                   rechter Stick runter     C      Zug zurück
  R (halten)          Schultertaste rechts     R      Last zeigen
  F                   Schultertaste links      L      nah und fern
  I / K, J / L        Steuerkreuz              Kreuz  Neigung, Abstand
  Eingabe oder Esc    Start                    Start  Pause; halbe Sekunde halten = nochmal

  Stahlhäuser (13 bis 17): Brenner, Seil und Birne arbeiten, solange die Leertaste gehalten wird.

  Zu Fuß: linke Hand schaut, rechte Hand läuft
  Pfeiltasten  laufen (Umschalt: langsam)      A / D, W / S  umsehen
  Leertaste    schlagen, Ladung ankleben       Q             Hammer oder Ladung
  X (halten)   Lunte anzünden, in Deckung sofort zünden       F  springen
  I / K        Zündstufe, Zug zurück           R (halten)    Last ansehen
  J / L        nach der Zündung: von außen oder mit eigenen Augen
               nach dem Sieg: noch einmal hinein

  Schadensmodus: Leertaste legt und nimmt Ladungen, W Stufe, S Seite, Q letzte weg, X halten zündet

  Zu zweit: ein Pad reihum weitergeben oder ein zweites anschließen, das geht auch mitten im Spiel.
  Sterne, Bestwerte und Optionen bleiben in spielstand.eeprom neben diesem Skript.

  V Vollbild    M Ton aus und an    Cmd+Q oder Fenster schließen: beenden
  Schalter: --stumm (ohne Ton)  --ram4 (wie ohne Expansion Pak)  --pruefen (Selbsttest ohne Fenster)  --hilfe

TEXT
case "${1:-}" in -h|--hilfe|--help) exit;; esac
"$H/emulator/fenster" "$H/total-kaputt-64.z64" --eeprom "$H/spielstand.eeprom" "$@" 2>"$H/emulator/fenster.log" || { r=$?; echo "Das Fenster endete mit Fehler $r:" >&2; tail -5 "$H/emulator/fenster.log" >&2; exit $r; }
