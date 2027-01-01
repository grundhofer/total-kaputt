#!/bin/sh
# Oeffnet Total Kaputt (SNES, SA-1) in einem Fenster mit Ton. Emulator: Mesen aus ketten/snes/, mit eigenen Einstellungen in emulator/mesen/
set -eu
H=$(cd "$(dirname "$0")" && pwd); P=$H/../..; Q=$P/ketten/snes/mesen/Mesen.app/Contents; Z=$H/emulator/mesen/Mesen.app/Contents; M=$Z/MacOS/Mesen; a=${1:-}
SOLL=c36fc6f8118e2185ad6ea5f49a017ee7dee059b4      # SHA-1 des geprueften ROMs, Pruefsumme B9E9. Bei einem neuen ROM hier mit aendern
case "$a" in ""|--vollbild|--stumm|--pruefen|-h|--hilfe|--help) ;; *) echo "unbekannt: $a (spielen.sh [--vollbild] [--stumm] [--pruefen] [--hilfe])" >&2; exit 2;; esac
cat <<'TEXT'
TOTAL KAPUTT, GROSSE FASSUNG (SNES mit SA-1)

  Tastatur          Pad am Mac               SNES    Wirkung
  Pfeiltasten       Steuerkreuz, l. Stick    Kreuz   zielen; im Menü: wählen
  Leertaste         unten  (A / Kreuz)       B       Werkzeug benutzen: Hammer halten = stark, Kanone halten = Flugbahn; im Menü: ja
  A (halten)        rechts (B / Kreis)       A       Ladungen zünden
  W                 links  (X / Viereck)     Y       Werkzeug wechseln; im Menü: zurück
  S                 oben   (Y / Dreieck)     X       Zündstufe
  Q                 Schultertaste links      L       Haus drehen; Pfeil links + Q dreht zurück
  E                 Schultertaste rechts     R       Last zeigen; die Nachbarn verschwinden, man zielt durch sie hindurch.
                                                     Kurz tippen = an, nochmal = aus. Halten = nur so lange
  R                 Select                   Select  Zug zurück
  Eingabe           Start                    Start   Pause; halten = nochmal

  Beim ersten Start fragt das Spiel nach der Sprache: Kreuz wählt Deutsch oder Englisch, B oder Start bestätigt.

  Im Menü
  SPIELEN          14 Häuser, je drei Sterne: Ziel erreicht, sparsam, Nachbar heil. In 13 gibt es Stützen, in 14 ein Seil mit Winde.
                   Stütze: aufs Dach zielen, B stellt sie darunter. Seil: Wand hoch oben, B hängt es ein, es zieht das Haus dorthin.
  ZU ZWEIT         Abwechselnd ein Schlag, ein Schuss oder eine Ladung, passen geht nicht. Wer das Haus umwirft, gewinnt. Zwei Runden zum Sieg.
                   Y Werkzeug, B loslassen = der Zug zählt. Ein Pad oder die Tastatur wird weitergegeben. Zwei Pads: auf dem zweiten X drücken, dann hat jeder seins.
  SCHADENSMODUS    Bis zu drei Ladungen an den Schornstein, X stellt die Zündstufe, A halten zündet einmal. Dann läuft das Geld, bis alles ruht.
                   Verlieren kann man nicht. Gleiche Ladungen ergeben denselben Betrag.
  FREI SPRENGEN    Jedes Haus, alle Werkzeuge ohne Grenze, keine Wertung. Pause (Start): neu aufbauen oder anderes Haus.
  OPTIONEN         Deutsch/Englisch, Musik, Klänge, Blitze, Wackeln.

  Mesen: F11 Vollbild, Esc anhalten, Tab halten = schnell, Rücktaste halten = zurückspulen, Cmd+Q beenden.
  Nach dem Einschalten lädt der Ton rund 3 Sekunden, ein Druck auf Start zählt schon.
  Schalter: --vollbild  --stumm (ohne Ton)  --pruefen (Selbsttest ohne Fenster und Ton)  --hilfe

TEXT
case "$a" in -h|--hilfe|--help) exit;; esac
[ -e /opt/homebrew/opt/sdl2/lib/libSDL2-2.0.0.dylib ] || { echo "SDL2 fehlt: brew install sdl2" >&2; exit 1; }
if [ ! -x "$M" ]; then      # eigene Fassung, damit weder die Prueflaeufe noch ein anderes Mesen gestoert werden. cp -c teilt sich auf APFS den Platz mit dem Original
  [ -x "$Q/MacOS/Mesen" ] || { echo "Mesen fehlt: erst $P/konsolen/snes/kette/einrichten.sh" >&2; exit 1; }
  mkdir -p "$Z/MacOS"; cp -cR "$Q/Info.plist" "$Q/Resources" "$Z/"
  for f in "$Q"/MacOS/*.dylib "$Q/MacOS/Mesen"; do cp -c "$f" "$Z/MacOS/"; done
fi
IST=$(shasum "$H/total-kaputt.sfc" | cut -d' ' -f1); [ "$IST" = "$SOLL" ] || { echo "total-kaputt.sfc ist nicht das gepruefte ROM: $IST statt $SOLL" >&2; [ "$a" != --pruefen ] || exit 1; }
python3 "$H/emulator/einstellungen.py" "$Z/MacOS/settings.json"      # liegt sie neben dem Programm, nimmt Mesen diesen Ordner auch fuer Spielstaende
if [ "$a" = --pruefen ]; then      # waehlt Englisch, spielt vom Titel bis in Level 1 und schlaegt einmal zu
  T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; ln -f "$H/total-kaputt.sfc" "$T/selbsttest.sfc" 2>/dev/null || cp "$H/total-kaputt.sfc" "$T/selbsttest.sfc"
  rm -f "$Z/MacOS/Saves/selbsttest.srm"; e=0; BL_ERGEBNIS="$T/ergebnis.txt" "$M" --testRunner --timeout=120 --debug.scriptWindow.allowIoOsAccess=true "$H/emulator/selbsttest.lua" "$T/selbsttest.sfc" >"$T/log" 2>&1 </dev/null || e=$?
  rm -f "$Z/MacOS/Saves/selbsttest.srm"; cat "$T/ergebnis.txt" 2>/dev/null || tail -5 "$T/log"; exit $e
fi
# Frueher hiess das ROM bruchlast.sfc, und Mesen nennt den Spielstand nach dem ROM: einen alten Stand einmal uebernehmen
alt=$Z/MacOS/Saves/bruchlast.srm; neu=$Z/MacOS/Saves/total-kaputt.srm; [ ! -f "$alt" ] || [ -e "$neu" ] || mv "$alt" "$neu"
set -- "$H/total-kaputt.sfc"; case "$a" in --vollbild) set -- "$@" --fullscreen;; --stumm) set -- "$@" --noAudio --doNotSaveSettings;; esac
exec "$M" "$@" >"$H/emulator/mesen.log" 2>&1
