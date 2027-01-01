# N64-Kette

Baut N64-ROMs auf diesem Mac und prüft sie ohne Fenster und ohne Ton. Stand 31.12.2026.

## Drei Befehle

| Zweck | Befehl (in `konsolen/n64/kette/`) |
|---|---|
| einmal einrichten, wiederholbar | `./einrichten.sh` |
| bauen | `./bauen.sh [Ordner]` |
| bauen und prüfen | `./pruefen.sh [Ordner] [Name] [Schalter]` |

Ohne Ordner gilt die Probe-ROM `probe/`. Ein eigener Ordner muss im Projekt liegen und braucht
`Makefile`, `Name.skript` und eine ROM `Name.z64`. `probe/Makefile` ist die Vorlage.
Das Ergebnis liegt in `Ordner/build/pruefung/`: Bilder, `messwerte.json`, `bilder.csv` (je Bild), `protokoll.txt` (Ausgabe von `debugf`).

Die erste Einrichtung dauerte in einem leeren Ordner 3:14 Minuten (gemessen), ein zweiter Lauf 3 Sekunden.

## Was drin ist

| Teil | Stand | Ort |
|---|---|---|
| Compiler GCC 16.2 für mips64-elf, libdragon (Zweig preview, `39d0d60`), Tiny3D (`62977c0`) mit `gltf_to_t3d` | Docker-Abbild `bruchlast-n64:1`, 1,7 GB | `docker/Dockerfile` |
| ares v148, nur der N64-Kern, mit Flicken | `emulator/ares-v148.patch` | `ketten/n64/bau/ares` |
| `n64pruef`, eigenes Prüfprogramm auf dem ares-Kern | `emulator/n64pruef.cpp` | `ketten/n64/bin/n64pruef` |
| Probe-ROM: Mauer aus 96 Blöcken, Steuerkreuz, A schlägt einen Block heraus, Stick dreht, Ton | `probe/` | |
| Eich-ROM: 20 Grundkosten als Tabelle, läuft auch auf einer Konsole | `eichung/` | |
| Abgleich mit Messwerten einer echten Konsole | `abgleich/abgleich.sh` | |

Kein BIOS nötig: Die PIF-ROMs von Nintendo, die in ares liegen, löscht `einrichten.sh`. `n64pruef` setzt den Startzustand selbst; das IPL3 in der ROM ist das freie von libdragon.

`.gitignore` braucht zusätzlich `*.z64`. `build/` und `ketten/` stehen schon drin.

## Prüfskript

Eine Zeile je Befehl: `Bild Befehl …`. Bild 0 ist der Moment, in dem die ROM `pruef_bereit = PRUEF_LOS` setzt (`messen.h`); 60 Bilder je Sekunde. Auch `120-180/30` geht (alle 30 Bilder).

| Befehl | Wirkung |
|---|---|
| `tippe A+B [Bilder]` | drücken, nach 4 Bildern los |
| `halte RECHTS+Z` / `halte nichts` | gedrückt halten |
| `stick x y` | Stick in Prozent, +y nach oben |
| `bild name` | PNG speichern |
| `lies var …` | Variable lesen: `name[+versatz][:u8 s8 u16 s16 u32 s32 f32 u64 hex][*anzahl]` |
| `setze var wert` | Variable setzen |
| `erwarte var == wert` | auch `!= < > <= >=` |
| `messen name` | erstes Mal Anfang, zweites Mal Ende eines Messabschnitts |
| `ende` | letzter Befehl |

Tasten: `A B Z L R START HOCH RUNTER LINKS RECHTS C-HOCH C-RUNTER C-LINKS C-RECHTS`.
Schalter: `--ram 4|8`, `--ton` (schreibt `ton.wav`, spielt nichts ab), `--genau` (Interpreter, etwa 8-mal langsamer), `--rdp aus|spitze|konsole`, `--speicher` (RDRAM als Datei), `--max-sekunden N`.
Rückgabe: 0 gut, 1 Erwartung verfehlt, 2 Bedienfehler, 3 Absturz der ROM, 4 Zeit abgelaufen.

Eigene Zeiten: `MESS_PLATZ(kern)`, `MESS_AN(kern)`, `MESS_AUS(kern)` aus `messen.h`. Sie stehen danach als `stoppuhren` in `messwerte.json`. Dort stehen auch RSP- und RDP-Zeit, Dreiecke, Zeilen, Pixel, Cache-Fehler und Anteile der CPU-Funktionen.

## Wie weit stimmen die Zeiten?

Unverändertes ares taugt dafür nicht: Der RDP kostet dort keine Zeit, Zugriffe ohne Cache auch nicht. Deshalb:

