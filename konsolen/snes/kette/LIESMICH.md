# SNES-Kette

Stand 31.12.2026. Läuft auf Apple Silicon, ohne Fenster und ohne Ton.

```
./einrichten.sh          einmalig, holt alles nach ketten/snes/
./bauen.sh [name]        baut build/<name>/<name>.sfc   (Vorgabe: probe)
./pruefen.sh [name]      spielt den Prüfplan ab, Ende 0 = bestanden
```

| ROM | Zweck |
|---|---|
| `probe` | Kugel mit dem Steuerkreuz, A schlägt zu. Mode 1, HDMA-Himmel, Farbrechnung, Sprites, DMA, Ton |
| `messung` | prüft die Uhr des Emulators, vergleicht C mit Assembler |
| `sa1` | dasselbe C auf dem Zusatzprozessor SA-1 |

## Werkzeuge

| Teil | Version | Wofür |
|---|---|---|
| Calypsi 65816 | 5.19 | C99-Compiler, Assembler, Linker. **Nur x86_64, läuft über Rosetta 2.** Freie Nutzung, auch kommerziell; nicht quelloffen |
| MesenCE | 2.2.1 | Emulator mit Prüflauf und Lua. arm64, braucht SDL2 aus Homebrew |
| PVSnesLib | 4.8.0 | hier nur `wla-spc700` für den Tonprozessor; `816-tcc` als Vergleich. arm64 |
| bsnes | 11fa5e7 | zweiter Emulator zur Gegenprobe. Aus dem Quelltext gebaut, plus ein kleiner Patch, damit man das WRAM lesen kann |
| ca65 | 2.19 (Git 568b49d) | aus dem Quelltext gebaut, übersetzt ein 65816-Schnipsel. **Kein ROM damit gebaut**, nicht Teil von `einrichten.sh` |

Fällt Rosetta weg, bleiben PVSnesLib (C, WLA) und ca65. Eine Linux-Fassung von Calypsi gibt es auch nur für x86_64; in Docker nicht erprobt.

## Eigenes ROM anlegen

Ordner neben `probe/` anlegen. `bauen.sh` nimmt daraus:

- alle `*.c` und `*.s`, dazu `start/*.s` (Kopf, Vektoren, Start, Stoppuhr)
- `bilder.py ZIELORDNER`, falls vorhanden (erzeugt Daten für `.incbin`)
- `*.spc`: Tonprogramm, wird zu `<name>.bin`
- `auch`: Liste weiterer C-Dateien, Pfade ab diesem Ordner
- `SA1`: leere Marke, dann gilt der Speicherplan `start/sa1.scm`
- `ROM_KB=1024 ./bauen.sh …` für mehr ROM. Zusätzlich das Ende von `FastROM` in `start/*.scm` und die Größe in `start/kopf.s` anheben. Erprobt sind nur 512 KB.

Pflicht im eigenen Code: `main()` und ein NMI-Label `nmi_schnell`, das mit `rti` endet.

## Prüfplan

Beispiel: `probe/pruefplan.lua`. Bilder zählen ab 1.

| Aufruf | Wirkung |
|---|---|
| `p.taste(70, 109, "right")` | Taste halten, Bild 70 bis 109 |
| `p.foto(136, "riss")` | PNG 256 × 224 |
| `p.u8/u16/s16/u32(name, index)` | Variable über ihren C-Namen lesen, auch `static` |
| `p.schreib16(name, wert, index)` | Variable setzen |
| `p.miss("funktion")` | Takte je Aufruf; das ROM bleibt unverändert |
| `p.strecke("NMI", "nmi_schnell", "nmi_ende")` | Takte zwischen zwei Labels |
| `p.gleich`, `p.zwischen` | Prüfung, Fehlschlag gibt Ende 1 |
| `p.bei(bild, funktion)`, `p.ende(bild)` | Zeitpunkt, Schluss |

Ausgabe in `build/<name>/lauf/`: PNG, `bericht.txt`, `messung.csv`, `mesen.log`.
Endwerte: 1 Prüfung fehlgeschlagen, 2 Fehler im Prüfplan, 255 Frist abgelaufen (`BL_FRIST`, Vorgabe 120 s).

`p.miss` gilt für Funktionen, die der Compiler nicht einbettet. Der erste Aufruf je Rufstelle zählt nicht mit, Unterbrechungen sind enthalten.

Gegenprobe im zweiten Emulator, mit WAV-Datei des Tons (wird nicht abgespielt):

```
python3 werkzeug/zweitmeinung.py probe 420 70-109:right 130-131:a -- kugel_x treffer
```

## Wie weit stimmen die Zeiten?

**Gemessen.** Das ROM `messung` stoppt sich selbst mit den H/V-Zählern (Auflösung 4 Takte). Sollwerte aus den Hardware-Angaben: 6 Takte je Zyklus aus FastROM, 8 aus WRAM und SlowROM, DMA 8 je Byte, Speicherauffrischung 40 je Zeile.

