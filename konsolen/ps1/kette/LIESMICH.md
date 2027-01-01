# PS1-Kette

Baut Programme für die PlayStation 1 und prüft sie ohne Fenster und ohne Ton. Stand 31.12.2026.
Kennzeichen: **[G]** hier gemessen, **[Q]** aus einer Quelle, **[A]** Annahme. Auf einer echten PS1 lief noch nichts.

## Befehle

```
make -C konsolen/ps1/kette einrichten     # einmal: Werkzeuge nach ketten/ps1/ (GCC-Bau 10 bis 20 min)
make -C konsolen/ps1/kette                # bauen: build/probe/probe.exe
make -C konsolen/ps1/kette test           # bauen, spielen, Bilder, Werte, Takte, Ton; endet selbst (2 bis 16 s)
make -C konsolen/ps1/kette cd             # CD-Abbild probe.bin/.cue
make -C konsolen/ps1/kette gegenprobe     # derselbe Ablauf in zwei anderen Emulatoren
make -C konsolen/ps1/kette zeitpruefung   # Emulator-Takte gegen Messwerte echter Konsolen
```

Rückgabe des Tests: 0 bestanden, 1 Erwartung verfehlt, 2 Lauf gescheitert oder Absturz. Alle drei Fälle sind ausprobiert [G].
`ketten/` und `build/` stehen schon in `.gitignore`, es muss nichts dazu.

## Was wo liegt

| Pfad | Inhalt |
|---|---|
| `ps1.mk` | Bauregeln für eigene Programme |
| `platte/` | Startcode, Unterbrechungen, GPU, GTE, Pad, SPU, Zeitmessung, EXE- und CD-Packer. C99, ohne fremde Bibliothek |
| `probe/` | Probeprogramm: drehbares Haus, Blöcke brechen heraus, Staub, Geräusch. Texturen, Schrift und Geräusch werden berechnet |
| `test/lauf.py`, `lauf.lua` | Testlauf in PCSX-Redux |
| `test/gegenprobe.py` | derselbe Ablauf in mednafen_psx und swanstation (libretro-Kerne) |
| `test/zeitpruefung.py` | Vergleich mit echten Konsolen |

Eigenes Programm bauen (Makefile):

```
PROG    := spiel
QUELLEN := haupt.c kern.c
AUS     := build
alles: build/spiel.exe
include ../kette/ps1.mk
```

Dann `python3 ../kette/test/lauf.py build/spiel.elf ablauf.json`.

## Testablauf (JSON)

```
{ "dauer": 300,                                  Ende nach so vielen VBlanks (60 je Sekunde)
  "eingaben": [[60, "RECHTS", 60]],              ab VBlank, Taste, Dauer
  "bilder": [30, 125], "vram": [290],            Bildschirm als PNG, ganzer VRAM als PNG
  "variablen": {"bloecke": "u32", "feld": "s16[8]"},   globale Namen aus dem Programm (u8 bis s32)
  "lesen": [30, 90],  "lesen_jedes": false,
  "funktionen": ["szene_bauen"],                 Takte je Aufruf, ohne Änderung am Programm (noinline nötig)
  "pruefen": [{"wert": "bloecke == alt.bloecke - 5", "bei": 215, "ab": 125}] }
```

Tasten: HOCH RUNTER LINKS RECHTS KREUZ KREIS QUADRAT DREIECK L1 L2 R1 R2 START SELECT.
Der Ordner `build/…/test_NAME/` enthält danach PNGs, `ergebnis.json`, `emulator.log` und mit `--ton` eine `ton.wav`.
Mit `--ton` gibt es beim Prüfen zusätzlich `laut`: mittlere Lautstärke kurz vor dem Lesezeitpunkt. So fällt ein hängender Ton auf, ohne dass jemand hinhört.
`--profil` zählt Befehle je Funktion, `--einfach` schaltet die genauen Zeiten ab (Takte dann unbrauchbar).
Stürzt das Programm ab, nennt der Test Funktion, Zeile und Adresse. Zwei Läufe ergeben dieselben Werte bis auf den Takt [G].

## Werkzeuge

| Teil | Stand | Herkunft |
|---|---|---|
| binutils 2.47, GCC 16.2.0 `mipsel-none-elf` | selbst gebaut | ftp.gnu.org, Prüfsummen wie in der Formel von pcsx-redux/homebrew-mips |
| PCSX-Redux dfb1395d mit OpenBIOS | fertig, macOS Arm | distrib.app (Projektseite), md5 und sha1 stimmen |
| mkpsxiso 2.30 | fertig | GitHub, sha256 stimmt |
| nugget 3e90e88 | Quellen, MIT | nur für die Zeitprüfung |
| mednafen_psx, swanstation | Tagesstand vom 30.12.2026 | buildbot.libretro.com, dort nur der heutige Stand, der sich vom benutzten unterscheiden kann |