- **RDP:** `n64pruef` rechnet jeden Befehl mit einem Kostenmodell nach (`emulator/rdpzeit.hpp`) und meldet das Ende entsprechend später. Das Modell stammt aus dem Projekt dacolera/playtendo (BSD-3-Clause) und beruht auf Messungen an einer echten Konsole.
- **CPU und Speicher:** Der Flicken setzt Werte aus denselben Messungen ein (Cache-Fehler 35, Zurückschreiben 14, Lesen ohne Cache 32, Schreibpuffer 17 Takte, SP-DMA) und macht `TICKS_READ` taktgenau.

`abgleich/abgleich.sh` lässt die Mess-ROM desselben Projekts bei uns laufen und vergleicht 210 Zeiten mit den Werten der Konsole (NTSC, 4 MB). **Gemessen**, Abweichung unserer Zeit:

| Teil | Werte | Median | Mittel | Größte |
|---|---|---|---|---|
| RSP | 20 | 0,0 % | 2,0 % | 10 % |
| RDP | 104 | 3,9 % | 10,9 % | 94 % |
| CPU, einzelne Befehle | 34 | 9,3 % | 16,0 % | 100 % |
| Speicher und DMA | 52 | 2,9 % | 12,1 % | 63 % |

Kein unabhängiger Beweis: Modell und Speicherwerte sind an Messungen aus derselben Quelle angepasst. Wir selbst haben nichts auf einer Konsole laufen lassen.

Wo es daneben liegt:

| Fall | Unser Wert gegen Konsole |
|---|---|
| CPU greift zu, während der RDP in derselben 1-MB-Bank zeichnet | CPU 24–63 % zu schnell, RDP 21–41 % zu schnell. Ist nicht nachgebildet. |
| dasselbe, aber in einer anderen Bank | CPU liest bis 10 %, schreibt 27–45 % zu schnell |
| kleine Dreiecke mit Z (bis 16 Pixel breit) in der Mess-ROM | 20–38 % zu schnell. Für Szenen aus Spielen nennt die Quelle 3 % Fehler je Szene. |
| Flächen, die ganz am Z-Test scheitern | bis 94 % zu langsam |
| 32-Bit-Bild mit Z oder mit Lesen des Bildes | 12 % zu schnell |
| Laden aus dem Cache, Wert erst später gebraucht | 2 statt 1 Takt, also zu langsam |
| PI-DMA | Die Quelle maß ein EverDrive, kein Modul |

**Faustregel (angenommen, nicht gemessen):** Höchstens 80 % des Bildes verplanen. Bei 30 Bildern/s sind das rund 26 von 33 ms.
`--rdp spitze` gibt die untere Schranke nach Datenblatt; sie ist für kleine Dreiecke viel zu günstig.
Die Bildausgabe kommt von paraLLEl-RDP und gilt als bitgenau (Angabe des Projekts, nicht geprüft).

## Was für das Spiel daraus folgt

- **Zeilen sind teurer als Pixel.** Eine schmale Dreieckszeile mit Z kostet auf der Konsole rund 75 RCP-Takte (gemessen in der Quelle: 8x8-Dreieck mit Z 590 Takte, ohne Z 200).
- Beispiel Probe-ROM: 531 Dreiecke, 10.003 Zeilen, nur 1,1 Bildschirme Pixel. Nach Datenblatt 1,7 ms, nach dem Konsolenmodell 15,5 ms. Sie läuft mit 46 statt 60 Bildern/s.
- Also: Flächen zusammenfassen, verdeckte Flächen gar nicht erst schicken und Z weglassen, wo die Reihenfolge feststeht.
- Farbe, Z und CPU-Daten in **verschiedene 1-MB-Bänke** legen. Gemessen in der Quelle: Lesen ohne Cache in der Bank, in der gerade gezeichnet wird, dauert 46 % länger, in einer anderen nur 1 %. `zeilen_farbe_z_gleiche_bank` in `messwerte.json` soll 0 sein.

## Geprüft

- Zwei Läufe der Probe-ROM: drei verglichene Bilder und alle Zeiten je Bild gleich.
- Mit 4 MB RAM, mit Ton in Datei, aus einem frisch eingerichteten Ordner.
- Rückgaben 0 bis 4 je einmal ausgelöst, Absturz durch einen Schreibzugriff auf Adresse 0x40.
- Bilder der Probe- und der Eich-ROM angesehen: Mauer, Loch, fliegender Block, Schrift und Tabelle stimmen.

## Nicht geprüft

- Echte Hardware. Dafür `eichung.z64` und `probe.z64` auf eine Speicherkarte legen und die Tabelle vergleichen.
- Ein zweiter Emulator. gopher64 gibt es für den Mac, öffnet aber ein Fenster und nutzt denselben Zeichenkern; ein Vergleich hätte wenig gezeigt.
- PAL, Speichern (EEPROM, Controller Pak), Rumble, mehrere Controller.
- `gltf_to_t3d` ist gebaut, wurde aber nicht mit einem Modell benutzt.