| Stück | Mesen | bsnes | Abstand zum Soll |
|---|---|---|---|
| 1024 NOP, FastROM | 12.644 | 12.644 | −4 |
| 1024 NOP, SlowROM | 14.776 | 14.776 | 0 |
| 128 × LDA aus WRAM | 4.472 | 4.472 | 0 |
| DMA, 2048 Byte | 17.192 | 17.192 | +8 |

Alle acht Messwerte waren in beiden Emulatoren gleich. Beim SA-1 lagen sie bis zu 2,6 % auseinander, wenn beide Prozessoren ums ROM streiten.

**Urteil.** Haupt-CPU und DMA: für Budgets verlässlich. SA-1: 5 % Reserve einplanen **[angenommen]**. Auf einer echten Konsole lief nichts davon; die Sollwerte stammen aus Dokumentation.

**Was der Emulator nicht beweist.** Ob Mesen diese Fehler echter Konsolen nachbildet, ist nicht geprüft ([Errata](https://snes.nesdev.org/wiki/Errata)):

- DMA, die genau vor einer HDMA endet, kann die erste CPU-Version abstürzen lassen. DMA nur im VBlank oder bei abgeschalteter HDMA.
- HDMA auf `$2100` kann auf CPU-Version 2 eine spätere DMA verhindern.
- Helligkeit ändert sich auf der 1-Chip-Konsole langsam. Zum Abschalten `$8F` schreiben, nicht `$80`.

## C oder Assembler?

Gemessen: ein Lastdurchlauf über 700 Zellen (10 × 8 × 10), alle Fassungen mit gleichem Ergebnis. Ein Muster, nicht der echte Kern.

| Fassung | Takte | Anteil eines Bildes |
|---|---|---|
| `816-tcc` (PVSnesLib) | 883.318 | 247 % |
| Calypsi C, Felder | 621.152 | 174 % |
| Calypsi C, Wortfeld und Zeiger | 682.284 | 191 % |
| Assembler, gleiche Daten wie C | 359.988 | 101 % |
| Assembler, Gewicht als Wortfeld | 203.368 | 57 % |
| SA-1, Calypsi C | 213.580 | 60 % |
| SA-1, Assembler mit Wortfeld | 76.268 | 21 % |

- C für Ablauf und Spiellogik, Assembler für innere Schleifen.
- Der Datenaufbau zählt so viel wie die Sprache: ein Index, 16-Bit-Felder.
- Globale Felder mit Index sind in Calypsi schneller als Zeiger.
- Die SA-1-Werte gelten, wenn die Haupt-CPU im WRAM wartet. Wartet sie im ROM, sind es 288.120 und 100.016.
- Ein Modul mit SA-1 hat kein FastROM. Dasselbe `last_c` braucht dort auf der Haupt-CPU 728.164 Takte.
- Der `816-tcc`-Wert stammt aus `messung/tcc/vergleich.sh` und enthält die Unterbrechungen der PVSnesLib.

## SA-1

Der C-Code läuft dort unverändert: Datenbank `$40`, dann liegt jede Variable im BW-RAM an derselben 16-Bit-Adresse wie im WRAM. Beispiel in `sa1/`.

Multiplikation und Division gehen so nicht: mit `--target=snes` nutzt Calypsi Rechenregister, die nur die Haupt-CPU erreicht. Code für den SA-1 ohne diese Option übersetzen (nicht erprobt).

## Fallen

- **Fotos:** `emu.takeScreenshot()` lieferte im Schnelllauf manchmal ein altes Bild. Der Prüfstand nimmt `getScreenBuffer()` und schaltet das Auslassen von Bildern ab. Danach waren acht Läufe bitgleich.
- **Speicher beim Einschalten ist zufällig** (`BL_RAM`). Eine Fertig-Marke braucht deshalb einen festen Wert wie 4711, nicht „ungleich 0“.
- **Calypsi 5.19:** `(uint8_t)((uint32_t)feld >> 16)` mit fester Adresse bricht ab. Abhilfe: Funktion mit `noinline`. `scatter-to` im Speicherplan bricht den Linker ab; `rom_fertig.py` ersetzt es.
- **NMI:** ist in Assembler geschrieben und darf die Pseudoregister `_Dp` nicht anfassen, sonst zerstört er laufenden C-Code.
- **PPU-Multiplizierer:** Calypsi benutzt ihn. In Mode 7 mit `BL_CFLAGS=--no-ppu-mul` bauen.
- **Bank `$80`** ist die Datenbank: ROM-Tabellen in Bank 0 werden so mit 3,58 MHz gelesen.

## Nicht geprüft

- Mesen mit Fenster von Hand (`ketten/snes/mesen/Mesen.app`). Beim ersten Start fragt es nach einem Ordner.
- Echte Konsole, PAL, ROM über 512 KB, Speichern auf Batterie.