Homebrew wurde nicht benutzt. Kein Sony-BIOS, kein PsyQ. PCSX-Redux läuft mit `-no-ui -testmode`: kein Fenster, Tonausgabe auf „dummy“.
Zusammen 385 MB; die 3 GB für den GCC-Bau sind gelöscht.

## Wie weit kann man den Takten trauen?

Der Test nutzt den Interpreter mit `-bustiming` (Cache, Lade- und Schreibzeiten) und `-gpudrawtiming` (Zeichenzeit).
Vergleich mit Messreihen echter Geräte aus nugget [G, Vergleichswerte Q]:

| Bereich | Abweichung des Emulators | Urteil |
|---|---|---|
| CPU, 486 Fälle, fünf Konsolen | Median 0 %, 95 % der Fälle unter 5,5 %, Summe +0,3 % | sehr gut |
| CPU ohne `-bustiming` | Median 69 % | unbrauchbar |
| GPU deckend, SCPH-5501 | Median 2 %, Summe −3 % | gut |
| GPU halbtransparent mit Textur, SCPH-5501 | Median 14 %, Summe −14 % | 15 % aufschlagen |
| dasselbe auf SCPH-1000 (alte GPU) | Summe −47 % | Staub kostet dort fast das Doppelte |
| GPU deckend, SCPH-1000 | Summe −20 % | 25 % aufschlagen |
| Texturfenster oder Maskenbit | bis zum 5,7-Fachen daneben | nicht verwenden, um Zeiten zu schätzen |

Einschränkungen:
- Das CPU-Modell wurde vom Projekt an genau diese Messfälle angepasst. Bei anderem Code kann der Fehler größer sein.
- Der erste Zugriff auf eine neue Textur ist zu billig: kleine Flächen bis 55 % zu kurz. Bei einem gemeinsamen 64x64-Block zählt das wenig.
- Nicht geprüft: CD-Ladezeiten, DMA neben der CPU, MDEC, Bremsen durch die Bildausgabe.
- Faustregel [A]: CPU 10 %, GPU 25 % Luft lassen. Eine Messung auf echter Hardware ersetzt das nicht.

Gegenprobe am Probeprogramm, VBlank 59 (195 Flächen) [G]. Spielzustand und Bild sind in allen drei Emulatoren gleich:

| | CPU-Takte | GPU-Takte |
|---|---|---|
| PCSX-Redux | 169.200 | 187.800 |
| mednafen_psx | 146.600 | 183.100 |
| swanstation | 157.300 | 122.400 (rechnet ohne Vorbereitungszeit) |

## Befunde für das Spiel

- **250 CPU-Takte je Fläche sind mit schlichtem C nicht erreicht.** `szene_bauen` braucht rund 153.000 bis 207.000 Takte bei 193 bis 282 Flächen, also etwa 700 bis 800 je Fläche samt Suche im Raster [G]. Um das Budget zu halten, braucht es Ecken aus dem Raster, Scratchpad und eigene Schleifen je Richtung.
- **Der Compiler-Schalter zählt.** Mittel für `szene_bauen` [G]: GCC -O3 181.000, clang 23 -O2 186.000, GCC -O2 240.000, GCC -Os 255.000 Takte. Voreinstellung ist deshalb -O3, je Programm mit `OPT=` änderbar. Für den Kern neu messen, der Befehlscache hat nur 4 KB.
- Das Pad kostet je Abfrage 6.200 Takte Warten (0,5 % bei 30 Bildern/s) [G].

## Fallen

- GCC 16 braucht `-fno-fuse-ops-with-volatile-access`, sonst kann es 32-Bit-Register als 16 Bit lesen [Q].
- clangs eigener Assembler kennt `rfe` und die GTE-Befehle nicht. GTE-Code nur mit GCC.
- Die GPU rundet Texturkoordinaten: Endwerte auf den letzten Texel setzen (u+15, nicht u+16), sonst erscheint die Nachbarkachel.
- Vor der Pad-Abfrage den Empfangspuffer leeren, sonst bleibt das Pad in mednafen stumm.
- libgcc baut auf dem Mac nur mit GNU sed; `gcc-bauen.sh` baut es mit.
- Unterbricht ein VBlank einen GTE-Befehl, darf der nicht doppelt laufen. `start.S` behandelt das; der Fall ist nicht eigens getestet.
- Das CD-Abbild enthält Sonys Lizenzblock nicht. PCSX-Redux startet es mit OpenBIOS [G], mednafen_psx nicht (dort läuft die EXE direkt). Ob eine umgebaute PS1 es annimmt, ist offen.
- PCSX-Redux gibt es nur als laufenden Entwicklungsstand. Verschwindet dieser vom Verteiler, in `einrichten.sh` Pfad und sha1 tauschen und `zeitpruefung` wiederholen.
